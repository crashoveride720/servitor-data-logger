# Bench Test Status and Findings

## Current status

**Current bench status: PASS — end-to-end recording/offload workflow confirmed on 2026-12-14; random/mixed synthetic endurance testing reported through 500,000 frames with zero generator-reported errors.**

These tests validate synthetic CAN receive, asynchronous microSD recording, CSV generation, Wi-Fi upload, server ingestion, receipt verification, and post-receipt local-file deletion. They do not validate Yamaha R7 connector pinout, vehicle electrical compatibility, live-bike CAN traffic, vibration, motorcycle power transients, or road-use reliability. Enclosure fitment and motorcycle connector pinning remain outstanding.

Test date: 2026-12-08 (Phoenix local time in supplied device/server evidence)  
Firmware reported by device: ESPHome 2026.11.2  
Controller: ESP32-S3, 16 MB flash, octal PSRAM  
CAN bitrate: 500 kbps  
CAN frame: standard ID 0x123, DLC 8 for the December 8 endurance runs  
Transmitter: Waveshare USB-CAN Adapter Model A using canusb over /dev/ttyUSB0  
Logger address: 192.168.0.41  
Offload endpoint: http://192.168.0.12:8090/api/v1/rides

## Repeatable test setup and procedure

The Waveshare USB-CAN adapter injected synthetic standard CAN frames onto the bench bus. The Data Logger received ID 0x123 at 500 kbps and appended frames only while manual recording was active.

One-hour test command:

    /home/cyrus/USB-CAN-A/canusb -d /dev/ttyUSB0 -s 500000 -i 123 -j 1122334455667788 -n 18000 -g 200 -m 2

Command arguments:
- -d /dev/ttyUSB0: USB-CAN serial device.
- -s 500000: 500 kbps bitrate.
- -i 123: standard CAN ID 0x123.
- -j 1122334455667788: eight-byte test payload.
- -n 18000: send 18,000 frames.
- -g 200: configured 200 ms inter-frame gap in the tested command.
- -m 2: adapter utility mode used for these tests.

At a 200 ms gap, the nominal rate is 5 frames/second, or 300 frames/minute. This predicts 9,000 frames in 30 minutes and 18,000 in 60 minutes. The observed server record counts matched those targets. The interval interpretation is based on observed behavior with this command; confirm against the adapter utility documentation if using different tool versions.

Procedure:
1. Confirm the previous ride was committed and its local CSV removed.
2. Reboot before the test if a clean diagnostic baseline is desired. Reboot resets cumulative-since-boot counters; it is not required for recording operation.
3. Wait for Wi-Fi and SD mount. Confirm SD Card Mounted is ON, SD Pending Writes is 0, and Recording CSV Size is 0 B.
4. Note diagnostic baselines.
5. Press Remote Recording Toggle to start recording.
6. Run the selected canusb command.
7. Allow the injector to finish, then press Remote Recording Toggle to stop recording.
8. Allow the offload worker to drain SD writes, hash the CSV, upload it, and validate the server receipt.
9. Confirm receipt verification and deletion of /sdcard/can_test.csv.
10. Check the server record for frame count, file size, and SHA-256.

The firmware blocks starting a new recording while an earlier can_test.csv remains pending. Do not manually delete a pending ride unless intentionally discarding it.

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


## December 11, 2026 — new ESP32-S3 board/transceiver CAN receive validation

**Result: PASS — 2,000-frame and 8,000-frame mixed-profile synthetic CAN tests completed with all records received, queued, committed by the server, and receipt-verified.** The 2,000-frame diagnostic snapshot showed zero CAN bus errors. This is the first successful full-count 8,000-frame result after the controller-board/transceiver hardware change and the switch from ESP32 TWAI `LISTENONLY` to `NO_ACK`.

### Hardware changes under test

The receive-path hardware was changed from the earlier UIICPAL ESP32-S3 N16R8 development-board setup to the **Edgehax S3 Pro ESP32-S3-WROOM-1 N16R8** board, using its onboard microSD socket. The CAN transceiver module was also changed to the **TK109 SN65HVD230** module.

Current firmware pin assignments on branch `possible-hardware`:

| Function | ESP32-S3 GPIO |
|---|---:|
| CAN TX → transceiver CTX | GPIO1 |
| CAN RX ← transceiver CRX | GPIO6 |
| SD SPI CLK | GPIO12 |
| SD SPI MOSI | GPIO11 |
| SD SPI MISO | GPIO13 |
| SD SPI CS | GPIO10 |
| Recording button | GPIO4 |
| Status LED | GPIO5 |

The CAN controller remains configured for 500 kbps. The CAN receive queue is 128 entries and `max_frames_per_loop` is 200. The SD writer queue is configured to 64 entries.

### Configuration change

The key firmware change was the ESP32 TWAI operating mode:

- Previous mode: `LISTENONLY`.
- Tested mode: `NO_ACK`.

The Waveshare USB-CAN Adapter Model A remained the traffic source. For these tests the ESP32-S3 logger was configured in `NO_ACK`; the Waveshare adapter was not changed to NO_ACK as part of this comparison.

