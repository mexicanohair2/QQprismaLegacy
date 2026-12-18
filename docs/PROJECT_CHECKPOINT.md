# QQPrisma Project Checkpoint

Date: 2026-12-18
Project: QQPrisma
Repository: mexicanohair2/QQprisma
Workstream: QQ Systems (Bedrock implementation remains a separate workstream).

## Verified Git state before this checkpoint update

- Base branch: develop
- Base HEAD: ca9f06ffbd768a261913b4b8791a84550c901584
- Working branch: feature/qqprisma-system-features
- Working HEAD: f9fc4384d542aa17c183d88b895baedb9434bb3e
- Working branch comparison: 21 commits ahead, 0 behind develop.
- Draft PR #2: https://github.com/mexicanohair2/QQprisma/pull/2
- PR #2: open, Draft, unmerged; head matches the working branch; GitHub mergeable_state clean.
- Bedrock branch: feature/qqprisma-native-bedrock
- Bedrock branch HEAD: 559b54f35c58b8a729f011b90df52ca45b5f2a87
- Bedrock PR #1: open, Draft, unmerged; 17 commits ahead / 0 behind develop.
- develop unchanged by QQ Systems work.

## Current task state

Task: QQSYS-001 — implement read-only Instance DNA manifest v1.
Status: implemented on branch; needs_review pending build, tests and independent QA.

### Files added
- launcher/qqsystems/InstanceDNA.h
- launcher/qqsystems/InstanceDNA.cpp
- tests/InstanceDNA_test.cpp

### Files modified
- launcher/CMakeLists.txt — registered InstanceDNA source/header at the end of CORE_SOURCES.
- tests/CMakeLists.txt — registered InstanceDNA_test.cpp immediately after FileSystem_test.cpp.
- docs/QQPRISMA_SYSTEM_FEATURES.md — architecture audit plus implementation update.
- docs/PROJECT_CHECKPOINT.md — this checkpoint.

## Implementation behavior

- Creates schema v1 manifest with caller-supplied instance ID and metadata.
- Hashes files using SHA-256 in 1 MiB streaming chunks.
- Sorts normalized relative paths before generating the canonical compact JSON fingerprint payload.
- Excludes saves/worlds, logs, crash reports, screenshots, caches, backups, temporary and native runtime directories.
- Skips symlink files and paths resolving outside the canonical instance root.
- Enforces maximum file count and total bytes; exceeding a limit fails instead of producing a partial manifest.
- Fails on open/read errors and detects file size/last-modified changes during hashing.
- Read-only: no file writes, restore, export/import, history persistence or UI wiring.

## Tests authored (not yet executed)

- Deterministic output and sorted paths.
- Fingerprint changes when file content changes.
- Exclusion of world/log/cache data.
- Invalid root, empty instance ID and invalid limits.
- File-count and byte-count limits.
- JSON schema and fingerprint fields.

## Verification

- Re-read the new source, test and CMake registration through GitHub.
- Confirmed the source and test are registered on the QQ Systems branch.
- Created Draft PR #2 to obtain CI validation.
- Queried GitHub Actions runs for the PR head: zero workflow runs returned.
- No local checkout or compiler is available through the current GitHub connector session. CMake configure/build and Qt tests have not been run.
- Independent QA: needs_review; static source review only.
- No workflow was dispatched; the GitHub connector exposes GET-only workflow fetch and no workflow-dispatch action.

## Parallel Bedrock coordination

- Bedrock PR #1 is still open Draft, 17 commits ahead / 0 behind develop.
- Its changed files include launcher/CMakeLists.txt and tests/CMakeLists.txt.
- QQ Systems adds its registrations at separate positions in those files. Current PR #2 reports clean mergeability against develop, but merging the two PRs together still requires a fresh check after either branch changes.
- No Bedrock files, branch, or PR metadata were changed.

## Risks / known limitations

- Instance DNA scan API is synchronous; callers must use Prism's Task framework before UI integration.
- PackProfile, Java runtime and launch settings are not automatically extracted into metadata yet.
- No manifest history, compare service, export/import, restoration, or UI integration exists.
- Windows junction/reparse-point behavior and large real instance performance are not runtime-tested.
- No actual build, test execution, Windows validation or CI result exists.
- PR #2 is Draft and must not be merged automatically.

## Next concrete actions

1. Obtain actual CMake/Qt test results for PR #2. GitHub Actions currently returned no runs; use GitHub Actions UI if needed.
2. Run independent review of InstanceDNA.cpp, especially path traversal and Windows reparse-point behavior.
3. Fix any compiler/test issues discovered.
4. Only after the engine passes, add a cancellable Task wrapper and a dedicated metadata adapter using PackProfile/Java launch data.
5. Keep PR #2 Draft until build/tests and independent QA are complete.
