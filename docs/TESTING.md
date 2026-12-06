# Testing

## Automated (host)

```sh
make test       # 61 checks: PKG/SFO parsing, restore order, copy safety, catalog, settings, i18n
make desktop    # full app against desktop SDL2
```

`make test` builds fake PKGs (header, entry table and a real `param.sfo`) and checks:

- metadata comes from the package, not the file name; truncated or foreign files are rejected;
- restore order is base → newest cumulative update → add-ons, older updates are listed as not installed, `dumps/` is ignored, unreadable files are reported;
- copies never overwrite, write through `.part`, remove partial files on cancel, replace a stale `.part`, and report a missing source;
- the catalog finds base, update, add-ons on `/mnt/ext1` and names backup files the way Itemzflow does;
- settings round-trip through `settings.ini`.

The suite also runs cleanly under `-fsanitize=address,undefined`.

## Manual on desktop

Create a simulated console (any folder laid out like the PS4: `user/app/<TitleID>/app.pkg`, `user/patch/...`, `user/addcont/...`, `mnt/usb0/...`) and run:

```sh
FPKG_SIM_ROOT=$HOME/fpkg-sim ./build/fpkg-manager
```

Backups copy real files inside the simulation, so the whole backup → restore-list flow can be exercised. Installing, dumping and launching need a PS4.

## On console (required before a release)

Record the firmware, GoldHEN version, USB file system and result for each row. Nothing below has been run on a PS4 yet.

| # | Scenario | Expected |
| --- | --- | --- |
| 1 | Install the `.pkg`, launch | Home screen; controller works; fonts render; safe area correct on the TV |
| 2a | Close from the PS4 menu while idle on any screen | App closes; console stays responsive; log shows no jailbreak active |
| 2b | Triangle → Exit app | App closes cleanly; log ends with "leaving through the system launcher" |
| 2 | Start without GoldHEN active | Home shows "Console access unavailable"; no crash |
| 3 | Backup screen | All installed games (internal, ext0, ext1) with icon, size, update, add-ons, FPKG tag |
| 4 | Back up one FPKG with update and two add-ons to exFAT USB | Folder `<TitleID>/` with `_base`, `_patch` and named add-on files; sizes equal the installed files; no `.part` left |
| 5 | Repeat 4 | Item "Skipped – already on the USB"; files unchanged |
| 6 | Back up to FAT32 a game whose base exceeds 4 GB | Failure "File over 4 GB: format as exFAT"; partial file removed |
| 7 | Back up to a nearly full USB | Refused before starting with needed/free sizes |
| 8 | Pull the USB during a copy | Item fails with "USB storage was disconnected"; queue stops; no crash |
| 9 | Cancel during a copy | Current file removed; finished files kept; remaining items "Not started" |
| 10 | Restore the backup from 4 after uninstalling the game | Base, update and add-ons install in order; each item ends "Installed" only after BGFT finishes |
| 11 | Restore when the game is installed | Base "Already installed"; nothing uninstalled |
| 12 | Install a patch whose base is missing | "The base game is not installed" |
| 13 | Install a corrupt or non-PKG file | "Not a valid PKG" before calling the installer |
| 14 | Install a queue of 3 and cancel during the first | First finishes; others "Not started" |
| 15 | Dump: choose Dump on a game that is not running | Offer to start it; game launches |
| 16 | Press PS, reopen the app with the game suspended | App resumes **and the game stays suspended** (ADR 0002 open risk); choose Dump → runs; output in `<usb>/dumps/` |
| 17 | Dump again with the output folder present | Refused, nothing deleted |
| 18 | Plug or unplug USB while on Restore/Install PKG | Lists refresh within about 2 s |
| 19 | Change language, confirm button and destination; restart | Settings kept |
| 20 | Network disconnected / router logs | App behaves identically; no outbound traffic |
| 21 | Repeat 1, 4 and 10 on the lowest and highest firmware available | Same results |