### Investigation and test sequence

1. With the new board/transceiver setup and logger in `LISTENONLY`, the CAN Bus Error Count increased by exactly 16 as soon as a traffic-generation test began. It remained at that value during the test and increased by another 16 at the start of each subsequent test. Leaving the logger recording without bus traffic did not increase the counter.
2. Two separate 8,000-frame mixed-profile tests in the earlier configuration each produced exactly 1,021 CSV records. This repeatable result prompted investigation of the CAN receive path rather than further SD/offload changes.
3. The ESPHome CAN mode was changed from `LISTENONLY` to `NO_ACK`. No SD queue, CAN receive queue, GPIO, or callback changes were made for this comparison.
4. A 2,000-frame mixed-profile test was run with seed 1234. The logger received and queued all 2,000 frames. The dashboard showed CAN Bus Error Count = 0, CAN TX Failed Count = 0, SD Dropped Writes = 0, and SD Physical Writes Failed = 0. The server committed 2,000 records (48.4 KB), verified the receipt, and the logger confirmed CSV deletion.
5. An 8,000-frame mixed-profile test was run with the same seed and profile used for the earlier 8K comparison. The logger's offload log reported a verified receipt for 8,000 records and confirmed CSV deletion. The server showed 8,000 records (195.5 KB).

### 8,000-frame command

Run from the host in `~/USB-CAN-A`:

```bash
python3 can_traffic_generator.py \
  --transmit \
  --device /dev/ttyUSB1 \
  --bitrate 500000 \
  --profile mixed \
  --count 8000 \
  --seed 1234
```

Generator-reported completion:
- Frames completed by serial-write accounting: 8,000.
- Generator errors: 0.
- Elapsed time: 372.7 seconds.
- Average reported rate: 21.46 frames/second.

The generator's count reflects successful serial writes to the adapter, not an independent CAN ACK measurement. Logger-side received/queued counters and the server's committed row count are separate evidence.

### Results

| Test | Logger received / queued | Server records | Server file size | CAN Bus Error Count | Result |
|---|---:|---:|---:|---:|---|
| Earlier LISTENONLY 8K tests (two runs) | Not fully reconciled in retained evidence | 1,021 each | About 25 KB each | Increased by 16 at test start | FAIL / partial capture |
| NO_ACK mixed test | 2,000 / 2,000 | 2,000 | 48.4 KB | 0 in dashboard snapshot | PASS |
| NO_ACK mixed test | Receipt verified for 8,000; stop log reports 8,000 records | 8,000 | 195.5 KB | Not captured in the supplied final 8K evidence | PASS |

**2,000-frame server receipt / ride ID and SHA-256:**  
`r7-0d30a9321d9e37f92718776387d8f5109d4e72f90d303d4976a115211a6b3b01`

**8,000-frame server receipt / ride ID and SHA-256:**  
`r7-2cfdb2c2cf1689617ebf8a4019a89c474ae03883fa14d00c05aed358e645d00f`

For the 8,000-frame run, the device log sequence was:
- 23:55:37 — recording stopped.
- 23:55:40 — sequential offload worker started.
- 23:55:46 — server receipt verified for 8,000 records; CSV deletion requested.
- 23:55:46 — deletion confirmed.

### Findings

1. **The new hardware can receive and record the full 8,000-frame mixed-profile test when configured in NO_ACK mode.** The server committed exactly 8,000 rows.
2. **The repeatable 1,021-record ceiling was not present in the NO_ACK 8K run.**
3. **The 2,000-frame NO_ACK test showed zero CAN bus errors**, compared with the repeatable +16 increase at the start of each test in LISTENONLY mode.
4. **The evidence strongly implicates the TWAI operating-mode change in the observed improvement**, but the comparison does not isolate every possible electrical or timing interaction. Do not claim the root cause is fully proven yet.
5. **The SD/offload path completed successfully.** The 2K dashboard showed zero SD dropped writes and zero physical write failures; both tests received verified server receipts and confirmed local CSV deletion.
6. **This remains synthetic bench validation.** It does not validate live R7 CAN traffic, Yamaha connector pinout, vehicle electrical compatibility, vibration, power transients, or road use.

### Planned endurance tests — results pending

The next planned tests are:
- 200,000-frame random/mixed traffic run.
- 500,000-frame random/mixed traffic overnight run.

These tests have **not yet been run** and are intentionally left without results. Add the generator output, logger diagnostics, server row counts, file sizes, receipt IDs, and any reset/error observations here after completion.

### Evidence and limitations

This entry is based on the supplied generator output, ESPHome log excerpts, dashboard screenshot, and server ingestion rows from the December 11 test session. The 2,000-frame screenshot provides the zero-error diagnostic snapshot. The 8,000-frame log and server row establish the 8,000-record receipt and deletion, but the supplied 8K evidence does not include a final CAN Bus Error Count screenshot. Raw CSVs were deleted after server receipt verification, as configured.

## December 14, 2026 — final end-to-end validation and endurance results

