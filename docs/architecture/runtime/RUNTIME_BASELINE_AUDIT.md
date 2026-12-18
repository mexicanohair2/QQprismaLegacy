# QQPrisma Runtime Baseline Audit

**Date:** 2026-12-18  
**Repository:** mexicanohair2/QQprisma  
**Baseline:** develop @ ca9f06ffbd768a261913b4b8791a84550c901584  
**Workstream:** Runtime & Instance  
**Scope:** Minecraft Java Edition runtime only; Windows-first  
**Status:** Source audit / design input. No application code changed. No build or runtime behavior is claimed as verified.

## 1. Executive result

The current Prism Core baseline already contains substantial implementation for versions, loader components, Java discovery and installation, instance configuration, authentication flow, launch orchestration, process tracking, and file checksums. QQPrisma should extend these mechanisms rather than introduce parallel managers.

The highest-priority blocker is account-token persistence: AccountData serializes access and refresh token material into the account-list JSON file. QSaveFile provides an atomic file replacement and the current code sets restrictive Qt file permissions, but this is not an OS-protected secret store and does not provide encryption at rest.

A second security concern is OAuth reply-handler diagnostics that log raw response bodies. Those bodies should be treated as untrusted and potentially sensitive.

No Runtime C++ implementation is included in this audit. The cross-module Functional Contract assigns SecretStore and shared security primitives to the Master Architect; the Runtime workstream should consume that approved abstraction rather than create a competing one.

## 2. Source map — existing Prism mechanisms

| Capability | Existing source entry points | Audit result |
|---|---|---|
| Version metadata | launcher/minecraft/MojangVersionFormat.cpp, VersionFile.cpp, BaseVersionList.* | Mojang metadata parser already reads compatibleJavaMajors and compatibleJavaName. |
| Instance profile/components | MinecraftInstance.*, PackProfile.*, Component.*, ComponentUpdateTask.* | Existing canonical instance and component model; reuse it. |
| Loader identity | launcher/minecraft/ModLoaderType.cpp | Component IDs exist for NeoForge, Forge, Fabric and Quilt (plus other loader types). |
| Loader installation/update | ComponentUpdateTask.*, component metadata/profile machinery | Shared component resolver and update task are the installation foundation. Exact support/version behavior still needs per-loader integration tests. |
| Java discovery | launcher/java/JavaInstallList.cpp, JavaChecker.cpp, JavaUtils.* | Java candidates are discovered and probed through a Java checker process. |
| Java auto-install | launcher/minecraft/launch/AutoInstallJava.cpp | Reads compatible Java majors from the resolved Minecraft profile, tries available Java metadata versions and propagates task progress/cancellation. |
| Java compatibility gate | launcher/minecraft/launch/VerifyJavaInstall.cpp | Compares the selected Java major with the profile's compatible-major list; an explicit ignore-compatibility setting can bypass the failure with a warning. |
| Account model | launcher/minecraft/auth/AccountData.*, MinecraftAccount.*, AccountList.* | Existing account domain and persistence path. Token persistence is a release blocker for QQPrisma. |
| Microsoft OAuth | launcher/minecraft/auth/steps/MSAStep.*, MSADeviceCodeStep.*, AuthFlow.* | Authorization-code/browser and device-code flows exist, followed by Xbox, Minecraft-services, entitlement and profile steps. |
| Launch orchestration | launcher/LaunchController.*, launcher/minecraft/MinecraftInstance.*, launcher/launch/LaunchTask.*, launch steps | Existing launch controller and task sequence should remain canonical. |
| Game process | launcher/minecraft/launch/LauncherPartLaunch.cpp, launcher/LoggedProcess.* | Uses QProcess through LoggedProcess; process state and exit code are exposed. |
| Integrity | NetJob.*, ChecksumValidator.*, asset/library update tasks | Existing checksum and download/update primitives; end-to-end repair acceptance remains to be tested. |

### Ownership recommendation

Do not add another Instance Manager, Version Manager, Java Manager, Account Manager, Download Manager, Launch Controller or Task Scheduler. Map QQPrisma additions onto the source above. Shared path policy, secret storage, operation journal and cross-module events remain architect-owned under the proposed Functional Contract.

## 3. Windows-first Java compatibility policy

### Source-backed rule

