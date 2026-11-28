# Research report and architecture proposal

**Date:** 2026-11-28
**Audited Itemzflow revision:** `4013e1ef188672db63346fef4221b1d8f4f13f02` (2026-10-21), shallow Git checkout at `.workspace/upstream/Itemzflow-git`.
**Phase:** Research and planning. No PS4 application functionality has been implemented here.

## Findings

Itemzflow contains the requested FPKG backup path and delegates game-content dumping to its GPLv3 `libdumper` component. It also contains local PKG installation through PS4 BGFT/AppInstUtil services, installed-game catalog code, PKG header classification, patch/DLC lookup, and USB mount detection. This is enough to identify concrete reuse candidates, but not enough to copy them unchanged: the backup path can overwrite existing files, its copy routine does not check write return values, some errors can leave partial output, and its capacity check is not based on the complete output set. Build/runtime behavior and firmware compatibility still need target validation.

## Repositories

| Project | Verified source | Relevance and remaining work |
| --- | --- | --- |
| [LightningMods/Itemzflow](https://github.com/LightningMods/Itemzflow/tree/4013e1ef188672db63346fef4221b1d8f4f13f02) | Pinned revision above; GPL-3.0 `LICENSE`; tree includes `itemzflow`, daemon, loader, external libraries, and app assets | Primary source; file-level reuse/licensing and exact platform compatibility still need review |
| [Itemzflow `libdumper`](https://github.com/LightningMods/Itemzflow/tree/4013e1ef188672db63346fef4221b1d8f4f13f02/external/libdumper) | `source/main.cpp` states GPLv3 and calls dump routines | Existing content dump implementation; keep separate from PKG backup |
| [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) | Named in project specification | Build candidate; compatibility with Itemzflow's actual OrbisDev makefiles must be established |
| [flatz/ps4_remote_pkg_installer](https://github.com/flatz/ps4_remote_pkg_installer) | Named in project specification | Additional installation candidate; inspect separately. Itemzflow already has a local path-based installer worth evaluating first |

## Feature map: exact source paths and functions

All source links below point to the pinned upstream revision.

| Capability | Source evidence | Findings and caveats |
| --- | --- | --- |
| Installed-game discovery | [`rescan_for_apps` and `refresh_apps_for_cf`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/itemzflow/source/GLES2_itemzflow.cpp#L273), [`index_items_from_dir`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/itemzflow/source/ls_dir.cpp#L630) | Scans internal and external app directories, resolves `app.pkg`, then loads `param.sfo` and title/icon data. |
| FPKG classification | [`is_fpkg`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/itemzflow/source/utils.cpp#L2181), used by `index_items_from_dir` | Reads the PKG header and tests its FPKG flag. The source logic and read/error handling need target validation before treating its result as definitive. |
| Installed FPKG backup | [`Start_Dump`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/itemzflow/source/GLES2_itemzflow.cpp#L1575) | `SEL_FPKG` creates `<destination>/<TitleID>/`, copies the installed base to `<TitleID>_base.pkg`, patch to `<TitleID>_patch.pkg`, and available add-on `ac.pkg` files under DLC titles. This backs up existing packages; it is separate from game-content dumping. |
| Copy/progress behavior | [`copyFile`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/itemzflow/source/utils.cpp#L310) | Can show byte-copy progress. It opens the destination with create/truncate flags, ignores write return values, and can leave incomplete files. The FPKG routine does not preflight the aggregate size of base+patch+DLC. Preserve upstream code, but place a safety adapter/validation around these gaps if integration requires it; document every patch. |
| Dump mode routing | [`Dump_w_opts`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/itemzflow/source/sig_handler.cpp#L228), option enum in [`GLES2_common.h`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/itemzflow/include/GLES2_common.h#L345) | Routes ALL, BASE, PATCH, REMASTER, and DLC to `Dumper_Options`. ALL attempts DLC, base (with remaster fallback), then patch when present. `SEL_FPKG` is the package-copy action, not a dump mode. |
| Dump implementation | [`Dumper`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/external/libdumper/source/main.cpp#L18), [`dump_dlc` and `__dump`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/external/libdumper/source/dump.cpp#L87) | Extracts from mounted PS4 sandbox/PFS content and creates dump folders/GP4 metadata. A dump is not necessarily an installable PKG. `libdumper` is GPLv3. |
| Patch/DLC discovery | [`does_patch_exist` and `count_dlc`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/itemzflow/source/utils.cpp#L2358), [`query_dlc_database`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/external/libdumper/source/common.cpp#L85) | Patch lookup checks internal and external patch paths. DLC metadata comes from `/system_data/priv/mms/addcont.db`; available content is checked against add-on paths and mounted sandbox data. This is platform-specific and needs firmware testing. |
| USB detection | [`usbpath`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/itemzflow/source/utils.cpp#L419) | Uses the USB mass-storage event flag and returns the first mounted index among 0–7. It is not a general storage inventory/capacity API. |
| Local PKG installation | [`pkginstall`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/itemzflow/source/installpkg.cpp#L295), declarations in [`installpkg.h`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/itemzflow/include/installpkg.h#L178) | Accepts a filesystem path, reads Title ID/package type, registers a BGFT storage task using that local path, and starts it. This is a concrete offline/local candidate; verify USB paths and firmware on hardware. |
| Install progress/result | [`install_prog`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/itemzflow/source/installpkg.cpp#L207) | Polls BGFT transferred/length and `error_result`, then reports success/failure. When `show_install_prog` is false, `pkginstall` returns after task start without monitoring completion; do not treat that return as completed installation. No app-level multi-package restore planner is established by this code. |
| Build dependencies | [`itemzflow/Makefile`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/itemzflow/Makefile), [`build.sh`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/itemzflow/build.sh) | `ORBISDEV` is mandatory and the Makefile includes `ps4sdk.mk`. Build script builds sibling `libyaml-cpp`, `libdumper`, daemon, then app; `eboot` uses Python 2 `make_fself.py`; package target uses `pkgTool` and a GP4 manifest. OpenOrbis compatibility is not implied. |

> **Correction to the first draft:** the source audit now establishes `libdumper` as the dump engine, confirms separate backup and dump paths, and identifies `ORBISDEV` rather than assuming OpenOrbis. The linked functions were inspected in the pinned checkout, but not tested on a console.

## Reuse recommendations

1. **Game discovery and metadata:** adapt the catalog/indexing and SFO/icon lookup after identifying the smallest dependencies; retain existing PS4-specific behavior.
2. **FPKG backup:** call the existing `SEL_FPKG` flow only after adding preflight for all package sizes, collision policy, reliable write/close checks, and incomplete-file handling. Do not silently alter upstream source; isolate and document a minimal patch or wrapper.
3. **Game dumping:** call `Dump_w_opts`/`libdumper` for upstream-supported modes only. The UI must explain that the output is a dump, not necessarily an installable package.
4. **Restore and installer:** `pkginstall` is the strongest local install candidate. Build a separate package metadata/order planner; only report completion when BGFT progress reports completion, and distinguish task registration from success.
5. **Storage:** reuse `usbpath` as a mount hint, then separately establish capacity, writable target, and disconnect behavior. The current first-mounted-USB helper does not meet the complete storage requirements alone.

## Licensing and attribution

Itemzflow root license is GPL-3.0; `external/libdumper/source/main.cpp` declares GPLv3. Itemzflow's README also lists components under other licenses (including MIT, Apache-2.0, and GPLv2). A repository-level license does not relicense those dependencies. Before importing files, audit the exact component and bundled assets, preserve their notices, record the upstream commit/path, mark changes, and meet applicable source-distribution obligations for distributed builds. The project-level GPL v3 text is in [`LICENSE`](../LICENSE).

## Proposed architecture

Keep the original controller-first UI and coordinator separate from narrow adapters for the catalog, backup/dump, package metadata, install service, and storage. A restore planner should group packages from metadata and orchestrate `pkginstall` serially unless concurrency is proven safe. Operation states must reflect actual BGFT/dumper events. The architecture in [`ARCHITECTURE.md`](../ARCHITECTURE.md) remains a proposal pending review.

## WSL build/export plan

The adjacent DS4Health repo documents its OpenOrbis setup under WSL 2 and builds packages into `dist/`. The audited Itemzflow source instead requires `ORBISDEV` and its sibling libraries/build tools. The new project's actual toolchain must be decided after a compatibility check. The intended host workflow remains Ubuntu/WSL 2 → reproducible PS4 package build → `.pkg` under `dist/` → copy to `/mnt/c/Users/<WindowsUser>/Downloads/...` for transfer to PS4. `Makefile` in this repository is still empty, so this is documentation for a future workflow, not a working build instruction. See [`CONTRIBUTING.md`](../CONTRIBUTING.md).

## Open work before implementation

- Audit exact firmware gates for each imported operation and validate them on target consoles.
- Inspect the remote installer candidate and compare it with `pkginstall` for local USB and progress behavior.
- Decide vendoring/submodule strategy from the actual dependency/build graph and document an ADR.
- Review package metadata compatibility and install ordering for base, patch, and DLC.
- Define safe overwrite, atomic copy, free-space, disconnect, cancellation, and diagnostic behavior.
- Build and test the WSL export flow before documenting it as executable.
