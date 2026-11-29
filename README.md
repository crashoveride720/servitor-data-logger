# Servitor Data Logger

Project home for the **2025 Yamaha YZF-R7 data logger**: firmware, hardware records, engineering notes, test status, and future development.

> **Prototype status:** The Data Logger has now passed a documented bench CAN receive-and-microSD recording test using synthetic traffic. The supplied ESPHome YAML baseline is in `firmware/esphome/`; it references Home Assistant secrets that were not supplied. Compiled binaries remain local because the build log indicates password-based OTA and the images may contain credentials. The YAML was not modified.

## Current snapshot

- **Controller:** UIICPAL ESP32-S3 N16R8 development board (16 MB flash, 8 MB PSRAM, dual USB-C), as recorded in the Servitor carrier-board project.
- **Carrier:** Servitor/Mimir ESP32-S3 carrier board, integrating CAN transceiver support, a removable SPI microSD module, GPIO screw terminals, and dedicated power input terminals.
- **Verified bench behavior:** On 2026-11-28, the logger received synthetic standard CAN frames at 500 kbps and stored them in a CSV on microSD. The read-back file contained 132 records, including two complete 50-frame changing-payload sequences. Details and limitations are in [Bench Test Status](docs/BENCH_TESTING.md).
- **Historian:** A separate Historian CAN transmit test reports error-passive and BUS OFF. That fault remains under investigation and is not evidence of a Data Logger receive-path failure.
- **Mechanical fit:** 92 × 58 mm enclosure reported; board mounts on ABS standoffs. Fit and dimensions need confirmation against the final assembly.
- **Bike connection:** 6-pin Yamaha diagnostic harness is planned/in progress. Pinout and electrical characteristics are **unverified**.

## Repository map

- [Project overview](docs/PROJECT_OVERVIEW.md)
- [Hardware specification](docs/HARDWARE_SPECIFICATION.md)
- [Bill of materials](docs/BOM.md)
- [Power architecture](docs/POWER_ARCHITECTURE.md)
- [Wiring and diagnostic interface](docs/WIRING_AND_DIAGNOSTIC.md)
- [Bench test status](docs/BENCH_TESTING.md)
- [Firmware artifact inventory](docs/FIRMWARE_ARTIFACTS.md)
- [Factory and OTA binaries](firmware/artifacts/)
- [Roadmap](docs/ROADMAP.md)
- `firmware/esphome/data-logger.yaml` — imported ESPHome configuration baseline.
- `firmware/esphome/README.md` — build context and secret handling notes.

## Evidence labels

- **Recorded** means described in the project conversation or an existing project document.
- **Verified** means confirmed against the physical build, source, measurement, or test record.
- **Unverified / TBD** means no primary evidence is currently in this repository.

Electrical values and connector pin assignments are intentionally left unfilled until verified. Do not use this repository as a wiring instruction for connecting to the motorcycle.

## Related hardware reference

The [mimir-breakout-board repository](https://github.com/crashoveride720/mimir-breakout-board) documents the ESP32-S3 carrier and its reference modules. Details copied into this project are attributed there and should be checked against the actual logger assembly.

## Importing firmware

The supplied YAML is preserved at `firmware/esphome/data-logger.yaml`. The corresponding `secrets.yaml` and original ESPHome folder were not supplied. Compiled artifact filenames and SHA-256 hashes are recorded in `docs/FIRMWARE_ARTIFACTS.md`; the binaries are not in Git.

## License

No license has been selected for this repository yet.
