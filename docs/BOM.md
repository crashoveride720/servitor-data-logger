# Bill of Materials

This BOM records the validated logger hardware configuration and identifies estimates or details that still require physical verification. Proposed S3 Pro hardware is tracked separately on the `dark-logger` branch and is not treated as validated hardware here.

| Item | Recorded identification | Qty | Status / notes |
|---|---|---:|---|
| ESP32-S3 development board | UIICPAL ESP32-S3 N16R8, 16 MB flash, 8 MB PSRAM, dual USB-C; [product listing](https://www.amazon.com/dp/B0H2918LZD) | 1 | Identified board used for the current logger build |
| Carrier PCB | Mimir/Servitor carrier PCB, REV. 1.2.a | 1 | Revision confirmed |
| CAN transceiver module | SN65HVD230, 3.3 V; [reference listing](https://www.amazon.com/dp/B0GVD5LM42) | TBD | Part identification is recorded in the prior BOM; confirm exact fitted module and quantity |
| microSD module | SPI adapter, push-push socket, 3.3 V; [product listing](https://www.amazon.com/dp/B0BV8ZQ81F) | 1? | Listing identified; confirm fitted module quantity |
| microSD card | PNY Elite-X microSDXC, 64 GB; [3-pack product listing](https://www.amazon.com/PNY-Elite-X-microSDXC-Memory-3-Pack/dp/B08T6QSBPJ) | 1? | Card family/capacity identified; confirm exact card variant and installed card |
| Buck converter | MP1584EN mini buck converter board; [product listing](https://www.amazon.com/dp/B0B779ZYN1) | 1? | Advertised input 5–30 V, fixed 5 V output, 1.8 A output. Advertised rating; continuous output in this assembly has not been independently measured |
| Enclosure | Zulkit black ABS project box, 92 × 58 × 32 mm; [product listing](https://www.amazon.com/dp/B0CN8SM4PV?th=1) | 1 | Dimensions and material identified |
| ABS standoffs and hardware | M2 black nylon male-female hex standoff assortment; [product listing](https://www.amazon.com/dp/B0GGYSH2FT?th=1) | TBD | 6 mm standoff length confirmed; installed count and associated screw/nut/washer sizes not recorded |
| Yamaha diagnostic connector / six-pin harness | SING F LTD MWTRB-06-1A-R, 6-pin motorcycle connector repair set; [product listing](https://www.amazon.com/dp/B0G548BS5N) | 1? | Connector model identified; confirm installed quantity and final verified pinout |
| Interconnect wire | Repurposed USB-C cable | As needed | Estimated 26 AWG power and ground conductors; estimated 28–30 AWG signal conductors. Gauge, conductor construction, and insulation rating are unverified. |

## Bench test equipment

These items were used to validate the logger on the bench. They are test equipment, not components installed in the motorcycle data logger.

| Item | Recorded identification | Qty | Status / notes |
|---|---|---:|---|
| USB-CAN adapter | Waveshare USB to CAN Adapter Model A, STM32-based; USB serial interface presented as `/dev/ttyUSB0` during the December 8, 2026 tests | 1 | Used with the Waveshare `canusb` utility to inject synthetic CAN frames at 500 kbps, standard ID `0x123`. Adapter was the bench traffic source, not part of the installed logger. |

## BOM completion checklist

- Confirm the exact fitted CAN transceiver module and its quantity.
- Confirm installed quantities for the microSD module, card, buck converter, standoffs, and connector assembly.
- Record the final verified six-pin harness pinout.
- Measure wire gauge or retain the current estimated values with an explicit unverified note.
- Record any substitutions and link datasheets or assembly photographs.
