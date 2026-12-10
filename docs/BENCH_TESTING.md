# Bench Test Status and Findings

## Current status

**Bench acquisition and delivery pipeline: PASS — validated through mixed/random synthetic CAN stress testing, multi-ride queue/recovery testing, and the December 10 overnight accumulation campaign using a PNY 32GB microSD card. The December 10 campaign committed 317,590 records across eight rides, including two approximately 100K-frame rides and one ride recovered after deliberate hard power removal.**

The validated pipeline includes CAN reception, asynchronous microSD recording, multiple independent ride files, sequential offload, Wi-Fi upload, server ingestion, SHA-256 receipt verification, and local-file deletion only after the server receipt is verified. Recovery has now been demonstrated after both a software-initiated reboot and a deliberate hard power interruption during recording. The hard-power test proves recovery and upload of the recovered file; it does not establish whether any records still buffered at the instant power was removed were lost.

These are bench results using synthetic CAN traffic. They do **not** establish Yamaha R7 CAN decoding, motorcycle connector pinout, vehicle electrical compatibility, vibration tolerance, or road-use reliability. Physical motorcycle integration remains the next major validation phase.

### Latest validated results

| Test | Date | Result | Key evidence |
|---|---|---|---|
| Mixed/random traffic stress test | 2026-12-09 | PASS | 20,000 received, 20,000 queued, 20,000 committed; zero SD dropped writes and zero physical write failures |
| Multi-ride and software-restart recovery | 2026-12-09 | PASS | Four independent files; 9,133 records committed; all four receipts verified before local deletion |
| Overnight accumulation, hard power pull, and large-file stress | 2026-12-10 | PASS | PNY 32GB microSD; eight files; 317,590 records committed; includes one hard-power-interrupted ride and two approximately 100K-frame rides |
| Fixed-pattern endurance test | 2026-12-08 | PASS | 18,000 records committed during approximately one-hour synthetic bench run |

The December 9 tests and December 10 campaign are separate test events; their record counts must not be combined as one run. Detailed procedures, diagnostics, evidence, and limitations are recorded in the dated sections below.

## Current recording and offload behavior

The current implementation supports multiple independent recordings on the microSD card:

- Starting a recording creates a uniquely named CSV file; the naming format is `ride_<millis>_<suffix>.csv`.
- Only one recording can be active at a time.
- Stopping a recording finalizes that file. A later recording creates a separate file rather than overwriting a pending recording.
- Multiple pending CSV files can remain on the card.
- The offload worker processes pending files sequentially.
- A failed upload or unverified receipt leaves the local file available for retry.
- A local file is deleted only after the server receipt has been verified.
- An interrupted recording was recovered after a software-initiated restart (December 9) and after deliberate hard power removal during recording (December 10). For the hard-power test, the recovered file was committed and receipt-verified; exact loss, if any, of data still buffered at power removal was not measured.

The production working firmware retains automatic offload after Wi-Fi connection, periodic retry while connected, automatic offload after stopping a ride when connected, and the manual **Offload Ride Now** control.

## Current bench setup reference

The December 9, 20,000-frame test used the following bench configuration:

- Controller: ESP32-S3, 16 MB flash, octal PSRAM.
- Firmware environment: ESPHome 2026.11.2 with ESP-IDF.
- CAN bitrate: 500 kbps.
- CAN interface: Waveshare USB-to-CAN Adapter Model A.
- Traffic source: host-side `can_traffic_generator.py`, using the `mixed` profile and seed `1234`.
- Logger receive queue: 128 entries; `max_frames_per_loop`: 200.
- SD work queue depth for that run: 64.
- Logger static IP: `192.168.0.41`.
- Offload endpoint: `http://192.168.0.12:8090/api/v1/rides`.

These are the settings reported for that specific test, not a guarantee that every branch or later firmware build uses identical values. The dated test section below records the exact command and measured results.

## General bench validation procedure

