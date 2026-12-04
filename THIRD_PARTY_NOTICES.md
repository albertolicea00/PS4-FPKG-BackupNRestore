# Third-party notices

PS4 FPKG Backup & Restore is licensed under the GNU General Public License v3.0 (see `LICENSE`). It includes or links the components below, each under its own license. The full upstream license texts are in the repository paths given here. A copy of this file ships in the package as `assets/THIRD_PARTY_NOTICES.md`.

This notice is a good-faith record, not legal advice. Entries marked *to verify* still need checking against the upstream author's own statement.

## Included in the application binary or package

| Component | Where | License | Notes |
| --- | --- | --- | --- |
| Itemzflow: libdumper (Al Azif, LightningMods) | `third_party/itemzflow/libdumper` | GPL-3.0 (`LICENSE` in that folder; per-file headers) | Game dump engine. One-line patch in `third_party/itemzflow/patches`. |
| libdumper bundled: pugixml (Arseny Kapoulkine) | `libdumper/source/pugixml.cpp` | MIT | Notice at the end of the source file. |
| libdumper bundled: log.c (rxi) | `libdumper/source/log.cpp` | MIT | |
| libdumper bundled: inih (Ben Hoyt) | `libdumper/source/ini.c` | BSD-3-Clause | |
| libdumper bundled: hash library (Stephan Brumme) | `libdumper/source/{crc32,md5,sha1,sha256}.cpp` | zlib-style, per the author's disclaimer page (*to verify*) | |
| libdumper bundled: ELF headers (John D. Polstra, David E. O'Brien) | `libdumper/include/elf_64.hpp`, `elf_common.hpp` | BSD-2-Clause (FreeBSD) | |
| Itemzflow: jailbreak PRX (LM, Sleirsgoevy, Specter) | `third_party/itemzflow/jailbreak-prx` → `assets/jb.prx` | GPL-3.0 (Itemzflow repository license) | Its README credits ps4-libjbc as a reference; that project's license is *to verify*. |
| Itemzflow: `SfoReader` and adapted functions | `src/upstream/itemzflow_sfo.hpp`, and the files listed in `docs/UPSTREAMS.md` | GPL-3.0 | |
| Itemzflow: libdumper strings | `assets/dumper-lang.ini` | GPL-3.0 | `[DUMPER]` section of Itemzflow `lang.ini`. |
| DS4Health input backend | `src/pad.cpp`, `src/pad.h` | MIT (`docs/DS4Health-MIT.txt`) | |
| stb_image (Sean Barrett) | `third_party/stb/stb_image.h` | Public domain or MIT (choice) | Icon PNG decoding. |
| Lato font (Łukasz Dziedzic) | `assets/font.ttf` | SIL OFL 1.1 (`assets/OFL.txt`) | |
| SDL2 | OpenOrbis SDK `libSDL2.a` | zlib | |
| SDL2_ttf 2.0.15 | built by `scripts/build-ps4-portlibs.sh` | zlib | |
| FreeType 2.10.4 | built by `scripts/build-ps4-portlibs.sh` | FreeType License (FTL), chosen over GPLv2 | Portions of this software are copyright © The FreeType Project (www.freetype.org). All rights reserved. |
| SQLite 3.46.1 | built by `scripts/build-ps4-portlibs.sh` | Public domain | Reads the console add-on database, read-only. |
| OpenOrbis toolchain runtime (musl libc, LLVM libc++/libc++abi, crt objects, system stubs) | OpenOrbis SDK | musl: MIT; libc++: Apache-2.0 WITH LLVM-exception; OpenOrbis toolchain: GPL-3.0 | `sce_module/libc.prx`, `libSceFios2.prx` and `right.sprx` come from the OpenOrbis SDL2 sample. |

## Source availability

The complete corresponding source for any distributed `.pkg` is this repository at the tag or commit it was built from, plus the pinned port-library sources downloaded by `scripts/build-ps4-portlibs.sh` (URLs and SHA-256 sums are in the script).
