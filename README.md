# PS4 FPKG Backup & Restore

**Backup. Restore. Install.**

An offline PlayStation 4 homebrew app for GoldHEN consoles that backs up installed FPKG games to USB, restores them, and installs PKG files. The interface is original; the console-level work reuses proven code from [Itemzflow](https://github.com/LightningMods/Itemzflow).

> **Status: feature-complete, not yet tested on a console.** Everything below builds into an installable `.pkg` and is covered by host tests and a desktop simulation. No part has run on a PS4 yet; see the [console test plan](docs/TESTING.md) before relying on it.

## Test console

Console testing targets this device. Results are recorded in the [console test plan](docs/TESTING.md); other models and firmware versions have not been verified.

| Item | Value |
| --- | --- |
| Console | PlayStation 4 Slim, 1 TB |
| System software | 11.50 |
| Homebrew enabler | GoldHEN v2.4b18.6 |
| Southbridge | Belize2 A0 (0x40100) |

## Features

- **Backup:** lists installed games (internal and extended storage) with icon, size, update, add-ons and FPKG/retail tag. Mark several with Square and copy them to USB in Itemzflow's layout (`<TitleID>/<TitleID>_base.pkg`, `_patch.pkg`, `<DLC name>.pkg`), so either app can restore them. Free space is checked first. Existing files are never overwritten, copies are written as `.part` and renamed only when complete, and a failed add-on counts as a failure.
- **Dump:** runs Itemzflow's libdumper (All, Base, Update, Add-ons, Remaster) into `<usb>/dumps/`. A dump extracts the game's files and is **not** an installable PKG. The game has to be running; the app starts it and you come back with the PS button ([why](docs/decisions/0002-dumping-without-daemon.md)).
- **Restore:** finds backups on USB from this app or Itemzflow, groups packages by the Title ID in their headers, and installs the base game, the newest update and the add-ons in that order with one action.
- **Install PKG:** browse USB folders, see each package's metadata, and install one or a queue.
- **Honest progress:** queued, in progress, done, skipped and failed per item; bytes, speed and time left only from measured values; nothing is reported installed until the PS4 installer finishes.
- **Safe by default:** one operation at a time; cancel only where safe; never uninstalls games; USB removal and full disks are reported clearly; a detailed log in `/data/PS4-FPKG-Backup-n-Restore/app.log`, copied automatically to `PS4-FPKG-Backup-n-Restore/app.log` on the USB so you can read it on a PC.
- **Offline:** no accounts, network requests, telemetry, covers or update checks.
- Six interface languages (English default, Spanish, Portuguese, French, German, Italian). Settings persist and follow the console's Cross/Circle assignment by default.

## Controls

| Button | Action |
| --- | --- |
| D-pad / left stick | Move (Left/Right jump a page in lists) |
| Cross (or Circle, per system setting) | Select, start, confirm |
| Circle | Back / cancel |
| Square | Mark or unmark |
| Triangle | Options for the focused item, including Cancel during an operation |
| L1 / R1 | Switch section |

On desktop: arrows/WASD, Enter, Escape, X (mark), T (options), F1 (guide), Tab (next section), Q (quit).

## Build

From Ubuntu on WSL 2 (full steps in [CONTRIBUTING.md](CONTRIBUTING.md)):

```sh
export OO_PS4_TOOLCHAIN=$HOME/OpenOrbis/PS4Toolchain
scripts/build-ps4-portlibs.sh            # once: FreeType, SDL2_ttf, SQLite for PS4
make -j6                                 # dist/IV0000-FPKG00001_00-FPKGBACKUP000000-v01.00.pkg
make export                              # copy it to the Windows Downloads folder
make test                                # host unit tests
make desktop                             # desktop preview
```

## Documentation

- [Architecture](docs/ARCHITECTURE.md): modules, data flow, safety invariants
- [Testing](docs/TESTING.md): automated tests and the console checklist
- [Architecture decisions](docs/decisions/README.md)
- [Upstream register](docs/UPSTREAMS.md): every reused file and change
- [Roadmap](docs/ROADMAP.md)
- [Research report](docs/research-report.md)
- [Contributing and build environment](CONTRIBUTING.md)
- [Third-party notices](THIRD_PARTY_NOTICES.md)

## License

GPL-3.0 ([LICENSE](LICENSE)), the same as Itemzflow, whose libdumper and jailbreak PRX are included. Bundled components keep their own licenses; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

This project is independent and is not affiliated with or endorsed by Sony Interactive Entertainment. Use it only with content and devices you are authorized to manage.
