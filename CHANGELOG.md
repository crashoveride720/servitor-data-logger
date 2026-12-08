# Changelog

## Unreleased

- Documented the 2026-12-08 synthetic CAN bench test series in docs/BENCH_TESTING.md: 5K, 10K, approximately 30-minute/9K, and approximately one-hour/18K runs.
- Recorded the repeatable Waveshare USB-CAN Model A canusb command, test setup, ESPHome diagnostic meanings, asynchronous SD writer behavior, receipt validation, and receipt-gated local CSV deletion.
- Recorded server-side record counts, file sizes, SHA-256 identifiers, and device-side completion evidence for the 9K and 18K runs.
- Documented the SD diagnostics added to the ESPHome YAML and custom SD component, including the distinction between dropped writes and physical write failures.
- Recorded remaining work: enclosure fitment, motorcycle connector pinning and verification, 3 mm status LED replacement, optional GPIO5 PWM dimming, and controlled vehicle validation.
- No firmware behavior was changed as part of this documentation update.

## Earlier history

- Created the private project repository.
- Added project overview, provisional hardware notes and BOM, power and wiring unknowns, reported bench status, and roadmap.
- Imported the user-provided ESPHome YAML configuration unchanged; Home Assistant secrets were not provided.
- Recorded build metadata and SHA-256 hashes for generated files.
- Uploaded factory and OTA firmware images to the private repository with the user's approval; the ELF and raw build log remain local.
- Recorded the 2026-11-28 Data Logger CAN receive and microSD end-to-end bench validation: two complete 50-frame synthetic sequences plus 32 earlier test records were verified in the read-back CSV (132 records total).
- Documented the separate unresolved Historian BUS OFF transmit fault; it is not conflated with the successful Data Logger test.
