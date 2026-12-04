# Roadmap

Status as of 2026-12-03.

## Phase 0: Research and architecture

- [x] Pin Itemzflow at `4013e1ef188672db63346fef4221b1d8f4f13f02` and trace discovery, FPKG detection, metadata, updates/DLC, USB, backup, dump modes and the local installer ([research report](research-report.md)).
- [x] Audit OpenOrbis and the remote package installer ([upstream register](UPSTREAMS.md)).
- [x] Audit per-file licenses of everything imported ([notices](../THIRD_PARTY_NOTICES.md)).
- [x] Resolve the ORBISDEV/OpenOrbis mismatch and record the integration decision ([ADR 0001](decisions/0001-upstream-integration.md)).
- [ ] Firmware requirements: expected to match Itemzflow because the same system calls are used; needs console confirmation ([testing](TESTING.md)).

## Phase 1: UI shell and build

- [x] Mockup-style SDL2 interface, DualShock 4 and keyboard, six languages (English default).
- [x] Reproducible PS4 port libraries (`scripts/build-ps4-portlibs.sh`) and a real `.pkg` from `make`.
- [x] Persistent settings, system Cross/Circle assignment, Triangle context menus.

## Phase 2: Catalog and storage

- [x] Installed titles on internal, ext0 and ext1, with icon, size, update and add-ons.
- [x] USB slots 0–7 with capacity, write probe, destination choice and plug/unplug detection.

## Phase 3: Backup and dump

- [x] Itemzflow-compatible FPKG backup with space preflight, no overwrite, `.part` + rename, checked writes, honest DLC failures.
- [x] Multi-title queue on a worker thread with real progress, speed and ETA.
- [x] libdumper dump modes (All, Base, Update, Add-ons, Remaster) with the "not an installable PKG" warning ([ADR 0002](decisions/0002-dumping-without-daemon.md)).

## Phase 4: Restore and installer

- [x] Backup discovery on USB (Itemzflow and this app), grouping by header Title ID, base → update → add-ons ordering.
- [x] Safe BGFT installer wrapper with queued/installing/installed/failed states.
- [x] USB file browser, metadata panel, multi-select install queue.

## Phase 5: Reliability and release

- [x] Host unit tests (`make test`) and desktop simulation.
- [x] No network code linked (symbol audit of the ELF and `jb.prx`).
- [ ] Console test matrix in [TESTING.md](TESTING.md): full disk, USB removal, existing destinations, interruptions, firmware range, the dump suspend flow.
- [ ] Screenshots taken on a console for the README.
- [ ] Tagged release with the `.pkg` and source.
