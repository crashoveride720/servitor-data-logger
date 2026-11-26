# Roadmap

Status reflects the project conversation and has not been independently rechecked.

## Phase 1 — Preserve and import current baseline

- [ ] Locate the existing firmware project folder.
- [ ] Inventory source, build configuration, dependencies, assets, and current working-tree changes.
- [ ] Preserve the firmware as-is and identify its current revision/build environment.
- [ ] Import the existing project into `firmware/` without refactoring.
- [ ] Record a known-good baseline and reproduce the reported bench behavior.

## Phase 2 — Finish hardware and harness documentation

- [ ] Confirm carrier, module, converter, enclosure, and connector revisions.
- [ ] Complete the BOM with exact part numbers and quantities.
- [ ] Verify and document power architecture and protections.
- [ ] Build and verify the six-pin Yamaha diagnostic harness from authoritative evidence.
- [ ] Record wiring diagrams, measurements, and mechanical fit checks.

## Phase 3 — Controlled vehicle integration

- [ ] Define a safe first-bike test procedure after electrical review.
- [ ] Validate data acquisition and logging on the motorcycle.
- [ ] Record ride/test metadata and representative output files.
- [ ] Update firmware requirements based on measured behavior.

## Phase 4 — Future capabilities

Ideas mentioned in the project context; not implemented or committed:

- [ ] Wi-Fi data offload
- [ ] Server/database integration
- [ ] Telemetry analysis
- [ ] Additional dashboard and data-format documentation

Priorities and acceptance criteria remain to be agreed after the baseline import and vehicle-interface verification.
