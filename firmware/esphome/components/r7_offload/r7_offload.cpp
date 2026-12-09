#include "r7_offload.h"
#ifdef USE_ESP32
#include "esphome/core/log.h"
#include "esp_http_client.h"
#include "mbedtls/sha256.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <new>
#include <algorithm>
#include <inttypes.h>

namespace esphome { namespace r7_offload {
static const char *const TAG = "r7_offload";
static constexpr size_t CHUNK = 1024;

static const char *json_value_(const char *json, const char *key) {
  char quoted[40]; const size_t n = strlen(key);
  if (n + 3 > sizeof(quoted)) return nullptr;
  quoted[0]='"'; memcpy(quoted+1,key,n); quoted[n+1]='"'; quoted[n+2]='\0';
  const char *p=strstr(json,quoted); if (!p) return nullptr;
  p += n+2;
  while (*p==' '||*p=='\t'||*p=='\r'||*p=='\n') ++p;
  if (*p++!=':') return nullptr;
  while (*p==' '||*p=='\t'||*p=='\r'||*p=='\n') ++p;
  return p;
}
static bool verify_receipt_(const char *json,const char *hash,uint32_t rows) {
  const char *c=json_value_(json,"committed");
  if (!c||strncmp(c,"true",4)!=0||(c[4]!=','&&c[4]!='}'&&c[4]!=' ')) return false;
  const char *r=json_value_(json,"receipt"); if (!r||*r++!='"') return false;
  const char *e=strchr(r,'"'); if (!e||size_t(e-r)!=strlen(hash)||strncmp(r,hash,strlen(hash))) return false;
  const char *v=json_value_(json,"can_records"); if (!v||*v<'0'||*v>'9') return false;
  char *end=nullptr; unsigned long count=strtoul(v,&end,10);
  if (end==v||(*end!=','&&*end!='}'&&*end!=' '&&*end!='\r'&&*end!='\n')) return false;
  return count==rows;
}
void R7Offload::dump_config() {
  ESP_LOGCONFIG(TAG,"Sequential ride offload:");
  ESP_LOGCONFIG(TAG,"  Endpoint: %s",url_base_.c_str());
  ESP_LOGCONFIG(TAG,"  Worker active: %s",YESNO(busy_.load()));
}
bool R7Offload::start() {
  if (busy_.exchange(true)) { ESP_LOGW(TAG,"Offload already running"); return false; }
  if (!sd_||!sd_->is_mounted()) { busy_=false; ESP_LOGE(TAG,"SD unavailable; retaining rides"); return false; }
  if (xTaskCreate(&R7Offload::task_entry,"r7_offload",10240,this,tskIDLE_PRIORITY+2,nullptr)!=pdPASS) {
    busy_=false; ESP_LOGE(TAG,"Could not create offload worker"); return false;
  }
  ESP_LOGI(TAG,"Sequential offload worker started"); return true;
}
void R7Offload::task_entry(void *p) {
  auto *self=static_cast<R7Offload *>(p); self->run_(); self->busy_=false; vTaskDelete(nullptr);
}
void R7Offload::run_() {
  if (!sd_||!sd_->is_mounted()) return;
  for (uint32_t i=0;i<100&&sd_->pending_writes()!=0;++i) vTaskDelay(pdMS_TO_TICKS(100));
  if (sd_->pending_writes()!=0) { ESP_LOGW(TAG,"SD queue did not drain; retry later"); return; }
  auto files=sd_->list_csv_files();
  if (files.empty()) { ESP_LOGI(TAG,"No pending ride CSV files"); return; }
  for (const auto &path:files) {
    if (!sd_->is_mounted()) return;
    if (sd_->pending_writes()!=0) { ESP_LOGW(TAG,"Writes appeared; pausing queue"); return; }
    if (!upload_file_(path)) {
      ESP_LOGW(TAG,"Stopping queue after failure; remaining rides retained");
      return;
    }
    vTaskDelay(pdMS_TO_TICKS(250));
  }
}
bool R7Offload::upload_file_(const std::string &path) {
  const size_t size=sd_->file_size(path);
  if (!size) {
    if (!sd_->file_exists(path)) return true;
    // A power cut immediately after creating a ride can leave an empty CSV.
    // It contains no CAN records, so remove it rather than letting it block
    // every later ride in the sequential upload queue.
    ESP_LOGW(TAG,"%s is empty; deleting zero-record file",path.c_str());
    if (!sd_->delete_file(path)) return false;
    for (uint32_t i=0;i<100&&sd_->pending_writes()!=0;++i) vTaskDelay(pdMS_TO_TICKS(100));
    return sd_->pending_writes()==0 && !sd_->file_exists(path);
  }
  vTaskDelay(pdMS_TO_TICKS(1500));
  if (sd_->pending_writes()!=0||sd_->file_size(path)!=size) {
    ESP_LOGW(TAG,"%s changed during settle; retaining",path.c_str()); return false;
  }
  FILE *f=sd_->open_read_file(path);
  if (!f) { ESP_LOGE(TAG,"Cannot open %s",path.c_str()); return false; }
  auto *buf=new(std::nothrow) uint8_t[CHUNK];
  if (!buf) { sd_->close_read_file(f); return false; }
  mbedtls_sha256_context sha; mbedtls_sha256_init(&sha);
  bool ok=mbedtls_sha256_starts(&sha,0)==0; uint32_t rows=0;
  while(ok) {
    size_t n=0; bool eof=false;
    if(!sd_->read_file_chunk(f,buf,CHUNK,&n,&eof)){ok=false;break;}
    for(size_t i=0;i<n;++i) if(buf[i]=='\n') ++rows;
    if(n&&mbedtls_sha256_update(&sha,buf,n)!=0){ok=false;break;}
    if(eof||n==0) break; vTaskDelay(1);
  }
  uint8_t digest[32];
  if(ok&&mbedtls_sha256_finish(&sha,digest)!=0) ok=false;
  mbedtls_sha256_free(&sha);
  if(!ok||rows==0||!sd_->seek_read_file(f,0)) {
    delete[] buf; sd_->close_read_file(f); ESP_LOGE(TAG,"Hash/row validation failed for %s",path.c_str()); return false;
  }
  char hex[65]; for(size_t i=0;i<32;++i) snprintf(hex+i*2,3,"%02x",digest[i]); hex[64]=0;
  const std::string ride_id=std::string("r7-")+hex, url=url_base_+"/"+ride_id;
  esp_http_client_config_t cfg={}; cfg.url=url.c_str(); cfg.timeout_ms=30000; cfg.disable_auto_redirect=true;
  esp_http_client_handle_t client=esp_http_client_init(&cfg);
  if(!client){delete[] buf;sd_->close_read_file(f);return false;}
  esp_http_client_set_method(client,HTTP_METHOD_POST);
  const std::string auth=std::string("Bearer ")+token_;
  esp_http_client_set_header(client,"Authorization",auth.c_str());
  esp_http_client_set_header(client,"Content-Type","text/csv");
  esp_http_client_set_header(client,"X-Content-SHA256",hex);
  bool upload_ok=esp_http_client_open(client,size)==ESP_OK;
  while(upload_ok) {
    size_t n=0; bool eof=false;
    if(!sd_->read_file_chunk(f,buf,CHUNK,&n,&eof)){upload_ok=false;break;}
    if(n==0){if(!eof)upload_ok=false;break;}
    size_t sent=0;
    while(sent<n){int w=esp_http_client_write(client,reinterpret_cast<const char*>(buf+sent),n-sent);
      if(w<=0){upload_ok=false;break;} sent+=size_t(w);}
    if(eof)break; vTaskDelay(1);
  }
  sd_->close_read_file(f); delete[] buf;
  if(upload_ok) esp_http_client_fetch_headers(client);
  int status=esp_http_client_get_status_code(client);
  char response[1024]={}; size_t len=0; bool response_ok=upload_ok&&status==200;
  while(response_ok&&len<sizeof(response)-1){
    int got=esp_http_client_read(client,response+len,sizeof(response)-1-len);
    if(got==0)break; if(got<0){response_ok=false;break;} len+=size_t(got);
  }
  response[len]='\0'; esp_http_client_close(client); esp_http_client_cleanup(client);
  if(!response_ok||len==0||!verify_receipt_(response,hex,rows)){
    ESP_LOGW(TAG,"Upload not verified for %s (HTTP %d); retaining",path.c_str(),status); return false;
  }
  ESP_LOGI(TAG,"Verified receipt for %s (%" PRIu32 " records); deleting CSV",path.c_str(),rows);
  if(!sd_->delete_file(path)){ESP_LOGE(TAG,"Could not queue deletion for %s",path.c_str());return false;}
  for(uint32_t i=0;i<100&&sd_->pending_writes()!=0;++i)vTaskDelay(pdMS_TO_TICKS(100));
  if(sd_->pending_writes()==0&&!sd_->file_exists(path)){
    ESP_LOGI(TAG,"Deletion confirmed: %s",path.c_str()); return true;
  }
  ESP_LOGE(TAG,"Deletion not confirmed: %s",path.c_str()); return false;
}
}}
#endif
