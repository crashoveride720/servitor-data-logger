# Servitor Data Logger

Project home for the **2025 Yamaha YZF-R7 data logger**: firmware, hardware records, engineering notes, test status, and future development.

> **Prototype status:** The hardened `possible-hardware` firmware has passed the reported end-to-end synthetic bench workflow through a 1,000,000-frame ride. The December 14 series comprised 11 rides and 1,740,000 total frames; all rides were ultimately verified by server SHA-256 receipts and deleted locally only after verification. Across the reported runs, CAN errors, SD dropped writes, and SD failed batches were all zero. The 500K and 1M uploads required retries after first-attempt HTTP failures/timeouts. This does not validate live Yamaha R7 traffic, connector pinout, vehicle electrical compatibility, or road use. See [December 2026 hardened firmware and endurance testing](docs/DECEMBER_2026_ENDURANCE_TESTING.md) and [Bench Test Status and Findings](docs/BENCH_TESTING.md) for scope and evidence limitations.

## Current snapshot

- **Controller:** ESP32-S3-WROOM-1 N16R8 development board (16 MB flash, 8 MB PSRAM) used in the current endurance test assembly.
- **Storage:** Current test assembly uses the board's onboard microSD slot with a 32 GB PNY card. This differs from the earlier separate SD-module prototype.
- **Firmware:** Latest regression build: ESPHome 2026.12.0 with ESP-IDF 6.1.1. The `possible-hardware` branch includes the ESPHome compatibility migrations (ArduinoJson 7.4.3 receipt parsing and PSA Crypto SHA-256) and the idle SD-writer sleep optimization. The 2026.12.0 build has passed three 1K and three 10K synthetic bench runs; staged larger-volume regression testing is in progress. See [Bench Test Status and Findings](docs/BENCH_TESTING.md).
- **Verified bench behavior:** December 14 mixed/random synthetic traffic testing completed 11 rides totaling 1,740,000 frames (three each at 10K, 20K, and 50K, plus 500K and 1M rides). All rides were ultimately server-verified and locally deleted after receipt validation. CAN errors, SD drops, and SD failed batches were zero; queue high-water peaked at 15/64. The 500K and 1M uploads needed retries after initial HTTP failures/timeouts. See [December 2026 hardened firmware and endurance testing](docs/DECEMBER_2026_ENDURANCE_TESTING.md).
- **SD diagnostics:** Live pending writes, queue high-water, physical writer success/failure counters, per-ride received/queued frame counters, and active CSV size are exposed in the dashboard. Historical 500K/1M endurance runs peaked at 15/64. The latest 2026.12.0 regression series recorded 1K queue high-water values of 7, 1, and 5 (average 4.33), and 10K values of 7, 7, and 9 (average 7.67); all six runs reported zero dropped writes and zero failed batches.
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
- [December 2026 hardened firmware and endurance testing](docs/DECEMBER_2026_ENDURANCE_TESTING.md)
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

## Historical December 11, 2026 — new hardware CAN receive validation

This section records the earlier December 11 checkpoint and is superseded by the December 14 endurance report linked above. It remains in the bench history for chronology.
