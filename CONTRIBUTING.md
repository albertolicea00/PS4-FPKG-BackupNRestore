# Contributing

Thanks for helping with PS4 FPKG Backup & Restore. The initial UI shell is in place. Operation integrations must follow the source audit and preserve the safety invariants in [the architecture](docs/ARCHITECTURE.md).

## Principles

- Search established PS4 homebrew projects before writing low-level functionality.
- Itemzflow is the primary reference. Reuse proven behavior with small adapters and minimal patches.
- Keep imported code close to upstream form. Do not reformat or modernize it without an integration need.
- Preserve copyright and license notices. Record every imported component and local change in [the upstream register](docs/UPSTREAMS.md).
- Keep the product offline and within the scope in the README.
- Never silently overwrite or delete packages, backups, or installed games.
- Report only progress and completion signals supplied by the underlying implementation.

## Before proposing an implementation

1. Read [the research report](docs/research-report.md), [architecture](docs/ARCHITECTURE.md), and [the upstream register](docs/UPSTREAMS.md).
2. Identify the exact upstream repository, immutable commit SHA, source paths, functions, call chain, license, dependencies, and firmware requirements.
3. Establish whether the existing implementation supports the needed local operation and whether it can report status or be cancelled safely.
4. Explain the smallest integration change and its data-integrity behavior.

## Build environment — Windows with WSL 2

Build in Ubuntu under WSL 2, following the DS4Health workflow, then copy the resulting installable `.pkg` from the WSL project directory to a Windows folder for transfer to the console. This project uses the SDL2/OpenOrbis path from DS4Health for the UI and DualShock 4 backend. Itemzflow's operation sources use a separate `ORBISDEV` build setup; evaluate ABI/toolchain compatibility before integrating them.

Install WSL 2 and Ubuntu from Windows. In Ubuntu, install the host tools:

```sh
sudo apt update
sudo apt install build-essential clang lld llvm cmake pkg-config curl git
```

Install OpenOrbis v0.5.4 and set its SDK root in the Ubuntu shell:

```sh
export OO_PS4_TOOLCHAIN="$HOME/OpenOrbis/PS4Toolchain"
```

Build the PS4 executable and package:

```sh
cd /path/to/PS4-FPKG-Backup-n-Restore
make -j4
```

`make` creates `dist/eboot.bin` and the installable package under `dist/`. To export it to Windows, use the mounted Windows filesystem from WSL. Set `WIN_USER` to the Windows account name:

```sh
WIN_USER=your_windows_username
WIN_EXPORT="/mnt/c/Users/$WIN_USER/Downloads/PS4-FPKG-Backup-n-Restore"
mkdir -p "$WIN_EXPORT"
cp dist/*.pkg "$WIN_EXPORT/"
```

Alternatively, from PowerShell on Windows, copy from the WSL distribution using `\\wsl.localhost\Ubuntu\home\<LinuxUser>\...`. Confirm the actual distribution and Linux username first. The `.pkg` is the installable artifact; an executable such as `eboot.bin` alone is not an installable package.

The OpenOrbis SDK provides SDL2 and package tools. This app also needs the PS4 SDL2_ttf port and its FreeType libraries; set `PS4_PORTLIBS` if they are installed outside the SDK. The Makefile checks for these headers and package tools. `make desktop` requires desktop SDL2 2.0.18 or newer, SDL2_ttf, and `pkg-config`. Do not claim firmware compatibility until tested on stated PS4 firmware and GoldHEN versions.

`make export` builds the installable package and copies it to `C:\Users\albertolicea00\Downloads\PS4-FPKG-Backup-n-Restore` through WSL's `/mnt/c` mount. Override the destination when needed, for example `make export WINDOWS_EXPORT_DIR=/mnt/c/Users/albertolicea00/Desktop/PS4-builds`.

## Change descriptions and verification

Explain user-visible behavior, platform assumptions, reused upstream code, and data-integrity implications. For operation changes, include reproduction steps and expected queued/running/completed/failed states. When build and test workflows exist, report exact commands, host/toolchain versions, and hardware used. Separate source-based findings from actual PS4 testing.

## Licensing

The project is licensed under GPL-3.0. Contributions must be compatible with GPL-3.0. Mixed-license dependencies and assets retain their own notices and require review before redistribution. Keep upstream copyright notices, mark modified files where required, and update `docs/UPSTREAMS.md`. This guidance is not legal advice.
