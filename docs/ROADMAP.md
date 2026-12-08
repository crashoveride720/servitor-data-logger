# Roadmap

Status reflects the project conversation and recorded test evidence. Reconfirm physical hardware status before treating a checklist item as complete.

## Phase 1 — Firmware baseline and bench pipeline

- [x] Preserve the ESPHome YAML and custom components in the repository.
- [x] Expose SD queue, physical write, CSV-size, and per-ride frame diagnostics.
- [x] Compile and flash the diagnostic firmware successfully (user-reported).
- [x] Validate synthetic CAN reception and SD CSV recording at 5K and 10K frames.
- [x] Complete approximately 30-minute / 9,000-frame sustained recording test.
- [x] Complete approximately one-hour / 18,000-frame endurance test.
- [x] Verify server-side record counts and file sizes for the 9K and 18K runs.
- [x] Verify server SHA-256 receipts and receipt-gated local CSV deletion.
- [ ] Retain/export selected server-side raw CSV test artifacts if future byte-level analysis is required; test files were intentionally deleted from the device after verified commit.

## Phase 2 — Finish hardware and harness

- [ ] Fit and secure the assembled electronics inside the enclosure; the assembly was still temporarily supported by its USB-C cable at last report.
- [ ] Confirm enclosure clearances, mounting, cable routing, and strain relief.
- [ ] Pin the motorcycle connector using authoritative connector/service documentation.
- [ ] Verify connector cavity orientation and each conductor independently; do not infer vehicle-side pins from MCU GPIO assignments.
- [ ] Perform continuity and short-circuit checks before connecting to the motorcycle.
- [ ] Install the ordered 3 mm prewired status LED (uxcell B07TJ75KP2); verify polarity and electrical characteristics.
- [ ] Consider GPIO5 PWM dimming after confirming replacement LED wiring; PWM has not yet been implemented or tested.
- [ ] Recheck the assembled logger on the bench after mechanical and wiring changes.

## Phase 3 — Controlled vehicle integration

- [ ] Verify Yamaha diagnostic connector pinout and electrical levels against authoritative 2025 R7 documentation.
- [ ] Define a safe receive-only first-bike test procedure after electrical review.
- [ ] Validate real R7 CAN reception and recording without transmitting onto the motorcycle bus.
- [ ] Record representative real-bike data and validate timestamps, frame counts, file integrity, and server ingestion.
- [ ] Evaluate vibration, temperature, vehicle power conditions, and ride-duration reliability.
- [ ] Update firmware requirements based on measured vehicle behavior.

## Phase 4 — Future capabilities

- [ ] Telemetry decoding and analysis.
- [ ] TrackBike Hive/web presentation integration (separate later work).
- [ ] Additional dashboard and data-format documentation.
- [ ] File rotation/capacity strategy if future recording requirements exceed the tested single-file workflow.

The synthetic bench endurance milestone is complete. The next critical path is physical integration and verified motorcycle-interface wiring, followed by controlled vehicle testing.
