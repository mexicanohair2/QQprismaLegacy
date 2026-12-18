# QQPrisma Runtime — Java Runtime Fallback Checkpoint

**Snapshot date:** 2026-12-18
**Project:** QQPrisma
**Repository:** mexicanohair2/QQprisma
**Base branch / SHA:** develop / ca9f06ffbd768a261913b4b8791a84550c901584
**Feature branch:** runtime/java-runtime-fallback-20261218
**Current PR:** #10 — https://github.com/mexicanohair2/QQprisma/pull/10
**Current branch HEAD at this checkpoint refresh:** c87a7ef0d063313a336e92bca41b9a49b7cc0f08
**Status:** needs_review; PR remains Draft and unmerged

## Scope

Runtime-owned Java runtime selection and fallback in `launcher/minecraft/launch/AutoInstallJava.cpp`. No shared API, CMake/test registration, `develop`, `main`, production, Bedrock or other workstream files are changed.

## Confirmed original defect

The runtime download task had two handlers connected to the same `Task::failed` signal. The first removed the incomplete runtime and called the parent `AutoInstallJava::emitFailed(reason)`. `Task::emitFailed()` changes the parent task state to Failed before emitting its failure signal. The second callback then called `tryNextMajorJava()`, whose running-state guard returned. The intended fallback was unreachable.

## Current implementation

The child runtime task failure handler now:
1. Removes the failed/incomplete candidate runtime directory.
2. Emits a fixed warning without forwarding provider-controlled failure text.
3. Calls `tryNextMajorJava()` while the parent step remains Running.

The redundant second `Task::failed` connection was removed.

The `Java::DownloadType::Unknown` branch now:
1. Emits a fixed unsupported-metadata warning.
2. If this is an automatic update and the exact candidate Java executable already exists at `finalPath/bin/JavaUtils::javaExecutable`, selects that executable through `setJavaPath(existingJavaPath)` and preserves the installation.
3. Otherwise skips the unsupported candidate and tries the next compatible Java major.
4. Does not delete the candidate directory in the Unknown branch.

This exact-path check avoids treating a partial directory as a valid installation and avoids reconstructing the path from the pack-profile alias.

## Changed paths

- `launcher/minecraft/launch/AutoInstallJava.cpp`
- `docs/architecture/runtime/JAVA_RUNTIME_FALLBACK_CHECKPOINT.md`

The latest branch comparison reports 15 commits ahead of `develop`, 0 behind, and exactly these two changed paths.

## Regression-test investigation

The current `tests/CMakeLists.txt` registers Qt tests through the shared `LauncherTests` target and `TEST_SOURCES`. It includes `Task_test.cpp` and `JavaVersion_test.cpp`, but no AutoInstallJava regression test.

`AutoInstallJava` currently obtains application settings, metadata, instance/profile objects and concrete download tasks directly. Its header has no narrow injection seam for a deterministic metadata provider or child-task factory. A reliable test therefore needs an approved seam/refactor or a coordinated higher-level fixture.

The Master Architect owns shared test/CMake registration under the functional contract. No shared CMake file was changed and no unregistered test file was added.

Required regression cases:
- failed runtime download/install advances to the next compatible major while the parent remains Running;
- incomplete candidate directory is removed before retry;
- abort cleans up without starting another candidate;
- exhaustion reaches the documented default-Java fallback;
- Unknown metadata preserves a valid existing executable during update;
- Unknown metadata without an existing executable skips to the next candidate.

**Status:** blocked pending Architect coordination for the seam and shared test-registration boundary.

## Current verification snapshot

- Current PR #10 HEAD: `c87a7ef0d063313a336e92bca41b9a49b7cc0f08`.
- PR #10: open, Draft, unmerged; GitHub currently reports `mergeable: true`.
- Compare: 15 ahead / 0 behind; two changed paths.
- `.github/workflows/build.yml` has a `pull_request` trigger and includes Windows MinGW and Windows MSVC build matrix jobs.
- Actions API lookup for this exact PR head returned zero workflow runs. This is missing execution evidence, not proof the workflow is disabled.
- Review history contains one `COMMENTED` review by the repository owner; it is not an independent approval.
- Source re-fetched from the current branch confirms the Unknown-metadata preservation/retry logic and the child-task cleanup → retry sequence.
- `Task.cpp` re-fetched from `develop` confirms `emitFailed()` sets Failed before emitting `failed`.
- No CMake configure, compilation, CTest, simulated download failure, cancellation test, live Java download or Windows runtime execution was run.

## Risks and next action

