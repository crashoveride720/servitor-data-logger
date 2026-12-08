# ESPHome firmware baseline

`data-logger.yaml` is the ESPHome Builder configuration. The SD SPI component is maintained in this repository under `components/sd_spi_card/` and is fetched directly from the `esp32-s3-offload-fix` branch during validation/build. No component folder needs to be copied into Home Assistant.

## One-time private GitHub access

This repository is private, so ESPHome's Git client needs credentials to clone it.

1. Create a GitHub fine-grained personal access token restricted to this repository, with **Contents: Read-only** permission.
2. In the ESPHome configuration directory, create `secrets.yaml` from `secrets.yaml.example`.
3. Set `github_username` to `crashoveride720` and `github_token` to the token value.
4. Keep `secrets.yaml` local. Do not commit it or paste the token into the YAML.

ESPHome stores authenticated Git checkout details in its local `.esphome` cache. Treat the Home Assistant host and its backups as trusted locations. Revoke the token if that environment is compromised.

## Normal update path

The YAML pins the component source to `esp32-s3-offload-fix` and uses `refresh: 0s`, so ESPHome checks GitHub on each validation/build rather than waiting for the default daily refresh. Push component changes to that branch, then validate or install from ESPHome Builder. No local Git workflow is required.

## Build context from the supplied install log

- ESPHome: 2026.11.1
- App version: 2026.11.1
- Target: ESP32-S3, `esp32-s3-devkitc-1`
- Framework: ESP-IDF 5.5.6
- Minimum ESPHome version declared by the YAML: 2026.4.0

The YAML also imports Home Assistant and Wi-Fi secrets. The corresponding `secrets.yaml` was not supplied and is intentionally not included. Use `secrets.yaml.example` as the key list and retain your existing values.

The configuration routes syslog to a private LAN address and enables OTA/web access. Review those settings before granting repository access or making the repository public. No credential values are committed.

## Recorded build warnings

The supplied ESPHome log reports GPIO19 and GPIO20 conflicts with USB-Serial-JTAG and recommends replacing password-based OTA with encryption. These are recorded observations only; this change does not alter the board pin assignments or OTA settings.

See [firmware artifact inventory](../../docs/FIRMWARE_ARTIFACTS.md) for build-file names and checksums.
