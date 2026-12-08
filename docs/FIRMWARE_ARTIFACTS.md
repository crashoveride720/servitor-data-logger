# Firmware Build Notes

## Source available

The ESPHome configuration is committed at [`firmware/esphome/data-logger.yaml`](../firmware/esphome/data-logger.yaml). The corresponding local `secrets.yaml` is not committed.

## Build context

The preserved build record identifies:

- ESPHome 2026.11.1
- App version 2026.11.1
- Target `esp32s3`
- ESP-IDF 5.5.6
- ESPHome config path in Home Assistant: `/config/esphome/data-logger.yaml`

The original build log reported warnings for GPIO19/GPIO20 use alongside USB-Serial-JTAG and for password-based OTA. The YAML baseline was preserved; verify these settings before relying on a new build.

## Compiled artifacts

Compiled firmware images are intentionally excluded from this repository. Factory images, OTA images, ELF files, MD5 sidecars, and raw build logs should be retained privately and generated through ESPHome Builder when needed.

The previously uploaded factory and OTA binaries have been removed from the current branch contents. This file does not publish their hashes or download links.

## Credential handling

The ESPHome configuration references local secrets for Wi-Fi, API encryption, OTA, and web authentication. Keep `secrets.yaml` out of Git. Any credentials that were embedded in previously compiled images should be rotated before the repository is made public or those images are shared.
