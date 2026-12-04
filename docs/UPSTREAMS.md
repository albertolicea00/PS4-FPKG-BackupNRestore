# Upstream and third-party register

Every piece of reused code, where it came from and what was changed. Licenses are summarized in [`THIRD_PARTY_NOTICES.md`](../THIRD_PARTY_NOTICES.md); the integration approach is [ADR 0001](decisions/0001-upstream-integration.md).

## Itemzflow

- Repository: https://github.com/LightningMods/Itemzflow
- Revision: `4013e1ef188672db63346fef4221b1d8f4f13f02` (2026-10-21), retrieved 2026-11-28
- License: GPL-3.0 (copy at `third_party/itemzflow/LICENSE`)
- Local checkout for audits: `.workspace/upstream/Itemzflow-git` (ignored by Git)

### Vendored verbatim

| Upstream path | Local path | Changes |
| --- | --- | --- |
| `external/libdumper/` | `third_party/itemzflow/libdumper/` | `source/lang.cpp`: one string, see `third_party/itemzflow/patches/0001-libdumper-bundled-lang-file.patch` |
| `external/Jailbreak PRX/` (src, include, Makefile, README) | `third_party/itemzflow/jailbreak-prx/` | None. Built by this project's Makefile with two linker/compiler flags explained in ADR 0001 |
| `itemzflow/lang.ini` `[DUMPER]` section | `assets/dumper-lang.ini` | Extracted section only, plus a header comment |
| `itemzflow/include/sfo.hpp` | `src/upstream/itemzflow_sfo.hpp` | C++17 `if constexpr` instead of explicit specializations; bounds checks |
| `itemzflow/include/stb_image.h` (stb v2.28) | `third_party/stb/stb_image.h` | None |

### Adapted into this project's sources

| Upstream function (file) | Adapter | What changed and why |
| --- | --- | --- |
| `bgft_init`, `bgft_fini`, `app_inst_util_init`, `pkginstall`, `install_prog`, `installpkg.h` structs (`itemzflow/source/installpkg.cpp`) | `src/installer.cpp` | Same BGFT/AppInstUtil calls and parameters. Never calls `sceAppInstUtilAppUnInstall`; "already exists" is reported, not resolved by uninstalling. Services are cleaned up by the destructor on every path. Polls every 250 ms, guards length 0, detects a 10-minute stall, and only reports success when BGFT reports the whole length transferred with no error (and, for games, `sceAppInstUtilAppExists` confirms). Add-ons as well as patches require the base game. Task is visible in the system notifications (`DISABLE_CDN_QUERY_PARAM`) instead of `INVISIBLE`. |
| `Start_Dump` `SEL_FPKG` (`GLES2_itemzflow.cpp`), `copyFile` (`utils.cpp`) | `src/backup.cpp`, `src/operations.cpp` | Same output layout and names (`<TitleID>_base.pkg`, `_patch.pkg`, `<DLC name>.pkg`). New copy routine: aggregate free-space check before starting, never overwrites, writes to `.part` then renames, checks every `write`/`fsync`/`close`, verifies the final size, removes partial files on failure or cancel, and counts a failed DLC as a failure. DLC names are made filesystem-safe. |
| `does_patch_exist`, `count_dlc` (`utils.cpp`), `query_dlc_database` (`external/libdumper/source/common.cpp`), `rescan_for_apps`/`index_items_from_dir` paths, `is_fpkg` | `src/catalog.cpp`, `src/platform.cpp`, `src/pkgmeta.cpp` | Same paths, plus `/mnt/ext1` for add-ons. `addcont.db` opened read-only with a bound parameter (upstream opens it read-write and concatenates SQL). Falls back to scanning add-on folders when the database is unavailable. FPKG flag test identical, after checking magic and a full header read. |
| `get_ps4_pkg_offset`, `pkg_header` layout (`demo-font.cpp`, `installpkg.h`) | `src/pkgmeta.cpp` | Bounds-checked reading of the header, entry table and embedded `param.sfo`. |
| `sceShellCoreUtilIsUsbMassStorageMounted_func`, `usbpath` (`utils.cpp`) | `src/platform.cpp`, `src/dump_adapter.cpp` | Same event-flag test; the app enumerates all eight slots and adds capacity and a write probe (`src/storage.cpp`). `usbpath()` is kept with upstream semantics for libdumper. |
| `Launch_App` (`utils.cpp`), `LncAppParam` (`utils.h`) | `src/platform.cpp` | Same launch parameters; no repair dialogs. |
| `Dump_w_opts` (`sig_handler.cpp`) | `src/dump_adapter.cpp` | Same mode routing, including the remaster fallback for "All". Does not delete existing dump folders; refuses instead. No dialogs. |
| Jailbreak loading (`main.cpp`) | `src/platform.cpp` | Same `jailbreak_me`/`rejail_multi` symbols from `jb.prx`, loaded from `/app0/assets/jb.prx`. Rejails on exit. |

## Other components

| Project | Use | License / status |
| --- | --- | --- |
| [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) v0.5.2 | Compiler sysroot, system library stubs, SDL2, packaging tools | GPL-3.0 for the toolchain; runtime pieces under their own licenses (see notices) |
| [DS4Health](https://github.com/albertolicea00/DS4Health) | DualShock 4 backend in `src/pad.cpp`/`src/pad.h` | MIT, `docs/DS4Health-MIT.txt`; only logger naming adapted |
| FreeType 2.10.4, SDL2_ttf 2.0.15, SQLite 3.46.1 | Built for PS4 by `scripts/build-ps4-portlibs.sh` (pinned URLs and SHA-256) | FTL / zlib / public domain |
| Lato | `assets/font.ttf` | SIL OFL 1.1 |
| [flatz/ps4_remote_pkg_installer](https://github.com/flatz/ps4_remote_pkg_installer) | Researched only. Needs a host-side HTTP server (not offline USB) and has no clear license grant; nothing copied | Not used |

## Updating Itemzflow

1. Check out the new revision in `.workspace/upstream/Itemzflow-git`.
2. Diff `external/libdumper` and `external/Jailbreak PRX` against the vendored copies; replace the folders and re-apply `third_party/itemzflow/patches/*.patch`.
3. Diff the functions in the "Adapted" table and port relevant fixes into the adapters.
4. Update the revision in this file, `THIRD_PARTY_NOTICES.md`, the attribution comments and `assets/dumper-lang.ini`.
5. Run `make test`, `make`, and the console checklist in `docs/TESTING.md`.
