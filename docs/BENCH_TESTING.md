# Bench Test Status and Findings

## Current status

**Bench recording/offload pipeline: PASS through an approximately one-hour, 18,000-frame synthetic CAN endurance test on 2026-12-08.**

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
