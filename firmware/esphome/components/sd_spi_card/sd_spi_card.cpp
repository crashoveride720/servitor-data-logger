#include "sd_spi_card.h"

#ifdef USE_ESP32

#include "esphome/core/log.h"
#include <cstring>
#include <cstdio>
#include <sys/stat.h>
#include <sys/unistd.h>
#include <dirent.h>
#include <algorithm>
#include <cerrno>

namespace esphome {
namespace sd_spi_card {

static const char *const TAG = "sd_spi_card";

// ---------------------------------------------------------------------------
// Lifecycle
// ---------------------------------------------------------------------------
void SDSPICard::setup() {
  ESP_LOGCONFIG(TAG, "Setting up SD card over SPI...");

  this->mutex_ = xSemaphoreCreateMutex();
  if (this->mutex_ == nullptr) {
    ESP_LOGE(TAG, "Failed to allocate mutex");
    this->mark_failed();
    return;
  }

  this->queue_ = xQueueCreate(this->queue_depth_, sizeof(SDWriteRequest));
  if (this->queue_ == nullptr) {
    ESP_LOGE(TAG, "Failed to allocate write queue");
    this->mark_failed();
    return;
  }

  if (!this->mount_()) {
    // Do not mark_failed(): a missing card should not take the whole device
    // down. Everything else keeps running and enqueue_ simply returns false.
    ESP_LOGE(TAG, "SD card not mounted — writes will be dropped");
    return;
  }

  // 8 kB stack: FATFS plus stdio and the batched append buffer.
  // Priority 4 gives the writer more scheduling preference while keeping
  // the task below higher-priority system/driver work.
  BaseType_t ok = xTaskCreate(&SDSPICard::writer_task_trampoline, "sd_writer", 8192, this,
                              4, &this->writer_task_);
  if (ok != pdPASS) {
    ESP_LOGE(TAG, "Failed to start writer task");
    this->mark_failed();
    return;
  }

  this->update_space_();
}

void SDSPICard::loop() {
  // The main loop does nothing expensive. All card access is on the task.
  // Space figures are cheap-ish but still touch the filesystem, so throttle.
  const uint32_t now = millis();
  if (this->mounted_ && now - this->last_space_update_ > 60000) {
    this->last_space_update_ = now;
    this->update_space_();
  }
}

void SDSPICard::dump_config() {
  ESP_LOGCONFIG(TAG, "SD Card (SPI):");
  ESP_LOGCONFIG(TAG, "  CLK Pin: GPIO%u", this->clk_pin_);
  ESP_LOGCONFIG(TAG, "  MOSI Pin: GPIO%u", this->mosi_pin_);
  ESP_LOGCONFIG(TAG, "  MISO Pin: GPIO%u", this->miso_pin_);
  ESP_LOGCONFIG(TAG, "  CS Pin: GPIO%u", this->cs_pin_);
  ESP_LOGCONFIG(TAG, "  Mount point: %s", this->mount_point_.c_str());
  ESP_LOGCONFIG(TAG, "  Frequency: %u kHz", this->frequency_khz_);
  ESP_LOGCONFIG(TAG, "  Queue depth: %u", this->queue_depth_);
  ESP_LOGCONFIG(TAG, "  SPI host: SPI%d_HOST", (int) this->spi_host_ + 1);
  ESP_LOGCONFIG(TAG, "  Mounted: %s", YESNO(this->mounted_));

  if (this->mounted_ && this->card_ != nullptr) {
    ESP_LOGCONFIG(TAG, "  Card name: %s", this->card_->cid.name);
    ESP_LOGCONFIG(TAG, "  Card size: %llu MB",
                  ((uint64_t) this->card_->csd.capacity) * this->card_->csd.sector_size / (1024 * 1024));
  }
}

// ---------------------------------------------------------------------------
// Mounting
// ---------------------------------------------------------------------------
bool SDSPICard::mount_() {
  esp_err_t ret;

  sdmmc_host_t host = SDSPI_HOST_DEFAULT();
  host.slot = this->spi_host_;
  host.max_freq_khz = (int) this->frequency_khz_;

  spi_bus_config_t bus_cfg = {};
  bus_cfg.mosi_io_num = this->mosi_pin_;
  bus_cfg.miso_io_num = this->miso_pin_;
  bus_cfg.sclk_io_num = this->clk_pin_;
  bus_cfg.quadwp_io_num = -1;
  bus_cfg.quadhd_io_num = -1;
  bus_cfg.max_transfer_sz = 4000;

  ret = spi_bus_initialize(this->spi_host_, &bus_cfg, SDSPI_DEFAULT_DMA);
  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "spi_bus_initialize failed: %s", esp_err_to_name(ret));
    return false;
  }

