# December 2026 — Hardened firmware and synthetic endurance validation

## Executive result

**Bench result: PASS for the tested synthetic workflow through 1,000,000 CAN frames in one ride.**

The December 14 endurance series covered 11 rides and **1,740,000 total synthetic CAN frames**. All 11 rides were ultimately committed by the ingestion service, returned a matching SHA-256 receipt, and were deleted from the logger's SD card only after receipt verification.

Across the reported runs:
- CAN errors: 0.
- SD dropped writes: 0.
- SD failed write batches: 0.
- No missing frames between the logger's per-ride received and queued counters.
- Queue high-water never exceeded 15 of the configured 64 entries, including the 500K and 1M runs.
- The 500K and 1M uploads each needed a retry after the first HTTP attempt timed out/failed. Both retries completed successfully and verified the full server record count.

This validates the synthetic bench capture, SD persistence, and receipt-gated offload path. It does **not** validate live Yamaha R7 CAN traffic, message meanings, motorcycle connector pinout, electrical compatibility, vibration, vehicle power transients, or road operation.

## Why this test method was used

The work was deliberately staged so that failures could be localized instead of testing several unknowns at once.

1. **Synthetic traffic before motorcycle integration.** A controlled transmitter provides known traffic volume and repeatable payload patterns. This lets us compare transmitted frames with logger receive/queue counters and server-side record counts without risking the motorcycle electrical system.
2. **Mixed/random traffic rather than only a fixed frame.** Varying identifiers, payload lengths, and payload bytes exercises CSV formatting and receive handling more broadly than repeating one standard ID and payload.
3. **Increasing frame counts.** 10K, 20K, 50K, 500K, and 1M steps expose scaling problems in the receive callback, SD queue, file lifecycle, hashing, and HTTP transfer. Short tests alone would not expose long-duration or large-file behavior.
4. **Independent checks at each boundary.** Device receive count, queued count, dropped/failed counters, queue high-water, server record count, file size, SHA-256 receipt, and local deletion are separate signals. A successful enqueue alone is not proof that data reached the card or server.
5. **Multiple rides and sequential offload.** Repeated files test ride isolation and whether pending rides are processed in sequence rather than only proving one file can upload.
6. **Retry and recovery behavior.** Retaining a CSV after an uncertain upload outcome is safer than deleting it prematurely. The server receipt and idempotent retry path are therefore part of the end-to-end test, not optional cleanup.
7. **Temperature and queue observation.** These help identify resource growth and buffering pressure during longer runs. They are supporting diagnostics, not substitutes for data-integrity checks.

## Test setup

- Target: 2025 Yamaha YZF-R7 data logger, bench-only synthetic CAN testing.
- Controller: ESP32-S3-WROOM-1 N16R8 board, 16 MB flash / 8 MB PSRAM.
- Storage: onboard microSD slot with a 32 GB PNY microSD card.
- CAN interface: Waveshare USB-CAN-A transmitter and SN65HVD230 3.3 V CAN transceiver.
- CAN bitrate: 500 kbps.
- Firmware framework: ESPHome 2026.11.3, ESP-IDF.
- Firmware configuration: `firmware/esphome/data-logger.yaml`, external components pinned to `logger-hardening` at the time of the test.
- Traffic generator: repository `can_traffic_generator.py`, used with the Waveshare USB-CAN-A adapter (serial device varied by host setup, including `/dev/ttyUSB1`).
- Profiles: mixed/random synthetic traffic; identifiers in the standard CAN range and payload lengths varied from DLC 1 through 8 in the reported generator run.
- Bus mode: ESPHome TWAI configured as `NO_ACK` for isolated bench traffic generation.
- Recording: manual start/stop, asynchronous SD writer, per-ride CSV.
- Offload: Wi-Fi upload to the separate Docker ingestion service; server SHA-256 receipt checked before local CSV deletion.

### Hardware and firmware changes relevant to this test series

The newer test assembly differs from the earlier prototype:
- Replaced the earlier ESP32-S3 test board with an ESP32-S3-WROOM-1 N16R8 development board that has an onboard microSD slot; the test build no longer uses the separate SD card module.
- Replaced the SD card with a 32 GB PNY card.
- Used the SN65HVD230 3.3 V CAN transceiver with the Waveshare USB-CAN-A adapter.
- CAN pins in the current YAML: TX GPIO1 and RX GPIO6.
- SD SPI pins in the current YAML: CLK GPIO12, MOSI GPIO11, MISO GPIO13, CS GPIO10.
- Recording button GPIO4; external status LED GPIO5.
- SD SPI clock: 20 MHz.
- SD work queue depth: 64 (the ESPHome component/configuration limit encountered during build validation).
- CAN receive queue: 256; maximum frames processed per loop: 64.
- ESPHome CAN mode: `NO_ACK` for this isolated bench test.

