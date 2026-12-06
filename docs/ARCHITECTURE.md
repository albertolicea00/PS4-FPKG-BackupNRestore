# Architecture

C++17, SDL2 and SDL2_ttf on OpenOrbis, with a desktop build of the same sources for development. The original work is the interface, navigation and coordination; PS4-specific work is done by code reused from Itemzflow (see [ADR 0001](decisions/0001-upstream-integration.md) and [the upstream register](UPSTREAMS.md)).

## Modules

| Module | Files | Responsibility |
| --- | --- | --- |
| Entry and main loop | `src/main.cpp` | SDL setup, controller and keyboard input, USB plug/unplug polling (every 1.5 s), settings persistence, refresh after operations |
| Navigation and state | `src/app.h`, `src/app.cpp` | Pages, focus, Triangle menus, confirmation dialogs, USB file browser, translating user intent into operations |
| Interface | `src/ui.h`, `src/ui.cpp`, `src/i18n.*` | Drawing every screen in the approved blue mockup style at 1920×1080; six languages, English default |
| Operations coordinator | `src/operations.*` | One worker thread, one operation at a time; queued/running/done/skipped/failed per item; progress, speed and ETA from measured values only; cancellation where safe |
| Backup | `src/backup.*` | Itemzflow-compatible plan and a safe copy routine |
| Dump | `src/dump_adapter.*`, `third_party/itemzflow/libdumper` | Mode routing and host glue for libdumper |
| Restore planning | `src/restore.*` | Find backups on USB, group by Title ID, order base → update → add-ons |
| Installer | `src/installer.*` | BGFT/AppInstUtil wrapper with terminal states |
| Package metadata | `src/pkgmeta.*`, `src/sfo.*`, `src/upstream/itemzflow_sfo.hpp` | PKG header, entry table and embedded `param.sfo` |
| Catalog | `src/catalog.*` | Installed titles, update, add-ons, icon, sizes, FPKG flag |
| Storage | `src/storage.*`, `src/fs.*` | USB slots 0–7, capacity, write probe, destination choice |
| Platform | `src/platform.*`, `third_party/itemzflow/jailbreak-prx` | Scoped jailbreak (`JailbreakScope`, ADR 0003), exit through the launcher, event flags, launcher, add-on database, system button assignment; desktop simulation through `FPKG_SIM_ROOT` |
| Settings | `src/settings.*` | `/data/PS4-FPKG-Backup-n-Restore/settings.ini`, written atomically |
| Input | `src/pad.*` | DualShock 4 backend from DS4Health |

## Data flow

```mermaid
flowchart LR
  Pad[DualShock 4 / keyboard] --> App[app.cpp: navigation, menus, dialogs]
  App -->|start/cancel| Ops[operations.cpp worker]
  Ops --> Backup[backup.cpp copy]
  Ops --> Installer[installer.cpp BGFT]
  Ops --> Dump[dump_adapter.cpp → libdumper]
  App --> Catalog[catalog.cpp]
  App --> Restore[restore.cpp planner]
  App --> Storage[storage.cpp]
  Catalog --> Meta[pkgmeta.cpp / sfo.cpp]
  Restore --> Meta
  Ops -->|snapshot every frame| UI[ui.cpp]
  App --> UI
  Platform[platform.cpp: jailbreak, USB flags, launcher, addcont.db] --- Catalog
  Platform --- Storage
  Platform --- Dump
```

The main thread never blocks on a long operation. The worker writes progress into a mutex-protected `OpSnapshot`; the main loop copies it each frame and draws it. When an operation finishes, the main loop rescans storage, and then the catalog (after installs) or the restore list (after backups).

## Screens

- **Home:** four tiles as in the mockup (Backup, Restore, Install PKG, Settings).
- **Backup:** installed games with icon, name, size, update version, add-on count, Title ID, version and FPKG/RETAIL tag. Square marks, Cross copies the marked games (or the focused one) to the chosen USB. Triangle menu: back up marked or this game, dump this game (All, Base, Update, Add-ons, Remaster), mark all, clear, rescan, guide.
- **Restore:** games found on USB (any folder up to two levels deep, `dumps/` excluded) and the install order for the focused game, with notes for packages that will not be installed and why. Cross restores the whole game.
- **Install PKG:** USB devices, then folders and `.pkg` files with a metadata panel. Square marks; Cross opens a folder or installs the marked packages (or the focused one).
- **Settings:** safe-area guide, button hints, confirm button (system, Cross, Circle), language, backup destination, connected storage.
- **Operation panel:** modal while an operation runs: game, package, status, bar, bytes, speed, time left and the queue with per-item states. Triangle offers Cancel when it is safe.

## Safety invariants and where they are enforced

| Invariant | Enforcement |
| --- | --- |
| Backups never modify the installed title | Sources opened `O_RDONLY` (`backup.cpp`) |
| Never overwrite or delete a backup | `copyPackage` returns `Exists` for any existing target and re-checks before the final rename; only its own `.part` files are removed |
| Check free space and write access first | `requestBackup` (dialog) and `runBackup` (worker) compare the aggregate bytes still to copy plus a 16 MB margin; `canWrite` probe per device |
| Detect incomplete copies | Write to `.part`, check every write/`fsync`/close, compare sizes, then rename |
| USB removal | A write failure on an unmounted slot is reported as "USB disconnected" and stops the queue |
| No implicit uninstall | `InstallService` reports `AlreadyInstalled` and stops there |
| Success only on real completion | BGFT `transferred >= length > 0` with `error_result == 0`, plus `sceAppInstUtilAppExists` for games |
| Distinct queued/installing/installed/failed | `ItemState` and per-item message in `OpSnapshot` |
| One operation at a time | `Coordinator::launch` refuses while one is active; the panel is modal |
| Cancel only where safe | Backup: between 4 MB chunks (partial file removed). Install/restore: before the next package; the running BGFT task is never stopped. Dump: not cancellable |
| No fabricated progress | Percentages, speed and ETA come from measured bytes; speed needs 2 s of samples; libdumper's own percentage is shown as reported |
| Offline | No network code is linked. The only socket call is `socketpair(AF_UNIX)` in `jb.prx` (local) |
| Local diagnostics | `/data/PS4-FPKG-Backup-n-Restore/app.log`, mirrored to `<usb>/PS4-FPKG-Backup-n-Restore/app.log` on the destination USB. Every line has a timestamp and thread; it records firmware and system details, path access, every input and screen change, USB kernel data, each package read, every copy and BGFT call, frame timings every 5 s, and close or crash signals |

## Desktop development mode

`make desktop` builds the same sources against desktop SDL2. With `FPKG_SIM_ROOT=/some/dir` the catalog, storage and restore code read `/some/dir/user/app`, `/some/dir/mnt/usb0`, and so on. Backups really copy files there. Install, dump and launch report "only available on the PS4". `FPKG_DATA_DIR` moves `settings.ini`. `FPKG_DEMO_KEYS` and `FPKG_SCREENSHOT` replay keys and save screenshots (see `CONTRIBUTING.md`).
