#pragma once

#ifdef USE_ESP32

#include "esphome/core/component.h"
#include "esphome/core/automation.h"
#include "esphome/core/helpers.h"
#include "esphome/components/sensor/sensor.h"

#include <string>
#include <vector>
#include <atomic>
#include <stdio.h>
#include <stdint.h>

#include "driver/sdspi_host.h"
#include "driver/spi_common.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

namespace esphome {
namespace sd_spi_card {

// One queued write. Fixed-size so the queue needs no heap allocation — an
// important property on an MCU where fragmentation kills long-running devices.
static const size_t SD_PATH_MAX = 64;
static const size_t SD_DATA_MAX = 192;

enum class WriteMode : uint8_t { APPEND, TRUNCATE, DELETE, FINALIZE };

struct SDWriteRequest {
  char path[SD_PATH_MAX];
  char data[SD_DATA_MAX];
  uint16_t len;
  WriteMode mode;
};

class SDSPICard : public Component {
 public:
  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::DATA; }

  // --- setters, called from generated code -------------------------------
  void set_clk_pin(uint8_t p) { this->clk_pin_ = p; }
  void set_mosi_pin(uint8_t p) { this->mosi_pin_ = p; }
  void set_miso_pin(uint8_t p) { this->miso_pin_ = p; }
  void set_cs_pin(uint8_t p) { this->cs_pin_ = p; }
  void set_mount_point(const std::string &m) { this->mount_point_ = m; }
  void set_format_if_mount_failed(bool f) { this->format_if_mount_failed_ = f; }
  void set_max_files(uint8_t n) { this->max_files_ = n; }
  void set_frequency_khz(uint32_t khz) { this->frequency_khz_ = khz; }
  void set_queue_depth(uint8_t d) { this->queue_depth_ = d; }
  // 1 = SPI2_HOST, 2 = SPI3_HOST. Matches the SPI_HOSTS map in __init__.py.
  void set_spi_host(uint8_t h) { this->spi_host_ = (spi_host_device_t) h; }

  void set_total_space_sensor(sensor::Sensor *s) { this->total_space_sensor_ = s; }
  void set_used_space_sensor(sensor::Sensor *s) { this->used_space_sensor_ = s; }
  void set_free_space_sensor(sensor::Sensor *s) { this->free_space_sensor_ = s; }

  // --- public API, safe to call from lambdas ------------------------------
  // These ENQUEUE work; they do not touch the card. They return false only if
  // the queue is full or the card is not mounted.
  bool append_file(const std::string &path, const std::string &data);
  bool append_file(const std::string &path, const char *data, size_t len);
  bool finalize_file(const std::string &path);
  bool write_file(const std::string &path, const std::string &data);
  bool delete_file(const std::string &path);

  // Flushes the queue and unmounts. Call before pulling the card.
  void unmount();

  bool is_mounted() const { return this->mounted_; }
  uint32_t get_dropped_writes() const { return this->dropped_.load(); }
  uint32_t get_successful_writes() const { return this->successful_writes_.load(); }
  uint32_t get_failed_writes() const { return this->failed_writes_.load(); }
  uint32_t get_queue_high_water() const { return this->queue_high_water_.load(); }
  void reset_queue_high_water() { this->queue_high_water_.store(0); }

  uint32_t pending_writes() const { return this->pending_writes_.load(); }
  uint32_t queued_writes() const { return this->queue_ != nullptr ? (uint32_t) uxQueueMessagesWaiting(this->queue_) : 0; }
  uint32_t writer_active() const { return this->in_flight_writes_.load(); }
  FILE *open_read_file(const std::string &path);
  bool read_file_chunk(FILE *file, uint8_t *buffer, size_t capacity, size_t *bytes_read, bool *eof);
  bool seek_read_file(FILE *file, long offset);
  bool close_read_file(FILE *file);
  size_t file_size(const std::string &path);
  bool file_exists(const std::string &path);
  // Returns true for present OR unknown; only returns false when absence is confirmed.
  bool file_exists_or_unknown(const std::string &path);
  bool create_empty_file(const std::string &path);
  std::vector<std::string> list_csv_files();

 protected:
  bool mount_();
  void update_space_();
  bool enqueue_(const std::string &path, const std::string &data, WriteMode mode);
  bool enqueue_(const std::string &path, const char *data, size_t len, WriteMode mode);
  bool flush_append_file_(bool close_file);
  void service_queue_();               // runs on the writer task
  void handle_request_(const SDWriteRequest &req);
  std::string full_path_(const std::string &path) const;

  static void writer_task_trampoline(void *param);

  // Every card access must hold this. The writer task and the main loop can
  // otherwise touch FATFS concurrently, and ESP-IDF's SDMMC protocol layer
  // does no locking of its own.
  //
  // IMPORTANT: callers on the main loop pass timeout_ms = 0 and skip their
  // work if the lock is busy. Blocking loop() on a slow card is exactly what
  // the writer task exists to avoid.
  bool lock_(uint32_t timeout_ms);
  void unlock_();

  uint8_t clk_pin_{0}, mosi_pin_{0}, miso_pin_{0}, cs_pin_{0};
  std::string mount_point_{"/sdcard"};
  bool format_if_mount_failed_{false};
  uint8_t max_files_{5};
  uint32_t frequency_khz_{10000};
  uint8_t queue_depth_{128};

  bool mounted_{false};
  std::atomic<uint32_t> dropped_{0};
  std::atomic<uint32_t> successful_writes_{0};
  std::atomic<uint32_t> failed_writes_{0};
  std::atomic<uint32_t> queue_high_water_{0};
  std::atomic<uint32_t> pending_writes_{0};
  std::atomic<uint32_t> in_flight_writes_{0};
  uint32_t last_space_update_{0};

  sdmmc_card_t *card_{nullptr};
  spi_host_device_t spi_host_{SPI2_HOST};

  QueueHandle_t queue_{nullptr};
  SemaphoreHandle_t mutex_{nullptr};
  TaskHandle_t writer_task_{nullptr};
  FILE *append_handle_{nullptr};
  std::string append_path_;
  uint32_t last_flush_ms_{0};

  sensor::Sensor *total_space_sensor_{nullptr};
  sensor::Sensor *used_space_sensor_{nullptr};
  sensor::Sensor *free_space_sensor_{nullptr};
};

// ---------------------------------------------------------------------------
// Actions
// ---------------------------------------------------------------------------
template<typename... Ts> class AppendFileAction : public Action<Ts...>, public Parented<SDSPICard> {
 public:
  TEMPLATABLE_VALUE(std::string, path)
  TEMPLATABLE_VALUE(std::string, data)
  void play(const Ts &...x) override {
    this->parent_->append_file(this->path_.value(x...), this->data_.value(x...));
  }
};

template<typename... Ts> class WriteFileAction : public Action<Ts...>, public Parented<SDSPICard> {
 public:
  TEMPLATABLE_VALUE(std::string, path)
  TEMPLATABLE_VALUE(std::string, data)
  void play(const Ts &...x) override {
    this->parent_->write_file(this->path_.value(x...), this->data_.value(x...));
  }
};

template<typename... Ts> class DeleteFileAction : public Action<Ts...>, public Parented<SDSPICard> {
 public:
  TEMPLATABLE_VALUE(std::string, path)
  void play(const Ts &...x) override { this->parent_->delete_file(this->path_.value(x...)); }
};

template<typename... Ts> class UnmountAction : public Action<Ts...>, public Parented<SDSPICard> {
 public:
  void play(const Ts &...x) override { this->parent_->unmount(); }
};

}  // namespace sd_spi_card
}  // namespace esphome

#endif  // USE_ESP32