The resolved Minecraft version metadata is authoritative. MojangVersionFormat.cpp parses compatibleJavaMajors; VersionFile.cpp transfers that list to the profile; AutoInstallJava.cpp uses it for runtime selection/installation; VerifyJavaInstall.cpp checks the selected Java major against it.

Therefore the implementation should not maintain a second hard-coded Java-major database. For a version with explicit metadata:

1. Read the compatible Java major list from the resolved profile.
2. Filter detected Java installations against that list.
3. Prefer an already installed compatible runtime according to the existing Prism selection policy.
4. If none is available, use the existing managed Java metadata/download task.
5. Verify the resulting executable and version before launch.
6. If metadata is absent or malformed, do not silently invent compatibility; use a documented conservative fallback or stop with an actionable error.

### Representative upstream compatibility bands

The following is a planning aid, not a replacement for version metadata. Legacy snapshots, custom versions and loader installer requirements may differ.

| Minecraft Java version family | Typical game runtime major | Runtime decision |
|---|---:|---|
| Legacy versions through 1.16.5 | 8 | Prefer Java 8 when metadata confirms it. |
| 1.17.x | 16 | Prefer Java 16 when metadata confirms it. |
| 1.18.x through 1.20.4 | 17 | Prefer Java 17 when metadata confirms it. |
| 1.20.5 and later | 21 | Prefer Java 21 when metadata confirms it. |
| Snapshots / custom / incomplete metadata | Metadata-dependent | Resolve explicit metadata; otherwise require a conservative compatibility decision. |

### Loader compatibility

| Loader | Existing Prism identity | Required compatibility gate |
|---|---|---|
| Vanilla | Minecraft component | Minecraft metadata Java majors. |
| Fabric | net.fabricmc.fabric-loader | Exact loader build must declare/support the selected Minecraft version; game Java majors remain governed by resolved profile metadata. |
| Forge | Forge component ID | Exact Forge build and Minecraft version must be compatible; do not infer support from loader name alone. |
| NeoForge | NeoForge component ID | Exact NeoForge build and Minecraft version must be compatible; do not infer support from loader name alone. |
| Quilt | org.quiltmc.quilt-loader | Exact loader build must declare/support the selected Minecraft version; game Java majors remain governed by resolved profile metadata. |

**Not yet verified:** complete loader-build availability, installer-Java requirements (which can differ from game runtime Java), all historical Minecraft bands, and behavior for custom manifests. These require fixture-backed integration tests against the actual metadata sources.

## 4. Microsoft authentication and secret-persistence trace

### Confirmed persistence path

1. MinecraftAccount::saveToJson() delegates to AccountData::saveState().
2. AccountData::saveState() serializes the MSA, Xbox/user, Minecraft-services and Yggdrasil token structures.
3. tokenToJSONV3() writes non-empty token and refresh_token values plus the token extra map into JSON properties.
4. Token::persistent defaults to true in AccountData.h.
5. AccountList::saveList() serializes every account into the account-list JSON and writes it through QSaveFile.
6. The current writer sets Qt file permissions to owner/user read and write, then commits the file atomically.

**Conclusion:** the account file contains plaintext token values. Atomic replacement and restrictive file permissions do not satisfy the QQPrisma OS-protected secret-storage requirement.

### OAuth flow observations

- Browser authorization uses QOAuth2AuthorizationCodeFlow in MSAStep.cpp.
- Device authorization is implemented separately in MSADeviceCodeStep.cpp.
- The browser flow does not explicitly call setPkceMethod() in the inspected source.
- The repository requires Qt 6.8 or newer. Qt 6.8 documents S256 as the default PKCE method for QOAuth2AuthorizationCodeFlow; this makes implicit PKCE likely on the current baseline, but the code should explicitly pin S256 and tests should inspect the authorization/token exchange. Do not mark PKCE verified from source presence alone.
- Callback handling uses Prism's reply-handler path and the application OAuth reply signal. Strict callback/state/redirect behavior still needs focused tests.
- The device-code flow keeps its device code in memory while polling; inspected logging does not print the device code itself.

### Logging concerns

