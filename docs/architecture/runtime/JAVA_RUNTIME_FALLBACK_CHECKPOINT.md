# QQPrisma Runtime Java Runtime Fallback Checkpoint

**Date:** 2026-12-18
**Repository:** mexicanohair2/QQprisma
**Base branch:** develop
**Base SHA:** ca9f06ffbd768a261913b4b8791a84550c901584
**Feature branch:** runtime/java-runtime-fallback-20261218
**Implementation commit:** 88dcefcd0122cc2c6af98e73f29dc29095dccdea
**Checkpoint commit:** d9814a47cd1a344205c568a114dcbe933bee30fc
**Final branch head (before this checkpoint refresh):** e40880ea345796de18767d900123f5f354ec4d0b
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

- Fetched the modified source back from GitHub at the feature branch head.
- Confirmed the failure handler performs cleanup, emits the fallback warning and calls `tryNextMajorJava()`.
- Confirmed the redundant direct failure connection in the runtime-download block is absent.
- Confirmed `tryNextMajorJava()` retains its running-state guard and increments the compatible-major index.
- Inspected `launcher/tasks/Task.cpp`: `Task::emitFailed()` sets `State::Failed` before emitting `failed`, confirming why the former handler order prevented fallback.
- GitHub compare against `develop` before the checkpoint refresh: two commits ahead, zero behind; exactly two changed paths (this checkpoint and `AutoInstallJava.cpp`).
- No CMake configure, compilation, CTest, Java metadata integration test or Windows runtime test was run.

## Risks and limitations

- The change is source-level verified only; runtime behavior still requires Windows MSVC build and focused tests.
- The final behavior when all compatible Java downloads fail remains the existing fallback to the default Java path with warnings; this PR does not redefine that policy.
- This does not audit or change loader installer-specific Java requirements.
- No shared API, CMake/test registration, `develop`, `main`, Bedrock or other project area was changed.

## Next action

Independent review, add or extend focused Qt coverage for failed runtime download followed by the next compatible major, then run Windows MSVC build and CTest. Keep Draft and unmerged pending those checks.