1. Confirm the logger boots, Wi-Fi connects, and the SD card mounts.
2. Confirm no recording is unexpectedly active and review the current SD pending-write and recording diagnostics.
3. Start a recording using the physical button or the Remote Recording Toggle.
4. Generate or observe the intended CAN traffic. For synthetic tests, record the generator profile, frame count, bitrate, and seed so the run is reproducible.
5. Stop the recording and allow the asynchronous SD writer to drain.
6. If testing multiple pending files, create additional recordings without deleting earlier pending files.
7. Invoke manual offload or allow the configured automatic trigger to start the offload worker.
8. Verify each server commit and matching integrity receipt. Confirm the device reports local deletion only after receipt verification.
9. Reconcile device received/queued counters with server record counts and review dropped-write, physical-write-failure, and pending-write diagnostics.
10. If testing recovery, record the interruption method precisely. A software restart is not equivalent to sudden power removal. For a hard-power test, record which ride was interrupted, the last known frame count if available, the recovered record count, and whether the server receipt matches the recovered file.

Do not manually delete a pending ride unless intentionally discarding that recording. A file that has not received a verified server receipt is the remaining local copy.

---

## December 8, 2026 results

| Test | Target frames | Server records | Server file size | Result |
|---|---:|---:|---:|---|
| Earlier 5K benchmark | 5,000 | 5,000 | 190.7 KB | PASS |
| 10K run | 10,000 | 10,000 | 386.0 KB | PASS |
| Approximately 30-minute run | 9,000 | 9,000 | 287.1 KB | PASS |
| Approximately one-hour run | 18,000 | 18,000 | 575.9 KB | PASS |

### 5,000-frame benchmark

- Server records: 5,000.
- CSV size: 190.7 KB.
- SD dropped writes: 0 in the reported test.
- Server receipt SHA-256 matched the uploaded recording.
- Server committed the ride and local CSV was removed after receipt verification.
- Established an early end-to-end upload/commit/delete baseline.

### 10,000-frame run

- Ride ID / SHA-256: c96c85284f204f07ac6212d46b8c6fe0fd376e5765d09cef2e620361865a3aca
- Server records: 10,000.
- File size: 386.0 KB.
- Server commit observed: 2026-12-08 05:47:14.
- ESPHome later retried the retained CSV after reboot, verified the matching receipt, and deleted the local file.
- Result: PASS.

### Approximately 30-minute sustained run

- Stop event: 09:19:31; precise start timestamp was not retained in the final log excerpt.
- Ride ID / SHA-256: f4d9b5f643da7234561a085d1d1d4551e3b8600038c78953465d5b8496c3f9bd
- CAN frames received: 9,000.
- Ride frames received: 9,000.
- Ride frames queued: 9,000.
- Server records: 9,000.
- Server file size: 287.1 KB.
- Server record timestamp: 2026-12-08 09:19:40.
- ESPHome stopped recording at 09:19:31, started offload at 09:19:34, verified receipt at 09:19:41, and confirmed deletion of /sdcard/can_test.csv at 09:19:41.
- Final diagnostics: SD dropped writes 0, pending writes 0, queue high water 1, physical write failures 0, and 9,001 successful writer/file operations after the test/reboot baseline.
- Result: PASS.

### Approximately one-hour endurance run

- Injector command: 18,000-frame command shown above.
- Recording stopped at 10:26:43.
- Offload worker started at 10:26:46.
- Server receipt verified at 10:26:58.
- Local /sdcard/can_test.csv deletion logged at 10:26:58 and confirmed at 10:26:59.
- Ride ID / SHA-256: 82c6de41841810d936528158546c111671a7f6f754928b578ff80fc08d41829a
- CAN frames received: 18,000.
- Ride frames received: 18,000.
- Ride frames queued: 18,000.
- Server records: 18,000.
- Server file size: 575.9 KB.
- Server record timestamp: 2026-12-08 10:26:56.
- Final diagnostics: SD dropped writes 0; SD pending writes 0; queue high water 1; SD physical writes failed 0; SD physical writes successful 18,001; Recording CSV Size returned to 0 B after deletion.
- Internal temperature snapshots during the run: approximately 38.8–40.8 °C.
- Loop-time snapshots fluctuated (examples: 49, 52, 53, 54, 55, and 78 ms) rather than showing a sustained upward trend.
- Heap-free snapshots varied roughly from 200 KB to 227 KB; heap-fragmentation snapshots varied roughly 19–23%. No progressive resource exhaustion was observed in the sampled readings.
- Result: PASS.

The 18,001 successful-operation count is one higher than the 18,000 data-frame target. The component success counter also records successful file operations such as final CSV deletion; it is an operation counter, not a pure CAN data-write count.

