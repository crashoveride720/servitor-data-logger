# Hardware Specification

## Status

This is a working specification assembled from the project conversation and the related carrier-board documentation. It is not yet verified against the complete data logger assembly. Confirm all part markings, interfaces, and dimensions before producing wiring or manufacturing instructions.

## Controller

The carrier-board reference identifies the development board as:

- **UIICPAL ESP32-S3 N16R8**
- ESP32-S3 MCU
- 16 MB flash
- 8 MB PSRAM
- Dual USB-C
- Reference product listing: [Amazon B0H2918LZD](https://www.amazon.com/dp/B0H2918LZD)

Exact board revision, module markings, and installed firmware target remain to be recorded.

## Carrier board

The related [Mimir ESP32-S3 carrier-board project](https://github.com/crashoveride720/mimir-breakout-board) describes:

- ESP32-S3 development-board carrier
- CAN module support
- SPI microSD module support
- GPIO screw terminals for field wiring
- Dedicated power-input terminals
- Access to both USB-C ports and removable microSD card after assembly

That repository describes its design as mechanically verified for its listed reference modules. The specific logger assembly revision still needs confirmation.

## CAN module

The carrier-board reference lists an **SN65HVD230 CAN Bus module**, 3.3 V operation, standard four-pin interface. Reference listing: [Amazon B0GVD5LM42](https://www.amazon.com/dp/B0GVD5LM42).

The module's fitted orientation, connector assignment, termination, bus speed, and logger firmware settings are unverified here.

## microSD module

The carrier-board reference lists an **SPI microSD adapter module** with a push-push socket and 3.3 V operation. Reference listing: [Amazon B0BV8ZQ81F](https://www.amazon.com/dp/B0BV8ZQ81F).

Card capacity, filesystem, SPI pin assignments, and logging format need confirmation from the source and physical build.

## Mechanical enclosure

The project conversation reports a **92 × 58 mm enclosure** and ABS standoffs for mounting the board. Enclosure height, material/resin, internal dimensions, ingress protection, mounting method, and final clearances are TBD. The reported dimensions have not been checked against a drawing.

## Firmware-configured interfaces (not physically verified)

The imported ESPHome YAML specifies these MCU connections:

| Function | Configuration |
|---|---|
| microSD SPI | CLK GPIO13, MOSI GPIO12, MISO GPIO14, CS GPIO11; 4 MHz |
| CAN | TX GPIO20, RX GPIO19; 500 kbps; `NO_ACK` mode |
| CAN test/filter ID | 0x123 |
| Board identification LED | GPIO48, one WS2812 LED |

These are configuration values, not confirmed continuity or carrier-board pin measurements. The build log warns GPIO19/GPIO20 are used by USB-Serial-JTAG and may conflict. Verify against the physical board and intended USB/debug use before making wiring changes.

The configuration also sends debug syslog to the private LAN endpoint `192.168.0.67:514/UDP`. Review that address before sharing the repository outside trusted access.

## Power and vehicle interface

Power converters are mentioned in the project notes, but their exact models, input/output ranges, protection features, and wiring are not recorded here. See [Power Architecture](POWER_ARCHITECTURE.md) and [Wiring and Diagnostic Interface](WIRING_AND_DIAGNOSTIC.md). No motorcycle connector pinout or electrical levels are verified.
