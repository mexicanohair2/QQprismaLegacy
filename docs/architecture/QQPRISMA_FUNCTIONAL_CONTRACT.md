# QQPrisma Functional Contract

**Version:** 0.2 (Master-approved architecture direction; implementation pending)  
**Date:** 2026-12-18  
**Repository:** mexicanohair2/QQprisma  
**Base:** develop at ca9f06ffbd768a261913b4b8791a84550c901584  
**Target:** Windows first; Minecraft Java Edition only

## 1. Purpose and authority

This document defines cross-module boundaries for QQPrisma functional work. It is the integration authority for the Runtime Engineer and Content & Lifecycle Engineer.

Before implementing an integration, each engineer must:
1. Read this contract and the current functional matrix.
2. Confirm the target API against current develop.
3. Declare the files/modules they intend to change.
4. Avoid changing another workstream's owned files.
5. Propose contract changes before changing shared models or public APIs.

The contract is compatible with Prism C++/Qt task and model infrastructure. It does not introduce Rust/Tauri/React services or duplicate Prism's instance, version, account, download or task managers.

## 2. Product boundaries

- Supported game: Minecraft Java Edition only.
- First platform: Windows.
- Core stack: C++ / Qt 6 / CMake. Current baseline sets C++23 although the product brief says C++20; architect must resolve this explicitly before changing the standard.
- Prism Core remains the launcher foundation.
- Bedrock is excluded. No Bedrock service, UI, detection, activation, packaging or tests are part of this contract.
- AI or diagnostic helpers may interpret data but do not own correctness, security decisions or unrestricted filesystem access.

## 3. Ownership and module boundaries

### Runtime Engineer — exclusive functional ownership

- Minecraft version metadata and installation.
- Fabric, Forge, NeoForge and Quilt installation.
- Java discovery, validation, download and selection.
- JVM arguments and runtime launch configuration.
- Instance runtime lifecycle, launch, stop and process tracking.
- Microsoft/offline account flow and account-to-instance selection.
- File integrity and repair of game/runtime files.

Runtime Engineer may consume content manifests and lifecycle APIs but must not implement Modrinth/CurseForge catalogue logic, mod dependency resolution, backup catalogues or migration workflows.

### Content & Lifecycle Engineer — exclusive functional ownership

- Modrinth and CurseForge/Flame provider integration.
- Mod search, metadata, file selection and download planning.
- Mod dependencies, conflicts, batch updates and rollback.
- Mod sets and modpack import/export.
- External launcher migration.
- Instance/world backups and restore.
- World/configuration lifecycle.
- Log/crash diagnostics and per-run history, with Runtime Engineer providing lifecycle events.

Content Engineer may consume instance/version/account/runtime interfaces but must not implement a second Java manager, account manager, launch controller or version installer.

### Master Architect — exclusive ownership

- Shared API and model definitions.
- Cross-module contracts, error taxonomy and operation state model.
- Filesystem safety primitives and transaction conventions.
- Security policy and secret-storage abstraction.
- Shared CMake/test integration coordination.
- Integration, system testing, documentation and architecture decisions.
- Conflict resolution where two workstreams require the same file.

No engineer may independently redefine shared enums, public structs, event semantics, path policy or persistence formats.

## 4. Existing Prism foundations to reuse

| Concern | Existing foundation | Contract rule |
|---|---|---|
| Async operations | Task, SequentialTask, ConcurrentTask, Qt signals | Extend/reuse; do not create a parallel task manager. |
| Instance state | BaseInstance, MinecraftInstance, InstanceList | One canonical instance identity and path resolver. |
| Version/component state | BaseVersionList, PackProfile, Component, ComponentUpdateTask | Reuse Prism metadata and loader components. |
| Java | JavaInstallList, JavaChecker, JavaInstall | One Java runtime catalogue and validator. |
| Authentication | MinecraftAccount, AccountList, AccountData, AuthFlow | One account domain model; replace persistence boundary for protected secrets. |
| Launch | LaunchController, LaunchTask, launch steps, LoggedProcess | One process/session lifecycle and event source. |
| Content providers | ModPlatform, ModIndex, Modrinth/Flame APIs | One provider abstraction and shared dependency model. |
| Archive I/O | MMCZip, ArchiveReader/Writer, import/export tasks | Centralize validation and safe extraction rules. |
| Worlds | World, WorldList, WorldTasks | Extend existing world model; do not create a parallel world registry. |
| Tests | Qt LauncherTests and CTest | Every new service must be registered and run in CI. |

## 5. Shared operation contract

Long-running operations must use Prism's Task lifecycle unless the architect approves a concrete limitation.

### State mapping

Use existing Task::State values:
- Inactive — created, not yet scheduled.
- Running — operation is executing.
- Succeeded — all requested work completed and outputs are committed.
- Failed — operation failed; a safe, actionable reason is available.
- AbortedByUser — cancellation was accepted and cleanup reached a safe terminal point.

Do not invent a competing status enum for the same lifecycle. Domain-specific result states may describe outcomes such as NoChanges, PartiallyRecovered or NeedsUserAction, but must not contradict Task state.

### Signals and progress

Reuse existing signals:
- started()
- progress(current, total)
- status(text)
- details(text)
- stepProgress(TaskStepProgress)
- warningLogged(text)
- succeeded()
- failed(reason)
- aborted()
- finished()
- abortStatusChanged(canAbort)