  sdspi_device_config_t slot_config = SDSPI_DEVICE_CONFIG_DEFAULT();
  slot_config.gpio_cs = (gpio_num_t) this->cs_pin_;
  slot_config.host_id = this->spi_host_;

  esp_vfs_fat_sdmmc_mount_config_t mount_config = {};
  mount_config.format_if_mount_failed = this->format_if_mount_failed_;
  mount_config.max_files = this->max_files_;
  mount_config.allocation_unit_size = 16 * 1024;

  ret = esp_vfs_fat_sdspi_mount(this->mount_point_.c_str(), &host, &slot_config, &mount_config,
                                &this->card_);
  if (ret != ESP_OK) {
    if (ret == ESP_FAIL) {
      ESP_LOGE(TAG, "Mount failed. Card may not be FAT-formatted. "
                    "Set format_if_mount_failed: true to format it (destroys data).");
    } else {
      ESP_LOGE(TAG, "Card init failed: %s. Check wiring and that the card is seated.",
               esp_err_to_name(ret));
    }
    spi_bus_free(this->spi_host_);
    return false;
  }

  this->mounted_ = true;
  ESP_LOGI(TAG, "SD card mounted at %s", this->mount_point_.c_str());
  return true;
}

// ---------------------------------------------------------------------------
// Public API — these only enqueue
// ---------------------------------------------------------------------------
bool SDSPICard::append_file(const std::string &path, const std::string &data) {
  return this->enqueue_(path, data.data(), data.size(), WriteMode::APPEND);
}

bool SDSPICard::append_file(const std::string &path, const char *data, size_t len) {
  return this->enqueue_(path, data, len, WriteMode::APPEND);
}

bool SDSPICard::finalize_file(const std::string &path) {
  return this->enqueue_(path, nullptr, 0, WriteMode::FINALIZE);
}

bool SDSPICard::write_file(const std::string &path, const std::string &data) {
  return this->enqueue_(path, data.data(), data.size(), WriteMode::TRUNCATE);
}

bool SDSPICard::delete_file(const std::string &path) {
  return this->enqueue_(path, nullptr, 0, WriteMode::DELETE);
}

bool SDSPICard::enqueue_(const std::string &path, const std::string &data, WriteMode mode) {
  return this->enqueue_(path, data.data(), data.size(), mode);
}

bool SDSPICard::enqueue_(const std::string &path, const char *data, size_t len, WriteMode mode) {
  if (!this->mounted_ || this->queue_ == nullptr) {
    this->dropped_++;
    return false;
  }
  if (path.size() >= SD_PATH_MAX || len >= SD_DATA_MAX || (len > 0 && data == nullptr)) {
    ESP_LOGW(TAG, "Path or data too long (max %u / %u), dropping",
             (unsigned) SD_PATH_MAX - 1, (unsigned) SD_DATA_MAX - 1);
    this->dropped_++;
    return false;
  }

  SDWriteRequest req = {};
  strncpy(req.path, path.c_str(), SD_PATH_MAX - 1);
  if (len > 0) memcpy(req.data, data, len);
  req.len = (uint16_t) len;
  req.mode = mode;

  // Zero timeout: never block the caller. A full queue means the card cannot
  // keep up, and dropping is better than stalling the main loop.
  this->pending_writes_.fetch_add(1);
  if (xQueueSend(this->queue_, &req, 0) != pdTRUE) {
    this->pending_writes_.fetch_sub(1);
    this->dropped_++;
    ESP_LOGW(TAG, "Write queue full, dropped (total dropped: %lu)", (unsigned long) this->dropped_.load());
    return false;
  }
  const uint32_t pending = this->pending_writes_.load();
  uint32_t high = this->queue_high_water_.load();
  while (pending > high && !this->queue_high_water_.compare_exchange_weak(high, pending)) {}
  return true;
}

// ---------------------------------------------------------------------------
// Writer task
// ---------------------------------------------------------------------------
bool SDSPICard::lock_(uint32_t timeout_ms) {
  if (this->mutex_ == nullptr)
    return false;
  return xSemaphoreTake(this->mutex_, pdMS_TO_TICKS(timeout_ms)) == pdTRUE;
}

void SDSPICard::unlock_() {
  if (this->mutex_ != nullptr)
    xSemaphoreGive(this->mutex_);
}

void SDSPICard::writer_task_trampoline(void *param) {
  static_cast<SDSPICard *>(param)->service_queue_();
}