## Diagnostics added for endurance testing

The ESPHome YAML and custom SD component were updated on branch esp32-s3-offload-fix to expose diagnostics. The user compiled and flashed this firmware successfully before the 30-minute and one-hour runs.

Dashboard sensors:
- Recording CSV Size: current byte size of can_test.csv. This is the active ride file, unlike SD Test File Size.
- SD Pending Writes: current pending writer work. Transient values of 1 were observed and returned to 0.
- SD Queue High Water: highest pending-work count observed since boot. It remained 1 in the 30-minute and one-hour tests. This is a pending-work high-water metric, not a direct measurement of physical throughput.
- SD Physical Writes Successful: cumulative successful SD writer/file operations since boot. Includes successful file operations such as deletion, so it is not strictly a CAN-record count.
- SD Physical Writes Failed: cumulative failed SD writer/file operations since boot.
- Ride Frames Received: CAN frames received while manual recording is active.
- Ride Frames Queued: ride frames accepted into the SD write queue.
- SD Dropped Writes: existing dropped/rejected write counter.
- SD Test File Size: size of test.txt, not the active ride CSV.

Diagnostic interpretation:
- A brief SD Pending Writes = 1 followed by 0 is normal asynchronous writer behavior.
- SD Queue High Water = 1 indicates the writer kept pace with this synthetic input rate; it does not prove performance at every possible CAN traffic pattern.
- SD Dropped Writes = 0 alone is not sufficient to prove physical writes succeeded. Check SD Physical Writes Failed too.
- Counters are cumulative since boot, not per ride. Compare before/after values or reboot for a clean baseline.
- Configured SD work queue depth is 16.
- CAN receive callbacks enqueue CSV records; a separate FreeRTOS writer task performs physical SD writes.

## What was learned and what worked

1. Asynchronous SD writing is the working design. CAN receive callbacks enqueue CSV lines; a separate FreeRTOS writer task performs physical writes so the ESPHome main loop remains available.
2. Queue diagnostics were needed. The dashboard previously lacked live pending count, queue high-water, and physical write success/failure counters. These were added before longer endurance testing.
3. Dropped-write and physical-failure metrics are different. The dropped counter tracks enqueue rejection/queue-full/unmounted conditions and related writer-lock timeout handling. Physical open/write/close failures are tracked separately.
4. A successful enqueue is not proof of a successful card write. Physical writer counters and server-side record counts provide additional evidence.
5. Use Recording CSV Size to monitor can_test.csv. SD Test File Size monitors test.txt and is not the ride-file size.
6. Receipt-gated deletion works. The logger hashes the CSV, uploads it, validates the server's committed receipt and record count, and only then deletes the local file. If upload or receipt validation fails, the CSV is retained for retry.
7. Offload runs outside the ESPHome main loop. Logs report the offload worker starts while the ESPHome loop remains available.
8. Remote Recording Toggle mirrors the physical recording control: it checks SD availability, blocks a new ride if a CSV is pending, resets per-ride counters on start, and queues offload on stop.
9. Synthetic endurance tests do not establish Yamaha message decoding or vehicle installation readiness.

## Tested firmware configuration reference

The tested YAML is firmware/esphome/data-logger.yaml on esp32-s3-offload-fix. Key configured values:
- ESPHome 2026.11.2 reported by device.
- ESP32-S3, ESP-IDF, 16 MB flash, octal PSRAM at 80 MHz.
- SD SPI: CLK GPIO8, MOSI GPIO12, MISO GPIO10, CS GPIO11; 4 MHz; queue depth 16.
- CAN: TX GPIO13, RX GPIO14; 500 kbps; NO_ACK; receive filter ID 0x123.
- Recording button GPIO4.
- Status LED GPIO5, currently a simple GPIO switch with software status patterns; PWM dimming has not been implemented.
- Board identification LED GPIO48 (WS2812).
- Static IP 192.168.0.41.
- Offload endpoint http://192.168.0.12:8090/api/v1/rides.

These are firmware configuration values, not proof of Yamaha connector pinout or electrical compatibility. Verify current source and hardware before wiring.

## Remaining validation and integration

