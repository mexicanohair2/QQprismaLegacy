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

The manifest as inspected does not declare a `builtin-baseline` or per-dependency version constraints. The vcpkg submodule itself is pinned, but the manifest does not provide an explicit, independently readable version lock for each package. A complete package-level license/SBOM inventory must therefore resolve the actual ports and transitive dependencies from this pinned vcpkg revision and the target platform/triplet.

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

## 6. Checkpoint integrity

This document is an audit artifact only. It does not change application code, dependency pins, submodule URLs, `develop`, production, or any open feature PR. No claim of build success, complete SBOM coverage, or independent QA is made.
