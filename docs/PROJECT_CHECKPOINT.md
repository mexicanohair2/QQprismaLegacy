# QQPrisma Project Checkpoint

Date: 2026-12-18
Status: source audit completed; implementation not yet started.
Project: mexicanohair2/QQprisma
Workstream: QQ Systems only.

## Git state

- Base branch: develop
- Base HEAD: ca9f06ffbd768a261913b4b8791a84550c901584
- Working branch: feature/qqprisma-system-features
- Working branch latest HEAD before this checkpoint update: 40b2fccb973d3851ed8caac79a43b7f496c06b9c
- Branch comparison: 4 commits ahead, 0 behind develop before this checkpoint update.
- Bedrock branch: feature/qqprisma-native-bedrock
- Bedrock HEAD: 94cf032fbac5dddd53768c8f27bc112bb2a7f391
- Bedrock PR #1: open Draft, 16 ahead / 0 behind develop.
- develop unchanged by this workstream.

## Completed

- Restored actual repository, branch and PR state.
- Inspected InstanceList/BaseInstance/MinecraftInstance, World/WorldList/WorldTasks, Mod/Resource/WorldSave and parsing tasks, InstanceCopyTask and copy preferences, LaunchController/LaunchProfile/PackProfile, Task infrastructure, filesystem helpers, CMake and tests.
- Verified existing SHA-256 helper in HashUtils; no QQ DNA manifest or history exists in the audited paths.
- Verified BaseInstance notes/playtime/last-launch fields; these do not constitute session marker history.
- Classified all seven systems and documented Prism Core overlap, architecture boundaries, risks and priority.
- Identified shared CMake files touched by Bedrock PR #1.

## Files

- docs/QQPRISMA_SYSTEM_FEATURES.md — audit and architecture document, updated with targeted follow-up findings.
- docs/PROJECT_CHECKPOINT.md — current checkpoint.

## Verification

- GitHub metadata, branches, recursive tree, current develop SHA and open PR metadata inspected.
- Bedrock branch comparison: 16 ahead, 0 behind; six changed files.
- QQ Systems branch comparison before this checkpoint update: 4 ahead, 0 behind; two audit documents.
- No Actions workflow runs were returned for the inspected repository.
- Source code was read remotely. No local checkout, CMake configure, compilation or Qt test execution was performed.
- Documentation-only changes; no runtime behavior changed.

## Findings and risks

- Existing Prism provides useful primitives, not the requested end-to-end systems.
- HashUtils already supports SHA-256 and streaming QIODevice hashing. Its current read-error handling is insufficient as a trusted completeness signal for a DNA manifest.
- InstanceCopyTask's hard/symbolic links are sharing mechanisms, not safe isolation for mutable experiment data.
- WorldTasks cover import/copy/delete, not consistent snapshots, version graph or transactional restore.
- Existing provider metadata is not proof of local artifact provenance.
- Resource Memory still needs immutable object storage, durable references and crash-safe garbage collection.
- launcher/CMakeLists.txt and tests/CMakeLists.txt are touched by Bedrock PR #1; preserve its additions when integration is coordinated.
- No Windows runtime or local build environment was used; cross-platform behavior remains unverified.

## Bedrock coordination

No Bedrock files or PR state were changed. PR #1 remains open and unmerged. Shared CMake files must be re-read immediately before edits. No merge or PR review action was performed.

## Next concrete step

Design and implement the read-only Instance DNA manifest v1 under launcher/qqsystems, reusing PackProfile for component identity and SHA-256 hashing with strict per-file read validation. Add focused Qt tests. Keep all source/test registration out of shared CMake files until the Bedrock PR integration is coordinated or its current diff is explicitly accounted for.


## Parallel branch refresh — 2026-12-18

A final live GitHub check during this audit detected new commits in the parallel Bedrock workstream:

- Bedrock branch HEAD: `559b54f35c58b8a729f011b90df52ca45b5f2a87`.
- PR #1: open, Draft, unmerged; base `develop`.
- Bedrock compare: 17 commits ahead, 0 behind; merge base remains `ca9f06ffbd768a261913b4b8791a84550c901584`.
- Changed files remain exactly six: Bedrock documentation, `launcher/CMakeLists.txt`, Bedrock service header, Bedrock Qt test, `tests/CMakeLists.txt`, and the Windows diagnostic script.
- The system-features branch has not changed any of those six paths.

This live state supersedes earlier Bedrock HEAD and commit-count references in this checkpoint. Re-check the PR and compare immediately before any shared CMake integration.


## Session restore and execution — 2026-12-18 (orchestrator v2)

