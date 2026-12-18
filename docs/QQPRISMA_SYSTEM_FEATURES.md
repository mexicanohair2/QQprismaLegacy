# QQPrisma System Features

Status: initial source audit, 2026-12-18. This document records verified repository structure and the first-pass assessment of QQ Systems. It does not claim that any new feature is implemented.

## Architecture boundary

- **Prism Core** remains responsible for Minecraft Java instances, versions, loaders, Java runtime, resources, worlds, accounts, launch and task execution.
- **QQ Systems** adds independent, deterministic services that consume Prism Core APIs and own QQ-specific metadata and workflows.
- **QQPrisma AI** is a future consumer of bounded, structured service APIs. No placeholder AI integration is required.

New services should live under a dedicated `launcher/qqsystems/` namespace (or a more precise subdirectory selected during implementation), rather than expanding core classes with unrelated responsibilities.

## Repository baseline

- Repository: `mexicanohair2/QQprisma`
- Baseline branch: `develop`
- Baseline HEAD: `ca9f06ffbd768a261913b4b8791a84550c901584`
- Bedrock branch: `feature/qqprisma-native-bedrock`
- Bedrock PR: #1, open Draft, based on the exact baseline HEAD.
- Bedrock branch comparison: 17 commits ahead, 0 behind; six changed files.
- Bedrock PR touches shared build integration files `launcher/CMakeLists.txt` and `tests/CMakeLists.txt`. Do not independently edit these until coordination/rebase is performed.

## Existing Prism Core mechanisms verified

| Area | Existing source | Existing responsibility |
|---|---|---|
| Instance registry | `launcher/InstanceList.h/.cpp` | Qt list model, instance discovery/loading, lookup, grouping, trash/delete, staged instance paths. |
| Instance state | `launcher/BaseInstance.h/.cpp`, `launcher/minecraft/MinecraftInstance.h` | Identity, settings, root/game paths, playtime, notes, launch-related instance state. |
| Instance copy | `launcher/InstanceCopyPrefs.h`, `launcher/InstanceCopyTask.h/.cpp`, `launcher/FileSystem.h` | Filtered copies and optional clone/link modes; not a safe rehearsal transaction by itself. |
| Worlds | `launcher/minecraft/World.h/.cpp`, `WorldList.h/.cpp`, `WorldTasks.h/.cpp` | World metadata, discovery, import, copy, delete and model refresh. |
| Mods/resources | `launcher/minecraft/mod/ModFolderModel.h`, `ResourceFolderModel.h/.cpp`, resource parse tasks | Resource enumeration, metadata parsing, install/uninstall/enable operations and folder watching. |
| Hashing | `launcher/modplatform/helpers/HashUtils.h/.cpp` | MD4/MD5/SHA-1/SHA-256/SHA-512 and Murmur2 helpers, including asynchronous task wrapper. |
| Launch | `launcher/LaunchController.h/.cpp`, `minecraft/LaunchProfile.h`, `launch/LaunchTask.h`, `launch/steps/CheckJava.*` | Existing launch orchestration, version/profile data, Java checks and launch steps. |
| Tasks | `launcher/tasks/Task.h/.cpp`, `ConcurrentTask`, `SequentialTask` | Task state, progress, failure, cancellation contract and asynchronous orchestration. |
| Tests | `tests/CMakeLists.txt`, existing Qt test suite | Qt unit/integration-style tests; BUILD_TESTING controls test target inclusion. |

The repository currently has no `docs/` directory on `develop` at the audited baseline. The Bedrock PR adds its own documentation file on its branch.

## Seven-system audit

Statuses below describe the audited source paths, not a proof that no similar helper exists anywhere in all dependencies.

| System | Status | Evidence and gap |
|---|---|---|
| Instance DNA | Partially prepared | File/path APIs and SHA-256 hashing exist. No QQ-specific canonical manifest, deterministic inclusion/exclusion policy, per-instance fingerprint history, comparison format, or restore contract was found in the audited paths. Hash helpers alone are not a DNA system. |
| Mod Rehearsal | Partially prepared | Instance staging and copy tasks exist; copy preferences expose clone, symlink and hard-link options. No rehearsal lifecycle, immutable source protection, isolated config/world policy, experiment diff, validation gate or confirmed-apply transaction was found. Link modes must not be used as a safety boundary because writes may affect shared data. |
| World Lineage | Partially prepared | World metadata and asynchronous import/copy/delete tasks exist. No versioned snapshot catalogue, branch graph, content integrity manifest, retention policy or guarded restore workflow was found. Existing copy is not a version-history system. |
| Launch Contract | Partially prepared | LaunchProfile, Minecraft version data, Java version checks, instance settings and launch tasks exist. No persisted expected-vs-actual contract, structured severity model or contract validation API was found. |
| Mod Provenance | Partially prepared | Resource/mod metadata parsers and provider-oriented hashes exist. No durable per-file origin/install/update history ledger or provenance export contract was found. A hash does not establish trusted origin. |
| Resource Memory | Requires architecture | Existing file/cache/resource helpers exist, but no verified cross-instance content-addressable storage catalogue, reference accounting, safe reuse transaction or garbage-collection policy was found. Do not equate Minecraft asset/library caches with a QQ-managed deduplication store. |
| Session Markers | Partially prepared | BaseInstance has notes and playtime/last-launch state. No timestamped per-session marker model, session identity, search/export or marker history API was found. |