Rules:
- finished() means terminal, not successful.
- Only succeeded() means the requested operation completed successfully.
- failed(reason) must not contain tokens, authorization headers, signed URLs or other secrets.
- Use total = -1 for indeterminate progress where appropriate; do not invent percentages.
- Report progress at meaningful phase boundaries and for large file/network loops.
- Step identifiers should remain stable within one operation.
- UI code must not call a blocking operation on the GUI thread.

### Cancellation

- Cancellation is cooperative.
- abort() returns whether cancellation was accepted, not whether all cleanup is already complete.
- Once a transaction enters a non-interruptible commit/rename section, expose canAbort = false and finish the atomic commit or safe rollback.
- Cancellation must stop child tasks/network jobs where supported.
- Temporary files/staging directories must be cleaned or recorded for recovery.
- A cancelled operation must never report success.

### Error shape

At service boundaries, errors must be machine-distinguishable and user-presentable. Use existing Result<T> / std::expected pattern where practical; do not expose raw provider or filesystem exceptions directly to UI.

Recommended stable error categories:

| Category | Meaning |
|---|---|
| InvalidInput | Invalid identifier, option, manifest or user-supplied path. |
| NotFound | Requested instance, file, version or provider object does not exist. |
| PermissionDenied | OS or provider denied access. |
| NetworkFailure | Timeout, connection, TLS or transport failure. |
| ProviderFailure | Provider returned a semantic/API error. |
| IntegrityFailure | Hash, signature, size or content validation failed. |
| Incompatible | Game version, loader, Java or dependency constraints conflict. |
| StorageFailure | Disk full, write failure, unavailable secret store or filesystem failure. |
| Cancelled | Operation was cancelled and cleanup completed. |
| Conflict | Concurrent edit, duplicate target or stale revision. |
| SecurityViolation | Path traversal, unsafe archive entry, untrusted executable or policy violation. |
| InternalError | Unexpected defect; include correlation ID, never secrets. |

An implementation may retain a detailed internal diagnostic string, but UI receives a stable category, safe message and optional remediation hint.

## 6. Shared data/API conventions

- Use Qt value types and existing Prism domain types where they already represent the same concept.
- Use UUIDs for persistent instance/session/operation identities; do not use display names as primary keys.
- Use canonical filesystem paths for authorization and containment checks.
- Persist schema version on every new durable manifest/catalogue.
- Persist UTC timestamps in an unambiguous ISO-8601 representation.
- Use SHA-256 for content identity/integrity records where a digest is needed. A digest is not a malware verdict.
- Sort serialized collections deterministically before fingerprinting.
- Provider-specific IDs must be namespaced by provider; IDs from Modrinth and CurseForge are not interchangeable.
- Keep secrets out of generic JSON models, debug logs, crash reports, manifests, backups and exports.
- Public API changes require an update to this contract and focused compatibility tests.

## 7. Filesystem ownership and transaction policy

### Path safety

Every service accepting a path must:
1. Resolve the intended root from a trusted Prism instance object, not from an arbitrary caller-provided string alone.
2. Canonicalize existing roots and validate containment using path-component-aware comparison.
3. Reject absolute child paths, .., alternate separators/drive prefixes and device paths where applicable.
4. Detect symlinks and Windows reparse points; define whether each is rejected or safely handled.
5. Apply case-insensitive path comparison on Windows.
6. Enforce file count, directory count, nesting depth, per-file size and total-byte limits for archives/scans.
7. Avoid following links outside the authorized root.
8. Re-check the target immediately before commit to reduce TOCTOU exposure.

### Write transaction

For content replacement, backup restore, import and repair:
1. Build an immutable operation plan.
2. Download/read into a private staging directory.
3. Validate metadata, path, size, hash/signature and compatibility.
4. Show a preview/confirmation for destructive or broad changes.
5. Commit through atomic rename/replace where filesystem semantics permit.
6. Retain the previous state until the new state is verified.
7. Roll back on failure; if rollback itself fails, preserve recovery material and report a recovery-required state.
8. Never delete user data automatically as a cleanup shortcut.

### Ownership boundaries

- Runtime Engineer owns game/runtime install roots and launch process artifacts.
- Content Engineer owns mod/content staging, imported packs, backup archives, worlds and config snapshots.
- Architect owns shared path validators, archive policy and transaction primitives.
- A service may read another domain's data through its public API but must not mutate files owned by another service without an explicit transaction contract.

## 8. Security contract

### Secrets and authentication

- Microsoft tokens and refresh tokens must be stored only through an OS-protected secret-store abstraction (Windows Credential Manager/DPAPI-backed implementation for Windows).
- If protected storage is unavailable or fails, persistent sign-in fails safely. No plaintext fallback.
- OAuth must use PKCE where supported, strict redirect/state validation, HTTPS and least-privilege scopes.
- Never put access/refresh tokens in settings JSON, instance manifests, backups, logs, diagnostics or command-line arguments.
- Clear in-memory secrets when no longer needed where practical.
- Secret-store access failures must be surfaced as safe, actionable errors.

### Downloads and providers

