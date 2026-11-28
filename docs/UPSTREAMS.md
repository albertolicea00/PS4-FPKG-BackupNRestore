# Upstream and third-party register

The projects below are research candidates. The Itemzflow checkout is for source study only; no upstream code has been imported into the application.

| Project | Intended research use | License/status |
| --- | --- | --- |
| [LightningMods/Itemzflow](https://github.com/LightningMods/Itemzflow) | Primary reference for game catalog, FPKG backup/dumping, metadata, storage, and PS4 interactions | GPL-3.0. Shallow Git checkout at `4013e1ef188672db63346fef4221b1d8f4f13f02` under `.workspace/upstream/Itemzflow-git` |
| [LightningMods/libdumper](https://github.com/LightningMods/Itemzflow/tree/main/external/libdumper) | Dump implementation invoked by Itemzflow's `Dump_w_opts` | Included in the same upstream revision; `external/libdumper/source/main.cpp` identifies GPLv3 |
| [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) | PS4 build environment and platform interfaces | Version, exact license scope, and build requirements not yet audited |
| [flatz/ps4_remote_pkg_installer](https://github.com/flatz/ps4_remote_pkg_installer) | Research package installation service use | Local USB/offline fit and license not yet audited |

For every imported component, record its URL, immutable commit SHA, retrieval date, source and destination paths, copyright holder, license, dependency licenses, local patch rationale, firmware constraints, and source-distribution method. Do not claim implementation support from a feature list alone.
