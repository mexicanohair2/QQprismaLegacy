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


## Independent QA restore — 2026-12-18

### Live GitHub state (rechecked after QA report commit)
- Working branch HEAD: `7581d703803e721f427bbafbe45d1227a4b1557e`.
- Working branch comparison: 25 commits ahead, 0 behind `develop`.
- Working branch changed paths: `docs/INSTANCE_DNA_QA_REVIEW.md`, `docs/PROJECT_CHECKPOINT.md`, `docs/QQPRISMA_SYSTEM_FEATURES.md`, `launcher/CMakeLists.txt`, `launcher/qqsystems/InstanceDNA.cpp`, `launcher/qqsystems/InstanceDNA.h`, `tests/CMakeLists.txt`, `tests/InstanceDNA_test.cpp`.
- QQ Systems Draft PR #2: open, unmerged, points to current HEAD; GitHub REST reports `mergeable_state=clean`.
- Bedrock branch comparison: 20 commits ahead, 0 behind `develop`.
- Bedrock PR #1: open Draft, unmerged; latest observed head `f21b6b56d3d9366e611b013c3c8d219be38ae576`; GitHub reports mergeable=true.
- Both workstreams modify `launcher/CMakeLists.txt` and `tests/CMakeLists.txt`. Their current list additions are at separate positions; each PR currently reports a clean merge state against `develop`, but no combined merge/build was performed. Preserve both sets of entries.
- `develop` remains unchanged by QQ Systems work.

### Independent QA outcome
- Added `docs/INSTANCE_DNA_QA_REVIEW.md`.
- QA status: `needs_review`; no source files were changed by the QA review.
- Main P1 issue: implementation recursively scans the entire instance root using exclusions instead of the agreed explicit allowlist. It can include arbitrary files and instance/config data.
- Additional P1 gaps: metadata is generic caller-supplied JSON rather than typed Prism component/Java metadata; no cancellation/background task API; no manifest comparison API.
- P2 gaps: Windows reparse-point/junction policy and warning reporting are incomplete; concurrent-change detection is best-effort; schema omits timestamp/category/warning fields from the approved contract.
- Current tests assert inclusion of `config/mod.toml`, which conflicts with the agreed default allowlist policy. Tests do not yet cover symlink/reparse escape, read errors, cancellation, comparison, or metadata privacy.
- Positive: SHA-256 streaming, scan limits, sorted file records, read/open failure handling, launcher source registration and Qt test registration are present.

### Verification
- GitHub source and CMake reads: completed.
- Qt test source registration: verified.
- Local configure/build and Qt test execution: not run.
- Actions runs endpoint: zero workflow runs.
- Combined status query for QA report commit: no status entries; not a passing CI result. Current PR #2 has no reported Actions workflow runs.
- Independent QA report committed as `aa223d77b9b7bd7ea675dfef34ddf90b517bad8b`.

### Next task
Correct Instance DNA scan scope to explicit approved roots and replace arbitrary metadata with a typed, privacy-filtered metadata adapter. Do not mark QQSYS-001 complete until cancellation/comparison gaps are addressed, the tests are executed, and the updated implementation receives another independent review.


## Session restore and implementation follow-up — 2026-12-18

### Live GitHub state at start of this follow-up
- Repository confirmed: `mexicanohair2/QQprisma`.
- Working branch: `feature/qqprisma-system-features`.
- Branch HEAD before this follow-up: `c1811598cf7cfb26b7595b54c7fc4dc457146059`.
- Comparison against `develop`: 50 commits ahead, 0 behind; `develop` remains the base at `ca9f06ffbd768a261913b4b8791a84550c901584`.
- Draft PR #2: open, unmerged; head matched the working branch; GitHub reported mergeable=true on the latest PR fetch.
- Bedrock PR #1: still separate, open Draft and unmerged. Latest observed Bedrock branch head: `cc962e742afdc78be90142e65352b12333fa05be`.
- No Bedrock source, branch or PR files were changed by this QQ Systems follow-up.

### Work completed in this follow-up
- Re-read the current source, test suite, QA report, PR metadata and both workstream states.
- Confirmed the earlier QA findings had since been addressed in the current source at source-review level: explicit artifact roots, typed Prism metadata, cancellation/task adapter, comparison, parser, structured warnings and Windows reparse-point detection are present.
- Improved canonical serialization so manually constructed manifests also serialize components and artifacts in deterministic order.
- Changed hashing to open the already-resolved canonical path, reducing exposure to a replaced symlink at the original entry path.
- Added a regression test for canonical serialization order.
- Clarified in the public header that the Task adapter must be submitted through Prism's task runner for background execution; calling `start()` directly runs on the caller thread.

