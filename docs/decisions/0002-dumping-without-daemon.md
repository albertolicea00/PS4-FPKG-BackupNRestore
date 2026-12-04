# 0002 — Dumping without Itemzflow's daemon

**Status:** accepted, pending console validation (2026-12-03)

## Context

libdumper reads the running game's mounted image (`/mnt/sandbox/pfsmnt/<TitleID>-app0-nest/pfs_image.dat`), so the game must be running while the dump happens. A PS4 runs one big application at a time.

Itemzflow solves this with `itemz-daemon`, a separate process installed in the system partition. Before launching the game Itemzflow sends `CRITICAL_SUSPEND`; the daemon watches for the game to become the big app and relaunches Itemzflow (`sceLncUtilLaunchApp`), which suspends the game in the background. When Itemzflow resumes, its `SIGCONT` handler runs `Dump_w_opts`.

## Options

1. Install and drive Itemzflow's daemon. This writes to the system partition and pulls in its IPC, PS-button redirection and FUSE code. The project specification asks to avoid unnecessary system-level modifications.
2. Leave dumping out.
3. Use the same launcher calls without a daemon: the app starts the game with `sceLncUtilLaunchApp` (as Itemzflow's `Launch_App` does) and asks the user to come back with the PS button. When the app is in front again and the game image is mounted, the dump runs from the app itself.

## Decision

Option 3. The Dump menu checks `gameImageMounted()`. If the game is not running, it offers to start it and explains the PS-button step. If the game is running, it confirms and runs libdumper on the worker thread with the same mode routing as `Dump_w_opts`.

Differences from Itemzflow, all deliberate:

- Output goes to `<usb>/dumps/`, never next to `<usb>/<TitleID>/` backups.
- Existing dump folders are never deleted (Itemzflow `rmtree`s them). The app refuses and asks the user to move them.
- libdumper's "generate GP4?" question is answered yes; a dump without its GP4 project cannot be repackaged.

## Consequences

- No system-partition changes.
- **Open risk:** whether reopening a homebrew app from the home screen resumes it alongside a suspended game, or forces the game to close, must be confirmed on a console. If the system closes the game, dumping is unavailable in this design, and option 1 would need a separate decision. The UI states the requirement up front, and a failure is reported as "the game is not running", never as success.
- libdumper still writes its own logs: it truncates `/user/app/ITEM00001/logs/dumper.log` and `/mnt/usbN/itemzflow/dumper.log` if those folders exist (upstream behavior, unchanged).