- The custom OAuth reply handlers in MSAStep.cpp log reply->readAll() on failed OAuth requests. Raw provider response bodies should not be logged; log a sanitized error category and safe diagnostic fields only.
- OAuth error callbacks log provider error descriptions. These should be sanitized before they enter logs or task details.
- Account-list refresh diagnostics include profile names and internal account IDs. These are not bearer secrets, but should be minimized/redacted in diagnostic output where not needed.
- The inspected launch path applies a censor filter to session/access-token values before emitting launch diagnostics. Game authentication parameters are serialized into the launch protocol and written to the launched Java process over stdin by LauncherPartLaunch. They are not appended to the Java process command line by that path. Preserve this distinction and test that secrets never enter command-line arguments or logs.

## 5. Proposed protected-secret adapter design

This is a design proposal only. The shared SecretStore interface and security policy are Master-owned and require approval before implementation.

### Logical contract

- store(accountId, secretKind, secretValue) -> SecretReference / Result
- read(secretReference) -> SecretValue / Result
- remove(secretReference) -> Result
- isAvailable() -> capability

Use an opaque account UUID plus a stable secret-kind identifier. Do not use display names, profile names or raw tokens as secret identifiers. Secret values must not be copied into generic settings, JSON models, instance manifests, exports, backups, logs, crash reports or process arguments.

### Windows implementation boundary

Use the approved OS-backed Windows Credential Manager / DPAPI-backed implementation. Do not invent cryptography or use a custom encryption format. If the OS store is unavailable or rejects a write, persistent sign-in must fail closed; there is no plaintext fallback.

### Account-file migration requirements

1. Detect legacy account JSON containing token values.
2. For each account, write all required token material to the protected store.
3. Verify that every secret can be read back before removing plaintext from the account JSON.
4. Replace the JSON using the existing atomic-write pattern.
5. If any secret write/read-back or JSON commit fails, preserve recoverable state and report a safe migration error; do not silently discard the only working credentials.
6. Make migration idempotent and test interruption at every boundary.
7. Account deletion must remove the associated secret references; failure must be surfaced and must not silently leave orphaned credentials.
8. Export/backup paths must never include token material.

### Proposed ownership split

- Master Architect: shared SecretStore interface, Windows adapter, error taxonomy, migration/transaction conventions, shared CMake/test integration.
- Runtime Engineer: integrate AccountData/AccountList/AccountService with the approved SecretStore; ensure refresh/login/logout behavior and account-to-instance selection remain compatible.
- Content Engineer: consume account identity through approved APIs only; never read token material or secret-store entries directly.

## 6. Required security and compatibility tests

| Test | Expected result | Status |
|---|---|---|
| Serialized MSA account contains no access/refresh tokens | PASS only when token material is absent from JSON | NOT RUN |
| Secret store unavailable during persistent login | Safe failure; no plaintext fallback | NOT RUN |
| Secret write/read-back failure during migration | Preserve recoverable account state; no plaintext deletion | NOT RUN |
| Interrupted migration and retry | Idempotent, no lost credentials, no duplicate secret references | NOT RUN |
| Account deletion | Secret references removed or actionable failure returned | NOT RUN |
| OAuth authorization request | S256 PKCE challenge present | NOT RUN |
| OAuth callback state mismatch / invalid redirect | Reject safely | NOT RUN |
| OAuth error response contains sensitive fields | Logs contain no raw response body or token values | NOT RUN |
| AuthFlow / AccountList diagnostics | No bearer tokens, refresh tokens, device codes or unnecessary account identifiers | NOT RUN |
| Launch argument inspection | No access/refresh token in OS process command line | NOT RUN |
| Launch protocol diagnostics | Session/access tokens are censored | NOT RUN |
| Java metadata with multiple compatible majors | Compatible installed runtime selected deterministically | NOT RUN |
| Missing/corrupt Java executable | Actionable failure or managed reinstall path | NOT RUN |
| Fabric / Forge / NeoForge / Quilt incompatibility | Installation/launch rejected before mutation or process start | NOT RUN |
| Java install cancellation | Child task cancelled and temporary artifacts safely cleaned | NOT RUN |

## 7. Build, CI and verification state

- Baseline commit: ca9f06ffbd768a261913b4b8791a84550c901584.
- GitHub Actions lookup for the baseline commit returned no workflow runs for push or pull_request.
- Combined commit status returned no status entries.
- No local CMake configure, compilation, CTest, OAuth integration test or Windows runtime test was run in this audit.
- This document is source-level analysis only. It is not a security certification and does not claim that authentication is safe for release.

## 8. File ownership declaration

This Runtime audit branch changes only:

