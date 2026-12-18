# QQPrisma Runtime Java Runtime Fallback Checkpoint

**Date:** 2026-12-18
**Repository:** mexicanohair2/QQprisma
**Base branch:** develop
**Base SHA:** ca9f06ffbd768a261913b4b8791a84550c901584
**Feature branch:** runtime/java-runtime-fallback-20261218
**Implementation commit:** 88dcefcd0122cc2c6af98e73f29dc29095dccdea
**Implementation branch head:** d4c2d65b6ae3e9723edd2c214ee3bbc9f495c8d3
**Latest source change:** 272f220500a92c7fb221fe47cfbd958ac2b21dca
**Status:** needs_review

## Problem

The Java runtime download task in `AutoInstallJava::downloadJava()` had two handlers connected to the same `Task::failed` signal:

1. The first handler deleted the incomplete runtime directory and called `AutoInstallJava::emitFailed(reason)`.
2. The second handler called `tryNextMajorJava()` to try the next compatible Java major.

The base `Task::emitFailed()` changes the parent task state to `Failed` before emitting its `failed` signal. Therefore, when the second callback ran, `tryNextMajorJava()` observed `!isRunning()` and returned. The intended fallback was unreachable after a runtime download/installation failure.

## Change

The runtime task's failure handler now:

- removes the failed/incomplete runtime directory;
- emits a fixed warning that the next compatible Java version will be tried;
- calls `tryNextMajorJava()` while the parent AutoInstallJava task is still running.

The redundant second failure connection was removed. Existing successful-install, abort cleanup, metadata-load fallback and final default-Java behavior were left unchanged.

## Changed files

- `launcher/minecraft/launch/AutoInstallJava.cpp`
- `docs/architecture/runtime/JAVA_RUNTIME_FALLBACK_CHECKPOINT.md`

## Verification

- Fetched the modified source back from GitHub at the current feature branch head.
- Confirmed the failure handler performs cleanup, emits the fallback warning and calls `tryNextMajorJava()`.
- Confirmed the redundant direct failure connection in the runtime-download block is absent.
- Confirmed `tryNextMajorJava()` retains its running-state guard and increments the compatible-major index.
- Inspected `launcher/tasks/Task.cpp`: `Task::emitFailed()` sets `State::Failed` before emitting `failed`, confirming why the former handler order prevented fallback.
- Historical GitHub compare before the latest follow-up: 5 commits ahead, 0 behind; the current compare is recorded below.
- Current `develop` is confirmed at `ca9f06ffbd768a261913b4b8791a84550c901584`.
- At that earlier checkpoint, GitHub Actions lookup for `7a07df5678710558ef540fdc474ab86b57ac99c7` returned zero workflow runs.
- No CMake configure, compilation, CTest, Java metadata integration test or Windows runtime test was run.

## Regression-test investigation (2026-12-18)

The current `tests/CMakeLists.txt` builds the registered Qt tests through the shared `LauncherTests` target. It currently registers `Task_test.cpp` and `JavaVersion_test.cpp`, but no AutoInstallJava regression test.

The current AutoInstallJava implementation directly obtains application settings, Java metadata, the Minecraft instance/profile and concrete download tasks through global/application objects. Its header has no dependency-injection seam for substituting a deterministic metadata source or child download task. A reliable test for the fallback sequence therefore needs either a narrow test seam or a higher-level fixture capable of controlling those dependencies.

The test source list and registration in `tests/CMakeLists.txt` are shared test-integration ownership, not Runtime-owned. No change was made to that file, and no unregistered test file was added. Runtime regression coverage is consequently **blocked pending Architect coordination** for an approved test seam and test registration.

Required cases once the integration boundary is approved:
1. A failed runtime download/install advances to the next compatible Java major without failing the parent task first.
2. The incomplete runtime directory is removed before fallback.
3. Cancellation cleans up without incorrectly starting the next Java version.
4. Exhaustion of compatible versions ends through the documented default-Java fallback.
5. The parent task never emits failure before a retry that is still available.

## Unsupported Java download metadata follow-up (2026-12-18)

A second failure path was confirmed in the current develop implementation and corrected on this feature branch.

- Java::parseDownloadType() maps any value other than manifest or archive (including a missing value) to DownloadType::Unknown.
- The former Unknown switch arm unconditionally deleted finalPath and failed the launch step.
- During automatic updates, this could remove an already-installed runtime when provider metadata changed to an unsupported or malformed download type.
- Outside an update, one unsupported runtime candidate should not prevent trying later compatible Java majors.

The updated branch behavior:
1. Emits a fixed warning without logging provider-controlled metadata.
2. During an update, if the existing Java executable is present, preserves it and selects that exact executable path through setJavaPath(existingJavaPath). An incomplete directory without the executable is not treated as a valid installed runtime.
3. Otherwise, skips the unusable candidate and calls tryNextMajorJava().
4. Does not delete the runtime directory in the Unknown case.