## Architecture recommendations

1. Build QQ Systems as independent services with value-type inputs/outputs and explicit filesystem boundaries.
2. Keep deterministic validation and file operations in C++; AI must not own correctness or direct unrestricted filesystem access.
3. Reuse Qt task infrastructure for long operations, with cancellation semantics and explicit partial-operation cleanup.
4. Use SHA-256 (or stronger supported digest) for integrity identity; never describe a hash as a malware/safety verdict.
5. For snapshots and rehearsal, use staging plus atomic commit/rollback where filesystem semantics permit; never mutate source worlds/instances during preparation.
6. Treat symlinks/hardlinks as sharing mechanisms, not isolation. Copy-on-write or independent copies are required where writes must be isolated.
7. Keep user data out of automatic scanning by default. Define explicit file scopes for fingerprints and snapshots.
8. Add AI-facing read-only query APIs first; require explicit user confirmation for destructive or state-changing commands.
9. Add focused tests for corruption, interruption, insufficient space, concurrency, path traversal, symlink escape and recovery before UI exposure.

## Priority recommendation

| Priority | Work | Reason |
|---|---|---|
| P0 | Define filesystem safety primitives, data schemas, task/transaction contracts and test fixtures | Needed by DNA, Rehearsal, Lineage and Resource Memory. |
| P1 | Instance DNA | Bounded read-only first milestone; establishes deterministic manifests and diff format. |
| P1 | World Lineage snapshot core | Protects high-value user data; build after safe snapshot primitives. |
| P1 | Mod Rehearsal | Depends on safe copy/staging and DNA diff. |
| P2 | Launch Contract | Reuses existing launch data and checks, lower storage risk. |
| P2 | Mod Provenance | Can attach metadata to existing resource install/parse flow after schema defined. |
| P2 | Resource Memory | Highest filesystem lifecycle/reference-accounting complexity; requires dedicated design and stress tests. |
| P3 | Session Markers | User-facing feature after session lifecycle integration is mapped. |
| P3 | UI and AI adapters | Add only after service APIs are stable. |

Priority may be reordered after deeper code-path review and tests.

## Parallel Bedrock coordination

PR #1 currently changes:
- `launcher/CMakeLists.txt`
- `tests/CMakeLists.txt`
- `launcher/bedrock/BedrockLauncherService.h`
- `tests/BedrockLauncherService_test.cpp`
- `tools/bedrock/Inspect-MinecraftForWindows.ps1`
- `docs/QQPRISMA_NATIVE_BEDROCK.md`

The two CMake files are shared integration points. Keep QQ Systems source files isolated and avoid those CMake edits until PR #1 has a stable merged/rebased state or the two workstreams explicitly coordinate a combined edit. Do not modify Bedrock files or merge its PR from this workstream.

## Verification limits

- GitHub source files and recursive repository tree were inspected.
- GitHub compare confirms the Bedrock branch is 16 commits ahead and not behind the audited develop baseline.
- PR #1 is open Draft and not merged.
- No local CMake configure, compilation, test execution, Windows runtime test or filesystem stress test was performed.
- GitHub combined status query for the Bedrock head returned an empty statuses list; this is not proof of a successful CI run.


## 8. Targeted source review addendum — 2026-12-18

The following source-level details were verified after the initial audit:

