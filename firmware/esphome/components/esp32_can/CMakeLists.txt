idf_component_register(
  SRCS "esp32_can.cpp"
  INCLUDE_DIRS "."
  REQUIRES esp_driver_twai esp_hal_twai
)