- [ ] Complete final enclosure fitment and secure electronics; at last report the assembly was temporarily supported by its USB-C cable.
- [ ] Pin and verify the motorcycle connector from authoritative pinout evidence. Do not infer vehicle-side cavities from MCU GPIO assignments.
- [ ] Perform continuity and short checks before connecting to the motorcycle.
- [ ] Install the ordered 3 mm prewired status LED (uxcell B07TJ75KP2); verify lead polarity and electrical behavior before connection.
- [ ] Consider PWM dimming for GPIO5 after confirming replacement LED wiring; PWM has not yet been implemented or tested.
- [ ] Validate the assembled logger on the bench after mechanical changes.
- [ ] Conduct controlled, receive-only first-bike validation after connector pinout and electrical levels are independently verified.
- [ ] Record real R7 CAN traffic and validate real-world operation, vibration, power conditions, temperature, and offload.

## Evidence and limitations

December 8 results are based on device dashboard screenshots, ESPHome logs, and server ingestion rows supplied during the project session. The one-hour server row reports 18,000 records, 575.9 KB, the SHA-256 above, and a commit timestamp of 10:26:56. The matching ESPHome log reports receipt verification and local deletion. The raw 18,000-row CSV was not retained in the repository; it was intentionally deleted from the device after verified server commit.

Exact start timestamps for the 30-minute and one-hour runs were not captured in the final log excerpts. Duration labels are approximate, based on the test plan and observed injector interval/count, not independently calculated wall-clock start/stop intervals.

## Historical 2026-11-28 test

The earlier bench receive-and-record test used standard CAN ID 0x123, DLC 4, and two complete 50-frame changing-payload sequences plus 32 earlier records. The read-back CSV contained 132 records. This earlier test remains useful historical evidence but is superseded in scale by the December 8 endurance results.

The separate Historian CAN transmit test reported error-passive and BUS OFF. That fault remains an isolated Historian hardware/connection investigation and does not invalidate the successful Data Logger receive-path tests.


## December 9, 2026 — 20,000-frame mixed/random traffic stress test

**Result: PASS — end-to-end capture, SD persistence, server commit, receipt verification, and post-receipt deletion.**

This is the first documented 20,000-frame mixed/random-traffic run on the `esp32-s3-offload-fix` branch. Unlike the earlier fixed-ID/fixed-payload endurance runs, this test used the Python CAN traffic generator's `mixed` profile to vary the synthetic traffic.

### Branch and firmware under test

- Repository: `crashoveride720/servitor-data-logger`
- Branch: `esp32-s3-offload-fix`
- Firmware configuration: `firmware/esphome/data-logger.yaml`
- Logging configuration: global ESPHome logger `INFO`, SD component logger `INFO`, syslog `INFO`.
- Logging change commit: `c33b913a59a65925b5632fb76e26b2580583ef16` (`Reduce logger verbosity for CAN stress testing`).
- Device-reported ESPHome version: 2026.11.2.
- The INFO firmware was built and flashed by the user using the existing ESPHome workflow. This test result is a report of the physical-device run, not an independently reproduced build by CI.

### Test equipment and setup

- Logger: ESP32-S3 data logger board, 16 MB flash and octal PSRAM, running the Servitor Data Logger firmware.
- CAN interface/transmitter: Waveshare USB-to-CAN Adapter Model A (STM32-based), connected to the test host over USB serial as `/dev/ttyUSB0`.
- Host-side transmitter utility: `can_traffic_generator.py`, using the adapter's serial interface.
- CAN bitrate: 500 kbps.
- Bus mode on the logger: ESP32 CAN `NO_ACK`; logger receive queue configured at 128 entries and `max_frames_per_loop: 200`.
- SD interface: SPI microSD; firmware configuration at the time of this test used `queue_depth: 64`.
- Test was synthetic bench traffic. No motorcycle was connected and no live Yamaha R7 traffic was decoded.

### Traffic generator command

The 20,000-frame mixed-profile run used:

```bash
python3 can_traffic_generator.py \
  --transmit \
  --device /dev/ttyUSB0 \
  --bitrate 500000 \
  --profile mixed \
  --count 20000 \
  --seed 1234
```

Generator-reported completion:
- Transmissions requested/completed: 20,000.
- Generator errors: 0.
- Elapsed time: 961.4 seconds.
- Average reported rate: 20.80 frames/second.
- Traffic profile: `mixed`, seed `1234`; variable synthetic traffic rather than a single fixed test frame.

