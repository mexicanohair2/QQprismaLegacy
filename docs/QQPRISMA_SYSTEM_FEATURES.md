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


## 9. Instance DNA v1 — implementation contract (2026-12-18)

### 9.1 Scope

The first increment is a read-only, deterministic snapshot API. It does not modify an instance, create backups, restore files, upload data, or infer file safety.

The snapshot is a description of selected launcher-managed configuration and component files at one point in time. It is not a security verdict and does not prove that a mod or resource is trustworthy.

### 9.2 Canonical data model

A v1 manifest contains:

- `schemaVersion`: integer, initially 1.
- `instanceUuid`: the stable instance UUID supplied by BaseInstance; never use the instance display name as identity.
- `capturedAtUtc`: informational capture timestamp; excluded from the canonical digest.
- `minecraftVersion`: the `net.minecraft` component version from PackProfile.
- `components`: component records sorted by stable component UID; each record contains UID, effective version, enabled state and dependency-only state where available.
- `java`: selected Java major/version information when available; missing information is represented explicitly rather than guessed.
- `artifacts`: selected file records sorted by normalized relative path. Each record contains category, relative path, byte size and SHA-256.
- `warnings`: non-fatal omissions and metadata limitations. Warnings are not part of the digest.

The canonical digest is SHA-256 over compact canonical JSON containing only schemaVersion, instanceUuid, minecraftVersion, components, java and artifacts. Object keys and arrays have deterministic ordering. Timestamps, absolute paths, localized strings, warnings and transient launcher state are excluded.

### 9.3 Initial artifact allowlist

V1 must not recursively hash the entire instance directory. Initial candidates are limited to explicit, user-visible configuration and component locations whose paths are confirmed by the instance API:

- installed loader/component metadata from PackProfile;
- mod files from the instance mod directory;
- jar-mod files from the jar-mod directory;
- resource-pack, shader-pack and texture-pack files from their dedicated directories;
- explicitly selected configuration files only after the configuration root and exclusions are confirmed.

Do not include worlds, screenshots, logs, caches, downloaded assets, account/session data, launcher databases, temporary files, or arbitrary user documents in the initial default snapshot. World state belongs to World Lineage and requires separate user consent and snapshot semantics.

### 9.4 File traversal and hashing requirements

- Enumerate only allowlisted roots and file categories.
- Use relative paths normalized to forward slashes; reject absolute paths, traversal segments and paths that escape the approved root after canonical resolution.
- Do not follow symbolic links. Record a warning and omit the link. Detect Windows reparse points where Qt exposes them; if reliable detection is unavailable, fail closed for the affected entry.
- Do not silently skip unreadable files. A manifest is incomplete and must not receive a trusted digest if any selected file cannot be read completely.
- Stream file contents into QCryptographicHash::Sha256 in bounded chunks; do not load large files into memory.
- Check cancellation between entries and chunks. Cancellation produces no completed manifest and does not modify source files.
- Compare file size and modification metadata before and after hashing; if a file changes during capture, fail or retry that entry under a bounded policy. Do not claim a consistent snapshot otherwise.
- Reject duplicate normalized relative paths and deterministic-sort all records before serialization.

### 9.5 API boundary

Keep the service independent from UI and AI. The first public surface should be a value-oriented API:

- request: instance reference plus explicit snapshot options/allowlist;
- result: complete manifest or structured error;
- comparison: added, removed and changed component/artifact records;
- serialization: canonical JSON and digest generation.

Do not expose unrestricted filesystem paths or arbitrary read/write commands to future AI integrations. AI may request a snapshot and inspect its structured result; the service owns path validation and hashing.

### 9.6 Known Prism integration points

- `BaseInstance::uuid()` provides instance identity.
- `MinecraftInstance::getPackProfile()` and `PackProfile::getComponentVersion()` provide loader/Minecraft component metadata; component iteration can use PackProfile's existing component accessors.
- `MinecraftInstance` exposes dedicated mod, jar-mod, resource-pack, shader-pack and texture-pack directory accessors.
- `MinecraftInstance::getJavaVersion()` provides Java version information.
- `HashUtils` already contains SHA-256 support, but its current convenience API returns an empty string on some errors and logs a failed stream read without returning a structured failure. DNA must use a strict read-result path or extend hashing with an explicit error result; it must not treat a non-empty digest as proof of a complete read.

### 9.7 Acceptance criteria

1. Same unchanged inputs produce byte-identical canonical JSON and digest, independent of filesystem enumeration order.
2. Changing one included file changes exactly its artifact record and the aggregate digest.
3. Changing excluded data (worlds, logs, caches, screenshots, temporary files) does not change the digest.
4. An unreadable or concurrently modified selected file prevents a complete snapshot.
5. A symlink/reparse point cannot cause traversal outside an approved root.
6. Large files are streamed with bounded memory.
7. Cancellation terminates the operation without modifying instance data or publishing a partial manifest.
8. Comparison correctly classifies additions, removals and content changes.
9. Malformed or unsupported manifest schema versions are rejected explicitly.
10. No account tokens, session credentials, absolute user paths or arbitrary personal documents appear in exported JSON.