bool SDSPICard::flush_append_file_(bool close_file) {
  if (this->append_handle_ == nullptr)
    return true;

  bool ok = fflush(this->append_handle_) == 0;
  if (close_file) {
    if (fclose(this->append_handle_) != 0)
      ok = false;
    this->append_handle_ = nullptr;
    this->append_path_.clear();
  }
  this->last_flush_ms_ = millis();
  if (!ok)
    ESP_LOGE(TAG, "Failed to flush%s active ride file", close_file ? "/close" : "");
  return ok;
}

void SDSPICard::service_queue_() {
  SDWriteRequest req;
  for (;;) {
    // Sleep indefinitely when no ride file is open. Once recording opens an
    // append handle, wake periodically so buffered data is flushed at the
    // existing 250 ms cadence. Incoming requests always wake the task early.
    const TickType_t wait_ticks =
        this->append_handle_ != nullptr ? pdMS_TO_TICKS(250) : portMAX_DELAY;
    if (xQueueReceive(this->queue_, &req, wait_ticks) != pdTRUE) {
      if (this->lock_(0)) {
        if (this->append_handle_ != nullptr && !this->flush_append_file_(false)) {
          this->failed_writes_++;
          this->flush_append_file_(true);
        }
        this->unlock_();
      }
      continue;
    }
    this->in_flight_writes_.fetch_add(1);
    // Sample the outstanding count from the consumer side as well. This
    // catches short peaks that can be missed if the writer preempts enqueue_.
    const uint32_t pending_at_dequeue = this->pending_writes_.load();
    uint32_t high_at_dequeue = this->queue_high_water_.load();
    while (pending_at_dequeue > high_at_dequeue &&
           !this->queue_high_water_.compare_exchange_weak(high_at_dequeue, pending_at_dequeue)) {}

    // Coalesce consecutive appends to the same file. Keep the ride CSV open
    // across batches, flush periodically, and close it only during finalization.
    if (req.mode == WriteMode::APPEND) {
      char batch[SD_DATA_MAX * 16];
      size_t batch_len = req.len;
      uint32_t batch_count = 1;
      memcpy(batch, req.data, req.len);

      while (batch_count < 16 && uxQueueMessagesWaiting(this->queue_) > 0) {
        SDWriteRequest next = {};
        if (xQueuePeek(this->queue_, &next, 0) != pdTRUE)
          break;
        if (next.mode != WriteMode::APPEND || strcmp(next.path, req.path) != 0)
          break;
        // Check capacity before removing the request. If it cannot fit,
        // leave it queued for the next writer iteration.
        if (batch_len + next.len > sizeof(batch))
          break;
        if (xQueueReceive(this->queue_, &next, 0) != pdTRUE)
          break;
        memcpy(batch + batch_len, next.data, next.len);
        batch_len += next.len;
        batch_count++;
      }

      bool write_ok = false;
      if (this->lock_(5000)) {
        const std::string path = this->full_path_(req.path);
        if (this->append_handle_ != nullptr && this->append_path_ != req.path) {
          write_ok = this->flush_append_file_(true);
        } else {
          write_ok = true;
        }

        if (write_ok && this->append_handle_ == nullptr) {
          this->append_handle_ = fopen(path.c_str(), "a");
          if (this->append_handle_ != nullptr) {
            this->append_path_ = req.path;
            this->last_flush_ms_ = millis();
          } else {
            write_ok = false;
            ESP_LOGE(TAG, "Failed to open %s for batched append", path.c_str());
          }
        }

        if (write_ok) {
          const size_t written = fwrite(batch, 1, batch_len, this->append_handle_);
          write_ok = written == batch_len;
          if (!write_ok) {
            ESP_LOGE(TAG, "Batched append failed for %s: wrote %u of %u bytes",
                     path.c_str(), (unsigned) written, (unsigned) batch_len);
            this->flush_append_file_(true);
          } else if ((uint32_t)(millis() - this->last_flush_ms_) >= 250U) {
            write_ok = this->flush_append_file_(false);
            if (!write_ok)
              this->flush_append_file_(true);
          }
        }
        this->unlock_();
      } else {
        ESP_LOGW(TAG, "Timed out waiting for card lock, dropping batched write");
      }

      if (write_ok) {
        this->successful_writes_.fetch_add(1);
      } else {
        this->dropped_.fetch_add(batch_count);
        this->failed_writes_.fetch_add(1);
      }
      this->pending_writes_.fetch_sub(batch_count);
      this->in_flight_writes_.fetch_sub(1);
      continue;
    }

    // Non-append operations retain their original ordering and behavior.
    if (!this->lock_(5000)) {
      ESP_LOGW(TAG, "Timed out waiting for card lock, dropping write");
      this->dropped_++;
      this->failed_writes_++;
      this->pending_writes_.fetch_sub(1);
      continue;
    }
    this->handle_request_(req);
    this->unlock_();
    this->pending_writes_.fetch_sub(1);
    this->in_flight_writes_.fetch_sub(1);
  }
}