These are the current test firmware assignments, not Yamaha diagnostic connector pin assignments. Do not use them as a vehicle wiring guide.

## Test procedure

1. Confirm the device is booted, SD is mounted, Wi-Fi is connected, and there is no active recording or offload.
2. Check that no prior ride CSV is pending. Preserve any pending CSV; do not manually delete it to make a test pass.
3. Record baseline diagnostics: CAN errors, SD dropped writes, SD failed batches, queue high-water, and temperature.
4. Start a new ride using the manual recording control.
5. Run the selected synthetic traffic-generator profile and frame count at 500 kbps.
6. Stop recording after the generator completes.
7. Allow the SD writer to drain and the firmware to perform the ride snapshot/integrity checks and finalize the file.
8. Allow Wi-Fi offload to process the pending ride.
9. Verify the ingestion service's record count and SHA-256 receipt against the uploaded ride.
10. Confirm that the logger deletes the local CSV only after receipt verification.
11. Record any initial HTTP failure, retry, timeout, queue peak, temperature, and final result separately. A successful retry is a successful eventual offload, but the initial failure remains a performance/reliability finding.

## Endurance results

The following summarizes the reported December 14 series. Each row represents a separate recording/offload run; the repeated 10K/20K/50K rows are three independent rides at each size.

| Run | Frames received | Frames queued | Queue high-water | SD dropped | SD failed batches | Final server result |
|---|---:|---:|---:|---:|---:|---|
| 10K-1 | 10,000 | 10,000 | 4 | 0 | 0 | Receipt verified; CSV deleted |
| 10K-2 | 10,000 | 10,000 | 6 | 0 | 0 | Receipt verified; CSV deleted |
| 10K-3 | 10,000 | 10,000 | 5 | 0 | 0 | Receipt verified; CSV deleted |
| 20K-1 | 20,000 | 20,000 | 5 | 0 | 0 | Receipt verified; CSV deleted |
| 20K-2 | 20,000 | 20,000 | 6 | 0 | 0 | Receipt verified; CSV deleted |
| 20K-3 | 20,000 | 20,000 | 9 | 0 | 0 | Receipt verified; CSV deleted |
| 50K-1 | 50,000 | 50,000 | 8 | 0 | 0 | Receipt verified; CSV deleted |
| 50K-2 | 50,000 | 50,000 | 6 | 0 | 0 | Receipt verified; CSV deleted |
| 50K-3 | 50,000 | 50,000 | 9 | 0 | 0 | Receipt verified; CSV deleted |
| 500K | 500,000 | 500,000 | 15 | 0 | 0 | First HTTP attempt failed; retry receipt verified; CSV deleted |
| 1M | 1,000,000 | 1,000,000 | 15 | 0 | 0 | First HTTP attempt timed out; retry receipt verified; CSV deleted |
| **Total** | **1,740,000** | **1,740,000** | **15 max** | **0** | **0** | **11/11 ultimately verified** |

### SD and integrity observations

- The 500K run reported 496,634 successful SD write batches.
- The 1M run reported 993,348 successful SD write batches.
- The 500K CSV was 13,504,686 bytes (about 12.9 MiB).
- The 1M CSV was 27,005,458 bytes (about 25.8 MiB).
- Queue high-water was 15/64 for both large runs, leaving substantial observed headroom in these tests.
- No dropped writes or failed SD batches were reported.
- The per-ride received and queued counters matched for every run.
- The logger retained each local CSV until it received and verified the server receipt; successful runs then logged local CSV deletion.

The successful SD batch count is a writer-operation metric and should not be interpreted as a guaranteed one-batch-per-frame invariant or as a direct count of individual physical card transactions.

### Hashing, transfer, and temperature observations

| Run size | SHA preparation | HTTP body phase | Additional observation |
|---|---:|---:|---|
| 10K | 718–752 ms | 1,107–3,843 ms | All three completed on first attempt |
| 20K | 1,439–1,473 ms | 2,939–3,645 ms | All three completed on first attempt |
| 50K | 3,692–3,760 ms | 6,787–12,766 ms | All three completed on first attempt |
| 500K | 38,049 ms | Initial attempt failed | Retry completed; 37.7 °C reported |
| 1M | 76,167 ms | Initial attempt timed out at about 60 seconds | Retry completed; final temperature about 37.7 °C |

The firmware's custom offloader uses a 60,000 ms HTTP client timeout. The 1M log reported a response/header phase timeout at approximately 60,002 ms (HTTP result -28679). The 500K attempt reported HTTP result -1 with errno 0. The exact server-side phase responsible has not yet been established.