### Files changed in this follow-up
- `launcher/qqsystems/InstanceDNA.cpp`
- `launcher/qqsystems/InstanceDNA.h`
- `tests/InstanceDNA_test.cpp`
- `docs/QQPRISMA_SYSTEM_FEATURES.md`
- `docs/PROJECT_CHECKPOINT.md`

### Verification and QA
- GitHub source reads and compare: completed.
- Qt test source registration in `tests/CMakeLists.txt`: verified.
- Launcher source registration in `launcher/CMakeLists.txt`: verified.
- Test cases present in source: 16 test slots.
- Local CMake configure/build: not run.
- Qt test executable: not run.
- GitHub Actions workflow runs for the working branch head: none returned.
- PR #2 reviews and inline review threads: none submitted.
- Independent QA status: **needs_review**. The committed QA report documents the earlier source baseline; the updated implementation still needs a fresh review and runtime/build validation.

### Remaining risks
- File-change detection is best-effort (canonical path, size and last-modified timestamp), not a stable file-handle identity check or atomic snapshot.
- Windows junction/reparse-point behavior is implemented defensively but has not been exercised on Windows.
- Filesystem enumeration/read-permission edge cases have not been tested on supported platforms.
- No UI integration, manifest history, export/import, restore or AI adapter exists.
- PR #2 remains Draft and must not be merged automatically.

### Next action
Run CMake configure/build and the focused Qt test target on a real build host or functioning CI runner; then obtain a fresh independent review of the current branch head. Keep PR #2 Draft until both checks are complete.


### Final checkpoint refresh — 2026-12-18
- Last observed working HEAD before this checkpoint commit: `7b36e47c6da70d93b2a8b1f6e00774ad1ccc6971`.
- Branch comparison: 57 commits ahead, 0 behind `develop`.
- Draft PR #2 points to the working branch head and remains open/unmerged. The latest PR fetch returned `mergeable=false`; do not infer mergeability from the branch compare alone. Recheck GitHub's PR mergeability after the next refresh.
- GitHub Actions workflow runs: 0 returned.
- The latest source contains 16 Qt test slots; source registration and test registration remain present.
- The final two implementation commits in this session add canonical warning ordering and its regression coverage.
- No tests/build were executed. Status remains `needs_review`.


## Autonomous orchestrator restore — 2026-12-18

### Project identity and scope
- Project: QQPrisma.
- Repository: `mexicanohair2/QQprisma`.
- Working/base branch: `develop`.
- Mission: Prism-based Minecraft Java Edition launcher for Windows.
- Bedrock is outside the current project scope. PR #1 remains a separate open Draft and was not modified.
- No other QQ project was accessed.

### Verified GitHub state
- `develop` HEAD: `ca9f06ffbd768a261913b4b8791a84550c901584`.
- `develop` remains unchanged during this session.
- QQ Systems branch: `feature/qqprisma-system-features`.
- Latest QQ Systems branch HEAD: `f72edbca3de1e0f7e1aa1e7784336c7d8cb5bc30`.
- Branch comparison: 59 commits ahead, 0 behind `develop`.
- PR #2: open, Draft, unmerged; latest GitHub PR metadata reports mergeable=true. No merge was performed.
- Source/security audit branch: `docs/source-security-audit-20261218`.
- PR #3: open, Draft, unmerged; one audit document, no code changes.
- PR #1: open, Draft, unmerged; Bedrock work is outside current scope and untouched.

### Work completed
- Revalidated repository identity, default branch, branch list, open PRs, current HEADs and repository permissions.
- Inspected PR #2 current implementation, test source and CMake registrations.
- Confirmed the current PR #2 implementation now has explicit artifact roots, typed Prism metadata, bounded SHA-256 streaming, cooperative cancellation, comparison, parser validation and Windows reparse-point checks. Earlier QA findings describing their absence were based on an older source baseline.
- Compared Prism API use against current `develop` headers and confirmed the referenced MinecraftInstance/PackProfile accessors exist.
- Replaced stale `docs/INSTANCE_DNA_QA_REVIEW.md` with a current static QA report. The refreshed report identifies a remaining P1: the service accepts caller-supplied artifact roots and does not itself bind each category to its expected Prism directory. It also records unverified Windows runtime and task-runner integration.
- Committed the QA refresh as `f72edbca3de1e0f7e1aa1e7784336c7d8cb5bc30`.