void SDSPICard::handle_request_(const SDWriteRequest &req) {
  if (req.mode == WriteMode::FINALIZE) {
    // There is only one active append handle. Close it regardless of path
    // so a prior incomplete ride cannot remain buffered across finalization.
    const bool flushed = this->append_handle_ == nullptr || this->flush_append_file_(true);
    if (!flushed) {
      this->failed_writes_++;
      ESP_LOGE(TAG, "Ride finalization failed while flushing %s; integrity marker retained", req.path);
      return;
    }

    const std::string marker = this->full_path_(std::string(req.path) + ".incomplete");
    if (::remove(marker.c_str()) != 0 && errno != ENOENT) {
      this->failed_writes_++;
      ESP_LOGE(TAG, "Ride finalization could not remove integrity marker %s", marker.c_str());
      return;
    }
    this->successful_writes_++;
    ESP_LOGI(TAG, "Ride file finalized and integrity marker cleared: %s", req.path);
    return;
  }

  if (this->append_handle_ != nullptr && this->append_path_ == req.path) {
    if (!this->flush_append_file_(true))
      this->failed_writes_++;
  }

  const std::string path = this->full_path_(req.path);

  if (req.mode == WriteMode::DELETE) {
    if (::remove(path.c_str()) != 0) {
      ESP_LOGW(TAG, "Failed to delete %s", path.c_str());
      this->failed_writes_++;
    } else {
      ESP_LOGD(TAG, "Deleted %s", path.c_str());
      this->successful_writes_++;
    }
    return;
  }

  const char *fmode = (req.mode == WriteMode::APPEND) ? "a" : "w";
  FILE *f = fopen(path.c_str(), fmode);
  if (f == nullptr) {
    ESP_LOGE(TAG, "Failed to open %s for writing", path.c_str());
    this->failed_writes_++;
    return;
  }

  const size_t written = fwrite(req.data, 1, req.len, f);
  const int close_result = fclose(f);
  if (written != req.len || close_result != 0) {
    ESP_LOGE(TAG, "Write failed for %s: wrote %u of %u bytes; fclose=%d", path.c_str(),
             (unsigned) written, (unsigned) req.len, close_result);
    this->failed_writes_++;
  } else {
    this->successful_writes_++;
    ESP_LOGV(TAG, "Wrote %u bytes to %s", (unsigned) written, path.c_str());
  }
}

std::string SDSPICard::full_path_(const std::string &path) const {
  if (!path.empty() && path[0] == '/')
    return this->mount_point_ + path;
  return this->mount_point_ + "/" + path;
}

size_t SDSPICard::file_size(const std::string &path) {
  if (path.empty()) return 0;
  if (!this->mounted_)
    return 0;
  // Short timeout — this is usually called from a lambda on the main loop.
  if (!this->lock_(1000)) {
    ESP_LOGW(TAG, "file_size: card busy");
    return 0;
  }
  struct stat st;
  const bool ok = stat(this->full_path_(path).c_str(), &st) == 0;
  this->unlock_();
  return ok ? (size_t) st.st_size : 0;
}

bool SDSPICard::file_exists(const std::string &path) {
  if (!this->mounted_ || !this->lock_(1000)) return false;
  struct stat st;
  const bool ok = stat(this->full_path_(path).c_str(), &st) == 0 && S_ISREG(st.st_mode);
  this->unlock_();
  return ok;
}

bool SDSPICard::file_exists_or_unknown(const std::string &path) {
  if (!this->mounted_) return true;
  if (!this->lock_(5000)) {
    ESP_LOGW(TAG, "file_exists_or_unknown: card busy; treating state as unknown");
    return true;
  }
  struct stat st;
  const int result = stat(this->full_path_(path).c_str(), &st);
  const int stat_errno = errno;
  this->unlock_();
  if (result == 0) return true;
  // ENOENT is the only result that proves the marker is absent.
  return stat_errno != ENOENT;
}

bool SDSPICard::create_empty_file(const std::string &path) {
  if (!this->mounted_ || !this->lock_(1000)) return false;
  const std::string full = this->full_path_(path);
  FILE *f = fopen(full.c_str(), "wb");
  const bool ok = f != nullptr && fclose(f) == 0;
  this->unlock_();
  if (!ok) ESP_LOGE(TAG, "Could not create ride file %s", full.c_str());
  return ok;
}