The generator's completed transmission count is not, by itself, proof of logger reception. Logger counters and server row count were checked separately.

### Device-side results

| Diagnostic | Final result |
|---|---:|
| Ride Frames Received | 20,000 |
| Ride Frames Queued | 20,000 |
| SD Dropped Writes | 0 |
| SD Pending Writes after drain | 0 |
| SD Queue High Water | 22 of 64 |
| SD Physical Writes Failed | 0 |
| SD Physical Writes Successful | 4,985 operations |
| Recording CSV Size before offload | 502,177 bytes |
| Internal temperature at final screenshot | 35.8 °C |
| Loop Time at final screenshot | 31 ms |
| Device watchdog crash/reboot during this run | None reported |

The SD physical-writes-successful value is an operation counter, not a one-to-one CAN record count. It can include file operations and batching behavior. It must not be interpreted as the number of CAN records written.

Some long-operation warnings were observed during the run, including CAN component operation durations of 82, 346, 373, 471, and 809 ms. A later debug-component warning reported 54 ms. The final dashboard snapshot showed a 31 ms loop time after traffic completed. The test passed without a watchdog reset, but the transient loop-latency warnings remain a performance observation for future testing.

### Server-side commit and integrity receipt

The dashboard showed the new ride at the top of the recent-rides list:

- Ride ID: `r7-975c11b6d1c8270a83e5ab6c7d9802959c9648c8798f44845eaa60ccefc65214`
- Server CAN records: 20,000.
- Server-reported file size: 490.4 KB.
- SHA-256: `975c11b6d1c8270a83e5ab6c7d9802959c9648c8798f44845eaa60ccefc65214`
- Server commit timestamp: 2026-12-09 11:24:47 AM.

ESPHome log sequence:
1. 11:24:34 — remote recording stopped; offload queued.
2. 11:24:37 — offload worker started; ESPHome loop remained available.
3. 11:24:49 — server receipt verified for the ride ID above; CSV deletion requested.
4. 11:24:49 — CSV deletion confirmed after verified server receipt.

The server reported exactly 20,000 CAN records, matching both the device's received and queued counters. The server's SHA-256 is also the ride identifier. The device log explicitly confirms receipt verification and subsequent local CSV deletion.

### Findings

1. **Mixed/random synthetic traffic passed at 20,000 transmissions.** The logger's ride-received and ride-queued counters both reached 20,000.
2. **No SD enqueue drops or physical write failures were reported.** Pending writes returned to zero after recording.
3. **The configured 64-entry SD queue had headroom.** Its high-water mark was 22, not the full 64.
4. **The prior watchdog failure did not recur during this run.** The firmware was using INFO rather than DEBUG logging. This is strong evidence that reducing log verbosity improved stability under this workload, but one successful run does not prove logging verbosity was the sole cause.
5. **Transient loop delays remain.** The long-operation warnings show that the system can experience substantial loop stalls even when the final frame and storage counts reconcile. These should be tracked in additional stress runs; they do not negate the verified result of this run.
6. **The end-to-end integrity path passed.** The server committed 20,000 rows, returned a verifiable receipt, and the device deleted the CSV only after receipt verification.
7. **This validates the synthetic bench pipeline, not vehicle integration.** It does not establish real-bike CAN decoding, connector pinout, electrical compatibility, vibration tolerance, or road-use readiness.

### Evidence and limitations for this run

The result is based on the supplied generator completion output, ESPHome dashboard screenshot, ESPHome log excerpt, and server recent-rides dashboard screenshot from December 9, 2026. The raw CSV was deleted from the logger after the verified server receipt, in accordance with the configured retention behavior; it was not committed to the repository. The host-side generator source itself was not added or modified by this documentation update.


## December 9, 2026 — multi-ride queue and interrupted-recording recovery

**Result: PASS — four independently named ride CSVs were queued, sequentially committed, receipt-verified, and deleted only after verification.** This test validates the multi-file queue and recovery path. It was performed with the temporary `testing` branch, which was created from the then-current `esp32-s3-offload-fix` working branch and differed only by disabling automatic Wi-Fi offload triggers so the queue could be exercised manually. The production working branch retained automatic offload on Wi-Fi connection and the five-minute retry.

### Test method