### Files changed in this session
- `docs/INSTANCE_DNA_QA_REVIEW.md` — refreshed current-HEAD static review.
- `docs/PROJECT_CHECKPOINT.md` — this checkpoint.

### Verification
- GitHub repository/branch/PR reads: completed.
- Current PR #2 source and test static review: completed.
- Prism API header cross-check: completed.
- CMake source/test registration: verified in PR branch.
- Qt tests: not executed.
- CMake configure/build: not executed.
- GitHub Actions workflow runs for PR #2 head: none returned.
- Windows runtime/reparse-point validation: not executed.
- Dynamic independent QA: not completed.
- No changes were made to `develop`, production, secrets, or other branches.

### Current risks and next task
1. P1: enforce category-to-approved-directory mapping inside the Instance DNA service, not only in the trusted request builder; add a negative test that attempts to label `config/` as Mods.
2. Run CMake configure/build and Qt tests on a real Windows build host or functioning CI runner.
3. Add Windows junction/reparse-point runtime coverage and a task-runner integration test.
4. Re-review the resulting commit and update PR #2 status. Keep it Draft and do not merge without explicit user approval.
5. Continue the source audit backlog in PR #3 separately; exact 16x Launcher repository remains unidentified.


## Orchestrator restore + Instance DNA P1 remediation — 2026-12-18 (authoritative latest checkpoint)

### Project passport
- Project: QQPrisma.
- Repository: `mexicanohair2/QQprisma`.
- Base/development branch: `develop`.
- Active workstream: QQ Systems / Instance DNA.
- Mission: Prism-based Minecraft Java Edition launcher.
- Scope restriction: Bedrock is not part of this workstream. No Bedrock source, branch, or PR was modified.
- No other QQ repository was accessed.

### Restore findings and correction of stale checkpoint data
- Live `develop` HEAD: `ca9f06ffbd768a261913b4b8791a84550c901584`.
- Live QQ Systems branch: `feature/qqprisma-system-features`.
- Before this remediation, live QQ Systems branch HEAD was `f40b1ef322d2e28469c8cb52b6bc9019fe876933` (60 commits ahead, 0 behind `develop`).
- The previous checkpoint section incorrectly recorded `f72edbca3de1e0f7e1aa1e7784336c7d8cb5bc30` as latest branch HEAD and incorrectly described the branch as 59 commits ahead. The branch/PR live metadata takes precedence over that stale entry.
- PR #2 is open, Draft, unmerged. Its head tracks the QQ Systems branch. No merge was performed.
- PR #3 is open, Draft, unmerged, and remains the source/security audit workstream.
- PR #1 is the separate Bedrock workstream and remains untouched.
- No GitHub Actions workflow runs or commit status checks were returned for the reviewed PR #2 commits. A missing workflow run is not a passing CI result.

### Task executed: QQSYS-001 / P1 category-to-directory enforcement
Problem: public `InstanceDNARequest.artifactRoots` allowed a caller to label an arbitrary in-instance directory (for example `config/`) as Mods. Canonical containment alone did not enforce category identity.

Implementation committed on `feature/qqprisma-system-features`:
- Added service-side derivation of the approved path for each artifact category.
- `JarMods` is bound to `instanceRoot/jarmods`.
- Mods, resource packs, shader packs and texture packs are bound to Prism's active game root, applying the same `minecraft` versus `.minecraft` selection rule as `MinecraftInstance::gameRoot()`.
- Rejects roots that do not exactly match the approved Prism directory before scanning.
- Rejects duplicate category entries.
- Preserved existing canonical containment and symlink/reparse-point checks.
- Updated the public API comment to describe service-enforced category mapping.

### Files changed
- `launcher/qqsystems/InstanceDNA.cpp`
- `launcher/qqsystems/InstanceDNA.h`
- `tests/InstanceDNA_test.cpp`
- `docs/INSTANCE_DNA_QA_REVIEW.md`
- `docs/PROJECT_CHECKPOINT.md`

### Regression coverage authored
- `rejectsCategoryRelabelingOfConfigDirectory()`
- `acceptsPrismDotMinecraftGameRootWhenItIsActive()`
- Existing fixtures now use Prism's `minecraft/mods` game-root layout.
- Updated deterministic relative-path expectations accordingly.
- The Qt test file currently contains 18 test slots. These tests are authored, not executed.

