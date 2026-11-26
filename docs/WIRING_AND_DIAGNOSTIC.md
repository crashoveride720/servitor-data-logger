# Wiring and Yamaha Diagnostic Interface

## Status

A six-pin harness for the 2025 Yamaha YZF-R7 is planned/in progress according to the project conversation. No verified connector part number, pin mapping, wire colors, electrical levels, or protocol details are available in this repository.

**Treat all vehicle-interface wiring as unverified.** No pinout is provided here, and this document is not a connection guide.

## What is known

- The logger uses an ESP32-S3 carrier with CAN module support.
- A Yamaha diagnostic interface is part of the project scope.
- The project conversation identifies a six-pin harness as a next milestone.
- CAN was reported tested on the bench; the physical test setup and bus settings have not been recorded.

## Record before connection

For each connector cavity, record the source of the assignment and verify it with an appropriate measurement or authoritative service documentation:

| Cavity / wire | Function | Electrical level | Evidence / measurement | Status |
|---|---|---|---|---|
| TBD | TBD | TBD | TBD | Unverified |

Also document connector orientation, mating connector part number, wire gauge, strain relief, shielding/twisted-pair details where applicable, and continuity checks. Keep CAN-H, CAN-L, power, and ground assignments blank until independently verified.