std::vector<std::string> SDSPICard::list_csv_files() {
  std::vector<std::string> files;
  if (!this->mounted_ || !this->lock_(1000)) return files;
  DIR *dir = opendir(this->mount_point_.c_str());
  if (dir != nullptr) {
    struct dirent *entry;
    while ((entry = readdir(dir)) != nullptr) {
      const std::string name(entry->d_name);
      if (name.size() > 4 && name.compare(name.size() - 4, 4, ".csv") == 0 &&
          name.find('/') == std::string::npos) files.push_back(name);
    }
    closedir(dir);
  }
  this->unlock_();
  std::sort(files.begin(), files.end());
  return files;
}

FILE *SDSPICard::open_read_file(const std::string &path) {
  if (!this->mounted_ || !this->lock_(1000)) return nullptr;
  FILE *file = fopen(this->full_path_(path).c_str(), "rb");
  this->unlock_();
  return file;
}
bool SDSPICard::read_file_chunk(FILE *file, uint8_t *buffer, size_t capacity, size_t *bytes_read, bool *eof) {
  if (!file || !buffer || !bytes_read || !eof || !this->mounted_ || !this->lock_(1000)) return false;
  const size_t count = fread(buffer, 1, capacity, file);
  const bool err = ferror(file) != 0, at_eof = feof(file) != 0;
  this->unlock_(); *bytes_read = count; *eof = at_eof;
  return !err;
}
bool SDSPICard::seek_read_file(FILE *file, long offset) {
  if (!file || !this->mounted_ || !this->lock_(1000)) return false;
  const bool ok = fseek(file, offset, SEEK_SET) == 0; this->unlock_(); return ok;
}
bool SDSPICard::close_read_file(FILE *file) {
  if (!file) return true;
  if (!this->mounted_ || !this->lock_(1000)) return false;
  const bool ok = fclose(file) == 0; this->unlock_(); return ok;
}

void SDSPICard::update_space_() {
  if (!this->mounted_)
    return;

  // esp_vfs_fat_info() takes the VFS mount point and hands back byte counts
  // directly. The earlier f_getfree() approach reached into FATFS internals
  // and had to guess the drive number, which failed on the C6.
  // Zero timeout. This runs on the main loop; if the writer task holds the
  // card we simply skip this update and try again in 60 seconds.
  if (!this->lock_(0)) {
    ESP_LOGV(TAG, "Space update skipped, card busy");
    return;
  }

  uint64_t total = 0, freeb = 0;
  esp_err_t err = esp_vfs_fat_info(this->mount_point_.c_str(), &total, &freeb);
  this->unlock_();

  if (err != ESP_OK) {
    ESP_LOGW(TAG, "esp_vfs_fat_info failed: %s", esp_err_to_name(err));
    return;
  }

  if (this->total_space_sensor_ != nullptr)
    this->total_space_sensor_->publish_state((float) total);
  if (this->free_space_sensor_ != nullptr)
    this->free_space_sensor_->publish_state((float) freeb);
  if (this->used_space_sensor_ != nullptr)
    this->used_space_sensor_->publish_state((float) (total - freeb));
}

// ---------------------------------------------------------------------------
// Unmount — call before physically removing the card
// ---------------------------------------------------------------------------
void SDSPICard::unmount() {
  if (!this->mounted_)
    return;

  // Let any queued writes drain first, up to two seconds.
  if (this->queue_ != nullptr) {
    for (int i = 0; i < 100 && this->pending_writes_.load() > 0; i++) {
      vTaskDelay(pdMS_TO_TICKS(100));
    }
    if (this->pending_writes_.load() > 0) {
      ESP_LOGE(TAG, "Unmount: writes are still pending; leaving card mounted");
      return;
    }
  }

  if (!this->lock_(5000)) {
    ESP_LOGE(TAG, "Unmount: timed out waiting for card lock");
    return;
  }

  if (!this->flush_append_file_(true)) {
    ESP_LOGE(TAG, "Unmount: active ride file could not be flushed; leaving card mounted");
    this->unlock_();
    return;
  }

  esp_err_t err = esp_vfs_fat_sdcard_unmount(this->mount_point_.c_str(), this->card_);
  this->unlock_();

  if (err != ESP_OK) {
    ESP_LOGE(TAG, "Unmount failed: %s", esp_err_to_name(err));
    return;
  }

  this->mounted_ = false;
  this->card_ = nullptr;
  ESP_LOGI(TAG, "SD card unmounted — safe to remove");
}

}  // namespace sd_spi_card
}  // namespace esphome

#endif  // USE_ESP32