1. Compiled and flashed the temporary `testing` branch.
2. Generated synthetic random CAN traffic in separate runs, using different frame counts.
3. Started and stopped separate recordings to create independent CSV files while earlier files remained pending.
4. On the final run, started a nominal 4,000-frame random test and rebooted the logger while recording, at approximately the halfway point. The reboot was software-initiated using the device restart control; it was not a hard power interruption.
5. After reboot, invoked **Offload Ride Now** once.
6. Compared each ESPHome receipt-verification log with the server's committed ride list and record counts.

One recording was also started after the traffic generator had already begun transmitting. This confirmed that recording can begin while CAN traffic is already active; frames sent before recording began are outside that ride's capture window.

### Device and server results

| CSV | Server-verified CAN records | Server file size | Outcome |
|---|---:|---:|---|
| `ride_0000060398_000.csv` | 2,000 | 48.0 KB | Receipt verified; deletion confirmed |
| `ride_0000211325_000.csv` | 3,000 | 73.4 KB | Receipt verified; deletion confirmed |
| `ride_0000404454_000.csv` | 3,050 | 74.6 KB | Receipt verified; deletion confirmed |
| `ride_0000576686_000.csv` | 1,083 | 26.6 KB | Interrupted recording recovered; receipt verified; deletion confirmed |
| **Total** | **9,133** | **222.6 KB** | **4 of 4 committed** |

The fourth file was the interrupted recording. After reboot, the sequential offload worker found it and uploaded 1,083 records. The ESPHome log explicitly reported receipt verification and deletion confirmation for all four files.

The server dashboard independently displayed all four committed rides with the same record counts and file sizes. At the time of the supplied server screenshot, the dashboard showed 28 committed rides and 252,811 total CAN records.

### Findings

1. **Multiple pending rides work.** Each recording received a distinct CSV filename; later recordings did not overwrite earlier pending files.
2. **Variable file lengths work.** The queue handled four files with different record counts.
3. **Sequential offload works.** One manual offload invocation processed all four files in sequence.
4. **Receipt-gated deletion works for every file.** Each server receipt was verified before the corresponding local CSV deletion was confirmed.
5. **Interrupted-file recovery works after a software reboot.** The partial fourth CSV remained available and was committed with the 1,083 records that had reached the file.
6. **Starting during live CAN traffic works.** The recording captured traffic after its start event; it did not require restarting the transmitter.
7. **No record-count discrepancies were visible.** The four ESPHome receipt logs and server dashboard agreed on 2,000 + 3,000 + 3,050 + 1,083 = 9,133 records.

### Scope and limitations

- The reboot was initiated through the firmware's restart control. Sudden power removal and filesystem behavior during a hard power cut were not tested.
- The test used synthetic random CAN traffic on a bench, not live Yamaha R7 traffic.
- The manual-only `testing` branch deliberately omitted automatic offload triggers. The queue/offload worker itself was the same implementation as the working branch. Automatic Wi-Fi connection and periodic retry triggers were retained in `esp32-s3-offload-fix`; they were not the focus of this multi-file test.
- Long CAN component operation-time warnings appeared during some random runs. The displayed run summaries showed zero SD dropped writes and zero physical SD write failures in the first 2,000-frame test; the multi-ride receipt results confirm the saved records for all four rides. These warnings remain a performance observation, not a demonstrated data-loss event.
- This test does not establish vehicle electrical compatibility, connector pinout, vibration tolerance, or road-use readiness.

### Release branch state after validation

After the multi-ride test, the production `esp32-s3-offload-fix` branch was retained with automatic Wi-Fi offload on connection and a five-minute retry. The Remote Recording Toggle was moved into the CAN TESTING web-server group, and the CAN Test Packet button was removed. The user then compiled and flashed that production-branch firmware successfully.

The `develop` branch was subsequently fast-forwarded to the production working-branch commit. This section records the test evidence for the multi-ride and recovery implementation; it does not claim that the hard-power-loss or motorcycle-integration tests are complete.


## December 10, 2026 — overnight accumulation, hard power interruption, and large-file stress test

**Result: PASS — eight independent ride files containing 317,590 server-committed CAN records were sequentially offloaded, receipt-verified, and deleted from the device only after verification.** The campaign used a newly installed PNY 32GB microSD card.

