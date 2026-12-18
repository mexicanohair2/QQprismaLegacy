# QQPrisma — Dependency Submodule and License Audit

**Audit date:** 2026-12-18  
**Repository:** `mexicanohair2/QQprisma`  
**Inspected base:** `develop` at `ca9f06ffbd768a261913b4b8791a84550c901584`  
**Audit branch:** `adapt/qqprisma-branding-source-map-20261218`  
**Purpose:** Record verifiable provenance, pinned submodule revisions, and license evidence. This is a source-level audit, not a complete SBOM or legal opinion.

## 1. Submodule pins verified from the Git tree

The `.gitmodules` file on `develop` declares two submodules. Their exact gitlink entries (mode `160000`) were read from the recursive Git tree for the base commit.

| Path | Upstream | Pinned commit |
|---|---|---|
| `libraries/libnbtplusplus` | https://github.com/PrismLauncher/libnbtplusplus | `3538933614059f0f44388a2b16f3db25ce42285b` |
| `cmake/vcpkg` | https://github.com/microsoft/vcpkg | `908da3a305a0a8028d9602ab241b433652b3df69` |

The parent repository's `.gitmodules` file declares the URLs but does not itself contain the submodule contents. License inspection was therefore performed against the upstream repositories at the exact pinned commits, not against an assumed current default branch.

## 2. libnbt++ evidence

At the pinned revision, the upstream tree contains both `COPYING` and `COPYING.LESSER`.

- `COPYING` is GNU GPL version 3.
- `COPYING.LESSER` is GNU LGPL version 3.
- The inspected source/header/test file headers (including `src/tag.cpp`, `include/tag.h`, and `test/format_test.cpp`) explicitly license those files under LGPL-3.0-or-later.
- The library README identifies libnbt++ as a C++ library for Minecraft Named Binary Tag (NBT) files.
- Its CMake project is `libnbt++`, version 2.3, and the optional zlib stream feature links to ZLIB.

**Handling:** retain the upstream copyright and LGPL notices for copied/modified libnbt++ files, preserve the license texts in distributions as required, and review the exact linking/distribution model before packaging. Do not treat the presence of the GPL COPYING file as evidence that all library source files are GPL-only; the inspected file headers specify LGPL terms. This limited sample does not prove that every file in the upstream tree has identical terms, so a full per-file notice scan remains necessary before release.

Pinned upstream evidence:
- https://github.com/PrismLauncher/libnbtplusplus/tree/3538933614059f0f44388a2b16f3db25ce42285b
- https://github.com/PrismLauncher/libnbtplusplus/blob/3538933614059f0f44388a2b16f3db25ce42285b/COPYING
- https://github.com/PrismLauncher/libnbtplusplus/blob/3538933614059f0f44388a2b16f3db25ce42285b/COPYING.LESSER

## 3. vcpkg evidence and limits

At the pinned revision, the upstream vcpkg tree contains:

- `LICENSE.txt`: MIT License, copyright Microsoft Corporation.
- `NOTICE.txt`: a third-party notices collection for software incorporated into vcpkg.
- Port-specific copyright/license files for selected ports.

The vcpkg MIT license applies to vcpkg's own software and does **not** relicense the packages fetched/built through its ports. The notice file and individual port metadata/licenses must be retained and evaluated separately where applicable.

The project's root `vcpkg.json` declares these manifest dependencies:

- `cmark`
- `cppwinrt` (platform condition: MinGW)
- `ecm` (host dependency)
- `libarchive` with features `bzip2`, `lz4`, `lzma`, `lzo`, `zstd`
- `libqrencode`
- `tomlplusplus`
- `zlib`

The root manifest does not declare a `builtin-baseline` or per-dependency version constraints, but the repository **does** provide a separate `vcpkg-configuration.json` with a default-registry baseline. The configuration pins the Microsoft vcpkg registry to commit `2d6a6cf3ac9a7cc93942c3d289a2f9c661a6f4a7`. The vcpkg tool submodule itself is separately pinned to `908da3a305a0a8028d9602ab241b433652b3df69`. These are distinct pins serving different purposes.

Pinned upstream evidence:
- https://github.com/microsoft/vcpkg/tree/908da3a305a0a8028d9602ab241b433652b3df69
- https://github.com/microsoft/vcpkg/blob/908da3a305a0a8028d9602ab241b433652b3df69/LICENSE.txt
- https://github.com/microsoft/vcpkg/blob/908da3a305a0a8028d9602ab241b433652b3df69/NOTICE.txt

## 4. Risks and open verification

