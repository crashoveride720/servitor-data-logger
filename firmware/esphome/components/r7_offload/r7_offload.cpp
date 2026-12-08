#include "r7_offload.h"
#ifdef USE_ESP32
#include "esphome/core/log.h"
#include "esp_http_client.h"
#include "mbedtls/sha256.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <new>
#include <inttypes.h>

namespace esphome { namespace r7_offload {
static const char *const TAG = "r7_offload";
static constexpr const char *CSV_PATH = "can_test.csv";
static constexpr size_t CHUNK = 1024;

static const char *json_value_(const char *json, const char *key) {
  char quoted[40];
  const size_t key_len = strlen(key);
  if (key_len + 3 > sizeof(quoted)) return nullptr;
  quoted[0] = '"';
  memcpy(quoted + 1, key, key_len);
  quoted[key_len + 1] = '"';
  quoted[key_len + 2] = '\0';
  const char *p = strstr(json, quoted);
  if (p == nullptr) return nullptr;
  p += key_len + 2;
  while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') ++p;
  if (*p++ != ':') return nullptr;
  while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') ++p;
  return p;
}

static bool verify_receipt_(const char *json, const char *expected_hash, uint32_t expected_rows) {
  const char *committed = json_value_(json, "committed");
  if (committed == nullptr || strncmp(committed, "true", 4) != 0 ||
      (committed[4] != ',' && committed[4] != '}' && committed[4] != ' ')) return false;

  const char *receipt = json_value_(json, "receipt");
  if (receipt == nullptr || *receipt++ != '"') return false;
  const char *receipt_end = strchr(receipt, '"');
  if (receipt_end == nullptr || static_cast<size_t>(receipt_end - receipt) != strlen(expected_hash) ||
      strncmp(receipt, expected_hash, strlen(expected_hash)) != 0) return false;

  const char *records = json_value_(json, "can_records");
  if (records == nullptr || *records < '0' || *records > '9') return false;
  char *end = nullptr;
  unsigned long value = strtoul(records, &end, 10);
  if (end == records || (*end != ',' && *end != '}' && *end != ' ' && *end != '\r' && *end != '\n')) return false;
  return value == expected_rows;
}

void R7Offload::dump_config() {
  ESP_LOGCONFIG(TAG, "R7 cooperative offload:");
  ESP_LOGCONFIG(TAG, "  Endpoint: %s", url_base_.c_str());
  ESP_LOGCONFIG(TAG, "  Worker active: %s", YESNO(busy_.load()));
}

bool R7Offload::start(uint32_t seen, uint32_t queued, uint32_t dropped, bool incomplete, bool counters_valid) {
  if (busy_.exchange(true)) {
    ESP_LOGW(TAG, "Offload already running");
    return false;
  }
  if (sd_ == nullptr || !sd_->is_mounted()) {
    busy_ = false;
    ESP_LOGE(TAG, "SD unavailable; retaining ride");
    return false;
  }
  frames_seen_ = seen; frames_queued_ = queued; dropped_ = dropped;
  capture_incomplete_ = incomplete; counters_valid_ = counters_valid;
  BaseType_t ok = xTaskCreate(&R7Offload::task_entry, "r7_offload", 10240, this, tskIDLE_PRIORITY + 2, nullptr);
  if (ok != pdPASS) {
    busy_ = false;
    ESP_LOGE(TAG, "Could not create offload worker; retaining ride");
    return false;
  }
  ESP_LOGI(TAG, "Offload worker started; ESPHome loop remains available");
  return true;
}

void R7Offload::task_entry(void *p) {
  auto *self = static_cast<R7Offload *>(p);
  self->run_();
  self->busy_ = false;
  vTaskDelete(nullptr);
}

void R7Offload::run_() {
  if (sd_ == nullptr || !sd_->is_mounted()) return;
  // Wait for queued CAN writes to reach FAT before taking a stable snapshot.
  for (uint32_t i = 0; i < 100 && sd_->pending_writes() != 0; ++i) vTaskDelay(pdMS_TO_TICKS(100));
  if (sd_->pending_writes() != 0) {
    ESP_LOGW(TAG, "SD write queue did not drain; retaining CSV");
    return;
  }
  const size_t size_before = sd_->file_size(CSV_PATH);
  if (size_before == 0) { ESP_LOGI(TAG, "No ride CSV to upload"); return; }
  vTaskDelay(pdMS_TO_TICKS(1500));
  if (sd_->pending_writes() != 0 || sd_->file_size(CSV_PATH) != size_before) {
    ESP_LOGW(TAG, "Ride file changed during settle period; retaining CSV");
    return;
  }
  FILE *f = sd_->open_read_file(CSV_PATH);
  if (!f) { ESP_LOGE(TAG, "Could not open CSV; retaining it"); return; }
  auto *buf = new (std::nothrow) uint8_t[CHUNK];
  if (!buf) { sd_->close_read_file(f); ESP_LOGE(TAG, "Buffer allocation failed"); return; }

  mbedtls_sha256_context sha;
  mbedtls_sha256_init(&sha);
  bool ok = mbedtls_sha256_starts(&sha, 0) == 0;
  uint32_t rows = 0;
  while (ok) {
    size_t n = 0; bool eof = false;
    if (!sd_->read_file_chunk(f, buf, CHUNK, &n, &eof)) { ok = false; break; }
    for (size_t i = 0; i < n; ++i) if (buf[i] == '\n') ++rows;
    if (n && mbedtls_sha256_update(&sha, buf, n) != 0) { ok = false; break; }
    if (eof || n == 0) break;
    vTaskDelay(1);
  }
  uint8_t digest[32];
  if (ok && mbedtls_sha256_finish(&sha, digest) != 0) ok = false;
  mbedtls_sha256_free(&sha);
  if (!ok || !sd_->seek_read_file(f, 0)) {
    delete[] buf; sd_->close_read_file(f);
    ESP_LOGE(TAG, "Hash/rewind failed; retaining CSV"); return;
  }
  char hex[65];
  for (size_t i = 0; i < 32; ++i) snprintf(hex + i * 2, 3, "%02x", digest[i]);
  hex[64] = 0;

  bool capture_ok = rows > 0;
  if (counters_valid_) {
    capture_ok = capture_ok && !capture_incomplete_ && dropped_ == 0 &&
      frames_seen_ == frames_queued_ && frames_queued_ == rows;
    if (!capture_ok) {
      ESP_LOGE(TAG, "Capture mismatch: seen=%" PRIu32 " queued=%" PRIu32 " rows=%" PRIu32 " dropped=%" PRIu32,
        frames_seen_, frames_queued_, rows, dropped_);
    }
  } else {
    ESP_LOGW(TAG, "Retrying retained CSV after reboot; server receipt and row count required");
  }
  if (!capture_ok) {
    delete[] buf; sd_->close_read_file(f); return;
  }

  std::string ride_id = std::string("r7-") + hex;
  std::string url = url_base_ + "/" + ride_id;
  esp_http_client_config_t cfg = {};
  cfg.url = url.c_str(); cfg.timeout_ms = 30000; cfg.disable_auto_redirect = true;
  esp_http_client_handle_t client = esp_http_client_init(&cfg);
  if (!client) { delete[] buf; sd_->close_read_file(f); ESP_LOGE(TAG, "HTTP init failed"); return; }
  esp_http_client_set_method(client, HTTP_METHOD_POST);
  std::string auth = std::string("Bearer ") + token_;
  esp_http_client_set_header(client, "Authorization", auth.c_str());
  esp_http_client_set_header(client, "Content-Type", "text/csv");
  esp_http_client_set_header(client, "X-Content-SHA256", hex);
  bool upload_ok = esp_http_client_open(client, size_before) == ESP_OK;
  while (upload_ok) {
    size_t n = 0; bool eof = false;
    if (!sd_->read_file_chunk(f, buf, CHUNK, &n, &eof)) { upload_ok = false; break; }
    if (n == 0) { if (!eof) upload_ok = false; break; }
    size_t sent = 0;
    while (sent < n) {
      int w = esp_http_client_write(client, reinterpret_cast<const char *>(buf + sent), n - sent);
      if (w <= 0) { upload_ok = false; break; }
      sent += static_cast<size_t>(w);
    }
    if (eof) break;
    vTaskDelay(1);
  }
  sd_->close_read_file(f);
  delete[] buf;
  if (upload_ok) esp_http_client_fetch_headers(client);
  int status = esp_http_client_get_status_code(client);
  char response[1024] = {};
  size_t response_len = 0;
  bool response_ok = upload_ok && status == 200;
  while (response_ok && response_len < sizeof(response) - 1) {
    int got = esp_http_client_read(client, response + response_len,
                                   sizeof(response) - 1 - response_len);
    if (got == 0) break;
    if (got < 0) { response_ok = false; break; }
    response_len += static_cast<size_t>(got);
  }
  response[response_len] = '\0';
  esp_http_client_close(client); esp_http_client_cleanup(client);
  bool receipt_ok = response_ok && response_len > 0 &&
                    verify_receipt_(response, hex, rows);
  if (!upload_ok || status != 200 || !receipt_ok) {
    ESP_LOGW(TAG, "Upload not verified (HTTP %d); retaining CSV for retry", status);
    return;
  }
  ESP_LOGI(TAG, "Server receipt verified for %s; requesting CSV deletion", ride_id.c_str());
  if (!sd_->delete_file(CSV_PATH)) {
    ESP_LOGE(TAG, "Could not queue CSV deletion; retaining it");
    return;
  }
  for (uint32_t i = 0; i < 100 && sd_->pending_writes() != 0; ++i) vTaskDelay(pdMS_TO_TICKS(100));
  if (sd_->pending_writes() == 0 && sd_->file_size(CSV_PATH) == 0)
    ESP_LOGI(TAG, "CSV deletion confirmed after verified server receipt");
  else
    ESP_LOGE(TAG, "CSV deletion not confirmed; file retained for retry");
}
}}
#endif
