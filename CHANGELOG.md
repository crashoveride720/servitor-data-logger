# Changelog

## Unreleased

- Created the private project repository.
- Added project overview, provisional hardware notes and BOM, power and wiring unknowns, reported bench status, and roadmap.
- Imported the user-provided ESPHome YAML configuration unchanged; Home Assistant secrets were not provided.
- Recorded build metadata and SHA-256 hashes for generated files.
- Uploaded factory and OTA firmware images to the private repository with the user's approval; the ELF and raw build log remain local.
- Recorded the 2026-11-28 Data Logger CAN receive and microSD end-to-end bench validation: two complete 50-frame synthetic sequences plus 32 earlier test records were verified in the read-back CSV (132 records total).
- Documented the separate unresolved Historian BUS OFF transmit fault; it is not conflated with the successful Data Logger test.
