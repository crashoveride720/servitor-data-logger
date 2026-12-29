#pragma once

#ifdef USE_ESP32

#include "esphome/components/canbus/canbus.h"
#include "esphome/core/component.h"

#include <esp_twai.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

namespace esphome::esp32_can {

enum CanMode : uint8_t {
  CAN_MODE_NORMAL = 0,
  CAN_MODE_LISTEN_ONLY = 1,
  CAN_MODE_NO_ACK = 2,
};

class ESP32Can final : public canbus::Canbus {
 public:
  void set_rx(int rx) { rx_ = rx; }
  void set_tx(int tx) { tx_ = tx; }
  void set_mode(CanMode mode) { mode_ = mode; }
  void set_tx_queue_len(uint32_t tx_queue_len) { tx_queue_len_ = tx_queue_len; }
  void set_rx_queue_len(uint32_t rx_queue_len) { rx_queue_len_ = rx_queue_len; }
  void set_tx_enqueue_timeout_ms(uint32_t timeout_ms) { tx_enqueue_timeout_ticks_ = pdMS_TO_TICKS(timeout_ms); }
  canbus::CanStatus get_status() override;

 protected:
  bool setup_internal() override;
  canbus::CanEventFlags get_events() override;
  canbus::Error send_message(canbus::CanFrame *frame) override;
  canbus::Error read_message(canbus::CanFrame *frame) override;
  void handle_bus_off_recovery_();

  static bool on_rx_done_(twai_node_handle_t node, const twai_rx_done_event_data_t *edata, void *user_ctx);
  static bool on_state_change_(twai_node_handle_t node, const twai_state_change_event_data_t *edata, void *user_ctx);
  static bool on_error_(twai_node_handle_t node, const twai_error_event_data_t *edata, void *user_ctx);

  int rx_{-1};
  int tx_{-1};
  CanMode mode_{CAN_MODE_NORMAL};
  bool recovery_pending_{false};
  TickType_t tx_enqueue_timeout_ticks_{0};
  optional<uint32_t> tx_queue_len_{};
  optional<uint32_t> rx_queue_len_{};
  twai_node_handle_t twai_handle_{nullptr};
  QueueHandle_t rx_queue_{nullptr};
  volatile uint32_t pending_events_{0};
  volatile bool rx_queue_full_{false};
};

}  // namespace esphome::esp32_can

#endif
