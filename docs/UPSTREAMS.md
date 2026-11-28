# Upstream and third-party register

Itemzflow remains the source reference for the operation paths. Its `SfoReader` header is vendored with small C++17 and bounds-safety changes; the coupled catalog, backup, dumper, and installer functions are not imported. The controller backend and font are attributed separately below.

| Project | Intended research use | License/status |
| --- | --- | --- |
| [LightningMods/Itemzflow](https://github.com/LightningMods/Itemzflow) | Primary reference for game catalog, FPKG backup/dumping, metadata, storage, and PS4 interactions | GPL-3.0. Shallow Git checkout at `4013e1ef188672db63346fef4221b1d8f4f13f02` under `.workspace/upstream/Itemzflow-git` |
| Itemzflow `SfoReader` | `itemzflow/include/sfo.hpp`, copied to `src/upstream/itemzflow_sfo.hpp` for installed-title SFO metadata | GPL-3.0. Explicit template specializations were replaced with C++17 `if constexpr`; bounds and malformed-string checks were added. Source revision/path are recorded above. |
| [LightningMods/libdumper](https://github.com/LightningMods/Itemzflow/tree/main/external/libdumper) | Dump implementation invoked by Itemzflow's `Dump_w_opts` | Included in the same upstream revision; `external/libdumper/source/main.cpp` identifies GPLv3 |
| [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) | PS4 build environment and platform interfaces | Version, exact license scope, and build requirements not yet audited |
| [flatz/ps4_remote_pkg_installer](https://github.com/flatz/ps4_remote_pkg_installer) | Research package installation service use | Local USB/offline fit and license not yet audited |
| [DS4Health](https://github.com/albertolicea00/DS4Health) | DualShock 4 input backend adapted into `src/pad.cpp` and `src/pad.h` | MIT; original license text retained at `docs/DS4Health-MIT.txt`; only logger naming was adapted |
| Lato font | Bundled UI font in `assets/font.ttf` | SIL Open Font License 1.1; notice retained in `assets/OFL.txt` and `assets/ATTRIBUTION.txt` |

For every imported component, record its URL, immutable commit SHA, retrieval date, source and destination paths, copyright holder, license, dependency licenses, local patch rationale, firmware constraints, and source-distribution method. Do not claim implementation support from a feature list alone.
