# Roadmap

## Phase 0 — Research and architecture review

- [x] Obtain and pin Itemzflow source at `4013e1ef188672db63346fef4221b1d8f4f13f02` in the local ignored `.workspace/upstream/Itemzflow-git` checkout.
- [x] Trace Itemzflow game discovery, FPKG detection, metadata/icons, updates/DLC, USB access, backup, dump modes, and local installer to source functions; see the research report.
- [ ] Audit OpenOrbis and the separate PS4 Remote Package Installer source, recording commits and licenses.
- [ ] Trace local PKG installation, package metadata, queue/order, completion, progress, and cancellation behavior.
- [ ] Audit build scripts, dependencies, licenses, and firmware requirements.
- [ ] Compare integration options and record an architecture decision.
- [ ] Complete and review [the research report](research-report.md) before implementation.

## Phase 1 — UI shell

After Phase 0 approval: implement launch, TV-safe layout, controller navigation, focus, and offline startup. No package operation is implied.

## Phase 2 — Read-only catalog and storage

Show installed games and USB state through verified implementations. Validate metadata and disconnect handling on target firmware.

## Phase 3 — Backup and dump

Integrate upstream operations with a clear distinction between backing up existing PKGs and dumping game contents. Verify non-destructive behavior and genuine progress/error reporting.

## Phase 4 — Restore and package installer

Integrate package metadata, safe grouping/order, queueing, and native completion status. Confirm local USB support before exposing install actions.

## Phase 5 — Reliability and release

Exercise storage exhaustion, USB disconnects, duplicate destinations, interrupted operations, and firmware compatibility. Publish source, license notices, build instructions, and reproducible package artifacts.
