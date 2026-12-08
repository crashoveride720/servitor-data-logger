# Bill of Materials

This is a provisional inventory, not a purchasing-ready BOM. Quantities, exact variants, and installed revisions must be checked against the physical assembly. Reference module information below comes from the related [Mimir carrier-board documentation](https://github.com/crashoveride720/mimir-breakout-board).

| Item | Recorded identification | Qty | Status / notes |
|---|---|---:|---|
| ESP32-S3 development board | UIICPAL ESP32-S3 N16R8, 16 MB flash, 8 MB PSRAM, dual USB-C; [reference listing](https://www.amazon.com/dp/B0H2918LZD) | TBD | Reference module; confirm exact fitted board |
| Carrier PCB | Servitor/Mimir ESP32-S3 carrier board | 1? | Confirm revision and logger assembly |
| CAN transceiver module | SN65HVD230, 3.3 V; [reference listing](https://www.amazon.com/dp/B0GVD5LM42) | TBD | Confirm fitted module, termination, and connector |
| microSD module | SPI adapter, push-push socket, 3.3 V; [reference listing](https://www.amazon.com/dp/B0BV8ZQ81F) | TBD | Confirm fitted module and card |
| microSD card | Capacity/type not recorded | TBD | Filesystem and card requirements TBD |
| Buck converter(s) | Model and output(s) not recorded | TBD | Electrical ratings and protection TBD |
| Enclosure | Reported 92 × 58 mm | 1? | Height, material, and final dimensions TBD |
| ABS standoffs | Board mounting | TBD | Size, length, and fasteners TBD |
| Yamaha diagnostic connector and six-pin harness | Planned/in progress in project conversation | 1? | Connector part number, pinout, wire gauge, and verification TBD |
| Interconnect wire and terminals | Not recorded | TBD | Gauge, insulation rating, lengths, and terminal types TBD |

## Bench test equipment

These items were used to validate the logger on the bench. They are test equipment, not components installed in the motorcycle data logger.

| Item | Recorded identification | Qty | Status / notes |
|---|---|---:|---|
| USB-CAN adapter | Waveshare USB to CAN Adapter Model A, STM32-based; USB serial interface presented as `/dev/ttyUSB0` during the December 8, 2026 tests | 1 | Used with the Waveshare `canusb` utility to inject synthetic CAN frames at 500 kbps, standard ID `0x123`. Adapter was the bench traffic source, not part of the installed logger. |

## BOM completion checklist

- Match each installed module to a part marking, revision, or purchase record.
- Record quantity, supplier, part number, and substitutions.
- Record converter input/output ratings and protection.
- Add connector part numbers and wire specifications only after confirmation.
- Link any datasheets and assembly photographs.