- Require HTTPS for provider and metadata endpoints.
- Validate host/redirect policy; do not blindly follow arbitrary URLs from manifests.
- Verify trusted checksums/signatures where supplied and validate file size/type.
- Do not silently install unverified executable content.
- Respect provider terms, rate limits and attribution requirements.
- Do not ship Prism-owned API credentials in QQPrisma derivative builds.

### Diagnostics and telemetry

- Logs and crash reports remain local by default.
- Upload/share requires explicit, informed user consent and a preview/redaction pass.
- Redact tokens, authorization headers, account identifiers where not needed, signed URLs and personal filesystem paths.
- No automatic remote AI processing of logs without consent.

### Scripts and archives

- Never auto-execute scripts or arbitrary commands from modpacks/imported archives.
- Archive extraction must reject traversal, symlink escapes, device entries, duplicate normalized paths, excessive nesting and resource exhaustion.
- Unknown binaries require explicit trust/confirmation and integrity verification.

### Destructive operations

- Delete, overwrite, reset, chunk removal and restore operations require preview and confirmation.
- Keep a recoverable prior state until success is verified.
- No destructive automatic cleanup of worlds, configs, saves or user-selected files.

## 9. Cross-module API boundaries

The following are logical API boundaries; concrete class names and signatures must be checked against current code before implementation.

### Runtime domain

Owned by Runtime Engineer:
- VersionCatalog: query available game versions and metadata.
- LoaderInstaller: plan/install a selected loader build against a Minecraft version.
- JavaRuntimeService: detect, validate, download and select Java.
- LaunchSessionService: launch/stop and emit session lifecycle events.
- AccountService: login, refresh, logout and resolve account state, backed by secure storage.
- IntegrityRepairService: verify and repair game/runtime files.

### Content/lifecycle domain

Owned by Content Engineer:
- ContentProviderService: provider search, metadata and file candidates.
- DependencyPlanner: produce a dependency graph and deterministic install plan.
- ConflictAnalyzer: read-only compatibility diagnostics and proposed resolutions.
- ContentTransactionService: staged install/update/rollback.
- ModpackService: import/export and manifest validation.
- MigrationService: inspect and import external launcher data.
- BackupService: create/list/verify/restore backups.
- WorldService: list/import/copy/backup/restore worlds.
- ConfigHistoryService: validate and snapshot config changes.
- DiagnosticsService: parse local logs and return structured findings.

### Architect-owned shared services

- PathPolicy: canonical roots, containment and reparse-point policy.
- ArchivePolicy: bounded and safe archive inspection/extraction.
- SecretStore: protected secret read/write/delete.
- OperationPlan: immutable preview of filesystem/provider mutations.
- OperationJournal: durable progress/recovery record for multi-step writes.
- EventContract: normalized session/content lifecycle events.

These are architectural names, not permission to create duplicate managers. Before coding, map each boundary to existing Prism classes and implement only missing behavior.

## 10. Event contract between engineers

Runtime Engineer publishes events from existing launch/session lifecycle. Content Engineer may subscribe but must not infer process state from log-file timestamps.

Minimum logical events:
- LaunchStarted(instanceId, sessionId, startedAtUtc)
- LaunchSucceeded(instanceId, sessionId, processId)
- LaunchFailed(instanceId, sessionId, errorCategory)
- GameProcessExited(instanceId, sessionId, exitCode, endedAtUtc)
- LaunchCancelled(instanceId, sessionId)

Content/diagnostics may use these to finalize run history, trigger a user-configured post-game backup, close a world snapshot window and associate logs/crash reports with a session.

No event payload may contain tokens or private account data. Events must be idempotently consumable by persistent listeners.

## 11. Shared-file coordination

High-conflict integration points:
- launcher/CMakeLists.txt
- tests/CMakeLists.txt
- launcher/minecraft/MinecraftInstance.*
- launcher/tasks/Task.*
- shared provider/model headers
- shared filesystem/archive helpers
- this contract and the functional matrix

Rules:
- One named owner per shared file per implementation window.
- Before a PR touches a shared file, compare its base against current develop and all active feature branches.
- Never independently append competing CMake registrations. Architect coordinates the combined patch.
- Engineers work only in separate feature branches.
- No direct commits to develop or main.
- No PR merge without explicit user authorization.
- Do not force-push or overwrite another engineer's branch.
- If a conflict appears, stop overlapping edits and assign one owner.

## 12. Test contract

Every service must include applicable:
- unit tests for models, parsing and deterministic serialization;
- integration tests using temporary directories and controlled network/provider fixtures;
- failure tests for permission, missing/corrupt files, provider errors and disk exhaustion;
- cancellation tests at each cancellable phase;
- path traversal, symlink and Windows reparse-point tests;
- transaction interruption and rollback tests;
- compatibility tests across supported MC/loader/Java combinations;
- secret-leak tests for logs, serialized settings and diagnostics;
- regression tests proving existing Prism launch/instance behavior remains intact.

Tests must be registered in the existing Qt test executable/CTest path. Source presence or static review is not a passing test. Record exact commands, environment, commit SHA and actual result. A test not run is NOT TESTED.

## 13. Engineer work assignments

### Runtime Engineer — first assignment

**Goal:** establish P0 runtime baseline and close authentication security blocker.

