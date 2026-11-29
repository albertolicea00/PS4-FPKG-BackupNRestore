# Roadmap

## Phase 0 — Research and architecture review

- [x] Obtain and pin Itemzflow source at `4013e1ef188672db63346fef4221b1d8f4f13f02` in the local ignored `.workspace/upstream/Itemzflow-git` checkout.
- [x] Trace Itemzflow game discovery, FPKG detection, metadata/icons, updates/DLC, USB access, backup, dump modes, and local installer to source functions; see the research report.
- [x] Audit OpenOrbis and the separate PS4 Remote Package Installer source, recording suitability and licensing limitations.
- [x] Trace Itemzflow local PKG installation, progress, service lifecycle, and implicit uninstall behavior; package metadata/order remains open.
- [ ] Audit build scripts, dependencies, licenses, and firmware requirements.
- [ ] Compare integration options and record an architecture decision.
- [x] Complete the Itemzflow source report before starting the UI shell; remaining candidate/toolchain audits gate operation adapters.

## Phase 1 — UI shell

The interface follows the supplied blue-gradient home/list mockup. English is default, with Spanish, Portuguese, French, German, and Italian selectable for the current session. `make desktop` compiles in Ubuntu WSL. The PS4 `.pkg` build remains blocked on configuring OpenOrbis and its SDL2_ttf/FreeType ports. No package operation is implied.

## Phase 2 — Read-only catalog and storage

The PS4 catalog scan and title selection are implemented against Itemzflow's verified paths and SFO reader. Still needed: target validation, icon rendering, USB inventory/capacity, writable-destination checks, and disconnect handling.

## Phase 3 — Backup and dump

Integrate upstream operations with a clear distinction between backing up existing PKGs and dumping game contents. Verify non-destructive behavior and genuine progress/error reporting.

## Phase 4 — Restore and package installer

Integrate package metadata, safe grouping/order, queueing, and native completion status. Confirm local USB support before exposing install actions.

## Phase 5 — Reliability and release

Exercise storage exhaustion, USB disconnects, duplicate destinations, interrupted operations, and firmware compatibility. Publish source, license notices, build instructions, and reproducible package artifacts.
