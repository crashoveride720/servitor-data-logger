# Bench Test Status

## CAN receive and microSD end-to-end validation

**Status: PASS — synthetic bench traffic recorded and read back from microSD.**

Test date: 2026-11-28 (Phoenix local time)  
Firmware reported by device: ESPHome 2026.11.1  
Controller: ESP32-S3 N16R8  
CAN interface: existing WCMCU-230 / VP230-compatible transceiver on the carrier board  
CAN controller: ESPHome `esp32_can` / ESP32 TWAI  
CAN bitrate: 500 kbps  
Test source: Waveshare USB-CAN-A Model A, connected through CH340 serial interface (Linux device observed as `/dev/ttyUSB1`)  
CAN frame: standard ID `0x123`, DLC 4

### Test procedure

1. Connected the USB-CAN-A adapter and Data Logger to the bench CAN bus. Historian was not part of this validation.
2. Sent 50 individual standard CAN frames at approximately one-second intervals using the Waveshare `canusb` utility.
3. Used a changing four-byte payload for each frame. For sequence index `i = 0..49`, the bytes were `i`, `2i`, `3i`, and `4i` (each modulo 256).
4. Observed Data Logger ESPHome receive messages and the CAN Received Frames dashboard counter.
5. Removed the microSD card, opened `can_test.csv` on a Linux host, and inspected the stored records.

The command loop printed all 50 send iterations and completed. Its output confirms commands were submitted to the USB-CAN utility; successful reception is established separately by the Data Logger logs and CSV readback.

### Observed results

- ESPHome logged received standard frames with CAN ID `0x123` and size 4.
- The receive callback logged `Frame queued for SD logging`.
- The dashboard counter advanced during the test.
- The microSD card contained `can_test.csv` (approximately 3.6 kB in the file-manager screenshot).
- The supplied CSV readback contains **132 records**:
  - 32 earlier records with payload `DE AD BE EF`.
  - One complete 50-frame changing-payload sequence, from `00 00 00 00` through `31 62 93 C4`.
  - A second complete 50-frame changing-payload sequence with the same expected progression.
- Both 50-record sequences contain CAN ID `0x123`, DLC 4, and the expected payload progression in order.

### Result / scope

This validates the Data Logger's bench receive-and-record path end to end:

`USB-CAN transmitter → CAN bus → carrier transceiver → ESP32-S3/TWAI → ESPHome receive callback → SD logging → CSV on microSD → host readback`

The physical CSV readback is the evidence that records reached the card; callback queue messages alone would not establish that.

This test uses synthetic frames. It does **not** validate Yamaha R7 message decoding, motorcycle connector pinout, live-bike electrical compatibility, long-duration ride reliability, or data interpretation. It also does not validate Historian's CAN interface.

### Data-quality note

The CSV has no header row. Its four fields are timestamp, CAN ID, DLC, and payload. The first displayed timestamp differs substantially from the following values; preserve this as an observation rather than assuming a continuous timestamp epoch across prior test sessions or reboots.

### Separate Historian issue

Historian's CAN transmit test continued to report `entered error-passive` followed by `Bus off` during separate tests. Swapping CANH and CANL at Historian did not resolve that symptom. This remains an isolated Historian hardware/connection investigation and does not invalidate the successful Data Logger receive-and-record test.

## Earlier reported results

- Firmware boots and dashboard is operational.
- microSD mount/write testing was previously reported as successful.

## Next validation

- Verify actual R7 diagnostic connector pinout and electrical levels against authoritative 2025 documentation before motorcycle connection.
- Capture and identify real R7 CAN traffic without transmitting onto the motorcycle bus.
- Test longer-duration recording, restart/recovery behavior, and file rotation/capacity.
- Retain a copy of the raw `can_test.csv` as a test artifact in the project evidence set.