- Runtime behavior remains source-level verified only.
- Regression tests require Architect coordination; do not modify shared `tests/CMakeLists.txt` independently.
- Keep PR #10 Draft and unmerged until focused tests, Windows CI evidence and independent review are available.
- Next action: obtain an Architect-approved test seam and single-owner test registration plan, then add deterministic regression coverage.

## Restore after checkpoint consolidation (2026-12-18)

- The checkpoint consolidation commit was `880482226e38d028a581ef70591dd95074fb7a1a`. The subsequent status-note commit is `a27520913c67db9885cca2e10acdc746ecf57a37`; this is the current branch head.
- PR #10 remains open, Draft and unmerged. Latest direct GitHub PR REST metadata reports `mergeable: true` and `mergeable_state: clean`; the compare API reports 16 ahead / 0 behind, so the reason for the mergeable value is not established.
- The compare still contains exactly the two intended paths listed above.
- GitHub Actions lookup for exact head `880482226e38d028a581ef70591dd95074fb7a1a` returned zero workflow runs.
- The checkpoint was fetched back and its contents verified. Runtime source was unchanged by the documentation consolidation.
- No build, CTest, live Java download, cancellation test or Windows execution was run.

## Newly confirmed P1 risk — failed automatic update can remove the prior runtime (2026-12-18)

A follow-up source inspection found a separate data-preservation risk in the existing update path:

- When `m_shouldCheckForUpdate` is true and the Java candidate already exists, `downloadJava()` still passes the existing `finalPath` directly to `ManifestDownloadTask` or `ArchiveDownloadTask`.
- `ManifestDownloadTask::downloadJava()` creates/writes files directly under `m_final_path`; it does not stage the replacement in a separate directory.
- `ArchiveDownloadTask::extractJava()` creates an `ExtractZipTask` targeting the same `m_final_path`.
- The new/updated `AutoInstallJava` child-task failure handler unconditionally invokes `deletePath()`, which recursively deletes that same `finalPath`.

Therefore, if an automatic update fails after an existing installation was present, cleanup can remove the previously installed runtime as well as the incomplete update. This is not a hypothetical directory-existence issue: the current code path passes the existing candidate directory to the download/extraction tasks and deletes it on failure.

**Disposition:** P1 follow-up; not changed in this PR. Simply skipping cleanup is not a safe fix because ManifestDownloadTask and ArchiveDownloadTask write into the existing directory and may leave partially overwritten/corrupt files. A correct fix needs a staged update plus safe promotion/rollback (or an Architect-approved transaction primitive). The functional contract assigns filesystem transaction primitives and OperationPlan/Journal ownership to Architect. Runtime must coordinate before changing that shared boundary.

Required future tests:
1. Existing runtime remains byte-for-byte usable after manifest download failure.
2. Existing runtime remains usable after archive download or extraction failure.
3. Successful staged update promotes the new runtime and retires the old copy only after validation.
4. Abort during download/extraction restores or retains the prior runtime.
5. Failure during promotion rolls back without losing either the old runtime or recovery data.

This risk means PR #10's current cleanup behavior is only safe for a newly created candidate directory, not yet proven safe for an in-place automatic update. Keep PR Draft and do not treat fallback as release-ready until this is addressed.


## Autonomous restore and coordination — 2026-12-18 21:50 UTC+03

- Revalidated repository identity: `mexicanohair2/QQprisma`; default/work branch `develop` remains `ca9f06ffbd768a261913b4b8791a84550c901584`.
- PR #10 source head before this checkpoint update: `0510c57a756e38dce0756ffb02b766cff9886415`; open, Draft, unmerged; GitHub reports mergeable true. Compare to develop: 20 ahead / 0 behind; exactly two paths remain in scope (this checkpoint and `launcher/minecraft/launch/AutoInstallJava.cpp`).
- Exact-head GitHub Actions lookup for `0510c57a756e38dce0756ffb02b766cff9886415` returned zero pull_request workflow runs. No build, CTest, Java integration or Windows runtime evidence is available.
- Current source re-fetch confirms the unresolved P1 issue remains: manifest/archive tasks still receive the existing `finalPath`, and the failure callback still deletes that path. No code change was made to disguise this risk.
- Runtime Engineer reviewed contract v0.2 on Architect PR #4 and posted acknowledgement/coordination request: https://github.com/mexicanohair2/QQprisma/pull/4#issuecomment-7850216353. Requested an approved staged-replacement/OperationPlan/Journal API, deterministic AutoInstallJava test seam and single-owner test registration, plus SecretStore integration ownership/API details.
- **Next action:** wait for Architect's explicit API/ownership response before implementing staged Java replacement or touching shared tests/CMake. Continue only independent Runtime-owned work in the meantime.
- This checkpoint update changes documentation only; it does not alter runtime source, shared APIs, CMake, `develop`, `main` or production.