**Scope:**
- Audit versions/loaders/Java/launch/stop/account/integrity paths on current develop.
- Identify exact public Prism APIs that can be reused.
- Produce a Windows-first compatibility matrix for Minecraft version × loader × Java major.
- Trace Microsoft token persistence end-to-end and design the protected secret-store adapter.

**May edit:** a dedicated Runtime feature branch and newly owned Runtime service/test files only, after submitting the file ownership list.

**Must not edit:** Content provider, dependency planner, import/export, backup/world/config/diagnostics modules; shared CMake files without architect approval; develop, main or Bedrock code.

**Acceptance:** source map, proposed API delta, security design, unit/integration tests and Windows CI evidence. Do not claim secure login until protected storage and failure behavior are tested.

### Content & Lifecycle Engineer — first assignment

**Goal:** establish P0 provider/import/export baseline without duplicating Runtime.

**Scope:**
- Audit Modrinth and Flame/CurseForge provider paths, dependency resolver and current import/export formats.
- Produce a provider capability matrix and a safe import/export threat model.
- Identify existing MultiMC/Technic/Flame/Modrinth import behavior and missing migration formats.
- Propose staged content install/update/rollback transaction API.

**May edit:** a dedicated Content feature branch and newly owned Content service/test files only, after submitting the file ownership list.

**Must not edit:** Java/runtime/account/launch managers; shared CMake files without architect approval; develop, main or Bedrock code.

**Acceptance:** source map, provider/API compliance notes, safe archive policy proposal, dependency/error test matrix and executable CI evidence for any implementation PR.

## 14. Change control

A public API change requires:
1. Written proposal with reason and alternatives.
2. Impact list of consumers and shared files.
3. Migration/compatibility plan.
4. Test plan including failure and cancellation.
5. Architect approval before implementation.
6. Contract and matrix update in the same PR or a coordinated documentation PR.

## 15. Current open blockers

1. Microsoft token persistence in inherited account JSON path is not acceptable for release under the QQPrisma security requirement.
2. PKCE/redirect hardening has not been fully verified.
3. QQPrisma-owned Microsoft and CurseForge application registrations/credentials are not established in inspected baseline.
4. C++20 brief vs C++23 CMake baseline requires explicit decision.
5. Current QQ Systems PR #2 is unmerged; tests/build and Windows runtime validation remain unexecuted in audit evidence.
6. No verified CI run was available from the inspected Actions query.
7. Exact current source behavior of all 16Launcher advertised features remains partially unaudited; website claims must stay labeled as claims.

---

**Contract state:** Master-approved architecture direction. It becomes shared implementation authority after Runtime and Content engineers acknowledge the ownership boundaries. No new API or implementation is claimed to exist until code and tests are merged.


## 16. P0 Microsoft secret persistence — source map and implementation proposal

### Verified current persistence path on develop

The source path is confirmed by direct inspection:

`AccountData::saveState()` serializes `msaToken`, `userToken`, and `mojangservicesToken` through `tokenToJSONV3()`; that helper writes both `token` and `refresh_token` as JSON strings. `MinecraftAccount::saveToJson()` delegates to `data.saveState()`. `AccountList::saveList()` places each account JSON object in the `accounts` array and commits it to the configured `accounts.json` path using `QSaveFile`. `Application.cpp` configures this path as `accounts.json`.

Atomic file replacement is not encryption. The current implementation therefore violates the QQPrisma no-plaintext-token requirement.

### Windows protected-store options

| Option | Protection model | Constraint | Current assessment |
|---|---|---|---|
| Windows Credential Manager generic credentials | OS-managed current-user credential set through `CredWriteW/CredReadW/CredDeleteW` | Generic credential blob is limited to 5 × 512 bytes (2560 bytes). Requires explicit size handling and careful per-field namespacing. | Viable, but token sizes must be measured and rejected safely above the limit. |
| DPAPI `CryptProtectData` / `CryptUnprotectData` | OS-managed encryption tied by default to the current user credentials; includes a keyed integrity check. | User-profile/computer dependency; data loss may occur after certain administrative password resets. Must not use `CRYPTPROTECT_LOCAL_MACHINE` for user tokens. | Preferred candidate for an encrypted per-account secret blob because it avoids the 2560-byte generic-credential limit. Requires explicit Windows CI and migration tests. |

### Approved shared boundary (architecture decision; implementation pending)

- `SecretStore` is the only persistence boundary allowed to handle access/refresh tokens.
- Store records are keyed by a generated, persistent random account UUID (`secretRef`), not display name, profile name, raw profile ID or an arbitrary filesystem path.
- Windows implementation candidate: DPAPI CurrentUser protection (`dwFlags = 0`, no machine-wide protection), with `CRYPTPROTECT_UI_FORBIDDEN`; store the resulting ciphertext in a private per-account record using atomic replacement. No token plaintext is written to the record.
- Use an explicit versioned envelope and authenticated DPAPI output. Reject corrupt, truncated, unsupported-version and wrong-user records; never silently create an empty account or fall back to JSON.
- Keep secrets out of generic account JSON, settings, logs, crash reports, backups, exports, Instance DNA manifests and diagnostic uploads.
- Expose typed failures such as `Unavailable`, `AccessDenied`, `NotFound`, `CorruptRecord`, `UnsupportedVersion`, `TooLarge`, `CryptoFailure` and `StorageFailure`.
- Secret buffers must have a bounded lifetime and best-effort zeroization; never include secret bytes in error text.
- The API must support atomic account-secret replacement and deletion on logout/account removal. Multi-token updates must not leave a mixed old/new token set after failure.