This was a long-duration, multi-recording accumulation test. The logger was allowed to accumulate pending ride files rather than offloading after every recording. The test included varied random synthetic CAN recording lengths, a deliberate hard power interruption during the fifth ride, and two later recordings approaching 100,000 frames each. After the final recording stopped and offload began, the worker processed the pending files sequentially.

### Hardware and test method

- Logger storage under test: **PNY 32GB microSD card**, replacing the previously used 64GB card.
- Traffic source: synthetic/random CAN traffic generated on the bench. No motorcycle was connected.
- Recording pattern: multiple separate recordings with varied frame counts; files were accumulated on the card without intermediate offload.
- Power-interruption test: power was deliberately removed while the fifth recording was active. After power was restored and the logger recovered, the resulting ride file was included in the normal offload sequence.
- Large-file tests: the final two recordings each approached 100,000 CAN records.
- Offload: after the final recording stopped, the sequential offload worker processed the accumulated files.
- Integrity check: device receipt-verification and deletion-confirmation logs were compared with the server's committed ride list, record counts, and SHA-256 identifiers.

The exact host-side generator command, profile parameters, and random seed for this overnight campaign were not retained in the supplied test evidence. Do not treat the December 9 `mixed` profile command or seed as the command used for this separate campaign.

### Individual ride results

| Ride | Device CSV | Server records | Server file size | SHA-256 / ride ID suffix | Result |
|---:|---|---:|---:|---|---|
| 1 | `ride_0001330550_000.csv` | 1,962 | 49.8 KB | `ab6160de0dc487578a13c315daa8584804a84c0277ac1bc533f9eaab7288567a` | Receipt verified; deletion confirmed |
| 2 | `ride_0001556350_000.csv` | 7,861 | 200.8 KB | `1b2deeacf5f284d8e2e5e9c387519ad912f0af405f58cf2787b6c6e71babe5ad` | Receipt verified; deletion confirmed |
| 3 | `ride_0002007735_000.csv` | 4,927 | 158.8 KB | `f365d4d93d1cc697f343a9cfa38239953fc6430b0936a66064e3049ac891d8e8` | Receipt verified; deletion confirmed |
| 4 | `ride_0003015320_000.csv` | 7,605 | 194.3 KB | `dd4b9cb7cf100e27181f7cbe047adbe3162a57930bdeed4c2de9936b5ca1f51f` | Receipt verified; deletion confirmed |
| 5 — hard power pull | `ride_0003450012_000.csv` | 19,104 | 485.0 KB | `4c6f7490d9e804fe884dc6f75d0e898afde745c6caa1708e06ec15bc7f342886` | Recovered after power interruption; receipt verified; deletion confirmed |
| 6 | `ride_0004409861_000.csv` | 78,858 | 2.0 MB | `92b1a31bfbe8ce9a840caeb7431b06aeabfab067ba3ae5b3897812a604704672` | Receipt verified; deletion confirmed |
| 7 — large-file run | `ride_0031503311_000.csv` | 98,711 | 2.5 MB | `197695b806d42dbd433c0824aa545b169a9ac1eba90017a0921816d598482eb2` | Receipt verified; deletion confirmed |
| 8 — large-file run | `ride_0037789303_000.csv` | 98,562 | 2.5 MB | `cffe353128d0bba0292a98e6e77b4d2ca760b17a65a6cfb152ce7670a373a863` | Receipt verified; deletion confirmed |
| **Total** | **8 files** | **317,590** | **approximately 8.1 MB** | — | **8 of 8 committed and deleted after verification** |

The two largest rides contained 98,711 and 98,562 records. The server dashboard independently listed all eight rides with the same record counts and SHA-256 identifiers shown in the device receipt logs.

### Hard power interruption — ride 5

Ride 5 (`ride_0003450012_000.csv`) was the deliberate power-pull test. Power was removed while recording was active. After power was restored, the logger recovered the file and included it in the subsequent sequential offload.

Evidence:
- Recovered server record count: **19,104**.
- Server file size: **485.0 KB**.
- Server ride ID / SHA-256: `r7-4c6f7490d9e804fe884dc6f75d0e898afde745c6caa1708e06ec15bc7f342886`.
- Device log: receipt verified for the CSV, followed by deletion confirmation.
- Server listing: matching 19,104-record row and SHA-256.

**Finding:** The logger recovered a usable recording file after sudden power removal during an active ride, and the recovered file completed the normal server commit and receipt-gated deletion path.

