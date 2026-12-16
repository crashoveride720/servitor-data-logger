#include "r7_offload.h"
#ifdef USE_ESP32
#include "esphome/core/log.h"
#include "esp_http_client.h"
#include "esp_timer.h"
#include "esp_err.h"
#include <ArduinoJson.h>
#include "psa/crypto.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <new>
#include <algorithm>
#include <inttypes.h>

namespace esphome { namespace r7_offload {
static const char *const TAG = "r7_offload";
static constexpr size_t CHUNK = 4096;
// Yield every 64 KiB rather than 256 KiB during hashing and upload.
static constexpr uint32_t YIELD_EVERY_CHUNKS = 16;

static bool verify_receipt_(const char *json, const char *hash, uint32_t rows) {
  // ArduinoJson is supplied as an ESP-IDF managed component. Keep receipt
  // validation strict: exact boolean, exact hash string, and an integral
  // record count matching the number of CSV rows.
  JsonDocument doc;
  const DeserializationError error = deserializeJson(doc, json);
  if (error) return false;

  const JsonVariantConst committed = doc["committed"];
  if (!committed.is<bool>() || !committed.as<bool>()) return false;

  const char *receipt = doc["receipt"].as<const char *>();
  if (receipt == nullptr || strcmp(receipt, hash) != 0) return false;

  const JsonVariantConst records = doc["can_records"];
  if (!records.is<double>()) return false;
  const double record_count = records.as<double>();
  return record_count >= 0.0 &&
         record_count <= static_cast<double>(UINT32_MAX) &&
         record_count == static_cast<double>(rows);
}

void R7Offload::dump_config() {
  ESP_LOGCONFIG(TAG,"Sequential ride offload:");
  ESP_LOGCONFIG(TAG,"  Endpoint: %s",url_base_.c_str());
  ESP_LOGCONFIG(TAG,"  Worker active: %s",YESNO(busy_.load()));
}
bool R7Offload::start() {
  if (busy_.exchange(true)) { ESP_LOGW(TAG,"Offload already running"); return false; }
  if (!sd_||!sd_->is_mounted()) { busy_=false; ESP_LOGE(TAG,"SD unavailable; retaining rides"); return false; }
  last_run_complete_ = false;
  last_run_had_pending_ = false;
  if (xTaskCreate(&R7Offload::task_entry,"r7_offload",10240,this,tskIDLE_PRIORITY+2,nullptr)!=pdPASS) {
    busy_=false; ESP_LOGE(TAG,"Could not create offload worker"); return false;
  }
  ESP_LOGI(TAG,"Sequential offload worker started"); return true;
}
void R7Offload::task_entry(void *p) {
  auto *self=static_cast<R7Offload *>(p);
  self->last_run_complete_ = self->run_();
  self->busy_ = false;
  vTaskDelete(nullptr);
}
bool R7Offload::run_() {
  if (!sd_||!sd_->is_mounted()) return false;
  for (uint32_t i=0;i<100&&sd_->pending_writes()!=0;++i) vTaskDelay(pdMS_TO_TICKS(100));
  if (sd_->pending_writes()!=0) { ESP_LOGW(TAG,"SD queue did not drain; retry later"); return false; }
  auto files=sd_->list_csv_files();
  last_run_had_pending_ = !files.empty();
  if (files.empty()) { ESP_LOGI(TAG,"No pending ride CSV files"); return true; }
  for (const auto &path:files) {
    if (!sd_->is_mounted()) return false;
    if (sd_->pending_writes()!=0) { ESP_LOGW(TAG,"Writes appeared; pausing queue"); return false; }
    if (!upload_file_(path)) {
      ESP_LOGW(TAG,"Stopping queue after failure; remaining rides retained");
      return false;
    }
  }
  // A marker-protected or otherwise skipped CSV must prevent a success result.
  return sd_->list_csv_files().empty();
}
bool R7Offload::upload_file_(const std::string &path) {
  // New-format rides retain this marker until recording has stopped, all
  // writes have drained, and capture counters prove no frame was lost.
  // Legacy rides without a marker remain eligible for their existing workflow.
  const std::string incomplete_marker = path + ".incomplete";
  if (sd_->file_exists_or_unknown(incomplete_marker)) {
    ESP_LOGE(TAG, "Retaining %s: integrity marker is present", path.c_str());
    return true;  // Skip this ride but continue processing later rides.
  }
  const size_t size=sd_->file_size(path);
  if (!size) {
    if (!sd_->file_exists(path)) return true;
    ESP_LOGW(TAG,"%s is empty; deleting zero-record file",path.c_str());
    if (!sd_->delete_file(path)) return false;
    for (uint32_t i=0;i<100&&sd_->pending_writes()!=0;++i) vTaskDelay(pdMS_TO_TICKS(100));
    return sd_->pending_writes()==0 && !sd_->file_exists(path);
  }
  if (sd_->pending_writes()!=0||sd_->file_size(path)!=size) {
    ESP_LOGW(TAG,"%s changed during settle; retaining",path.c_str()); return false;
  }
  FILE *f=sd_->open_read_file(path);
  if (!f) { ESP_LOGE(TAG,"Cannot open %s",path.c_str()); return false; }
  auto *buf=new(std::nothrow) uint8_t[CHUNK];
  if (!buf) { sd_->close_read_file(f); ESP_LOGE(TAG,"Buffer allocation failed; retaining %s",path.c_str()); return false; }

  // Hash the file without a delay on every 1 KB read. Yield only periodically
  // so the offload task does not monopolize the CPU.
  const psa_status_t psa_init_status = psa_crypto_init();
  if (psa_init_status != PSA_SUCCESS) {
    sd_->close_read_file(f);
    delete[] buf;
    ESP_LOGE(TAG, "PSA Crypto initialization failed: %d", (int) psa_init_status);
    return false;
  }
  const int64_t hash_start_us=esp_timer_get_time();
  psa_hash_operation_t hash_op = PSA_HASH_OPERATION_INIT;
  psa_status_t hash_status = psa_hash_setup(&hash_op, PSA_ALG_SHA_256);
  bool ok = (hash_status == PSA_SUCCESS);
  bool hash_active = ok;
  uint32_t rows=0, hash_chunks=0;
  while(ok) {
    size_t n=0; bool eof=false;
    if(!sd_->read_file_chunk(f,buf,CHUNK,&n,&eof)){ok=false;break;}
    for(size_t i=0;i<n;++i) if(buf[i]=='\n') ++rows;
    if(n) {
      hash_status = psa_hash_update(&hash_op, buf, n);
      if(hash_status != PSA_SUCCESS) { ok=false; break; }
    }
    ++hash_chunks;
    if(eof||n==0) break;
    if((hash_chunks % YIELD_EVERY_CHUNKS)==0) taskYIELD();
  }
  uint8_t digest[32];
  size_t digest_length=0;
  if(ok) {
    hash_status = psa_hash_finish(&hash_op, digest, sizeof(digest), &digest_length);
    if(hash_status != PSA_SUCCESS || digest_length != sizeof(digest)) ok=false;
    else hash_active = false;  // psa_hash_finish() terminates the operation.
  }
  if(hash_active) psa_hash_abort(&hash_op);
  const int64_t hash_ms=(esp_timer_get_time()-hash_start_us)/1000;
  if(!ok||rows==0||!sd_->seek_read_file(f,0)) {
    delete[] buf; sd_->close_read_file(f); ESP_LOGE(TAG,"Hash/row validation failed for %s",path.c_str()); return false;
  }
  char hex[65]; for(size_t i=0;i<32;++i) snprintf(hex+i*2,3,"%02x",digest[i]); hex[64]=0;
  ESP_LOGI(TAG,"Prepared %s: %u bytes, %" PRIu32 " rows; SHA-256 in %" PRId64 " ms",
           path.c_str(),(unsigned)size,rows,hash_ms);

  const std::string ride_id=std::string("r7-")+hex, url=url_base_+"/"+ride_id;
  esp_http_client_config_t cfg={}; cfg.url=url.c_str(); cfg.timeout_ms=60000; cfg.disable_auto_redirect=true;
  esp_http_client_handle_t client=esp_http_client_init(&cfg);
  if(!client){delete[] buf;sd_->close_read_file(f);ESP_LOGE(TAG,"HTTP client init failed; retaining %s",path.c_str());return false;}
  esp_http_client_set_method(client,HTTP_METHOD_POST);
  const std::string auth=std::string("Bearer ")+token_;
  esp_http_client_set_header(client,"Authorization",auth.c_str());
  esp_http_client_set_header(client,"Content-Type","text/csv");
  esp_http_client_set_header(client,"X-Content-SHA256",hex);

  const int64_t open_start_us=esp_timer_get_time();
  esp_err_t open_err=esp_http_client_open(client,size);
  const int64_t open_ms=(esp_timer_get_time()-open_start_us)/1000;
  bool upload_ok=(open_err==ESP_OK);
  if(!upload_ok) {
    ESP_LOGW(TAG,"HTTP open failed for %s: %s (0x%x), errno=%d, elapsed=%" PRId64 " ms",
             path.c_str(),esp_err_to_name(open_err),(unsigned)open_err,
             esp_http_client_get_errno(client),open_ms);
  } else {
    ESP_LOGI(TAG,"HTTP connection opened in %" PRId64 " ms; sending %u bytes",
             open_ms,(unsigned)size);
  }

  const int64_t send_start_us=esp_timer_get_time();
  size_t total_sent=0; uint32_t send_chunks=0;
  while(upload_ok) {
    size_t n=0; bool eof=false;
    if(!sd_->read_file_chunk(f,buf,CHUNK,&n,&eof)){upload_ok=false;ESP_LOGW(TAG,"SD read failed during upload at %u/%u bytes",(unsigned)total_sent,(unsigned)size);break;}
    if(n==0){if(!eof){upload_ok=false;ESP_LOGW(TAG,"Unexpected empty SD read during upload");}break;}
    size_t sent=0;
    while(sent<n) {
      int w=esp_http_client_write(client,reinterpret_cast<const char*>(buf+sent),n-sent);
      if(w<=0) {
        upload_ok=false;
        ESP_LOGW(TAG,"HTTP body write failed at %u/%u bytes: write=%d errno=%d",
                 (unsigned)(total_sent+sent),(unsigned)size,w,esp_http_client_get_errno(client));
        break;
      }
      sent+=size_t(w);
    }
    total_sent+=sent; ++send_chunks;
    if(!upload_ok||eof) break;
    if((send_chunks % YIELD_EVERY_CHUNKS)==0) taskYIELD();
  }
  const int64_t send_ms=(esp_timer_get_time()-send_start_us)/1000;
  ESP_LOGI(TAG,"HTTP body phase: %u/%u bytes in %" PRId64 " ms (%" PRIu32 " chunks)",
           (unsigned)total_sent,(unsigned)size,send_ms,send_chunks);
  sd_->close_read_file(f); delete[] buf;

  int64_t response_content_length=-1;
  int status=-1;
  bool response_ok=false;
  char response[1024]={}; size_t len=0;
  if(upload_ok&&total_sent==size) {
    const int64_t headers_start_us=esp_timer_get_time();
    response_content_length=esp_http_client_fetch_headers(client);
    const int64_t headers_ms=(esp_timer_get_time()-headers_start_us)/1000;
    status=esp_http_client_get_status_code(client);
    const int transport_errno=esp_http_client_get_errno(client);
    ESP_LOGI(TAG,"HTTP headers phase: result=%" PRId64 ", status=%d, errno=%d, elapsed=%" PRId64 " ms",
             response_content_length,status,transport_errno,headers_ms);
    response_ok=(status==200); // Unknown content length is valid for chunked responses.
    if(!response_ok) {
      ESP_LOGW(TAG,"HTTP response headers failed or unexpected status for %s (result=%" PRId64 ", HTTP %d, errno=%d)",
               path.c_str(),response_content_length,status,transport_errno);
    }
  } else if(upload_ok) {
    response_ok=false;
    ESP_LOGW(TAG,"HTTP body incomplete for %s: sent %u of %u bytes",
             path.c_str(),(unsigned)total_sent,(unsigned)size);
  }

  if(response_ok) {
    const int64_t read_start_us=esp_timer_get_time();
    bool response_complete=false;
    while(len<sizeof(response)-1) {
      int got=esp_http_client_read(client,response+len,sizeof(response)-1-len);
      if(got==0) { response_complete=true; break; }
      if(got<0) {
        response_ok=false;
        ESP_LOGW(TAG,"HTTP response read failed: got=%d errno=%d after %u bytes",
                 got,esp_http_client_get_errno(client),(unsigned)len);
        break;
      }
      len+=size_t(got);
    }
    if(response_ok&&!response_complete) {
      char extra;
      int got=esp_http_client_read(client,&extra,1);
      if(got>0) {
        response_ok=false;
        ESP_LOGW(TAG,"HTTP response exceeds %u-byte verification buffer",unsigned(sizeof(response)-1));
      } else if(got<0) {
        response_ok=false;
        ESP_LOGW(TAG,"HTTP response final read failed: errno=%d",esp_http_client_get_errno(client));
      } else {
        response_complete=true;
      }
    }
    response[len]='\0';
    const int64_t read_ms=(esp_timer_get_time()-read_start_us)/1000;
    ESP_LOGI(TAG,"HTTP response body: %u bytes, complete=%s, elapsed=%" PRId64 " ms",
             (unsigned)len,YESNO(response_complete),read_ms);
    response_ok=response_ok&&response_complete&&len>0;
  }
  const int final_errno=esp_http_client_get_errno(client);
  esp_http_client_close(client); esp_http_client_cleanup(client);

  if(!response_ok||!verify_receipt_(response,hex,rows)) {
    ESP_LOGW(TAG,"Upload not verified for %s (HTTP %d, errno=%d); retaining",
             path.c_str(),status,final_errno);
    return false;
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
