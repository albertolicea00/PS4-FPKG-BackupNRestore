# Architecture

**Status: proposed design.** This is a research-stage plan, not an implemented or approved system design.

## Application boundaries

| Component | Responsibility | Current state |
| --- | --- | --- |
| UI and controller navigation | TV-safe screens, focus, controller prompts, selection, and status | Original project work; not implemented |
| Application coordinator | Routes actions and prevents conflicting operations | Proposed; API depends on source audit |
| Game catalog | Installed titles, icons, Title IDs, versions, FPKG identification | Must map to verified existing code |
| Backup/dump adapters | Invoke existing backup and dump implementations | Must reuse upstream behavior |
| Package metadata | Read identity, type, and relationships from package metadata | Must map to verified implementation |
| Restore planner | Group packages and determine compatible install order | Proposed orchestration using metadata |
| Installer adapter | Submit local packages to native PS4 installation services | Candidate implementation not yet verified |
| Storage adapter | USB discovery, capacity, destination, write access, disconnect handling | Must map to existing platform code |
| Operation state | Queue/running/completed/failed status, progress and diagnostics | Proposed only where real signals exist |

Do not choose language, UI framework, API shapes, or integration strategy until the upstream dependency graph and build system are inspected.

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

The intended developer host is Ubuntu on WSL 2, following the workflow documented in the adjacent DS4Health project. The audited Itemzflow Makefile currently requires `ORBISDEV`; OpenOrbis is a project-specified candidate whose compatibility still needs review. The intended output is an installable `.pkg` in `dist/`, with an optional copy to a Windows directory through `/mnt/c/...`. No targets or packaging steps exist yet because this repo's `Makefile` is empty. See [Contributing](CONTRIBUTING.md) for the planned export steps.