### 9.8 Integration constraint

At the time of this contract, Bedrock PR #1 modifies both `launcher/CMakeLists.txt` and `tests/CMakeLists.txt`. Instance DNA source and test registration must not overwrite or drop those changes. Before source registration, re-fetch both files from the current Bedrock branch and coordinate an additive integration. The service implementation may be developed in isolated files, but it is not considered integrated or complete until it is registered, compiled and tested.


## Implementation update — Instance DNA v1 engine (2026-12-18)

A first read-only implementation slice is now present on `feature/qqprisma-system-features` and proposed in Draft PR #2.

### Added implementation

- `launcher/qqsystems/InstanceDNA.h/.cpp`: standalone `QQSystems::createInstanceDNAManifest` API and version-1 manifest model.
- `tests/InstanceDNA_test.cpp`: Qt tests for deterministic ordering/output, content-change sensitivity, exclusions, invalid roots/IDs/limits, byte and file-count bounds, and JSON schema/fingerprint fields.
- `launcher/CMakeLists.txt` and `tests/CMakeLists.txt`: source and test registration on the QQ Systems branch.

### Current behavior

- SHA-256 is streamed in 1 MiB chunks; the scanner does not load whole files into memory.
- File inventory is sorted by normalized relative path before canonical JSON payload hashing.
- Worlds/saves, logs, crash reports, screenshots, caches, backups, temporary folders and native runtime folders are excluded by default.
- Symlink files are skipped; canonical paths resolving outside the canonical instance root are skipped.
- File-count and total-byte limits fail the whole scan rather than returning an incomplete manifest.
- Open/read failures and files whose size or modification timestamp changes during hashing fail the whole scan.
- Manifest metadata is caller-supplied. The fingerprint identifies the manifest bytes; it does not establish file trust or safety.

### Scope limitations / follow-up

- This is a synchronous service API. UI callers must execute it through Prism's existing Task infrastructure; no UI wiring is included.
- Automatic metadata extraction from PackProfile, Java runtime and launch settings is not yet connected.
- History persistence, comparison UI, export/import and restoration are intentionally not included.
- Windows junction/reparse-point behavior, large real-world instances and actual filesystem read-error handling still require runtime validation.
- No local build or Qt test run has been performed. GitHub Actions has returned no workflow runs for the new PR head as of this checkpoint.
- Independent QA status: `needs_review`.

### Pull request / parallel work

- Draft PR #2: https://github.com/mexicanohair2/QQprisma/pull/2
- The PR currently reports `mergeable_state=clean` against develop. It is not merged.
- Bedrock PR #1 remains separate and open Draft. Both branches modify the two CMake integration files; their registrations are at different locations in the current files, but combined integration still requires a fresh conflict/diff check.


## Instance DNA follow-up implementation — 2026-12-18

The implementation has progressed beyond the first static QA baseline. The following source-level changes are now present on `feature/qqprisma-system-features`:

- Replaced whole-instance blacklist traversal with explicit, typed artifact roots for mods, jar mods, resource packs, shader packs and texture packs. The Prism adapter supplies these roots; config, worlds, logs, caches, screenshots and arbitrary documents are not scanned by default.
- Added a typed metadata builder using the instance UUID, PackProfile component IDs/versions/enabled/dependency-only state, Minecraft component version and Java version fields. No generic caller-supplied JSON metadata is included.
- Added canonical path containment checks, symlink omission warnings, Windows reparse-point detection, bounded directory/entry/file/byte traversal, and cooperative cancellation between entries and hash chunks.
- Added a Task adapter, schema-v1 parser with fingerprint verification, deterministic component/artifact comparison, structured warnings, capture timestamp and category metadata.
- Canonical JSON serialization now sorts component and artifact records even when a caller constructs a manifest with unsorted lists. Hashing opens the resolved canonical file path rather than the original directory-entry path to narrow symlink replacement exposure.
- Added tests for explicit allowlist boundaries, symlink omission on non-Windows, scan limits, cancellation, comparison, parser tampering, large streamed files, task completion, privacy of serialized paths and canonical ordering.

### Remaining verification limits

- These are source-level changes only. CMake configure, compilation, Qt test execution and Windows runtime tests have not been performed.
- GitHub Actions currently returns no workflow runs for the working branch head; no passing CI result exists.
- Concurrent-change detection compares canonical path, file size and last-modified timestamp before/after hashing. It is best-effort, not an atomic filesystem snapshot or stable file-handle identity guarantee.
- The Task adapter supports cooperative cancellation. Callers must submit it through Prism's task runner for background execution; direct `start()` runs on the calling thread.
- No UI, history persistence, restore/export/import or AI integration is included.

Status remains **needs_review** until a real build/test run and a fresh independent review of the updated source are available.