### Current source review
- Compared the derived paths against current `develop` implementations of `MinecraftInstance::gameRoot()`, `jarModsDir()`, `modsRoot()`, `resourcePacksDir()`, `shaderPacksDir()`, and `texturePacksDir()`.
- Re-read the modified source and test files from GitHub after commit.
- Static review indicates the previously identified P1 category/root confusion is addressed.
- QA report updated to state that the P1 is addressed in source but remains pending execution.

### Verification
- GitHub repository/branch/PR restore: completed.
- Static code review and Prism accessor cross-check: completed.
- Test source and CMake registration: verified.
- CMake configure/build: not run (no build host exposed in this session).
- Qt test execution: not run.
- Windows junction/reparse-point runtime validation: not run.
- GitHub Actions workflow runs: none returned.
- Independent dynamic QA: `needs_review`.
- No changes to `develop`, production, secrets, or Bedrock workstream.

### Next task
1. Obtain a real Windows build/CI environment and run CMake configure/build plus the focused `InstanceDNA` Qt tests.
2. Add/execute Windows junction and directory reparse-point runtime coverage.
3. Exercise `InstanceDNATask` through Prism's real task runner, not only direct synchronous `start()`.
4. Re-run independent QA against the then-current PR head.
5. Keep PR #2 Draft and unmerged until these checks pass and the user explicitly authorizes any merge.


## Orchestrator continuation — Windows junction test authored (2026-12-18)

### Live state before this checkpoint update
- Repository: `mexicanohair2/QQprisma`.
- Base `develop`: `ca9f06ffbd768a261913b4b8791a84550c901584`.
- Working branch: `feature/qqprisma-system-features`.
- Latest observed branch head before checkpoint write: `e3a0d4288d38c03c6c131badda9b7f07826f24fc`.
- Comparison: 69 commits ahead, 0 behind `develop`.
- PR #2: open, Draft, unmerged; head follows the working branch.
- Actions workflow runs for the working branch: 0.
- No workflow-dispatch action is exposed by the current GitHub connector. Fetching the workflow definition by API filename returned 404, although the workflow source file is readable from the branch.

### Work completed
- Added Windows-only Qt regression test `omitsWindowsDirectoryJunctionsAndRecordsWarning()` to `tests/InstanceDNA_test.cpp`.
- The test creates a real directory junction using `cmd.exe /C mklink /J`, with its target outside the instance root.
- It asserts that the junction target's file is excluded from the manifest and that `filesystem-link-omitted` is reported.
- Kept the existing non-Windows symlink test under `#ifndef Q_OS_WIN`; Windows junction test is under the corresponding `#else`.
- Corrected and re-read the C++ command-string escaping after the initial write.
- Updated `docs/INSTANCE_DNA_QA_REVIEW.md` to record the test and explicitly retain runtime `needs_review`.

### Commits
- Windows junction test and quoting correction: `fcd4f303a580d1c063567df08274b35637a252c4`.
- QA report follow-up: `e3a0d4288d38c03c6c131badda9b7f07826f24fc`.
- This checkpoint update is a subsequent commit; verify its resulting SHA from GitHub after write.

### Files changed in this continuation
- `tests/InstanceDNA_test.cpp`
- `docs/INSTANCE_DNA_QA_REVIEW.md`
- `docs/PROJECT_CHECKPOINT.md`

### Verification
- Re-read the modified test from GitHub after the final test commit.
- Confirmed `QProcess` is included only on Windows and the junction test is guarded by `Q_OS_WIN`.
- Confirmed the source-level command is `mklink /J "%1" "%2"`.
- CMake configure/build: not run.
- Qt tests: not run.
- Windows junction test: authored, not executed.
- Prism task-runner integration: not tested; existing task test still calls `start()` directly.
- Actions runs: none; no passing CI claim.
- Independent dynamic QA: `needs_review`.

### Active task
- `QQSYS-001` — Instance DNA safety and runtime verification.
- Status: `needs_review`.
- P1 category-to-directory enforcement is addressed in source and has a regression test.
- Windows junction regression source coverage is now authored.
- Remaining acceptance criteria: real Windows build and Qt test run; runtime confirmation of junction/reparse-point test; integration through Prism's actual task runner; fresh independent review of the final tested commit.

### Next action
1. Obtain a real Windows Actions run from the GitHub UI or another authorized Windows runner.
2. Run CMake configure/build and the focused `InstanceDNA` Qt test (then the complete Qt test suite).
3. Confirm the new junction test passes on Windows.
4. Identify and test Prism's actual task submission API before wiring this service into UI.
5. Update this checkpoint and QA report with actual logs/results. Keep PR #2 Draft and unmerged.
