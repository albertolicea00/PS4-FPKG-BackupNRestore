# 0001 — How Itemzflow code is integrated

**Status:** accepted (2026-12-03)

## Context

The project reuses Itemzflow (GPL-3.0, revision `4013e1ef188672db63346fef4221b1d8f4f13f02`) for game discovery, FPKG backup, dumping, USB detection and local PKG installation. Itemzflow builds with the ORBISDEV SDK (`ps4sdk.mk`, Python 2 `make_fself.py`), while this app builds with OpenOrbis v0.5.2 and SDL2, following DS4Health.

The relevant upstream code falls into two groups:

- **Self-contained libraries:** `external/libdumper` (the dump engine) and `external/Jailbreak PRX` (sandbox escape used by Itemzflow at startup). Their sources do not depend on the Itemzflow UI.
- **App-coupled functions:** `Start_Dump`, `copyFile`, `pkginstall`/`install_prog`, `usbpath`, `does_patch_exist`, `count_dlc`, `Launch_App`, `Dump_w_opts`. They call Itemzflow globals and its UI (`msgok`, `progstart`, `ani_notify`, `fmt`, `getLangSTR`), and the research report found safety defects in several of them (silent overwrite, unchecked writes, success reported after a DLC failure, implicit uninstall, unpaced polling).

## Options

1. **Git submodule of the whole Itemzflow repository.** Reproducible, but pulls ~27 MB of unrelated code (daemon, FTP, NFS, cheats, store), requires building through ORBISDEV for the coupled parts, and leaves the safety defects in place.
2. **Link against an ORBISDEV-built `libdumper.a`.** Mixes two toolchains' C++ runtimes; not reproducible from this repository.
3. **Vendor the self-contained libraries unmodified and adapt the coupled functions.** Copy `libdumper` and the jailbreak PRX into `third_party/itemzflow/` and build them with OpenOrbis. Port the coupled functions into small adapters in `src/`, keeping the upstream logic and system-call sequences and fixing only the documented defects.

## Decision

Option 3.

- `third_party/itemzflow/libdumper` and `third_party/itemzflow/jailbreak-prx` are verbatim copies of the pinned revision. The only change is `patches/0001-libdumper-bundled-lang-file.patch` (one string: load the bundled `assets/dumper-lang.ini` instead of `/user/app/ITEM00001/lang.ini`, without which `Dumper()` fails when Itemzflow is not installed).
- ORBISDEV-only headers are mapped by `third_party/compat/` (`ps4sdk.h`, `user_mem.h`, `sys/dirent.h`). The host symbols libdumper expects (`usbpath`, `progstart`, `Confirmation_Msg`, `sceMsgDialog*`) are provided by `src/dump_adapter.cpp`.
- Adapters with attribution comments: `src/installer.cpp` (installpkg.cpp), `src/backup.cpp` (Start_Dump SEL_FPKG layout; new copy routine), `src/catalog.cpp` (paths and lookups), `src/platform.cpp` (usbpath event flag, Launch_App, jailbreak loading, addcont.db query), `src/dump_adapter.cpp` (Dump_w_opts routing).
- Build differences from upstream are made in the Makefile, not the sources: clang 21 needs `-Wno-error=implicit-function-declaration` for `multi-jb.c` (it calls `realloc` without `<stdlib.h>`; clang applies the correct built-in prototype), and `--allow-multiple-definition` because both `multi-jb.c` and OpenOrbis `crtlib.o` define `_init`/`_fini` as identical `return 0` functions.

## Consequences

- One toolchain, reproducible from this repository plus `scripts/build-ps4-portlibs.sh`.
- Upgrading Itemzflow means re-copying two folders, re-applying one patch and reviewing the adapters against the upstream diff. `docs/UPSTREAMS.md` records every file and change.
- License: everything imported is GPL-3.0 or GPL-compatible (see `THIRD_PARTY_NOTICES.md`); the project stays GPL-3.0.
- Firmware: none of the adapted code changes the system calls Itemzflow makes, so firmware coverage should match Itemzflow's. This is an expectation, not a measurement, until console tests are recorded in `docs/TESTING.md`.
