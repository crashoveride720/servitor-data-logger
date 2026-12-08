# ESPHome firmware baseline

`data-logger.yaml` is the ESPHome Builder configuration. The SD SPI component is maintained in this repository under `components/sd_spi_card/` and is fetched directly from the public GitHub repository during validation/build. No component folder needs to be copied into Home Assistant.

## Normal update path

The YAML pins the component source to the `esp32-s3-offload-fix` branch and uses `refresh: 0s`, so ESPHome checks GitHub on each validation/build rather than waiting for the default daily refresh. Push component changes to that branch, then validate or install from ESPHome Builder. No GitHub token or local Git workflow is required for this public source.

## Local secrets

Create `secrets.yaml` from `secrets.yaml.example` in the ESPHome configuration directory. Fill in your own Home Assistant API encryption key, OTA password, Wi-Fi credentials, and web-server credentials. Keep `secrets.yaml` local; it is ignored by Git.

## Build context from the supplied install log

- ESPHome: 2026.11.1
- App version: 2026.11.1
- Target: ESP32-S3, `esp32-s3-devkitc-1`
- Framework: ESP-IDF 5.5.6
- Minimum ESPHome version declared by the YAML: 2026.4.0

The configuration routes syslog to a private LAN address and enables OTA/web access. Those are device configuration values, not GitHub authentication requirements.

## Recorded build warnings

The supplied ESPHome log reports GPIO19 and GPIO20 conflicts with USB-Serial-JTAG and recommends replacing password-based OTA with encryption. These are recorded observations only; this change does not alter the board pin assignments or OTA settings.

See [firmware build notes](../../docs/FIRMWARE_ARTIFACTS.md) for build guidance.
