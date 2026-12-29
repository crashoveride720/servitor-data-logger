#ifdef USE_ESP32
#include "esp32_can.h"
#include "esphome/core/log.h"

#include <esp_twai_onchip.h>
#include <algorithm>
#include <cstring>

namespace esphome::esp32_can {

ESPHOME_LOG_TAG(TAG, "esp32_can");

namespace {
constexpr uint32_t EVENT_PASSIVE = 1U << 0;
constexpr uint32_t EVENT_ACTIVE = 1U << 1;
constexpr uint32_t EVENT_BUS_OFF = 1U << 2;
constexpr uint32_t EVENT_RX_QUEUE_FULL = 1U << 3;
constexpr uint32_t DEFAULT_TX_QUEUE_LEN = 5;
constexpr uint32_t DEFAULT_RX_QUEUE_LEN = 5;

bool get_bitrate(canbus::CanSpeed bitrate, uint32_t *rate) {
  switch (bitrate) {
    case canbus::CAN_1KBPS: *rate = 1000; return true;
    case canbus::CAN_5KBPS: *rate = 5000; return true;
    case canbus::CAN_10KBPS: *rate = 10000; return true;
    case canbus::CAN_12K5BPS: *rate = 12500; return true;
    case canbus::CAN_16KBPS: *rate = 16000; return true;
    case canbus::CAN_20KBPS: *rate = 20000; return true;
    case canbus::CAN_25KBPS: *rate = 25000; return true;
    case canbus::CAN_50KBPS: *rate = 50000; return true;
    case canbus::CAN_100KBPS: *rate = 100000; return true;
    case canbus::CAN_125KBPS: *rate = 125000; return true;
    case canbus::CAN_250KBPS: *rate = 250000; return true;
    case canbus::CAN_500KBPS: *rate = 500000; return true;
    case canbus::CAN_800KBPS: *rate = 800000; return true;
    case canbus::CAN_1000KBPS: *rate = 1000000; return true;
    default: return false;
  }
}
}  // namespace

bool ESP32Can::setup_internal() {
  uint32_t bitrate = 0;
  if (!get_bitrate(this->bit_rate_, &bitrate)) {
    ESP_LOGE(TAG, "Unsupported CAN bitrate");
    return false;
  }

  const uint32_t rx_depth = this->rx_queue_len_.value_or(DEFAULT_RX_QUEUE_LEN);
  if (rx_depth == 0 || rx_depth > UINT16_MAX) {
    ESP_LOGE(TAG, "Invalid RX queue depth: %" PRIu32, rx_depth);
    return false;
  }

  this->rx_queue_ = xQueueCreate(rx_depth, sizeof(canbus::CanFrame));
  if (this->rx_queue_ == nullptr) {
    ESP_LOGE(TAG, "Failed to allocate CAN RX queue (%" PRIu32 " frames)", rx_depth);
    return false;
  }

  twai_onchip_node_config_t config = {};
  config.io_cfg.tx = static_cast<gpio_num_t>(this->tx_);
  config.io_cfg.rx = static_cast<gpio_num_t>(this->rx_);
  config.io_cfg.quanta_clk_out = GPIO_NUM_NC;
  config.io_cfg.bus_off_indicator = GPIO_NUM_NC;
  config.bit_timing.bitrate = bitrate;
  config.tx_queue_depth = this->tx_queue_len_.value_or(DEFAULT_TX_QUEUE_LEN);
  config.fail_retry_cnt = -1;
  if (this->mode_ == CAN_MODE_LISTEN_ONLY) {
    config.flags.enable_listen_only = true;
    ESP_LOGI(TAG, "CAN bus configured in LISTEN_ONLY mode");
  } else if (this->mode_ == CAN_MODE_NO_ACK) {
    // The new driver's self-test mode suppresses ACK checking while still allowing bus traffic.
    config.flags.enable_self_test = true;
    ESP_LOGI(TAG, "CAN bus configured in NO_ACK mode");
  }

  if (twai_new_node_onchip(&config, &this->twai_handle_) != ESP_OK) {
    ESP_LOGE(TAG, "Failed to create TWAI node");
    return false;
  }

  const twai_event_callbacks_t callbacks = {
      .on_rx_done = &ESP32Can::on_rx_done_,
      .on_state_change = &ESP32Can::on_state_change_,
      .on_error = &ESP32Can::on_error_,
  };
  if (twai_node_register_event_callbacks(this->twai_handle_, &callbacks, this) != ESP_OK) {
    ESP_LOGE(TAG, "Failed to register TWAI callbacks");
    twai_node_delete(this->twai_handle_);
    this->twai_handle_ = nullptr;
    return false;
  }

  if (twai_node_enable(this->twai_handle_) != ESP_OK) {
    ESP_LOGE(TAG, "Failed to enable TWAI node");
    twai_node_delete(this->twai_handle_);
    this->twai_handle_ = nullptr;
    return false;
  }

  ESP_LOGI(TAG, "TWAI node enabled at %" PRIu32 " bps; RX queue=%" PRIu32, bitrate, rx_depth);
  return true;
}

bool ESP32Can::on_rx_done_(twai_node_handle_t node, const twai_rx_done_event_data_t *, void *user_ctx) {
  auto *self = static_cast<ESP32Can *>(user_ctx);
  uint8_t data[canbus::CAN_MAX_DATA_LENGTH] = {};
  twai_frame_t rx_frame = {};
  rx_frame.buffer = data;
  rx_frame.buffer_len = sizeof(data);

  if (twai_node_receive_from_isr(node, &rx_frame) != ESP_OK) {
    return false;
  }

  canbus::CanFrame frame{};
  frame.can_id = rx_frame.header.id;
  frame.use_extended_id = rx_frame.header.ide;
  frame.remote_transmission_request = rx_frame.header.rtr;
  frame.can_data_length_code = static_cast<uint8_t>(std::min<uint16_t>(rx_frame.header.dlc, canbus::CAN_MAX_DATA_LENGTH));
  if (!frame.remote_transmission_request) {
    memcpy(frame.data, data, frame.can_data_length_code);
  }

  BaseType_t higher_priority_task_woken = pdFALSE;
  if (xQueueSendFromISR(self->rx_queue_, &frame, &higher_priority_task_woken) != pdTRUE) {
    __atomic_fetch_or(&self->pending_events_, EVENT_RX_QUEUE_FULL, __ATOMIC_RELAXED);
  }
  return higher_priority_task_woken == pdTRUE;
}

bool ESP32Can::on_state_change_(twai_node_handle_t, const twai_state_change_event_data_t *edata, void *user_ctx) {
  auto *self = static_cast<ESP32Can *>(user_ctx);
  if (edata->new_sta == TWAI_ERROR_BUS_OFF) {
    __atomic_store_n(&self->recovery_pending_, true, __ATOMIC_RELEASE);
    __atomic_fetch_or(&self->pending_events_, EVENT_BUS_OFF, __ATOMIC_RELAXED);
  } else if (edata->new_sta == TWAI_ERROR_PASSIVE) {
    __atomic_fetch_or(&self->pending_events_, EVENT_PASSIVE, __ATOMIC_RELAXED);
  } else if (edata->new_sta == TWAI_ERROR_ACTIVE) {
    __atomic_fetch_or(&self->pending_events_, EVENT_ACTIVE, __ATOMIC_RELAXED);
  }
  return false;
}

bool ESP32Can::on_error_(twai_node_handle_t, const twai_error_event_data_t *, void *) {
  return false;
}

canbus::CanEventFlags ESP32Can::get_events() {
  if (this->twai_handle_ == nullptr) {
    return {};
  }

  const uint32_t events = __atomic_exchange_n(&this->pending_events_, 0, __ATOMIC_ACQ_REL);
  canbus::CanEventFlags result = static_cast<canbus::CanEventFlags>(0);
  if (events & EVENT_PASSIVE) result = static_cast<canbus::CanEventFlags>(result | canbus::CAN_EVENT_PASSIVE);
  if (events & EVENT_ACTIVE) result = static_cast<canbus::CanEventFlags>(result | canbus::CAN_EVENT_ACTIVE);
  if (events & EVENT_BUS_OFF) result = static_cast<canbus::CanEventFlags>(result | canbus::CAN_EVENT_BUS_OFF);
  if (events & EVENT_RX_QUEUE_FULL) result = static_cast<canbus::CanEventFlags>(result | canbus::CAN_EVENT_RX_QUEUE_FULL);

  if (__atomic_load_n(&this->recovery_pending_, __ATOMIC_ACQUIRE)) {
    this->handle_bus_off_recovery_();
  }
  return result;
}

void ESP32Can::handle_bus_off_recovery_() {
  if (!__atomic_load_n(&this->recovery_pending_, __ATOMIC_ACQUIRE) || this->twai_handle_ == nullptr) {
    return;
  }
  const esp_err_t err = twai_node_recover(this->twai_handle_);
  if (err == ESP_OK) {
    __atomic_store_n(&this->recovery_pending_, false, __ATOMIC_RELEASE);
    this->status_clear_error();
  } else if (err != ESP_ERR_INVALID_STATE) {
    this->status_set_error(LOG_STR("Recovery after bus off failed"));
    ESP_LOGW(TAG, "TWAI bus-off recovery request failed: %s", esp_err_to_name(err));
  }
}

canbus::CanStatus ESP32Can::get_status() {
  canbus::CanStatus status{};
  if (this->twai_handle_ == nullptr) {
    return status;
  }

  twai_node_status_t node_status{};
  twai_node_record_t record{};
  if (twai_node_get_info(this->twai_handle_, &node_status, &record) != ESP_OK) {
    ESP_LOGD(TAG, "Failed to get TWAI node status");
    return status;
  }

  status.bus_off = node_status.state == TWAI_ERROR_BUS_OFF;
  status.rx_error_counter = static_cast<uint8_t>(std::min<uint16_t>(node_status.rx_error_count, UINT8_MAX));
  status.tx_error_counter = static_cast<uint8_t>(std::min<uint16_t>(node_status.tx_error_count, UINT8_MAX));
  status.bus_error_count = record.bus_err_num;
  // The new driver does not expose the legacy TX-failed, RX-missed, RX-overrun, or arbitration-lost counters.
  // Leave those fields at CAN_STATUS_UNSET rather than reporting fabricated equivalents.
  return status;
}

canbus::Error ESP32Can::send_message(canbus::CanFrame *frame) {
  if (this->mode_ == CAN_MODE_LISTEN_ONLY || this->twai_handle_ == nullptr) {
    return canbus::ERROR_FAIL;
  }
  if (frame->can_data_length_code > canbus::CAN_MAX_DATA_LENGTH) {
    return canbus::ERROR_FAILTX;
  }

  twai_frame_t message{};
  message.header.id = frame->can_id;
  message.header.ide = frame->use_extended_id;
  message.header.rtr = frame->remote_transmission_request;
  message.header.dlc = frame->can_data_length_code;
  message.buffer = frame->remote_transmission_request ? nullptr : frame->data;
  message.buffer_len = frame->remote_transmission_request ? 0 : frame->can_data_length_code;

  const int timeout_ms = static_cast<int>(pdTICKS_TO_MS(this->tx_enqueue_timeout_ticks_));
  const esp_err_t err = twai_node_transmit(this->twai_handle_, &message, timeout_ms);
  if (err == ESP_OK) {
    return canbus::ERROR_OK;
  }
  if (err == ESP_ERR_TIMEOUT) {
    return canbus::ERROR_ALLTXBUSY;
  }
  return canbus::ERROR_FAILTX;
}

canbus::Error ESP32Can::read_message(canbus::CanFrame *frame) {
  if (this->rx_queue_ == nullptr) {
    return canbus::ERROR_FAIL;
  }
  return xQueueReceive(this->rx_queue_, frame, 0) == pdTRUE ? canbus::ERROR_OK : canbus::ERROR_NOMSG;
}

}  // namespace esphome::esp32_can

#endif