This is a source-level correction. No test currently exercises this branch.
Follow-up hardening: the update-preservation check verifies the actual Java executable under the existing runtime's bin directory, not merely the runtime directory. This avoids treating an incomplete directory as a usable installation.
 The existing regression-test blocker remains: Qt test source registration is centralized in shared tests/CMakeLists.txt, and AutoInstallJava has no injectable metadata/download seam. No shared CMake file was changed.

## Fresh repository restore (2026-12-18)

- Repository default branch: develop.
- develop SHA: ca9f06ffbd768a261913b4b8791a84550c901584.
- PR #10 remains open and Draft; latest inspected head before the follow-up was 58721ead367c5b78af3f48d02177e01653adf4ee, mergeable reported true.
- GitHub Actions workflow-runs collection returned zero runs at restore time.
- The repository currently has 12 open Draft PRs; no PR was merged or closed during this session.
- No build, CTest, Java metadata integration test, or Windows runtime test was run.
## Risks and limitations

- The change is source-level verified only; runtime behavior still requires Windows MSVC build and focused tests.
- The final behavior when all compatible Java downloads fail remains the existing fallback to the default Java path with warnings; this PR does not redefine that policy.
- This does not audit or change loader installer-specific Java requirements.
- No shared API, CMake/test registration, `develop`, `main`, Bedrock or other project area was changed.
- PR #10 has one COMMENTED review, not an independent approval. Current GitHub PR metadata reports `mergeable: true`; no CI runs are associated with the latest head. Keep it Draft and unmerged.

## Next action

Coordinate with Architect on the smallest test seam and registration boundary for AutoInstallJava regression coverage. After approval, add focused tests and obtain Windows MSVC build/CTest evidence. Keep Draft and unmerged pending those checks and independent review.

## Final restore after source verification (2026-12-18)

- Source commit: 137453309793b66c6ee0775f24db20ae2a2bbe38; checkpoint commit before this final note: 5bfdb4243454ab1bc86148c23f0ba1aec1507684.
- At that pre-note branch tip, compare against develop reported 11 commits ahead / 0 behind and exactly the same two changed paths.
- PR #10 remained Draft and unmerged; latest metadata reported mergeable false. No reason for this value was established.
- Workflow runs for the exact pre-note head returned zero.
- Source was fetched back and confirmed: Unknown metadata does not delete the runtime; update preservation requires the Java executable; runtime task failure cleans the incomplete candidate before retrying.
- No compile, CTest, live download, cancellation, or Windows execution was performed.

## Exact-path preservation hardening (2026-12-18)

The unsupported-metadata update path now passes the exact validated executable path to setJavaPath(). It no longer recomputes the path from compatibleJavaName, avoiding a possible mismatch between the metadata runtime directory name and the pack-profile alias.

## Regression test architecture findings

- Existing Qt tests are consolidated in tests/CMakeLists.txt through TEST_SOURCES, create_test_sourcelist(), and the LauncherTests executable.
- Task_test.cpp demonstrates test-only Task subclasses and asynchronous completion assertions; JavaVersion_test.cpp demonstrates the QtTest data-driven style.
- AutoInstallJava currently depends directly on APPLICATION, MinecraftInstance, PackProfile, the metadata index, filesystem paths, and concrete download task constructors. There is no injectable metadata/download seam or isolated fallback policy unit.
- A meaningful regression test therefore requires either an Architect-approved narrow seam/refactor or a coordinated integration fixture. A detached test file that is not registered would not be executable and is not being presented as coverage.
- Architect owns tests/CMakeLists.txt registration under the shared contract. No shared CMake file was modified.
- Runtime test proposal: inject a small download-task factory and metadata candidate provider (or extract a pure fallback decision/state helper), then test failed candidate cleanup, retry while parent remains Running, abort cleanup, exhaustion, and preservation of an existing executable on Unknown metadata.


## Final session audit snapshot (2026-12-18)

- Source implementation commit: 272f220500a92c7fb221fe47cfbd958ac2b21dca.
- Checkpoint update commit before this snapshot: 203f15006638b09212f063caa60991f4ee77440a.
- PR #10 current HEAD at this snapshot: 203f15006638b09212f063caa60991f4ee77440a; Draft=true; merged=false; mergeable=false.
- Compare against develop: 14 ahead / 0 behind; exactly two changed files: AutoInstallJava.cpp and this checkpoint.
- The repository contains .github/workflows/build.yml with a pull_request trigger and a Windows MSVC/MinGW build matrix. The exact PR head currently has zero workflow runs. This indicates missing execution evidence, not proof that the workflow is disabled.
- PR #10 review history currently contains one COMMENTED review by the repository owner, not an independent approval.
- Source verification confirms Unknown metadata preserves only an existing executable at the exact candidate path; otherwise it retries the next compatible major. Child task failure removes the incomplete candidate before retry.
- The Qt regression test remains blocked on a narrow injectable seam/refactor and Architect-owned shared test registration. No detached, unregistered test was added.
- No merge, production change, shared CMake edit, build, CTest, or live runtime test was performed.