## Runtime restore and SecretStore integration review — 2026-12-18 22:15 UTC+03

### Live repository snapshot

- Repository: `mexicanohair2/QQprisma`; default branch: `develop`; observed develop SHA: `ca9f06ffbd768a261913b4b8791a84550c901584`.
- Runtime PRs remain open Draft / unmerged:
  - #8 OAuth redaction + PKCE: `5dae916099826979de548e97a5cc36065827a04d`, 25 ahead / 0 behind.
  - #9 Java Checker environment redaction: `3c3e894db48969a83e021cfdccb58c233cfeab07`, 3 ahead / 0 behind.
  - #10 Java fallback: `00c4f4c6708f9b8b183f61523ba1bd5548212b38`, 22 ahead / 0 behind.
  - #11 loader Java compatibility audit: `0a8ca916b475075bf9d6949a7b36a850c91e9821`, 2 ahead / 0 behind.
- Exact-head GitHub Actions `pull_request` workflow lookups for all four Runtime PR heads returned zero runs. No build, CTest, MSVC, live OAuth, Java runtime or Windows execution is evidenced.

### Architect SecretStore branch discovered

- Architect PR #14 is open Draft / unmerged, head `c0e56ba8a160138c7279513c17c0f158ba9502c7`, 12 ahead / 0 behind.
- Current PR #14 branch includes `launcher/security/SecretStore.h`, `WindowsDPAPISecretStore.h/.cpp`, `tests/SecretStore_test.cpp`, launcher/test CMake source registration, and conditional `Crypt32` linkage.
- Re-fetched PR #14 CMake confirms `target_link_libraries(Launcher_logic PRIVATE Crypt32)` under `if(WIN32)`. A prior Runtime comment incorrectly described this as missing based on the `develop` baseline; a correction was posted on PR #14. Do not retain the old observation as an open finding.
- Runtime posted integration questions on PR #14: canonical PathPolicy-approved storage directory, payload schema ownership, and safe legacy account migration/rollback policy. The primitive does not yet include AccountData/MinecraftAccount/AccountList integration.
- Runtime's initial contract acknowledgement and ownership request remain posted on PR #4. No Architect response to the staged Java replacement / test seam / SecretStore integration questions was present in the latest comment snapshot.
- PR #14 is Architect-owned. Runtime has not modified its branch or shared CMake files.

### Runtime disposition

- P1 Java in-place update data-loss risk remains unresolved. Do not implement cleanup-only behavior or a parallel transaction primitive.
- Microsoft account persistence remains blocked until the SecretStore storage path, opaque payload format, and migration/rollback contract are confirmed. No plaintext fallback is permitted.
- No Runtime source changes were made in this restore batch. This checkpoint is documentation-only and does not change `develop`, `main`, production, or Architect-owned files.
- Next action: continue Runtime static QA and wait for explicit Architect contract answers before account migration or staged Java replacement implementation.


## Account persistence trace and final batch checkpoint — 2026-12-18 22:30 UTC+03

- Runtime traced the existing account serialization path on develop: AccountData::saveState() writes persistent token records msa, utoken, xrp-mc, and ygg; each may contain token, refresh_token, and extra, while iat / exp are metadata. MinecraftAccount::saveToJson() delegates to this state serializer. AccountList::saveList() writes the full account array to accounts.json through QSaveFile, but token values remain plaintext. Loading flows through AccountList::loadList(), loadV3(), and AccountData::resumeStateFromV3().
- Runtime posted this source trace and migration requirements to Architect PR #14: https://github.com/mexicanohair2/QQprisma/pull/14#issuecomment-7851196198. The extra maps still require a sensitivity classification; all persistent token records must be considered together. No account source changes were made.
- Latest Runtime branch heads after static re-check documentation commits:
  - PR #8: 10009b201d11a7aec18bb26bb3ef121f82c8c695, 26 ahead / 0 behind.
  - PR #9: 959c071c5fdd9408703d41b107bb369dfb96b87f, 4 ahead / 0 behind.
  - PR #10: 4c7a274ebae61f303e8c4f4af07ced79dc1de6b9, 23 ahead / 0 behind.
  - PR #11: 0a8ca916b475075bf9d6949a7b36a850c91e9821, 2 ahead / 0 behind.
- Exact-head pull_request Actions lookup for all four Runtime branches returned zero workflow runs.
- MinecraftTarget parser was re-inspected. It intentionally mirrors Minecraft's permissive address parsing (source comment explicitly states this); no behavior change was made without a product-level validation contract.
- No Runtime C++ source changed in this batch. The only changes were checkpoint documentation and GitHub coordination comments. Build/CTest/Windows runtime verification remains unavailable.