For both large rides, the user inspected the ingestion server after the initial ESP32 failure and observed the ride already present server-side. That observation suggests the server may have committed the ride before the ESP32 received/processed the response, but it does not by itself prove transaction ordering or the exact failure point. The server request/parse/commit/receipt/response logs need correlation before assigning a root cause.

Temperatures were materially lower than some earlier firmware test builds that had reached 40 °C or more. During the hardened series, observed temperatures were generally in the mid-to-high 30s °C, with approximately 37.7 °C reported at the end of the 500K and 1M runs. These readings are observations, not a controlled thermal comparison.

## Firmware hardening carried into the promoted branch

The `logger-hardening` changes promoted into `possible-hardware` include:

### SD writer
- Persistent append-file handle for ride CSV writes instead of reopening the file for each batch.
- Explicit file finalization after the per-ride integrity snapshot.
- Flush/close before removing the incomplete marker; a failed finalization leaves the marker in place.
- Periodic flushing and flush/close on unmount.
- Increased writer task stack from 6144 to 8192 bytes.
- Improved synchronization and writer status accounting.

### Offload lifecycle
- Offload worker exposes completion and pending-ride status so the ESPHome loop does not need to scan the SD filesystem for completion on every short loop.
- Removed unnecessary settle and between-ride delays.
- Offload waits for queued SD writes to drain and processes pending rides sequentially.
- A stopped ride triggers a short retry path after the snapshot completes.
- A slower recovery scan handles pending rides after reboot.
- The stop request is cleared only after the worker starts or confirms there is nothing pending.
- CSV deletion remains gated on server receipt validation.

### CAN receive path and runtime work
- Standard and extended frame callbacks format CSV records into a bounded stack buffer and convert payload bytes directly to hexadecimal, avoiding per-byte `snprintf` and temporary string allocations.
- CAN RX queue increased from 128 to 256.
- Maximum frames handled per loop reduced from 200 to 64 to bound per-loop work.
- Existing pins, 500 kbps bitrate, 20 MHz SD clock, Wi-Fi settings, secrets, sensors, controls, and status behavior were retained.
- Queue depth is 64; a value of 128 was rejected by ESPHome Builder validation and was corrected before the successful test build.

## Interpretation and remaining work

### What these tests establish

- The tested ESP32-S3 can receive and queue the stated synthetic traffic volumes at 500 kbps.
- The SD subsystem sustained the reported 1M-frame ride without reported drops or failed batches.
- Ride snapshots and file finalization completed sufficiently for the offloader to process the files.
- The separate ingestion service ultimately stored all 1.74M records across 11 rides.
- SHA-256 receipt verification and receipt-gated local deletion worked, including after retry on the two largest uploads.
- Queue pressure remained below one quarter of the configured queue depth in the reported endurance runs.

### What these tests do not establish

- No live Yamaha R7 CAN traffic has yet been decoded or validated.
- No CAN identifier or payload meaning has been established.
- `NO_ACK` was selected for isolated bench traffic; it must be reviewed for live vehicle operation and is not a blanket production recommendation.
- The Yamaha diagnostic connector's pinout, voltage levels, and electrical behavior are not proven by MCU GPIO configuration.
- Motorcycle electrical transients, vibration, enclosure thermal behavior, weather resistance, and road reliability remain untested.
- The first-attempt large-file HTTP failure remains unresolved. A retry succeeds, but large-upload latency and server response timing need investigation.

### Next validation sequence

1. Correlate Docker ingestion logs with ESP32 logs for the 500K and 1M ride IDs: request start, body completion, hash validation, CSV parse, database transaction commit, receipt generation, and HTTP response completion.
2. Improve large-file upload observability and determine whether the 60-second timeout is occurring during body transfer, server processing, response headers, or response delivery.
3. Review retry/idempotency behavior in the ingestion service. Confirm that a repeated upload of an already-committed ride returns the same verified receipt without duplicate rows.
4. Keep synthetic CAN regression tests available as a baseline while beginning controlled capture of actual R7 traffic.
5. Before motorcycle connection, independently verify the diagnostic connector pinout, voltage levels, grounds, transceiver wiring, and receive-only/ACK behavior.
6. Perform controlled first-bike capture, then compare real frame rate, identifiers, payload patterns, and recording integrity with the synthetic bench baseline.

## Evidence notes

This record consolidates device dashboard values, ESPHome logs, server ingestion results, and test summaries reported during the project session. It is not a substitute for archived raw logs. The test CSVs were intentionally removed from the SD card after verified server receipts; raw ride CSVs are therefore not retained as repository artifacts.

Where exact per-run temperatures, durations, or individual SHA values were not preserved in the summarized evidence, they are intentionally not reconstructed. The aggregate counts and listed metrics are limited to values recorded in the project test notes.