- docs/architecture/runtime/RUNTIME_BASELINE_AUDIT.md — new Runtime-owned audit/design document.

No shared CMake file, shared model, Prism Core source, test registration, develop/main branch, Bedrock code or Content-owned file is modified.

## 9. Launch, stop, Continue Target and integrity findings

### Launch and process lifecycle

- LaunchController validates JVM arguments through JavaCommon::checkJVMArgs, resolves account state/refresh, and creates the canonical LaunchTask.
- MinecraftInstance::createLaunchTask orders metadata loading/checking, Java auto-install/discovery/compatibility verification, account claim, library/assets update (online mode), offline library presence check, memory validation, native extraction, asset reconstruction and LauncherPartLaunch.
- LauncherPartLaunch uses QProcess::start(program, QStringList) for the Java executable and argument vector; it does not compose a shell command for the normal Java launch path.
- The legacy game launch protocol is sent to the launched Java process over stdin. Session/access-token values are included in the launch protocol and the LaunchTask censor filter is applied to diagnostic output. Keep this channel out of command-line arguments and logs.
- LoggedProcess tracks start/running/finished/crashed/aborted states and exit code. A nonzero normal exit is currently surfaced by LauncherPartLaunch as a game crash.
- LaunchController::abort checks canAbort and asks for confirmation before delegating cancellation. LoggedProcess::kill calls QProcess::kill; this is a forceful stop, not a graceful Minecraft shutdown protocol.

### Existing history and Continue Target gap

- BaseInstance stores lastLaunchTime, lastTimePlayed and totalTimePlayed.
- setMinecraftRunning updates launch time and playtime only when the RecordGameTime setting is enabled.
- MinecraftInstance supports manually configured JoinServerOnLaunchAddress and JoinWorldOnLaunch settings.
- MinecraftTarget::parse currently documents that it cannot validate input and can accept junk; invalid port text silently falls back to 25565.
- No first-class persisted last-used world/server target or Continue Target resolver was confirmed in the inspected source paths. Existing lastLaunchTime is instance history, not a remembered world/server destination.
- WorldList exposes world metadata including last-played information, but a safe, availability-checked "continue last target" flow is not established by this audit.

**Design direction:** keep last-used instance selection separate from last world/server destination. A future target record should be typed (single-player world vs multiplayer server), scoped to an instance, validated before launch, and treated as stale when the world/server is unavailable. Do not create a new world registry; query the existing WorldList and existing server metadata. The shared target model/API needs Master approval before code changes.

### Integrity and repair boundary

- MinecraftInstance::createUpdateTask composes FoldersTask, LibrariesTask, LegacyFMLLibrariesTask and AssetUpdateTask.
- AssetUpdateTask fetches the asset index with the checksum supplied by Mojang metadata and validates it through the generic ChecksumValidator; it then downloads the referenced assets.
- EnsureOfflineLibraries checks that required library files exist before offline launch. That check is an existence check, not a complete content-hash audit.
- ChecksumValidator supports a caller-selected QCryptographicHash algorithm and compares the computed digest with the expected digest. Upstream metadata may specify SHA-1 for legacy Minecraft artifacts; do not replace an upstream-required algorithm blindly. QQPrisma-owned integrity manifests should follow the agreed SHA-256 policy.
- These are useful repair/update primitives, but a complete user-facing repair plan with selective component repair, rollback, repair journaling and explicit preservation guarantees for worlds/configuration was not confirmed.

**Runtime gaps to prioritize after the SecretStore architecture is approved:**
1. Full compatibility/repair verification for installed libraries, assets and loader components.
2. Safe validation of user-supplied server/world targets.
3. A Continue Target resolver that verifies availability and degrades safely when a target is missing.
4. A normalized launch-session event source for the Content engineer's history/diagnostics consumer.

**Ownership note:** target model/event changes and shared path/transaction primitives require Master approval. Runtime may own the implementation of the launch/target resolver after those boundaries are approved.

## 10. Next actions

1. Master Architect reviews the secret-store design and resolves ownership/API.
2. Master confirms whether the proposed Runtime integration files may be opened for implementation.
3. Runtime Engineer prepares a separate implementation PR against the approved SecretStore contract.
4. Add focused Qt tests for persistence migration, protected-store failure, OAuth redaction and PKCE.
5. Run Windows CI and integration tests before changing the security blocker status.