- `launcher/InstanceList.h/.cpp`: instance registry is a Qt model and already supports lookup, groups, trash/undo, deletion, staged instance paths, and committing staged instances.
- `launcher/BaseInstance.h`: existing per-instance identity, settings, root/game paths, notes, playtime, last-launch state, and launch-related settings are available. These are useful inputs, but they are not a session-marker history or a complete DNA manifest.
- `launcher/minecraft/MinecraftInstance.h/.cpp`: exposes mod/world/resource directory access, Java version access, Java arguments, launch environment, and `createLaunchTask`. Per-instance Java overrides and global passthrough settings are already registered.
- `launcher/minecraft/WorldList.h/.cpp`: watches the world directory and exposes world metadata including size, last-played information and filesystem path. It explicitly surfaces symlink/hard-link warnings.
- `launcher/minecraft/WorldTasks.cpp`: world import/copy/delete run as tasks. Copy uses the existing `World::install` path; no snapshot catalogue, ancestry, restore transaction or integrity record exists in these paths.
- `launcher/minecraft/mod/Resource.h` and `Mod.h/.cpp`: resources carry status, provider, version, metadata and local details. This supports partial provenance display but does not itself persist a per-file installation event ledger.
- `launcher/modplatform/helpers/HashUtils.h/.cpp`: SHA-256 is available; hashing is performed through Qt cryptographic hashing and a Task wrapper. The helper is not a canonical directory-manifest service.
- `launcher/LaunchController.h/.cpp`, `launcher/launch/LaunchTask.h/.cpp`, and launch steps: the existing launch pipeline performs Java argument checks, account selection and staged launch execution. Contract evaluation should be inserted into this flow as a preflight service, not replace it.
- `launcher/tasks/Task.h/.cpp`: existing Task supports progress, status, failure/success, abort state, and Qt runnable execution. New operations should reuse this API and define their own interruption recovery.
- `launcher/PSaveFile.h`: wraps `QSaveFile` and is a useful atomic single-file persistence primitive; it does not provide a multi-file transaction.
- `launcher/FileSystem.h`: provides copy/clone/link helpers. Link modes must not be interpreted as safe isolation or immutable content storage.

### Updated implementation implications

1. Instance DNA can be the first implementation, but should begin as a read-only deterministic manifest and comparison API. Do not add a generic recursive scan of all instance files.
2. Mod Rehearsal must explicitly avoid the existing optional linked-folder modes for every mutable path.
3. World Lineage must detect external links before snapshotting and produce independent snapshot data.
4. Launch Contract should reuse effective settings and Java validation already exposed by MinecraftInstance/LaunchController.
5. Provenance should preserve the distinction between provider-known metadata and locally unknown origin.
6. Resource Memory needs a new reference-accounting and recovery design; existing caches or hash utilities are insufficient.
7. Session Markers should add a per-session identity layer rather than overloading the existing free-form instance notes field.

This addendum remains a source audit. No implementation or tests were performed by this review.


## Targeted follow-up audit — 2026-12-18

The following details were verified after the initial audit:

- Existing SHA-256 support is present in launcher/modplatform/helpers/HashUtils.h/.cpp. HashUtils exposes SHA-256 and other algorithms over QIODevice, files and byte arrays; QCryptographicHash::addData(QIODevice*) provides streaming input. An asynchronous Hasher task also exists.
- This is a reusable hashing primitive, not an Instance DNA implementation. It does not define canonical manifests, scoped traversal, stable exclusions, fingerprint history, comparison or restore.
- The current hash helper logs a read failure but still proceeds to return the digest accumulated so far. A new DNA layer must treat read failure as a hard per-file error/skip record, never as a complete valid fingerprint.
- BaseInstance already persists free-form notes, UUID, last launch time and playtime. Those fields are useful existing Prism metadata but do not replace timestamped Session Markers or a session identity/history model.
- PackProfile stores versioned component records and resolves component versions/dependencies. This is a primary source for Minecraft and loader/component identity in DNA and Launch Contract; do not reconstruct those facts by parsing display text.
- InstanceCopyTask supports normal copy, clone and link modes. Its use of link modes, including optional save-copy behavior, confirms the need for a separate safe rehearsal policy rather than reusing all existing copy preferences unchanged.

### Revised Instance DNA implementation boundary

Reuse HashUtils SHA-256 only after adding strict per-file read-result handling (either a narrowly improved helper or a DNA-specific streaming wrapper). Build a deterministic manifest from PackProfile component IDs/versions, selected Java runtime details, relevant instance settings and explicitly scoped resource/config files. Exclude worlds, logs, caches, screenshots, crash reports and volatile runtime files by default. Keep the first milestone read-only: no export/import restore transaction until schema stability and integrity tests are established.

### Build coordination note

The Bedrock PR's only source registration is a comment plus one header in CORE_SOURCES; its test registration is one entry in TEST_SOURCES. The QQ Systems branch must preserve those exact additions when shared CMake integration eventually occurs. Do not copy the Bedrock branch wholesale or merge it.
