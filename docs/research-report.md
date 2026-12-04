# Research report and architecture proposal

**Date:** 2026-11-28
**Audited Itemzflow revision:** `4013e1ef188672db63346fef4221b1d8f4f13f02` (2026-10-21), shallow Git checkout at `.workspace/upstream/Itemzflow-git`.
**Phase:** Implementation complete; console validation pending.

> **Update 2026-12-03.** The findings below are unchanged, but several "open" items are now resolved: the OpenOrbis build works and produces a `.pkg`; libdumper and the jailbreak PRX compile unmodified with OpenOrbis (one string patch, see [ADR 0001](decisions/0001-upstream-integration.md)); the backup, installer, catalog, USB and dump paths are integrated through adapters that fix the defects listed here ([upstream register](UPSTREAMS.md)). The dump flow works without Itemzflow's daemon, which leaves one open risk ([ADR 0002](decisions/0002-dumping-without-daemon.md)). Sections such as "Incremental implementation status" and "WSL build/export plan" describe the state on 2026-11-28.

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
| Installed-title adapter | [`src/catalog.cpp`](../src/catalog.cpp), based on paths and metadata use above | A read-only PS4 adapter now scans `/user/app`, `/mnt/ext0/user/app`, and `/mnt/ext1/user/app`, obtains title/version from installed `param.sfo`, stores local icon paths, and classifies PKG headers only after a complete read and magic check. It uses Itemzflow's vendored `SfoReader`, hardened at the adapter boundary. It has not been compiled with OpenOrbis or run on console. |
| FPKG classification | [`is_fpkg`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/itemzflow/source/utils.cpp#L2181), used by `index_items_from_dir` | Reads the PKG header and tests its FPKG flag. The source does not check the header read result/short read before using the flags; validate the complete header before treating the result as definitive. |
| Installed FPKG backup | [`Start_Dump`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/itemzflow/source/GLES2_itemzflow.cpp#L1575) | `SEL_FPKG` creates `<destination>/<TitleID>/`, copies the installed base to `<TitleID>_base.pkg`, patch to `<TitleID>_patch.pkg`, and available add-on `ac.pkg` files under DLC titles. This backs up existing packages; it is separate from game-content dumping. It is coupled to Itemzflow globals, UI state, and platform helpers rather than exposed as a standalone library. |
| Copy/progress behavior | [`copyFile`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/itemzflow/source/utils.cpp#L310) | Can show byte-copy progress. It opens the destination with create/truncate flags, ignores write return values, and can leave incomplete files. The FPKG routine does not preflight the aggregate size of base+patch+DLC. A DLC copy failure can break its loop and still reach the overall `FPKG_COPY_SUCCESS` notification. Do not call the flow directly until collision, aggregate-space, write/close, and incomplete-output behavior are handled in a documented adapter/patch. |
| Dump mode routing | [`Dump_w_opts`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/itemzflow/source/sig_handler.cpp#L228), option enum in [`GLES2_common.h`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/itemzflow/include/GLES2_common.h#L345) | Routes ALL, BASE, PATCH, REMASTER, and DLC to `Dumper_Options`. ALL attempts DLC, base (with remaster fallback), then patch when present. `SEL_FPKG` is the package-copy action, not a dump mode. |
| Dump implementation | [`Dumper`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/external/libdumper/source/main.cpp#L18), [`dump_dlc` and `__dump`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/external/libdumper/source/dump.cpp#L87) | Extracts from mounted PS4 sandbox/PFS content and creates dump folders/GP4 metadata. A dump is not necessarily an installable PKG. `libdumper` is GPLv3. |
| Patch/DLC discovery | [`does_patch_exist` and `count_dlc`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/itemzflow/source/utils.cpp#L2358), [`query_dlc_database`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/external/libdumper/source/common.cpp#L85) | Patch lookup checks internal and external patch paths. DLC metadata comes from `/system_data/priv/mms/addcont.db`; available content is checked against add-on paths and mounted sandbox data. `Start_Dump`'s backup search omits `/mnt/ext1`, unlike some discovery logic. This is platform-specific and needs firmware testing. |
| USB detection | [`usbpath`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/itemzflow/source/utils.cpp#L419) | Uses the USB mass-storage event flag and returns the first mounted index among 0–7. It is not a general storage inventory/capacity API. |
| Local PKG installation | [`pkginstall`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/itemzflow/source/installpkg.cpp#L295), declarations in [`installpkg.h`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/itemzflow/include/installpkg.h#L178) | Accepts a local path, reads Title ID/type, registers a BGFT storage task with `sceBgftServiceIntDownloadRegisterTaskByStorageEx`, and starts it. It can also take an uninstall path when a title already exists; the new app must never invoke that path implicitly. |
| Install progress/result | [`install_prog`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/itemzflow/source/installpkg.cpp#L207) | Polls BGFT transferred/length and `error_result`. With `show_install_prog=false`, `pkginstall` returns after task start, not completion; monitored transfer reaching 100% is still not a sufficiently explicit terminal state for the new UI. The loop has no wait, risks division by zero, and several error returns skip service cleanup. Wrap initialization/cleanup, report queued/running/terminal states, and do not treat task registration as installation success. No multi-package restore planner is established here. |
| Remote installer candidate | [flatz/ps4_remote_pkg_installer](https://github.com/flatz/ps4_remote_pkg_installer) | Uses a remote HTTP service and host-side web server, not local USB/offline installation. Its repository root has no clear license grant, so do not copy its code absent license clarification. It is not a fit for this project's offline installer. |
| Build dependencies | [`itemzflow/Makefile`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/itemzflow/Makefile), [`build.sh`](https://github.com/LightningMods/Itemzflow/blob/4013e1ef188672db63346fef4221b1d8f4f13f02/itemzflow/build.sh) | `ORBISDEV` is mandatory and the Makefile includes `ps4sdk.mk`. Build script builds sibling `libyaml-cpp`, `libdumper`, daemon, then app; `eboot` uses Python 2 `make_fself.py`; package target uses `pkgTool` and a GP4 manifest. OpenOrbis compatibility is not implied. |

> **Correction to the first draft:** the source audit now establishes `libdumper` as the dump engine, confirms separate backup and dump paths, and identifies `ORBISDEV` rather than assuming OpenOrbis. The linked functions were inspected in the pinned checkout, but not tested on a console.

## Reuse recommendations

1. **Game discovery and metadata:** adapt the catalog/indexing and SFO/icon lookup after identifying the smallest dependencies; retain existing PS4-specific behavior.
2. **FPKG backup:** avoid calling Itemzflow's `Start_Dump` directly from this app: it depends on globals/UI state and its copy path can overwrite or report partial failures as success. Reuse the discovered source selection and naming behavior behind a narrow adapter that adds complete size preflight, collision policy, reliable write/close checks, and incomplete-file handling. Do not silently alter upstream source; isolate and document a minimal patch or wrapper.
3. **Game dumping:** call `Dump_w_opts`/`libdumper` for upstream-supported modes only. The UI must explain that the output is a dump, not necessarily an installable package.
4. **Restore and installer:** `pkginstall` is the strongest local install candidate. Build a separate package metadata/order planner and safe service-lifecycle wrapper; disable implicit uninstall, add paced progress polling and cleanup on every error, and distinguish task registration from terminal success. `ps4_remote_pkg_installer` is remote/network-dependent and has no confirmed reuse license.
5. **Storage:** reuse `usbpath` as a mount hint, then separately establish capacity, writable target, and disconnect behavior. The current first-mounted-USB helper does not meet the complete storage requirements alone.

## Licensing and attribution

Itemzflow root license is GPL-3.0; `external/libdumper/source/main.cpp` declares GPLv3. Itemzflow's README also lists components under other licenses (including MIT, Apache-2.0, and GPLv2). A repository-level license does not relicense those dependencies. Before importing files, audit the exact component and bundled assets, preserve their notices, record the upstream commit/path, mark changes, and meet applicable source-distribution obligations for distributed builds. The project-level GPL v3 text is in [`LICENSE`](../LICENSE).

## Incremental implementation status

The SDL2 shell now has Home, Backup, Restore, Package Installer, and Settings screens; controller/keyboard navigation; title selection from a PS4-only read-only catalog; a runtime safe-area guide; and bundled-font/UI package build wiring. The catalog shows title ID, version, and package type; it locates but does not yet render icons. The PS4 pad backend is adapted from adjacent DS4Health under MIT, with its notice retained. No backup/dump adapter, USB browser, restore planner, or installer is connected. `make desktop` and a host syntax compile of the PS4 catalog branch pass in Ubuntu WSL. The full PS4 build and catalog remain unverified because `OO_PS4_TOOLCHAIN` is not configured in that distro.

## Proposed architecture

Keep the original controller-first UI and coordinator separate from narrow adapters for the catalog, backup/dump, package metadata, install service, and storage. A restore planner should group packages from metadata and orchestrate `pkginstall` serially unless concurrency is proven safe. Operation states must reflect actual BGFT/dumper events. The architecture in [`ARCHITECTURE.md`](ARCHITECTURE.md) remains a proposal pending review.

## WSL build/export plan

The adjacent DS4Health repo documents its OpenOrbis setup under WSL 2. This project now has an OpenOrbis/SDL2 Makefile, a desktop preview target, a PS4 package target, and `make export` to copy a built `.pkg` from `dist/` into the Windows Downloads directory through `/mnt/c`. `make desktop` was built successfully in Ubuntu WSL. A PS4 package build has not yet been verified: the current distro has no `OO_PS4_TOOLCHAIN` configured, and SDL2_ttf/FreeType port libraries and packaging tools also need to be available. The Makefile checks SDK startup files and SDL2_ttf/FreeType headers/libraries, but the WSL recipe still needs exact port-library build steps and a real package run. Itemzflow's operation sources use a separate `ORBISDEV` build setup, so compatibility remains unresolved. See [`CONTRIBUTING.md`](../CONTRIBUTING.md).

## Open work before operation integration

- Audit exact firmware gates for each imported operation and validate them on target consoles.
- Inspect the remote installer candidate and compare it with `pkginstall` for local USB and progress behavior.
- Decide vendoring/submodule strategy from the actual dependency/build graph and document an ADR.
- Review package metadata compatibility and install ordering for base, patch, and DLC.
- Define safe overwrite, atomic copy, free-space, disconnect, cancellation, and diagnostic behavior.
- Run `make export` after configuring the SDK and validate package installation on a PS4/GoldHEN target.
