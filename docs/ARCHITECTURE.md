# Architecture

**Status: incremental design.** The initial UI shell uses this separation. The operation adapters and their APIs remain proposals pending integration review.

## Application boundaries

| Component | Responsibility | Current state |
| --- | --- | --- |
| UI and controller navigation | TV-safe screens, focus, controller prompts, selection, and status | Implemented in `src/ui.cpp`; SDL2 and the adapted DualShock 4 backend drive it. `src/i18n.cpp` provides English-default UI strings and five selectable Latin-script locales. |
| Application coordinator | Routes actions and prevents conflicting operations | Initial navigation state/reducer in `src/app.cpp`; operation coordination is not implemented |
| Game catalog | Installed titles, icons, Title IDs, versions, FPKG identification | Partial PS4-only scan in `src/catalog.cpp`; title selection and PKG type appear on Backup. Icons are located but not rendered yet; no console validation. |
| Backup/dump adapters | Invoke existing backup and dump implementations | Not connected; use Itemzflow and libdumper after minimal safety integration |
| Package metadata | Read identity, type, and relationships from package metadata | Not connected; source audit identified candidates |
| Restore planner | Group packages and determine compatible install order | Not implemented; must use parsed metadata |
| Installer adapter | Submit local packages to native PS4 installation services | Not connected; Itemzflow BGFT path identified, firmware/toolchain validation pending |
| Storage adapter | USB discovery, capacity, destination, write access, disconnect handling | Not connected; Itemzflow mount helper is only a first-mounted-USB hint |
| Operation state | Queue/running/completed/failed status, progress and diagnostics | UI currently shows honest idle/pending states; operation events are not wired |

The UI uses C++17, SDL2, and SDL2_ttf, matching the adjacent DS4Health build workflow. Do not choose operation adapter APIs or a vendoring strategy until the upstream dependency graph and ABI/toolchain compatibility are inspected.

## Proposed data flow

```mermaid
flowchart LR
  Pad[DualShock 4] --> UI[TV interface and navigation]
  UI --> Coordinator[Application coordinator]
  Coordinator --> Catalog[Game catalog and package metadata]
  Coordinator --> Backup[Backup and dump adapters]
  Coordinator --> Restore[Restore planner]
  Coordinator --> Installer[Native install adapter]
  Coordinator --> Storage[USB storage adapter]
  Backup --> State[Operation state and local diagnostics]
  Installer --> State
  Storage --> State
  Catalog --> UI
  State --> UI
```

This diagram describes a proposed separation. It does not assert that these APIs exist upstream.

## Safety invariants

- Backups never modify or delete the installed source title.
- Never silently overwrite or automatically delete destination packages/backups.
- Check free space and write access before a backup.
- Handle USB disconnects as explicit errors; do not report completion unless the underlying operation confirms it.
- Serialize conflicting operations unless concurrency is demonstrated safe.
- Show queued, active, complete, and failed states distinctly.
- Allow cancellation only where the underlying operation can safely be interrupted.
- Show percentage, speed, or ETA only if they can be calculated from reliable source measurements.
- Use package metadata for type and compatibility decisions where available; filenames alone are insufficient.

## Integration and vendoring decision

No choice between vendored source, a Git submodule, or another approach has been made. Inspect the upstream build scripts, external dependencies, and component boundaries first. Then compare reproducibility, patch size, firmware coupling, license obligations, and source distribution. Record the decision in `docs/decisions/` before importing code.

## Build and package flow

The developer host is Ubuntu on WSL 2 with OpenOrbis, following DS4Health. The Makefile builds a PS4 executable/package and an optional desktop preview; the installable `.pkg` is written under `dist/` and can be copied to Windows through `/mnt/c/...`. Itemzflow's operation sources require `ORBISDEV`, so binary/source compatibility between that integration and this UI build remains an explicit risk. See [Contributing](../CONTRIBUTING.md) for the WSL export steps.

The application icon artwork is kept at [`assets/app-icon.png`](../assets/app-icon.png). The packaged PS4 icon is [`sce_sys/icon0.png`](../sce_sys/icon0.png), generated from that square artwork at 512 × 512; the package staging step copies it to `sce_sys/icon0.png`.
