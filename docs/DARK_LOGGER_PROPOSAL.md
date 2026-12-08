# Dark Logger — Edgehax S3-PRO carrier evaluation

## Purpose

This branch is a **proposed hardware/firmware evaluation**, not a replacement for the proven ESP32-S3 logger baseline.

The current working logger remains on the existing ESP32-S3 carrier and continues to be the reference platform for completing the 2025 Yamaha YZF-R7 logger. The five PCBWay prototype boards ordered on 2026-12-08 are intended to evaluate the Edgehax S3-PRO development board and its integrated microSD socket.

If the S3-PRO proves reliable, the carrier architecture may also be useful for the upcoming Mimir Servitor project.

## Why evaluate the S3-PRO?

Expected advantages:

- **Integrated microSD socket:** removes the separate SPI microSD adapter module, its header, wiring, and several solder joints.
- **Simpler assembly:** fewer separate modules and interconnects on the carrier.
- **Three onboard status LEDs:** GPIO40, GPIO41, and GPIO42 are independently driven by the manufacturer's sample program.
- **More useful carrier real estate:** the external SD module/header area can be omitted from this S3-PRO-specific carrier revision.
- **Common ESP32-S3 platform:** retains the ESP32-S3-WROOM-1 N16R8 class of MCU (16 MB flash, 8 MB PSRAM).

This is primarily an **integration and assembly improvement**, not a claim that the S3-PRO has a faster processor or more memory than the existing ESP32-S3 N16R8.

Potential trade-off: the S3-PRO pinout does not show a connector for an external Wi-Fi antenna. The board has an onboard antenna. The plastic enclosure may be adequate, but Wi-Fi RSSI and offload reliability must be measured in the final enclosure and installation.

## Manufacturer pinout image

## PCBWay carrier-board renders

These are the front and back renders supplied for the Dark Logger carrier PCB order.

| Front / component side | Back / copper side |
|---|---|
| ![Dark Logger carrier board front](images/dark-logger-front.webp) | ![Dark Logger carrier board back](images/dark-logger-back.webp) |


The image below is from the Edgehax S3-PRO manufacturer's repository.