### Legacy migration policy

- Detect legacy JSON token fields without logging their values.
- Migration must first protect the complete account-secret bundle successfully, then atomically rewrite `accounts.json` without token fields.
- If protected storage fails, do not write tokens back to JSON, do not refresh/sign in using a plaintext persistence fallback, and do not destroy the only recoverable legacy data automatically. Mark the account as requiring user action and explain that re-authentication may be required.
- Do not claim migration is complete until a read-back through the protected store succeeds and a re-read of `accounts.json` confirms no access/refresh token fields remain.
- Exclude protected-secret records from all backup/export/diagnostic paths.

### Required tests

1. Round-trip a synthetic secret bundle through the Windows protected store.
2. Reject corrupted, truncated and unsupported-version records.
3. Simulate DPAPI failure and assert that no plaintext file or JSON fallback is written.
4. Verify `AccountData::saveState()` and `MinecraftAccount::saveToJson()` contain no access/refresh token values.
5. Verify migration writes the protected bundle before removing legacy fields.
6. Simulate protected-store failure during migration and verify legacy data is not overwritten or silently deleted.
7. Verify logout/account removal deletes the protected record and handles delete failure explicitly.
8. Verify backup/export/diagnostic code never includes secret records.
9. Verify user-scoped protection does not use `CRYPTPROTECT_LOCAL_MACHINE`.
10. Run tests on both Windows MSVC and MinGW CI configurations.

### Ownership and change control

Runtime Engineer owns the account flow and account persistence integration. Architect owns the shared `SecretStore` API, error model and persistence contract. Runtime Engineer must declare exact files before implementation. No Content & Lifecycle file may be edited for this task. No shared CMake change without architect approval.

References:
- Microsoft `CryptProtectData`: https://learn.microsoft.com/en-us/windows/desktop/api/dpapi/nf-dpapi-cryptprotectdata
- Microsoft `CREDENTIALW` / generic credential blob limit: https://learn.microsoft.com/en-us/windows/win32/api/wincred/ns-wincred-credentialw
- Microsoft `CredWriteW`: https://learn.microsoft.com/en-us/windows/win32/api/wincred/nf-wincred-credwritew

**Master architecture decision (2026-12-18): APPROVED FOR IMPLEMENTATION.** Use DPAPI CurrentUser for the Windows adapter. Credential Manager generic credentials are not selected because the 2560-byte blob ceiling is an avoidable constraint for the complete token bundle. This is an architectural decision, not an implementation or security-test result.

### Concrete interface and record contract

The shared API is platform-neutral; the Windows implementation is WindowsDPAPISecretStore. Keep it narrow and map it to the repository's existing Result<T> / std::expected convention after checking the actual shared result type:

- write(secretRef, payload) — create or atomically replace one complete secret bundle. A partial token-field update is forbidden.
- read(secretRef) — return the complete bundle or a typed failure; never synthesize an empty/default account on failure.
- remove(secretRef) — delete the protected record and report failure; account removal/logout must not silently ignore an orphaned secret.
- contains(secretRef) may be provided only if the existing account-load flow needs it; do not add redundant operations.

secretRef is a generated random UUID persisted as non-secret account metadata. Validate its exact UUID representation before deriving a record filename; never derive paths from display names, Microsoft IDs, provider values or arbitrary caller paths.

Windows record rules:
1. Serialize the complete token bundle in memory, including access token, refresh token, expiry and any token fields required to preserve refresh behavior. Do not copy tokens into a second generic settings model.
2. Protect the payload with CryptProtectData using current-user scope, CRYPTPROTECT_UI_FORBIDDEN, and without CRYPTPROTECT_LOCAL_MACHINE.
3. Persist only a versioned envelope and DPAPI ciphertext under the application-owned configuration/data directory. Use QSaveFile or an equivalent atomic replacement for ciphertext writes.
4. On read, validate envelope version and bounds before CryptUnprotectData; reject truncated, corrupt, unsupported-version and wrong-user records with typed errors. Do not fall back to plaintext.
5. Keep DPAPI buffers and plaintext payloads short-lived; zero memory on a best-effort basis after use. Never put payload bytes, tokens or sensitive OS error details into logs.
6. Unsupported platforms must return an explicit Unavailable failure for persistent secret operations until a separately reviewed platform adapter exists. A test fake is permitted only in tests.

Required error distinctions: Unavailable, AccessDenied, NotFound, CorruptRecord, UnsupportedVersion, TooLarge, CryptoFailure, and StorageFailure. User-facing messages must be safe and actionable; detailed diagnostics must not include secret bytes.

### Migration and compatibility gate

- Keep reading legacy account JSON only to detect the presence of legacy token fields and support a controlled migration/re-authentication path.
- Never write newly refreshed or newly acquired tokens to legacy JSON, including when DPAPI is unavailable.
- Before replacing the legacy account list, write the complete protected record, read it back, compare the recovered bundle in memory, then atomically write account JSON containing only secretRef and non-secret account metadata.
- If any protected write/read-back or JSON commit fails, preserve the original recoverable account file and return a migration-required/actionable state. Do not delete the legacy file or silently discard the only recoverable credentials.
- Migration must be idempotent and interruption-tested. After success, re-read accounts.json and assert that no access-token, refresh-token or token-extra values remain.
- Account logout/removal must attempt protected-record deletion and surface failure. Do not report complete secret cleanup if deletion failed.
- Protected records must be excluded from generic backup, export, diagnostics and Instance DNA capture.

