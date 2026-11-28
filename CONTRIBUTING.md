# Contributing

Thanks for helping with PS4 FPKG Backup & Restore. The project is in the research phase. Do not implement PS4 backup, dumping, storage, or installation functionality until the upstream audit is complete and the proposed architecture has been reviewed.

## Principles

- Search established PS4 homebrew projects before writing low-level functionality.
- Itemzflow is the primary reference. Reuse proven behavior with small adapters and minimal patches.
- Keep imported code close to upstream form. Do not reformat or modernize it without an integration need.
- Preserve copyright and license notices. Record every imported component and local change in [the upstream register](docs/UPSTREAMS.md).
- Keep the product offline and within the scope in the README.
- Never silently overwrite or delete packages, backups, or installed games.
- Report only progress and completion signals supplied by the underlying implementation.

## Before proposing an implementation

1. Read [the research report](docs/research-report.md), [architecture](ARCHITECTURE.md), and [the upstream register](docs/UPSTREAMS.md).
2. Identify the exact upstream repository, immutable commit SHA, source paths, functions, call chain, license, dependencies, and firmware requirements.
3. Establish whether the existing implementation supports the needed local operation and whether it can report status or be cancelled safely.
4. Explain the smallest integration change and its data-integrity behavior.

## Build environment — Windows with WSL 2

The intended development setup follows the DS4Health workflow: build in Ubuntu under WSL 2, then copy the resulting installable `.pkg` from the WSL project directory to a Windows folder for transfer to the console. **This project has no implemented Makefile targets yet**, so the commands below describe the planned environment and export pattern, not a currently working build.

Install WSL 2 and an Ubuntu distribution from Windows, then run the host-tool setup inside Ubuntu:

```sh
sudo apt update
sudo apt install build-essential clang lld llvm cmake pkg-config curl git
```

The pinned Itemzflow source requires `ORBISDEV` and includes `$(ORBISDEV)/make/ps4sdk.mk`. Its `build.sh` builds sibling `libyaml-cpp`, `libdumper`, and `itemz-daemon` before building the app and package. First evaluate the matching OrbisDev environment from the audited source. OpenOrbis remains a candidate from the project specification, but compatibility with these Makefiles must be established before switching toolchains. Set the actual path in Ubuntu:

```sh
export ORBISDEV="$HOME/OrbisDev"
```

Once a build system and package target are implemented, the intended flow will be:

```sh
cd /path/to/PS4-FPKG-Backup-n-Restore
make -j4
```

The release workflow should place the installable package under `dist/`. To export it to Windows, use the mounted Windows filesystem from WSL. Replace the destination with a real Windows folder:

```sh
WIN_USER=your_windows_username
WIN_EXPORT="/mnt/c/Users/$WIN_USER/Downloads/PS4-FPKG-Backup-n-Restore"
mkdir -p "$WIN_EXPORT"
cp dist/*.pkg "$WIN_EXPORT/"
```

Alternatively, from PowerShell on Windows, copy from the WSL distribution using `\\wsl.localhost\Ubuntu\home\<LinuxUser>\...`. Confirm the actual distribution and Linux username first. The `.pkg` is the installable artifact; an executable such as `eboot.bin` alone is not an installable package.

The audited Itemzflow target also uses `make oelf`, `make eboot` (which invokes Python 2 and `make_fself.py`), and `make pkg_build` (`pkgTool` plus a GP4 manifest). Those are upstream commands, not targets of this project. Before release instructions are complete, document this project's exact toolchain version, libraries, build targets, package naming, and clean build. Do not claim compatibility until tested on stated PS4 firmware and GoldHEN versions.

## Change descriptions and verification

Explain user-visible behavior, platform assumptions, reused upstream code, and data-integrity implications. For operation changes, include reproduction steps and expected queued/running/completed/failed states. When build and test workflows exist, report exact commands, host/toolchain versions, and hardware used. Separate source-based findings from actual PS4 testing.

## Licensing

The project is licensed under GPL-3.0. Contributions must be compatible with GPL-3.0. Mixed-license dependencies and assets retain their own notices and require review before redistribution. Keep upstream copyright notices, mark modified files where required, and update `docs/UPSTREAMS.md`. This guidance is not legal advice.