![Edgehax S3-PRO ESP32-S3-WROOM-1 N16R8 pinout](https://github.com/user-attachments/assets/9fbb3464-56e4-4e95-9346-ab31ce7b7f7e)

- [Manufacturer pinout PDF](https://edgehax.com/wp-content/uploads/2026/02/ESP32-S3-WROOM-N16R8-Pinout.pdf)
- [Manufacturer repository](https://github.com/edgehax/esp32-s3-wroom1-n16r8)
- [Manufacturer onboard LED sample program](https://github.com/edgehax/esp32-s3-wroom1-n16r8/blob/main/Edgehax-ESP32-S3-LED_Splash-Sample-Program/Edgehax-ESP32-S3-LED_Splash-Sample-Program.ino)

The manufacturer's sample defines LED1=GPIO40, LED2=GPIO41, and LED3=GPIO42, configures them as outputs, and drives them HIGH during its LED test. The visible board legend identifies the indicators as orange, white, and green respectively. Confirm actual polarity and behavior on the delivered board.

## Proposed GPIO allocation

| Function | S3-PRO GPIO | Notes |
|---|---:|---|
| CAN transceiver CTX / TXD | GPIO1 | ESP32 TWAI TX signal to SN65HVD230 TXD input. Kept as a required controller pin even though the controller is configured listen-only. |
| CAN transceiver CRX / RXD | GPIO6 | SN65HVD230 RXD output to ESP32 TWAI RX. Moved off GPIO14 to avoid the onboard SD interface pin group. |
| microSD SPI CS | GPIO10 | Inferred from FSPICS0 alternate function and the manufacturer's microSD pinout grouping. |
| microSD SPI MOSI | GPIO11 | Inferred from FSPID. |
| microSD SPI CLK | GPIO12 | Inferred from FSPICLK. |
| microSD SPI MISO | GPIO13 | Inferred from FSPIQ. |
| microSD DAT2 / extra SD signal | GPIO9 | Not used by the proposed SPI configuration. |
| microSD DAT1 / extra SD signal | GPIO14 | Not used by the proposed SPI configuration; deliberately not assigned to CAN. |
| Physical record button | GPIO4 | Retained from the working logger YAML and carrier design. |
| External status LED | GPIO5 | Retained from the working logger YAML. |
| External WS2812 identification LED | GPIO48 | Retained from the working logger YAML; confirm this external LED remains fitted on the S3-PRO carrier. |
| Onboard orange indicator | GPIO40 | Manufacturer sample LED1. |
| Onboard white indicator | GPIO41 | Manufacturer sample LED2. |
| Onboard green indicator | GPIO42 | Manufacturer sample LED3. |

### SD interface qualification

The four SPI signal assignments (CS=10, MOSI=11, CLK=12, MISO=13) are inferred from the S3-PRO pinout's FSPI labels and microSD signal grouping. The manufacturer repository currently provides a pinout and LED sample, but the material reviewed for this proposal does not include a board schematic proving the socket's exact net wiring or whether any level-shifting/buffering is present.

Therefore, treat the SD pin mapping as **proposed pending continuity/schematic verification**. Do not power the assembled carrier or assume the slot is wired as SPI until this is checked against the delivered S3-PRO board.

## Firmware proposal

Proposed ESPHome Builder file:

- `firmware/esphome/data-logger-s3pro-proposed.yaml`

It is copied from the tested `firmware/esphome/data-logger.yaml` on `develop` (same starting commit as `main` at branch creation), retaining the existing custom SD writer and receipt-verified offload pipeline, diagnostics, recording controls, and server endpoint.

Changes in the proposed YAML:

1. CAN TX pin changed from GPIO13 to GPIO1.
2. CAN RX pin changed from GPIO14 to GPIO6.
3. CAN mode changed from `NO_ACK` to `LISTENONLY` so the logger passively receives without transmitting or acknowledging frames.
4. The manual CAN Test Packet button was removed because this proposal is receive-only.
5. SD SPI pins changed to CLK=12, MOSI=11, MISO=13, CS=10, pending physical verification.
6. GPIO40/41/42 onboard LED controls added.
7. Device name changed to `data-logger-s3pro`.
8. Proposed static IP changed to `192.168.0.42` to avoid colliding with the existing logger at `192.168.0.41` during side-by-side testing.
9. External component source is pinned to this `dark-logger` branch so ESPHome Builder uses the branch's component source.

The original `data-logger.yaml` is not modified. This proposed file has **not yet been compiled or run on the S3-PRO hardware**. Keep it separate from the known-working firmware.

## Expected test sequence when boards arrive

1. Inspect the S3-PRO board revision and confirm the microSD socket wiring against a schematic or continuity measurements.
2. Assemble one prototype with the CAN transceiver, headers, power terminals, and CANH/CANL screw terminals.
3. Perform unpowered continuity and short checks; verify 3.3 V and ground distribution before inserting/powering the S3-PRO.
4. Build the proposed YAML in ESPHome Builder. Resolve compile/configuration issues before flashing.
5. Verify boot, Wi-Fi association, IP address, web server, and all three onboard LEDs.
6. Verify SD mount, create/read/write/delete test files, then run sustained CSV logging.
7. Verify CAN receive at 500 kbps using the existing bench injector. Confirm listen-only behavior and no transmit/ACK activity from the logger.
8. Verify upload, SHA-256 receipt, row counts, and receipt-gated local deletion.
9. Repeat the 30-minute and approximately one-hour endurance tests.
10. Compare Wi-Fi RSSI/offload stability against the existing board, including with the intended plastic enclosure fitted.

## Preserve the proven baseline

- Do not change `firmware/esphome/data-logger.yaml` as part of this evaluation.
- Do not alter the existing `esp32-s3-offload-fix` reference branch.
- Continue completing and documenting the logger with the original working ESP32-S3/carrier while S3-PRO prototypes are manufactured and evaluated.
- Do not connect to the motorcycle until the vehicle connector pinout and electrical characteristics are independently verified.

## Evidence and limitations

- **Recorded:** the existing logger YAML and custom SD/offload components are in the repository; bench tests on the original hardware passed the documented synthetic CAN logging and receipt-verified offload workflow.
- **Manufacturer-documented:** S3-PRO board pinout and onboard LED sample program.
- **Inferred/proposed:** S3-PRO microSD SPI socket mapping and the proposed carrier GPIO wiring.
- **Not yet tested:** ESPHome compile on this board, onboard SD operation, LED polarity, CAN operation on GPIO1/GPIO6, Wi-Fi range, thermal behavior, and endurance on the new hardware.