### File ownership for QQP-SEC-001

- Architect owns the shared SecretStore interface, typed error contract, Windows DPAPI adapter design, and shared test/CMake coordination.
- Runtime Engineer owns account persistence/authentication integration, legacy migration orchestration, refresh/logout behavior and account-specific tests.
- Runtime Engineer must declare the exact integration files before coding. The Architect will not concurrently edit Runtime-owned account files.
- No shared CMake or shared test-registration file may be edited until the Architect assigns a single owner and approves the combined patch.

### Approval boundary

The architecture and DPAPI selection are approved by Master. Runtime and Content engineers must acknowledge the updated contract and their file ownership before treating the whole document as a shared implementation authority. Windows MSVC/MinGW tests, migration tests and independent QA remain mandatory. No merge approval is implied.


### OAuth authorization-code flow — additional source verification

The current repository requires Qt 6.8 or newer and includes Qt NetworkAuth. In `MSAStep.cpp`, QQPrisma constructs `QOAuth2AuthorizationCodeFlow` but does not explicitly call `setPkceMethod()`.

Qt's documented default for `QOAuth2AuthorizationCodeFlow` from Qt 6.8 is PKCE S256. Qt's implementation generates a random state when none is set, includes it in the authorization request, rejects missing/mismatched callback state, includes the S256 challenge in the authorization request, and sends the matching code verifier in the token request. Therefore the inherited authorization-code path has source-level PKCE/state protection through Qt's default behavior; this is not a custom QQPrisma implementation.

**Hardening action:** Runtime Engineer should explicitly set `QOAuth2AuthorizationCodeFlow::PkceMethod::S256` in `MSAStep` (where supported by the declared Qt minimum), then add a focused test or a documented integration verification proving challenge-method and callback-state behavior. This makes the security requirement explicit rather than dependent on an implicit library default.

The separate `MSADeviceCodeStep` is an OAuth device-code flow and does not use the authorization-code PKCE exchange; it requires its own review of device-code polling, error handling, HTTPS and secret persistence.

Source evidence:
- QQPrisma `CMakeLists.txt` requires Qt 6.8 and `NetworkAuth`.
- QQPrisma `launcher/minecraft/auth/steps/MSAStep.cpp` uses `QOAuth2AuthorizationCodeFlow` without an explicit PKCE setter.
- Qt 6.8+ documentation states S256 is the default: https://doc.qt.io/qt-6.8/qoauth2authorizationcodeflow.html
- Qt implementation shows callback-state comparison and PKCE challenge/verifier generation: https://github.com/qt/qtnetworkauth/blob/dev/src/oauth/qoauth2authorizationcodeflow.cpp

**Verification boundary:** Source-level library behavior confirmed; no live Microsoft OAuth transaction or redirect integration test was run.


## 8. Master implementation addendum — DependencyPlanner C++ boundary (2026-12-18)

This addendum converts the Content acknowledgement's proposed first implementation window into a concrete, source-compatible contract. It does not claim that these files or APIs already exist.

### 8.1 Source facts verified on develop

The following existing types are the compatibility baseline:

- launcher/Result.h: Result<T, E = QString> is an alias for std::expected<T, E> and the header includes <expected>.
- Root CMakeLists.txt: CMAKE_CXX_STANDARD is explicitly 23 and CMAKE_CXX_STANDARD_REQUIRED is true.
- launcher/modplatform/ModIndex.h:
  - ModPlatform::ResourceProvider currently has MODRINTH and FLAME.
  - ModPlatform::Dependency contains QVariant addonId, DependencyType type, and QString version.
  - ModPlatform::IndexedVersion contains provider IDs, version identity, Minecraft versions, loader set, hash metadata and dependency declarations.
  - Dependency types currently include REQUIRED, OPTIONAL, INCOMPATIBLE, EMBEDDED, TOOL, INCLUDE and UNKNOWN.
- launcher/modplatform/ResourceAPI.h: DependencySearchArgs and getDependencyVersion() already provide the provider lookup boundary. The planner must not add another network client.
- launcher/minecraft/mod/tasks/GetModDependenciesTask.* remains the current UI-oriented asynchronous dependency fetcher. It is not replaced by this pure planner.
- tests/CMakeLists.txt uses TEST_SOURCES, create_test_sourcelist, and the *_test.cpp naming convention. The Content acknowledgement's initial tst_DependencyPlanner.cpp name is therefore corrected below.

This confirms that the checked source tree currently requires C++23. The product passport's C++20 statement remains a separate project-owner decision; do not downgrade the root standard as part of this task.

### 8.2 Approved first implementation file ownership

Content owns these five new files only:

- launcher/modplatform/DependencyPlan.h
- launcher/modplatform/DependencyPlan.cpp
- launcher/modplatform/DependencyPlanner.h
- launcher/modplatform/DependencyPlanner.cpp
- tests/DependencyPlanner_test.cpp

