# Servitor Data Logger

Project home for the **2025 Yamaha YZF-R7 data logger**: firmware, hardware records, engineering notes, test status, and future development.

> **Prototype status:** A working bench prototype is reported in the project conversation. Firmware source and its build configuration have not yet been imported because the source folder is not available in this Codex task. No firmware changes have been made here.

## Current snapshot

- **Controller:** UIICPAL ESP32-S3 N16R8 development board (16 MB flash, 8 MB PSRAM, dual USB-C), as recorded in the Servitor carrier-board project.
- **Carrier:** Servitor/Mimir ESP32-S3 carrier board, integrating CAN transceiver support, a removable SPI microSD module, GPIO screw terminals, and dedicated power input terminals.
- **Reported bench behavior:** firmware runs, records to microSD, CAN was tested, and the dashboard was operational. Test setup, measurements, and firmware revision still need to be recorded.
- **Mechanical fit:** 92 × 58 mm enclosure reported; board mounts on ABS standoffs. Fit and dimensions need confirmation against the final assembly.
- **Bike connection:** 6-pin Yamaha diagnostic harness is planned/in progress. Pinout and electrical characteristics are **unverified**.

## Repository map

- [Project overview](docs/PROJECT_OVERVIEW.md)
- [Hardware specification](docs/HARDWARE_SPECIFICATION.md)
- [Bill of materials](docs/BOM.md)
- [Power architecture](docs/POWER_ARCHITECTURE.md)
- [Wiring and diagnostic interface](docs/WIRING_AND_DIAGNOSTIC.md)
- [Bench test status](docs/BENCH_TESTING.md)
- [Roadmap](docs/ROADMAP.md)
- `firmware/` — reserved for the existing firmware and build files; import pending source-folder access.

## Evidence labels

- **Recorded** means described in the project conversation or an existing project document.
- **Verified** means confirmed against the physical build, source, measurement, or test record.
- **Unverified / TBD** means no primary evidence is currently in this repository.

Electrical values and connector pin assignments are intentionally left unfilled until verified. Do not use this repository as a wiring instruction for connecting to the motorcycle.

## Related hardware reference

The [mimir-breakout-board repository](https://github.com/crashoveride720/mimir-breakout-board) documents the ESP32-S3 carrier and its reference modules. Details copied into this project are attributed there and should be checked against the actual logger assembly.

## Importing firmware

The working firmware should be copied into `firmware/` with its current project structure, source, build configuration, and assets intact. Record the original revision and build environment before making changes. Initial import is a baseline; refactoring is out of scope.

## License

No license has been selected for this repository yet.