### Project passport
- Project: QQPrisma.
- Repository: `mexicanohair2/QQprisma`.
- Mission: Prism-based Minecraft launcher with independent QQ Systems; this chat owns Instance DNA, Mod Rehearsal, World Lineage, Launch Contract, Mod Provenance, Resource Memory, Session Markers and their future AI-facing contracts.
- Stack confirmed from source: C++20-era codebase, Qt, CMake, Qt Test; Windows compatibility is a requirement.
- Primary integration branch: `develop`; all work remains on `feature/qqprisma-system-features`.
- Bedrock is a separate workstream in the same repository and must not be modified here.

### Live Git state
- `develop`: `ca9f06ffbd768a261913b4b8791a84550c901584`.
- `feature/qqprisma-system-features` before this session's contract commit: `6d58aa8a30de2d2556a20e5e4364b3fd59cafe81`.
- Latest system-features commit created in this session: `d74fdbcefadebd48b9fc0f78c88d6b9106b48d12`.
- System-features branch comparison before this session: 10 commits ahead, 0 behind; only the two documentation files differ from develop.
- `feature/qqprisma-native-bedrock`: `559b54f35c58b8a729f011b90df52ca45b5f2a87`.
- PR #1: open, Draft, unmerged; six changed paths: `docs/QQPRISMA_NATIVE_BEDROCK.md`, `launcher/CMakeLists.txt`, `launcher/bedrock/BedrockLauncherService.h`, `tests/BedrockLauncherService_test.cpp`, `tests/CMakeLists.txt`, `tools/bedrock/Inspect-MinecraftForWindows.ps1`.
- The two shared CMake files remain a known integration conflict. No Bedrock-owned files were changed.

### CI and execution environment
- GitHub Actions REST endpoint returned zero workflow runs for the repository at the time checked. Combined status queries for the inspected system and Bedrock commits returned no status entries. This is not evidence of passing CI.
- GitHub repository/source APIs are available.
- No local checkout, compiler, CMake configure, build, or Qt test runner was available through the current execution tools. No C++ test is claimed to have run.

### Source findings verified this session
- Read current `develop` versions of `launcher/CMakeLists.txt`, `tests/CMakeLists.txt`, `HashUtils.h/.cpp`, `BaseInstance.h`, `MinecraftInstance.h`, `PackProfile.h/.cpp`, `Component.h`, `Mod.h`, `Resource.h`, folder model headers, `JavaVersion.h`, `Task.h`, and `FileSystem.h`.
- `BaseInstance::uuid()`, PackProfile component metadata, dedicated resource directories and Java version APIs provide inputs for a bounded DNA snapshot.
- Current `HashUtils::hash(QIODevice*, Algorithm)` logs a failed `addData` read but still returns `hash.result()`; this is insufficient for a complete manifest's integrity contract. DNA needs an explicit success/error hashing API.
- File traversal must be allowlisted, bounded, and symlink/reparse-point aware. Existing FS copy/link helpers are not a safe isolation boundary.

### Work completed
- Restored the exact project and repository identity from the current passport.
- Rechecked repository metadata, branches, open PR, branch comparison, current docs and source files.
- Corrected the live branch facts for this session; earlier checkpoint lines describing 4 commits ahead and Bedrock 16 commits ahead are historical/stale, superseded by this section.
- Added the Instance DNA v1 implementation contract, canonical manifest shape, file allowlist rules, hashing/cancellation requirements, API boundary and 10 acceptance criteria to `docs/QQPRISMA_SYSTEM_FEATURES.md`.
- Updated this checkpoint.
- No production source code, CMake, tests or Bedrock files changed.

### Current verification status
- Documentation write returned commit `d74fdbcefadebd48b9fc0f78c88d6b9106b48d12`.
- Source/API reads completed through GitHub.
- CMake/build/Qt tests: not run.
- Independent QA: `needs_review` (no independent execution environment available).

### Risks and blockers
- DNA cannot be called integrated until source and tests are registered in the two shared CMake files without dropping Bedrock additions.
- The current hash helper does not provide strict read-completeness reporting.
- Qt/platform reparse-point handling must be designed and tested on Windows before claiming path traversal protection.
- A manifest cannot guarantee a point-in-time filesystem snapshot against concurrent external writers without stronger locking or before/after validation.

### Next task
Implement the read-only Instance DNA service and focused Qt tests in isolated `launcher/qqsystems/` and `tests/` files. Before touching either CMake file, re-fetch the Bedrock PR's current versions and prepare an additive, conflict-preserving integration. Do not claim completion until the service is registered, compiled, and tests execute in CI or a real build environment.
