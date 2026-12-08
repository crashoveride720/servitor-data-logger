# Firmware Artifact Inventory

## Source available

The ESPHome configuration is committed at [`firmware/esphome/data-logger.yaml`](../firmware/esphome/data-logger.yaml). It was copied from the user-provided ESPHome Builder export without editing. The source folder initially supplied alongside the build artifacts contained no YAML or Git repository.

The separate `secrets.yaml` referenced by the configuration was not supplied and is not committed.

## Build context

From `data-logger-install.txt` in the supplied artifact bundle:

- ESPHome 2026.11.1
- App version 2026.11.1
- Target `esp32s3`
- ESP-IDF 5.5.6
- ESPHome config path in Home Assistant: `/config/esphome/data-logger.yaml`
- External component `https://github.com/vinodhalaharvi/esphome-sd-spi`, ref `v0.1.1`

The log reports warnings for GPIO19/GPIO20 use alongside USB-Serial-JTAG and for password-based OTA. The YAML remains unchanged so this is a preserved baseline.

## Compiled artifacts

The factory and OTA images were uploaded to [`firmware/artifacts/`](../firmware/artifacts/) after the user approved including them in the private repository. The ELF, MD5 sidecar, and raw build log remain local. SHA-256 values identify the exact files:

| File | Bytes | SHA-256 | Status |
|---|---:|---|---|
| `data-logger-firmware.elf` | 20,345,468 | `ec1b7e872dbc0e6674c3a24c262a4cc6b72b972b5e8693df7a04359477678ab1` | Local only |
| [`data-logger-firmware.factory.bin`](../firmware/artifacts/data-logger-firmware.factory.bin) | 1,065,120 | `cdb140c4a40b073605493cffcc3369df9de495f395e0d8a29dad49b564cb54c0` | Uploaded |
| `data-logger-firmware.factory.bin.md5` | 67 | `fc17f1cd21bdac6567e464a977f620c788055aec0ed682aab5bb215514fa2870` | Local only |
| [`data-logger-firmware.ota.bin`](../firmware/artifacts/data-logger-firmware.ota.bin) | 999,584 | `f3d26dbc3e665cdaa287e9bcc3492bb925984a51385d998c19681cb9bd5b0941` | Uploaded |
| `data-logger-install.txt` | 23,098 | `dbe7acfa871c8a1fd98f092d4410eea961c1bd129704abcaea42a42d535da27c` | Local only |

## Credential handling

The build log confirms password-based OTA is configured, and the YAML uses secret references for Wi-Fi, API encryption, OTA, and web authentication. The user approved uploading the factory and OTA binaries to this private repository with awareness that compiled images may contain those credential values. No secret values or `secrets.yaml` were added as text files. Keep the repository private; rotate embedded credentials before making the repository public or sharing the images beyond trusted collaborators.
