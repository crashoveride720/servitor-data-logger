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
  bool start(uint32_t seen, uint32_t queued, uint32_t dropped, bool incomplete, bool counters_valid);
  bool is_busy() const { return busy_.load(); }
 protected:
  static void task_entry(void *p);
  void run_();
  sd_spi_card::SDSPICard *sd_{nullptr};
  std::string url_base_, token_;
  std::atomic<bool> busy_{false};
  uint32_t frames_seen_{0}, frames_queued_{0}, dropped_{0};
  bool capture_incomplete_{false}, counters_valid_{false};
};
template<typename... Ts> class StartAction : public Action<Ts...>, public Parented<R7Offload> {
 public:
  TEMPLATABLE_VALUE(uint32_t, frames_seen)
  TEMPLATABLE_VALUE(uint32_t, frames_queued)
  TEMPLATABLE_VALUE(uint32_t, dropped_writes)
  TEMPLATABLE_VALUE(bool, capture_incomplete)
  TEMPLATABLE_VALUE(bool, counters_valid)
  void play(const Ts &...x) override {
    this->parent_->start(frames_seen_.value(x...), frames_queued_.value(x...),
      dropped_writes_.value(x...), capture_incomplete_.value(x...), counters_valid_.value(x...));
  }
};
}}
#endif