The test filename follows the existing repository convention. The proposed tests/tst_DependencyPlanner.cpp is not approved.

The Architect retains sole ownership of:

- launcher/CMakeLists.txt source registration;
- tests/CMakeLists.txt test registration;
- any shared header, Result/Error abstraction, common PathPolicy/ArchivePolicy, OperationPlan/OperationJournal or global task/event contract.

Content must not modify existing files or shared CMake/test registration in the first implementation window. If implementation reveals a required change outside the five owned new files, stop and request a coordinated ownership update rather than editing it.

### 8.3 Concrete public data model

Use the existing global Result<T> alias and existing ModPlatform value types. Place the new types in namespace QQPrisma::Content.

~~~cpp
namespace QQPrisma::Content {

struct DependencyPlanLimits {
    qsizetype maxNodes;
    qsizetype maxEdges;
    qsizetype maxDepth;
};

struct DependencyPlanNode {
    QString id; // deterministic provider-scoped key; never a filesystem path
    ModPlatform::ResourceProvider provider;
    ModPlatform::IndexedVersion version;
    bool installed = false;
};

struct DependencyPlanEdge {
    QString sourceNodeId;
    ModPlatform::Dependency declaration;
    std::optional<QString> targetNodeId; // absent when provider resolution is unresolved
};

enum class DependencyPlanDiagnosticCode {
    MissingRequired,
    IncompatibleArtifact,
    UnknownCompatibility,
    ConflictingIncompatibleDependency,
    DependencyCycle,
    NodeBudgetExceeded,
    EdgeBudgetExceeded,
    DepthBudgetExceeded,
    UnclassifiedDependencyType
};

struct DependencyPlanDiagnostic {
    DependencyPlanDiagnosticCode code;
    bool blocking = true;
    QString sourceNodeId;
    QString targetNodeId;
    QString message; // safe user-facing message; no URLs, credentials or raw provider payloads
};

struct DependencyPlanInput {
    QStringList rootNodeIds;
    QList<DependencyPlanNode> nodes;
    QList<DependencyPlanEdge> edges;
    QString minecraftVersion;
    QSet<ModLoaderType> loaders;
    DependencyPlanLimits limits;
};

struct DependencyPlan {
    QList<DependencyPlanNode> nodes;
    QList<DependencyPlanEdge> edges;
    QStringList installOrder; // deterministic; excludes already-installed nodes
    QList<DependencyPlanDiagnostic> diagnostics;

    [[nodiscard]] bool isExecutable() const;
};

class DependencyPlanner final {
public:
    [[nodiscard]] static Result<QString> makeNodeId(
        ModPlatform::ResourceProvider provider,
        const ModPlatform::IndexedVersion& version);

    [[nodiscard]] static Result<DependencyPlan> build(
        const DependencyPlanInput& input);
};

} // namespace QQPrisma::Content
~~~

### 8.4 Required semantics

1. makeNodeId() must produce a stable, unambiguous provider-scoped identity from provider + project ID + file ID + provider version ID. It must not concatenate untrusted IDs with an ambiguous delimiter. Reject a version with no usable provider identity.
2. build() is pure: no network requests, filesystem access, downloads, writes, deletes, Qt task creation or UI calls.
3. Structural input errors (empty/duplicate node identity, missing root/source reference, invalid non-positive budgets, duplicate edge identity or malformed provider identity) return std::unexpected(QString) through the existing Result<T> alias.
4. A structurally valid but incomplete graph returns a DependencyPlan with diagnostics. isExecutable() is false if any blocking diagnostic exists. Never silently omit a required edge and still call the plan executable.
5. Every node supplied in `input.nodes` is checked against the target Minecraft version and loader set:
   - explicit mismatch => blocking IncompatibleArtifact;
   - missing/empty compatibility metadata => blocking UnknownCompatibility until the caller obtains user confirmation or better metadata;
   - known compatible metadata => eligible.
   - This preflight applies to all supplied nodes, including candidates referenced only by OPTIONAL edges and nodes outside the selected REQUIRED install closure. OPTIONAL means "preserve as a suggestion, do not auto-install"; it does not exempt a supplied candidate from compatibility validation. The caller must pass a deliberate candidate set and must not include unrelated search results.
6. REQUIRED edges must resolve to an exact target node. A missing target, incompatible target or required cycle is blocking.
7. OPTIONAL edges are preserved as suggestions and are never silently auto-installed by the planner.
8. INCOMPATIBLE edges are preserved as constraints. If their target is selected or already installed, emit a blocking conflict.
9. EMBEDDED, TOOL, INCLUDE and UNKNOWN declarations remain in the returned graph and produce an explicit UnclassifiedDependencyType diagnostic. Never silently reinterpret them as REQUIRED or discard them.
10. For acyclic REQUIRED edges, compute a stable topological install order. A dependency target must appear before the source node that requires it. Use a deterministic node-ID tie-breaker. Already-installed nodes satisfy edges but are excluded from installOrder.
11. Enforce maxNodes, maxEdges and maxDepth before returning an executable plan. Exceeding any budget yields a blocking diagnostic and a non-executable plan; never truncate silently.
12. Preserve provider provenance, exact selected version/file IDs, hash algorithm/value and original dependency declarations in the returned plan.
13. Diagnostics must be stable and safe. Never include API keys, authorization headers, signed URLs or raw provider response bodies.

