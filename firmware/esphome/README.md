# ESPHome firmware baseline

`data-logger.yaml` is copied unchanged from the user-provided ESPHome Builder export. It is the source configuration supplied for this import.

## Build context from the supplied install log

- ESPHome: 2026.11.1
- App version: 2026.11.1
- Target: ESP32-S3, `esp32-s3-devkitc-1`
- Framework: ESP-IDF 5.5.6
- Minimum ESPHome version declared by the YAML: 2026.4.0
- External component: `vinodhalaharvi/esphome-sd-spi`, ref `v0.1.1`

The YAML imports secret references. The corresponding `secrets.yaml` was not supplied and is intentionally not included. Use [`secrets.yaml.example`](secrets.yaml.example) to see the required key names; create your own local `secrets.yaml`, replace every placeholder, and do not commit it. The repository `.gitignore` excludes that file.

The configuration routes syslog to a private LAN address and enables OTA/web access. Review those settings before granting repository access or making the repository public. No credentials were included in the YAML export.

## Recorded build warnings

The supplied ESPHome log reports GPIO19 and GPIO20 conflict with the USB-Serial-JTAG interface, and recommends replacing the OTA password with encryption. These are recorded as observations only; the baseline YAML was not modified.

The factory and OTA binaries are stored in `../artifacts/` as approved for this private repository. They may contain credentials from Home Assistant secrets. Keep the repository private and rotate those credentials before any public release.

See [firmware artifact inventory](../../docs/FIRMWARE_ARTIFACTS.md) for build-file names and checksums.
