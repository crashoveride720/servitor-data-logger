# Servitor Data Logger

Project home for the **2025 Yamaha YZF-R7 data logger**: firmware, hardware records, engineering notes, test status, and future development.

> **Prototype status:** The synthetic CAN receive → microSD CSV recording → Wi-Fi upload → server ingestion → receipt verification → local-file deletion pipeline passed a 20,000-frame mixed/random-traffic bench test on 2026-12-09, in addition to the earlier 18,000-frame endurance run. The 20,000-frame test recorded matching device receive/queue counts and server rows, zero reported SD drops or physical write failures, a verified SHA-256 receipt, and confirmed post-receipt CSV deletion. Motorcycle connector pinout, vehicle electrical compatibility, enclosure fitment, and road-use validation remain outstanding. Compiled firmware artifacts are intentionally excluded from this repository and should be generated through ESPHome Builder.

## Current snapshot

- **Controller:** UIICPAL ESP32-S3 N16R8 development board (16 MB flash, 8 MB PSRAM, dual USB-C), as recorded in the Servitor carrier-board project.
- **Carrier:** Servitor/Mimir ESP32-S3 carrier board, integrating CAN transceiver support, a removable SPI microSD module, GPIO screw terminals, and dedicated power input terminals.
- **Firmware:** ESPHome 2026.11.2 reported by the device during the December 8 test series; ESP-IDF framework.
- **Verified bench behavior:** Synthetic CAN traffic at 500 kbps passed fixed-frame endurance runs up to 18,000 records, a 20,000-transmission mixed/random-profile run, and a four-ride sequential-offload/recovery test totaling 9,133 server-verified records. The December 9 mixed run produced 20,000 device-received frames, 20,000 queued frames, and 20,000 server records, with zero reported SD drops, zero physical write failures, a verified SHA-256 receipt, and confirmed local CSV deletion. A separate four-file test verified sequential offload of 9,133 records across four rides, including recovery of an interrupted recording after a software reboot. The INFO logging configuration was used; no watchdog crash occurred during the run. Transient long-loop-operation warnings were observed and are documented. Details, equipment, command, branch, and findings are in [Bench Test Status and Findings](docs/BENCH_TESTING.md).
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

## December 11, 2026 — new hardware CAN receive validation

The new Edgehax S3 Pro ESP32-S3-WROOM-1 N16R8 board and TK109 SN65HVD230 CAN transceiver were validated on the bench with the ESPHome TWAI controller set to `NO_ACK` instead of `LISTENONLY`. A 2,000-frame mixed-profile run captured and queued all 2,000 records with a dashboard CAN Bus Error Count of 0. An 8,000-frame mixed-profile run then produced 8,000 server-committed records (195.5 KB), with receipt verification and confirmed local CSV deletion. The earlier repeatable 1,021-record result was not reproduced.

This is synthetic bench validation, not live-bike validation. The 200,000-frame and 500,000-frame overnight endurance runs are planned; results are pending. Hardware changes, pin assignments, test procedure, evidence, and limitations are documented in [December 11 CAN receive validation](docs/BENCH_TESTING.md#december-11-2026--new-esp32-s3-boardtransceiver-can-receive-validation).
