# Project Overview

## Purpose

Servitor Data Logger is a prototype system for collecting and storing data from a 2025 Yamaha YZF-R7. This repository is intended to hold the existing firmware and build setup alongside hardware specifications, wiring records, bench results, and the project roadmap.

## Current state

The project conversation reports that a prototype:

- Runs firmware on an ESP32-S3.
- Records data to microSD.
- Has had CAN tested.
- Has an operational dashboard.
- Is being fitted into a 92 × 58 mm enclosure with the carrier mounted on ABS standoffs.
- Still needs its six-pin Yamaha diagnostic harness and motorcycle integration.

These are **reported status items**, not independently reproduced tests. Firmware revision, test equipment, conditions, and detailed results are not yet recorded.

## Scope

### Current prototype

- ESP32-S3 N16R8 development board
- Servitor/Mimir carrier with CAN and microSD support
- Enclosure and mounting
- Existing logger firmware and its build configuration (import pending)
- Yamaha diagnostic connector/harness (pinout unverified)

### Future work

- Validate the diagnostic harness and vehicle interface.
- Perform controlled motorcycle integration and logging checks.
- Improve documentation of the data format and firmware architecture.
- Consider Wi-Fi offload, server integration, and telemetry analysis after core vehicle logging is stable.

Future features are not implemented unless explicitly marked otherwise.

## Evidence and changes

Use the evidence labels in the repository README. Preserve the initial firmware as a known-good baseline. Any later firmware changes should be separate, reviewable work with a recorded baseline and test result.