### 8.5 Required unit-test matrix

Add fixture-driven Qt tests in tests/DependencyPlanner_test.cpp for:

- provider-scoped identity, file-only identity and invalid empty identity;
- duplicate node IDs, missing roots, invalid source/target references and invalid limits;
- one required dependency, transitive chain, shared transitive dependency and duplicate declarations;
- unresolved required dependency and provider-specific exact version/file resolution;
- optional dependency preservation without auto-install;
- incompatible dependency conflict when selected/installed;
- EMBEDDED, TOOL, INCLUDE and UNKNOWN preservation;
- compatible, incompatible and unknown Minecraft version/loader metadata;
- direct cycle, transitive cycle, self-loop and deterministic topological ordering;
- node, edge and depth budget boundaries;
- already-installed dependency satisfaction and exclusion from installOrder;
- deterministic output under reordered input nodes/edges.

The planner tests must not use live Modrinth/CurseForge calls or real credentials.

### 8.6 Approval and handoff

Master approves this five-new-file implementation boundary and the C++ data contract above. Content may begin implementation on its isolated feature branch after confirming the five paths are absent at its current branch head. Architect will review the new files and separately perform launcher/test CMake registration. Runtime acknowledgement of the shared contract remains outstanding. This approval does not authorize merge, production changes, provider credential changes or edits outside the five Content-owned files.


## 9. Runtime staged Java replacement — Architect handoff (2026-12-18)

**Status:** architecture decision and implementation handoff; no transaction implementation is claimed by this section.

### 9.1 Source-backed baseline

The current `develop` tree contains no `OperationPlan`, `OperationJournal`, or dedicated directory-replacement transaction implementation. These names currently describe required architecture boundaries, not existing reusable classes.

The existing `FS::move()` helper is not a safe atomic-commit primitive: its implementation first attempts `std::filesystem::rename`, then may fall back to copy followed by deletion. A caller cannot rely on that helper to provide an atomic directory promotion or rollback guarantee.

The Java download paths currently accept a destination directory directly:
- `ManifestDownloadTask` creates/writes manifest files beneath its configured `m_final_path`.
- `ArchiveDownloadTask` extracts the downloaded archive into its configured `m_final_path`.
- The current `AutoInstallJava` failure cleanup can recursively delete the candidate `finalPath`.

Consequently, an automatic update that targets an existing runtime directory can overwrite or delete the previously working installation when download/extraction fails. This is a P1 data-preservation risk, not merely a missing test.

### 9.2 Required behavior

Until a shared transaction implementation is available:

1. Runtime must not pass an existing installed runtime directory to a download or extraction task.
2. Runtime must not use `FS::move()` as proof of atomic promotion because its copy/delete fallback is not atomic.
3. On update failure or cancellation, preserve the previously installed runtime. Do not recursively delete a path that may contain the last usable installation.
4. If safe staging/promotion cannot be provided, fail the update safely and continue using the existing runtime when it is still valid. Do not silently downgrade to destructive in-place replacement.

The eventual implementation must:

1. Create a unique staging directory under the same managed runtime root/volume as the target.
2. Download and extract only into staging; validate the completed candidate before promotion.
3. Persist a bounded, versioned operation journal before each destructive rename/promotion transition.
4. Preserve the old target as recoverable backup material until the new runtime has passed validation and its selection/persistence step has succeeded.
5. Use strict same-volume rename operations for promotion; never silently fall back to copy/delete during the commit phase.
6. Roll back on ordinary failure. If rollback fails, retain all recovery material and expose an explicit recovery-required result; never report success.
7. Make cancellation cooperative during download/staging. Once the non-interruptible rename/commit phase starts, report `canAbort = false` until commit or rollback finishes.
8. Recover interrupted operations from the durable journal on the next application start. Unknown, corrupt or path-escaping journal records must fail closed and must not trigger arbitrary deletion.

### 9.3 Ownership and API boundary

- Architect owns the shared `OperationPlan`, `OperationJournal`, strict rename/promotion primitive, typed errors, recovery semantics and shared test/CMake registration.
- Runtime owns `AutoInstallJava` and Java download/install integration. Runtime supplies the managed runtime root, target identity, candidate validation and user-visible fallback behavior; it must not create a competing transaction manager.
- Existing `FS::move()` remains available for its current semantics but is not approved for transactional commit.
- No new shared implementation path or C++ signature is approved by this document alone. Architect must first map existing Prism filesystem/task abstractions, then publish the exact header/API and file ownership before Runtime integration begins.

### 9.4 Required regression evidence

The coordinated test suite must cover:
- new install failure and cancellation leave no selected partial runtime;
- update failure during manifest download preserves the old runtime;
- update failure during archive download/extraction preserves the old runtime;
- successful promotion retains the old runtime until candidate validation and selection succeed;
- failure during either rename restores the old target or produces a recovery-required state without deleting recovery material;
- interruption at each journal phase is recovered deterministically after restart;
- path traversal, symlink/reparse-point substitution and cross-volume staging are rejected;
- abort is accepted before commit and rejected once the non-interruptible commit phase begins.

This handoff is not a claim that the transaction API, journal, recovery worker, test seam, or tests already exist. Implementation remains Architect-owned and must be reviewed independently before Runtime uses it.
