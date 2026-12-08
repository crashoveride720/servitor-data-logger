# Servitor Data Logger

Project home for the **2025 Yamaha YZF-R7 data logger**: firmware, hardware records, engineering notes, test status, and future development.

> **Prototype status:** The synthetic CAN receive → microSD CSV recording → Wi-Fi upload → server ingestion → receipt verification → local-file deletion pipeline passed bench tests through an approximately one-hour, 18,000-frame run on 2026-12-08. Motorcycle connector pinout, vehicle electrical compatibility, enclosure fitment, and road-use validation remain outstanding. Compiled firmware artifacts are intentionally excluded from this repository and should be generated through ESPHome Builder.

## Current snapshot

- **Controller:** UIICPAL ESP32-S3 N16R8 development board (16 MB flash, 8 MB PSRAM, dual USB-C), as recorded in the Servitor carrier-board project.
- **Carrier:** Servitor/Mimir ESP32-S3 carrier board, integrating CAN transceiver support, a removable SPI microSD module, GPIO screw terminals, and dedicated power input terminals.
- **Firmware:** ESPHome 2026.11.2 reported by the device during the December 8 test series; ESP-IDF framework.
- **Verified bench behavior:** Synthetic standard CAN frames at 500 kbps, ID 0x123, DLC 8 were recorded and uploaded. Tests passed at 5,000, 10,000, 9,000 (approximately 30 minutes), and 18,000 (approximately one hour) records. The 18,000-record server row reported 575.9 KB and SHA-256 82c6de41841810d936528158546c111671a7f6f754928b578ff80fc08d41829a; the device verified the receipt and confirmed local CSV deletion. Details are in [Bench Test Status and Findings](docs/BENCH_TESTING.md).
- **SD diagnostics:** Live pending writes, queue high-water, physical writer success/failure counters, per-ride received/queued frame counters, and active CSV size are exposed in the dashboard. During the 30-minute and one-hour runs, queue high water remained 1, dropped writes and physical write failures remained 0.
- **Historian:** A separate Historian CAN transmit test reports error-passive and BUS OFF. That fault remains under investigation and is not evidence of a Data Logger receive-path failure.
- **Mechanical fit:** 92 × 58 mm enclosure reported; board mounts on ABS standoffs. Final fit and dimensions still need confirmation against the assembled hardware.
- **Bike connection:** Six-pin Yamaha diagnostic harness is planned/in progress. Connector pinout and electrical characteristics are **unverified**; do not connect based only on the logger's MCU GPIO configuration.
- **Remaining physical work:** Secure electronics in enclosure, pin and verify the motorcycle connector, install the ordered 3 mm prewired status LED, then perform controlled vehicle integration.

## Repository map

- [Project overview](docs/PROJECT_OVERVIEW.md)
- [Hardware specification](docs/HARDWARE_SPECIFICATION.md)
- [Bill of materials](docs/BOM.md)
- [Power architecture](docs/POWER_ARCHITECTURE.md)
- [Wiring and diagnostic interface](docs/WIRING_AND_DIAGNOSTIC.md)
- [Bench test status and findings](docs/BENCH_TESTING.md)
- [Firmware build notes](docs/FIRMWARE_ARTIFACTS.md)
- [Roadmap](docs/ROADMAP.md)
- `firmware/esphome/data-logger.yaml` — ESPHome configuration.
- [Dark Logger S3-PRO evaluation proposal](docs/DARK_LOGGER_PROPOSAL.md) — proposed pinout, manufacturer pinout image, rationale, and ESPHome Builder configuration.
- `firmware/esphome/data-logger-s3pro-proposed.yaml` — separate, unvalidated S3-PRO proposal; does not replace the tested baseline.
- `firmware/esphome/components/` — custom SD-card and offload components.
- `firmware/esphome/README.md` — build context and secret handling notes.

## Evidence labels

- **Recorded** means described in the project conversation or an existing project document.
- **Verified** means confirmed against the physical build, source, measurement, or test record.
- **Unverified / TBD** means no primary evidence is currently available.

Electrical values and connector pin assignments are intentionally left unfilled until verified. Do not use this repository as a wiring instruction for connecting to the motorcycle.

## Related hardware reference

The [mimir-breakout-board repository](https://github.com/crashoveride720/mimir-breakout-board) documents the ESP32-S3 carrier and its reference modules. Details copied into this project are attributed there and should be checked against the actual logger assembly.

## Importing firmware

The supplied YAML is preserved at `firmware/esphome/data-logger.yaml`. The corresponding local `secrets.yaml` and original ESPHome folder were not supplied. Compiled firmware artifacts are intentionally excluded from Git; build them through ESPHome Builder when needed.

## License

No license has been selected for this repository yet.