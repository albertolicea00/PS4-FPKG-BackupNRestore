# PS4 FPKG Backup & Restore

**Backup. Restore. Install.**

PS4 FPKG Backup & Restore is an offline-first PlayStation 4 homebrew utility for backing up, restoring, and installing FPKG packages on GoldHEN-enabled consoles. The original application work is a clear television interface, controller navigation, application flow, and integration of proven open-source implementations.

> **Status: early implementation.** The SDL2 interface follows the supplied blue-gradient mockup, with DualShock 4 navigation, keyboard preview, and a PS4-only installed-title scan. English is the default interface language; Settings can switch to Spanish, Portuguese, French, German, or Italian for the current session. The Backup screen shows title ID, version, patch availability, and detected package type, and lets you select titles. Actual copying, dumping, restore, USB browsing, package installation, and icon rendering are still pending. The PS4 build and scan have not been validated on a console.

## Scope

- Back up installed FPKG packages to USB without modifying installed content.
- Expose supported upstream game-dumping modes and explain that a dump is not necessarily an installable PKG.
- Discover and restore USB backups, using package metadata and existing native installation mechanisms.
- Browse and install individual PKG files from USB.
- Show storage availability and truthful operation status/progress.
- Operate fully offline, with no telemetry, online services, cover downloads, or update checks.

Dashboard replacement, FTP/NFS, remote launching, music, themes, trainers, cheats, save/trophy management, firmware management, and new dumping or installation engines are out of scope.

## Project documentation

- [Research report and architecture proposal](docs/research-report.md)
- [Application architecture](docs/ARCHITECTURE.md)
- [Contributing, build environment, and WSL export workflow](CONTRIBUTING.md)
- [Upstream and third-party license register](docs/UPSTREAMS.md)
- [Research and implementation roadmap](docs/ROADMAP.md)
- [Architecture decisions](docs/decisions/README.md)
- [GNU GPL v3 license](LICENSE)

The Itemzflow source checkout used for this audit is a shallow clone under `.workspace/upstream/Itemzflow-git` at commit `4013e1ef188672db63346fef4221b1d8f4f13f02`. `.workspace/` is intentionally local and ignored by Git; see the upstream register for reuse records.

## Build and preview

From WSL 2 / Ubuntu, configure `OO_PS4_TOOLCHAIN` as described in [Contributing](CONTRIBUTING.md), then run `make -j4`. The installable package is written to `dist/`. Run `make export` to copy it to the Windows Downloads folder; override `WINDOWS_EXPORT_DIR` to choose another Windows-mounted destination. Run `make desktop` for the SDL preview; use D-pad or WASD/arrows, Enter to select, Escape to go back, X to toggle, T/F1 for help, and Tab to switch sections.

## Upstream references

- [Itemzflow](https://github.com/LightningMods/Itemzflow) — primary source to audit for game discovery, backup, dumping, storage, and PS4 interactions.
- [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) — build environment candidate.
- [PS4 Remote Package Installer](https://github.com/flatz/ps4_remote_pkg_installer) — installation research candidate; local USB and offline support are not yet established.

The project is independent and is not affiliated with or endorsed by Sony Interactive Entertainment. Use only with content and devices you are authorized to manage.