**Result: PASS — the current `possible-hardware` firmware completed the end-to-end bench workflow, including recording control, CAN capture, SD persistence, post-stop behavior, Wi-Fi offload, server ingestion, receipt verification, and local CSV cleanup.**

This entry records the final bench validation reported on December 14. It is not a live-bike validation.

### End-to-end workflow

The tested operating sequence is:

1. Start a ride using the recording control.
2. Receive synthetic CAN traffic at 500 kbps.
3. Count received frames and queue CSV records for asynchronous SD writing.
4. Stop recording.
5. Stop recording-specific diagnostic polling when `recording_active` becomes false. This is intentional: CAN/SD recording diagnostics are polled while a ride is active, not continuously while idle.
6. Drain pending SD writes and process the completed CSV through the offload worker.
7. Upload the CSV to the R7 Telemetry API.
8. Verify the server's commit receipt, SHA-256, and record count.
9. Delete the local CSV only after receipt verification.

The user confirmed the complete workflow is now functioning end to end. The recording-specific polling stopping after recording ends is expected behavior, not a fault. The logger remains online for its controls, network connection, system diagnostics, and offload/retry functions.

### Endurance results

The final random/mixed synthetic CAN endurance sequence included 100,000-frame and 200,000-frame runs, followed by a 500,000-frame run.

| Test | Generator-reported frames | Generator errors | Result |
|---|---:|---:|---|
| 100K random/mixed | 100,000 | 0 | PASS |
| 200K random/mixed | 200,000 | 0 | PASS |
| 500K random/mixed | 500,000 | 0 | PASS |

For the 500,000-frame run:
- Generator completion: 500,000 frames.
- Errors: 0.
- Elapsed time: 23,778.9 seconds.
- Average rate: 21.03 frames/second.

The 500K run was followed by sequential offload processing. The generator's completed transmission count is not, by itself, proof of logger reception; logger-side capture/queue diagnostics and server-side committed record counts remain the authoritative reconciliation points for each ride. Where a specific per-ride server count or receipt identifier was not retained in the final notes, it is intentionally not fabricated here.

### Firmware and configuration notes

- Working branch: `possible-hardware`.
- Current controller: Edgehax S3 Pro ESP32-S3-WROOM-1 N16R8 with onboard microSD.
- CAN transceiver: SN65HVD230.
- CAN bitrate: 500 kbps.
- TWAI mode: `NO_ACK`.
- CAN TX/RX: GPIO1 / GPIO6.
- SD SPI: CLK GPIO12, MOSI GPIO11, MISO GPIO13, CS GPIO10.
- Recording button: GPIO4.
- Status LED: GPIO5.
- SD writer queue depth: 64.
- CAN receive queue length: 128; `max_frames_per_loop: 200`.
- Recording-specific diagnostic polling is gated by `recording_active`; the 1-second, 5-second, and 30-second diagnostic groups do not run while recording is stopped.
- HTTP client timeout in the custom offload component is 60 seconds.

### Findings

1. The current hardware/firmware configuration passed the reported synthetic endurance sequence through 500,000 frames without generator-reported errors.
2. Recording start/stop, SD-backed ride files, and sequential offload are functioning as an integrated workflow.
3. Recording-specific diagnostic polling stops when recording stops, as designed.
4. Offload remains a separate worker operation after recording has stopped; receipt verification gates local CSV deletion.
5. These results validate the bench data path. They do not validate live Yamaha R7 CAN decoding, connector pinout, vehicle electrical compatibility, motorcycle power transients, vibration, enclosure fitment, or road-use reliability.

### Evidence limitations

This update is based on the user's reported test completion and the final end-to-end confirmation on December 14, 2026. The 500K generator completion figures are retained above. Exact per-ride server record totals, SHA-256 receipts, and diagnostic snapshots for every endurance run were not present in the final notes available for this documentation update. Those values should be added only from the corresponding server rows and device logs.



## Per-recording SD diagnostics

The firmware exposes both lifetime-since-boot SD counters and per-recording counters. At each recording start, it requires the previous SD write queue and final snapshot to be complete, captures the cumulative counter baselines, and resets the SD queue high-water mark. The run counters are calculated as cumulative-counter deltas; the underlying lifetime counters are not reset.

- **SD Queue High Water** — peak outstanding SD write requests for the current recording.
- **SD Run Physical Writes Successful** — successful physical/batched filesystem write operations during the current recording. This is not a CAN-frame count; append batching means one operation can persist multiple CSV rows.
- **SD Physical Writes Successful / Failed** and **SD Dropped Writes** — lifetime-since-boot counters retained for cumulative diagnostics.
- **SD Run Physical Writes Successful** — the only duplicated write counter; it reports successful physical/batched filesystem write operations during the current recording. This is not a CAN-frame count.
- Failed-write and dropped-write diagnostics remain cumulative only; they are not duplicated as per-run dashboard sensors. The final run snapshot log still records the per-run failed and dropped deltas alongside queue high water and successful writes.

The final per-run snapshot is published after the SD writer queue drains. The obsolete SD Card Write Test, SD Test File Size, and Delete SD Test File controls/sensor have been removed; recording CSV storage and the normal writer path are unchanged.
