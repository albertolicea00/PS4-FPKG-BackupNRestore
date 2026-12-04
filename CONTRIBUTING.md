# Contributing

Thanks for helping with PS4 FPKG Backup & Restore. Read the [architecture](docs/ARCHITECTURE.md) and the [upstream register](docs/UPSTREAMS.md) first.

## Principles

- Reuse established PS4 homebrew code before writing low-level functionality; Itemzflow is the primary source.
- Keep vendored code in `third_party/` unchanged. When a change is unavoidable, add a `.patch` under `third_party/itemzflow/patches/` and record it in `docs/UPSTREAMS.md`.
- Adapters in `src/` that port upstream logic carry an attribution comment naming the upstream file, function and revision.
- Preserve the safety invariants in the architecture document: no silent overwrite or deletion, no implicit uninstall, no fabricated progress, no network access.
- Stay within the scope in the README. Larger changes need an ADR in `docs/decisions/`.
- Every user-facing string goes through `src/i18n.cpp` with all six languages; the build fails if one is missing.

## Build environment (Windows + WSL 2)

1. Install Ubuntu on WSL 2, then the host tools:

   ```sh
   sudo apt update
   sudo apt install build-essential clang lld llvm curl unzip pkg-config libsdl2-dev libsdl2-ttf-dev
   ```

2. Install the OpenOrbis toolchain. Extract the release archive (this project is built with the one whose `CHANGELOG.md` lists v0.5.2) and point to it:

   ```sh
   mkdir -p ~/OpenOrbis && tar xzf toolchain-llvm-18.tar.gz -C ~/OpenOrbis
   export OO_PS4_TOOLCHAIN=$HOME/OpenOrbis/OpenOrbis/PS4Toolchain   # add to ~/.bashrc
   ```

3. `PkgTool.Core` needs OpenSSL 1.1, which current Ubuntu no longer ships. Put `libssl.so.1.1` and `libcrypto.so.1.1` in a folder (for example `/opt/libssl1.1`, extracted from Ubuntu 20.04's `libssl1.1` package). The Makefile uses `/opt/libssl1.1` automatically, or set `LIBSSL11_DIR`.

4. Build the PS4 port libraries that OpenOrbis does not include (FreeType 2.10.4, SDL2_ttf 2.0.15, SQLite 3.46.1; sources pinned by SHA-256):

   ```sh
   scripts/build-ps4-portlibs.sh            # installs to ~/ps4-portlibs (the Makefile default)
   ```

   Use another prefix with `scripts/build-ps4-portlibs.sh /path` and `make PS4_PORTLIBS=/path`.

5. Build:

   ```sh
   make -j6          # dist/eboot.bin and dist/<CONTENT_ID>-v<VERSION>.pkg
   make export       # copies the .pkg to /mnt/c/Users/<you>/Downloads/PS4-FPKG-Backup-n-Restore
   ```

   Override the export folder with `make export WINDOWS_EXPORT_DIR=/mnt/c/...`. Only the `.pkg` is installable; `eboot.bin` alone is not.

`make` also builds `jb.prx` from `third_party/itemzflow/jailbreak-prx` and libdumper from `third_party/itemzflow/libdumper` with the flags described in [ADR 0001](docs/decisions/0001-upstream-integration.md).

## Tests and desktop preview

```sh
make test        # host unit tests, no SDL needed
make desktop     # build/fpkg-manager
FPKG_SIM_ROOT=$HOME/fpkg-sim ./build/fpkg-manager
```

`FPKG_SIM_ROOT` maps console paths (`/user/app`, `/mnt/usb0`, ...) into a folder so the catalog, backup and restore flows can be exercised without a console. `FPKG_DATA_DIR` changes where `settings.ini` is written.

To review layouts without a display:

```sh
SDL_VIDEODRIVER=dummy FPKG_SIM_ROOT=$HOME/fpkg-sim \
FPKG_DEMO_KEYS="Return,x,Down,x,t" FPKG_SCREENSHOT=$HOME/shots/s ./build/fpkg-manager
```

Each key is played every 12 frames and a BMP is saved after each step. This hook exists only in the desktop build.

## Pull requests

Describe the user-visible behavior, the upstream code reused, and the data-integrity implications. For operation changes, list the queued/running/done/failed states you exercised. Separate what was tested on desktop from what was tested on a PS4, and state the firmware and GoldHEN version for console results. Run `make test` and `make` before submitting.

## Licensing

The project is GPL-3.0. Contributions must be GPL-3.0-compatible. Keep upstream copyright notices, update `THIRD_PARTY_NOTICES.md` for any new component, and record imports in `docs/UPSTREAMS.md`. This guidance is not legal advice.
