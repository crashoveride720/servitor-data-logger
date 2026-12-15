#pragma once
#ifdef USE_ESP32
#include "esphome/core/component.h"
#include "esphome/core/automation.h"
#include "esphome/components/sd_spi_card/sd_spi_card.h"
#include <string>
#include <atomic>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace esphome { namespace r7_offload {
class R7Offload : public Component {
 public:
  void setup() override {}
  void dump_config() override;
  void set_sd(sd_spi_card::SDSPICard *sd) { sd_ = sd; }
  void set_url_base(const std::string &v) { url_base_ = v; }
  void set_token(const std::string &v) { token_ = v; }
  bool start();
  bool is_busy() const { return busy_.load(); }
  bool last_run_complete() const { return last_run_complete_.load(); }
  bool last_run_had_pending() const { return last_run_had_pending_.load(); }
 protected:
  static void task_entry(void *p);
  bool run_();
  bool upload_file_(const std::string &path);
  sd_spi_card::SDSPICard *sd_{nullptr};
  std::string url_base_, token_;
  std::atomic<bool> busy_{false};
  std::atomic<bool> last_run_complete_{false};
  std::atomic<bool> last_run_had_pending_{false};
};
template<typename... Ts> class StartAction : public Action<Ts...>, public Parented<R7Offload> {
 public:
  void play(const Ts &...x) override { this->parent_->start(); }
};
}}
#endif