**Limitation:** The recovered 19,104 records are the records present in the recovered file. The test did not independently measure the CAN frames that may have been in RAM or queued but not yet committed to the SD card at the instant power was removed. Therefore this demonstrates file recovery and successful offload, not guaranteed zero-frame loss at the exact power-cut boundary.

### Device log and offload sequence

The supplied ESPHome log shows the final recording stopped at 08:04:55 on December 10, followed by the sequential offload worker starting at 08:04:58. The worker then verified and deleted the eight files in order:

- 08:05:01 — ride 1, 1,962 records.
- 08:05:11 — ride 2, 7,861 records.
- 08:05:16 — ride 3, 4,927 records.
- 08:05:22 — ride 4, 7,605 records.
- 08:05:36 — ride 5, 19,104 records.
- 08:06:20 — ride 6, 78,858 records.
- 08:07:32 — ride 7, 98,711 records.
- 08:08:33 — ride 8, 98,562 records.

Every file reported both receipt verification and deletion confirmation. The server dashboard timestamps are approximately 1–10 seconds earlier than the corresponding device verification logs, consistent with server commit occurring before the device received and verified the receipt.

### Diagnostics and performance observations

- SD Dropped Writes: **0 reported** during the campaign, per the device diagnostics supplied during testing.
- SD Queue High Water: **61 of the configured 64** at the highest observed point during the accumulation testing. This is close to the configured outstanding-work limit and should remain a focus of follow-up testing.
- CAN component long-operation warnings were observed, with reported durations including 255, 526, 567, 574, 588, 682, 698, 785 ms, and others.
- Template sensor long-operation warnings included 59, 61, and 91 ms.
- One SD component long-operation warning reported 64 ms against a 50 ms threshold.
- Debug component long-operation warnings included 56 and 92 ms.
- These warnings indicate transient operation latency. They do not, by themselves, prove a dropped CAN frame or failed SD write.
- The supplied final offload log confirms all eight saved files were committed and deleted after receipt verification. A complete final snapshot of SD Physical Writes Failed and SD Pending Writes was not included in the supplied evidence, so no zero value is claimed for those two metrics here.

The SD queue high-water metric is a pending-work high-water count, not a direct measurement of the number of entries waiting in the FreeRTOS queue at one instant; it can include work currently being serviced by the writer task. A value of 61/64 nevertheless shows that the configured capacity was approached and merits attention.

### Findings

1. **The PNY 32GB card completed this campaign's workload.** Eight separate recordings accumulated on the card and were subsequently uploaded.
2. **Large recordings completed successfully.** Two files contained 98,711 and 98,562 records, respectively.
3. **Hard-power recovery was demonstrated.** Ride 5 survived a deliberate power interruption sufficiently to be recovered, committed by the server, receipt-verified, and deleted locally.
4. **Multi-file sequential offload worked at this larger accumulated workload.** All eight files were processed in order without a reported receipt or deletion failure.
5. **Integrity evidence reconciled.** Device logs and server rows agreed on each ride's record count and SHA-256.
6. **Queue headroom is the main outstanding storage concern.** The observed high-water of 61/64 is substantially higher than the 22/64 observed in the December 9 20,000-frame mixed-profile test. Do not increase queue depth until the behavior and actual dropped-write/physical-failure counters have been reviewed.
7. **Latency warnings remain a performance concern.** Long-operation warnings occurred during CAN, SD, template sensor, and debug work. No data loss is demonstrated by those warnings, but they should be monitored during subsequent tests.
8. **This remains synthetic bench validation.** The campaign does not establish real Yamaha R7 traffic capture, decoding, motorcycle power behavior, vibration tolerance, or road-use reliability.

### Evidence and limitations for this campaign

This record is based on the user-supplied ESPHome log excerpt and server ride table dated December 10, 2026, plus the user's identification of ride 5 as the deliberate power-pull test and the PNY 32GB card as the installed storage. The server table reports all eight committed rows; the device log reports matching receipt verification and deletion confirmation. The raw CSV files were removed from the device after verified commit and were not retained in the repository.

The exact PNY product model, card speed class, generator command, random seed, complete power-cut timing, and final SD Physical Writes Failed / SD Pending Writes snapshots were not present in the supplied evidence and are intentionally not inferred.