1. No generated SPDX or CycloneDX SBOM has been produced.
2. The exact resolved package versions and transitive dependency graph have not been generated for Windows, Linux, and macOS triplets.
3. No license policy scan has been run against the resolved dependency graph.
4. The vcpkg submodule's own MIT license must not be used as a substitute for individual port licenses.
5. The libnbt++ file-header sample is evidence for inspected files only; a full file-by-file scan is still required.
6. No build, test, binary scan, or release-package verification was run as part of this audit.

## 5. Next actions

1. Resolve the vcpkg manifest for each supported CI triplet at the pinned vcpkg commit.
2. Generate SPDX or CycloneDX output and archive the resolved package/version graph.
3. Collect each direct and transitive port's declared license expression and upstream notice files.
4. Run a license-policy review, including any non-OSI, copyleft, attribution, or source-distribution obligations.
5. Run a full file-header/license scan for libnbt++ and all retained legacy assets.
6. Attach reproducible CI evidence before treating the dependency audit as release-ready.


## 7. Expanded libnbt++ source/header/test notice scan

A follow-up scan inspected the file headers at the exact pinned revision `3538933614059f0f44388a2b16f3db25ce42285b`. The scan covered the upstream CMake project file, README, all listed C/C++ headers and source files under `include/` and `src/`, and the test CMake/header/source files.

Results:

- **38 C/C++ source, header, and test files** contained an explicit GNU LGPL notice in their file header.
- **3 files** had no matching file-level license header:
  - `include/io/zlib_streambuf.h`
  - `test/data.h`
  - `test/CMakeLists.txt`
- The top-level `CMakeLists.txt` and `README.md` also had no matching file-level license header; these are project metadata/documentation rather than C++ implementation files.

The absence of a file-level header is **not** a determination that a file is unlicensed or excluded from the upstream project's licensing. It is an attribution/provenance item that requires confirmation from the upstream maintainers or repository-level licensing policy before copying or modifying those specific files. Keep them unchanged until resolved, or replace them with independently authored equivalents only after checking technical and legal implications.

This scan checks the presence of recognizable license notices, not authorship, originality, copyright ownership, or whether every embedded binary test fixture has independent licensing requirements. The binary files under `test/testfiles/` were not decoded or separately rights-reviewed.

## 8. Revised license-scan status

The earlier limited three-file sample is superseded by the expanded scan above for the inspected source/header/test set. The repository-level dependency audit remains incomplete: vcpkg package resolution, transitive dependency license expressions, asset rights, and binary fixture provenance are still open. No build or test run was performed.


## 9. vcpkg baseline and CI triplet correction

The earlier wording that implied there was no package baseline was incomplete. A separate `vcpkg-configuration.json` exists on `develop`; it defines the default registry as the Microsoft vcpkg Git registry and pins its baseline to:

`2d6a6cf3ac9a7cc93942c3d289a2f9c661a6f4a7`

The baseline file at that exact commit resolves the seven direct manifest dependencies to the following baseline versions:

| Port | Baseline version | Port version |
|---|---:|---:|
| `cmark` | `0.31.1` | 0 |
| `cppwinrt` | `2.0.250303.1` | 0 |
| `ecm` | `6.7.0` | 1 |
| `libarchive` | `3.8.2` | 0 |
| `libqrencode` | `4.1.1` | 3 |
| `tomlplusplus` | `3.4.0` | 1 |
| `zlib` | `1.3.1` | 0 |

This confirms a registry baseline for the direct dependencies. It does **not** by itself establish the fully resolved transitive graph for every feature and target triplet, nor the final license expressions of the built packages.

The build workflow's dependency setup derives triplets from the runner platform and architecture. The repository includes custom triplet files for Linux, Windows, MinGW and macOS, including a universal macOS triplet. The repository also has an overlay port at `cmake/vcpkg-ports/vcpkg-tool-meson`; overlay ports must be included in the SBOM/license inventory rather than assuming every port comes from the default registry.

The build workflow defines a `workflow_dispatch` trigger as well as pull-request and reusable-workflow triggers. No workflow run was present when this audit session checked Actions, so this trigger's practical availability and the required repository permissions/secrets have not been tested. Do not trigger a release/package workflow as a substitute for a controlled CI build.

Pinned baseline evidence:
- https://github.com/microsoft/vcpkg/blob/2d6a6cf3ac9a7cc93942c3d289a2f9c661a6f4a7/versions/baseline.json
- https://github.com/mexicanohair2/QQprisma/blob/develop/vcpkg-configuration.json
- https://github.com/mexicanohair2/QQprisma/blob/develop/.github/actions/setup-dependencies/action.yml

## 10. Checkpoint integrity

This document is an audit artifact only. It does not change application code, dependency pins, submodule URLs, `develop`, production, or any open feature PR. No claim of build success, complete SBOM coverage, or independent QA is made.
