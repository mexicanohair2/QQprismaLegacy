# QQPrisma — Orchestrator Checkpoint

**Checkpoint date:** 2026-12-18  
**Project:** QQPrisma  
**Repository:** mexicanohair2/QQprisma  
**Product baseline:** `develop`  
**Product scope:** Windows first; Minecraft Java Edition only; C++/Qt/CMake; Prism Launcher Core  
**Owner:** Master Functional Architect

This checkpoint is a durable work record, not an always-on scheduler or a claim that background execution exists.

## 1. Verified repository state

- GitHub repository metadata confirms canonical repository `mexicanohair2/QQprisma`, default branch `develop`, public and writable by the connected account.
- `develop` HEAD at checkpoint: `ca9f06ffbd768a261913b4b8791a84550c901584`.
- CMake currently sets `CMAKE_CXX_STANDARD 23`; the project brief says C++20. No standard change has been made.
- `.github/workflows/build.yml` exists and declares pull-request, merge-group, workflow-call and manual-dispatch triggers. Its matrix includes Windows MSVC and MinGW; build steps configure CMake, build and run CTest.
- GitHub Actions queries for the inspected develop and feature heads returned no runs; combined status and check-runs were empty. This is **no CI evidence**, not a passing build.
- The connected GitHub toolset in this session exposes no workflow-dispatch action.
- No local checkout, Qt development kit, Windows runner, PowerShell runtime or actual Windows Minecraft installation is available through this session. No build, test or Windows runtime command was executed.

## 2. Open pull requests — verified

| PR | Branch / purpose | Current state | Architect disposition |
|---|---|---|---|
| #1 | `feature/qqprisma-native-bedrock`, Bedrock integration | Open Draft; 26 commits; 6 changed files; no CI runs | Out of current Java-only product scope. Do not extend or integrate. Leave untouched pending owner decision. |
| #2 | `feature/qqprisma-system-features`, Instance DNA v1 | Open Draft; 70 commits ahead / 0 behind; 8 changed files | Independent QA required. CMake/test registration changed; no build or Qt test evidence. Do not merge yet. |
| #3 | Source/license/security audit documentation | Open Draft; 1 documentation file | Useful audit evidence, but source inspection is partial and is not a security certification. |
| #4 | `architecture/functional-matrix-contract-20261218`, functional matrix + contract | Open Draft; 3 commits ahead / 0 behind at restore; 2 files | Current architecture documentation branch. Add this checkpoint here; no merge without explicit approval. |

PR #1's out-of-scope status does not authorize closing or deleting it. No PR was merged, retargeted, closed or otherwise mutated during this restore.

## 3. P0 finding — Microsoft token persistence

The following source chain was re-read on `develop`:

1. `launcher/minecraft/auth/AccountData.cpp`: `AccountData::saveState()` serializes Microsoft token structures through `tokenToJSONV3`.
2. `tokenToJSONV3` writes `token` and `refresh_token` as JSON string values.
3. `launcher/minecraft/auth/MinecraftAccount.cpp`: `MinecraftAccount::saveToJson()` returns `data.saveState()`.
4. `launcher/minecraft/auth/AccountList.cpp`: `AccountList::saveList()` serializes account objects into the account-list JSON and writes `accounts.json` through `QSaveFile`.
5. `launcher/Application.cpp`: configures `AccountList::setListFilePath("accounts.json", true)`.

`QSaveFile` protects the write/replace operation; it does not encrypt the JSON payload. This confirms a P0 security gap against the QQPrisma requirement: tokens must never be persisted in plaintext and there must be no plaintext fallback.

Additional observations:
- `AuthFlow.cpp` uses existing Prism authentication steps and Task lifecycle. Preserve this flow unless a targeted change is proven necessary.
- The checked `vcpkg.json` does not declare a keychain/credential-store package.
- Windows-specific application linkage already exists in the launcher CMake target; exact credential API linkage and MinGW/MSVC compatibility still require validation.
- No secure-storage implementation has been added. Do not claim login is secure.

### Required implementation direction

Design a narrow `SecretStore` abstraction and remove secret material from generic account JSON persistence. For Windows, evaluate the native Windows Credential Manager API (or an explicitly justified DPAPI-backed design) against MSVC and MinGW packaging. A protected-storage failure must fail persistent sign-in safely. Existing plaintext account files must not be silently copied into a new store or retained as a fallback; define a user-visible migration/re-authentication policy before implementation.

The abstraction must cover read/write/delete, account-key namespacing, error mapping, and secret lifecycle. Tests must cover unavailable store, denied access, corrupt/missing credential, migration, logout deletion, and ensuring serialized account JSON contains no access/refresh token values. No real credentials may be used in tests.

## 4. Durable task queue (manual checkpoint; not an automated scheduler)

| Task ID | Title | Priority | Owner | Status | Dependencies / next action |
|---|---|---|---|---|---|
| QQP-SEC-001 | Design and implement Windows protected token storage | P0 | Architect + Runtime Engineer | queued | Complete API/platform design and file ownership; then feature branch and tests. |
| QQP-SEC-002 | Audit OAuth PKCE, redirect and state validation | P0 | Runtime Engineer | queued | Inspect current MSAStep/device-code flow and define exact gaps before editing. |
| QQP-QA-001 | Independent review of Instance DNA v1 PR #2 | P1 | Architect / independent QA | needs_review | Review all 8 changed files and security/path/cancellation behavior; obtain Windows build + CTest evidence. |
| QQP-CONT-001 | Provider/dependency/import-export audit | P0 | Content & Lifecycle Engineer | queued | Map current Modrinth/Flame and archive paths; no duplicate provider or Java manager. |
| QQP-ARCH-001 | Resolve C++20 brief vs C++23 source baseline | P1 | Architect + project owner | blocked | Inspect language-feature use and upstream Prism requirements; do not change CMake until decision. |
| QQP-CI-001 | Obtain a real Windows build and CTest run | P0 | Architect / CI owner | blocked | Current API query found zero runs and no dispatch action. Use an authorized real runner/UI; do not mark tests passed. |
| QQP-DOC-001 | Review and approve functional matrix/contract | P1 | Architect + both engineers | needs_review | PR #4 draft; obtain acknowledgement before treating proposed API as implementation authority. |

## 5. Responsibility and file ownership

- Runtime Engineer owns version, loader, Java runtime, launch, account/OAuth, integrity and repair behavior.
- Content & Lifecycle Engineer owns provider catalogues, dependency planning, modpacks, migration, backup/restore, worlds, configs and diagnostics.
- Architect owns shared APIs, secret-store abstraction, shared models, filesystem/archive policy, CMake/test integration and cross-module contracts.
- Do not let two workstreams edit the same file concurrently. The account persistence and authentication files are reserved for the Runtime/security workstream with architect approval.
- Do not modify `develop` or `main` directly. No merge or production action without explicit approval.

## 6. Tool and execution capability snapshot

- GitHub connector: available; repository metadata, branch/PR/file/commit/status reads and feature-branch documentation writes were available.
- GitHub Actions: workflow definition readable; no runs returned for checked SHAs; no dispatch action exposed.
- Local Windows/Qt build runner: unavailable in this session.
- Supabase, Cloudflare, TinyFish, Replit, Railway, Vercel, Firecrawl, Exa, Context7, Figma, Canva, Notion, Dropbox, Box and PostHog: not required for the immediate source audit; availability must be checked before any task depends on them.
- No project-owned Task Queue, persistent worker, scheduler, independent QA service or always-on coordinator has been verified. This Markdown checkpoint and GitHub PRs are the current durable record only.

## 7. Next execution step

Start with `QQP-SEC-001`: finish a source-level map of account load/save/refresh/logout and platform build linkage; compare Windows Credential Manager and DPAPI options for MSVC and MinGW; propose exact API and owned files; then implement on a dedicated feature branch with no plaintext fallback. In parallel, Content & Lifecycle may perform a read-only provider/archive audit on its own branch after declaring its file ownership.

Do not start P2 work until the P0 account-storage and core Java runtime baseline is stable.

## 8. Verification ledger

- [x] Correct repository and default branch confirmed through GitHub metadata.
- [x] Current `develop` HEAD recorded.
- [x] Open PRs #1–#4 enumerated and scope reviewed.
- [x] Workflow definition inspected.
- [x] Account token JSON persistence source chain verified.
- [x] C++23 CMake baseline verified.
- [ ] Build/CTest executed — not available / not run.
- [ ] Windows protected storage behavior tested — not implemented.
- [ ] Independent QA of PR #2 — pending.
- [ ] Automated task queue, worker, scheduler and restart recovery — not implemented.


## 9. P0 secret-store design research update

A direct source trace confirms the plaintext path:
`AccountData::saveState()` → `MinecraftAccount::saveToJson()` → `AccountList::saveList()` → `accounts.json`. The token helper serializes both access and refresh token strings. `QSaveFile` only performs safe file replacement; it does not encrypt the JSON.

Microsoft API research compared two Windows options:
- Credential Manager generic credential blobs are limited to 2560 bytes.
- DPAPI `CryptProtectData` protects a data blob using the current user's logon credentials by default and adds an integrity check. The machine-wide flag must not be used for per-user account tokens.

**Preferred candidate:** DPAPI CurrentUser with one versioned, encrypted per-account secret record, atomic replacement and a stable random `secretRef`. This remains a design proposal; no code has been written and no Windows API has been executed. Legacy migration must protect and read back the complete secret bundle before rewriting `accounts.json` without token fields. Any protected-store failure blocks persistent login and never triggers a plaintext fallback.

Sources:
- https://learn.microsoft.com/en-us/windows/desktop/api/dpapi/nf-dpapi-cryptprotectdata
- https://learn.microsoft.com/en-us/windows/win32/api/wincred/ns-wincred-credentialw
- https://learn.microsoft.com/en-us/windows/win32/api/wincred/nf-wincred-credwritew

### Queue update
- `QQP-SEC-001`: design research advanced; status remains `queued` pending Runtime Engineer review, exact file ownership and API approval.
- Build/CTest, DPAPI runtime, migration, logout deletion and Windows MSVC/MinGW verification remain `NOT TESTED`.


## 10. Independent QA — PR #2 Instance DNA (static review)

A read-only review was completed against all eight PR #2 changed paths, with focused inspection of `InstanceDNA.cpp`, `InstanceDNA.h`, `InstanceDNA_test.cpp` and both CMake registrations. A non-approval COMMENT review was submitted to PR #2 (review ID `6414408704`).

### Findings

1. **Cross-platform relative-path validation gap.** `isSafeRelativePath()` uses host-dependent `QDir::isAbsolutePath()` and does not explicitly reject Windows drive-qualified forms. On POSIX, a manifest value such as `C:/outside/file.jar` can remain unchanged by normalization and may pass the current predicate. Reject drive prefixes, UNC/device prefixes and alternate-separator absolute paths independent of host OS. Add POSIX and Windows regression tests.
2. **Hash read loop can exceed the configured byte budget under concurrent growth.** The scan checks initial `QFileInfo::size()`, but `hashFile()` reads until EOF without enforcing `expectedSize` or remaining byte budget. The post-read metadata check only notices growth after the extra bytes have already been read. Bound bytes read during the loop and fail immediately on growth/replacement; add a mutation test.
3. **Task cancellation coverage gap.** Current test invokes the synchronous cancellation callback; it does not exercise `InstanceDNATask::abort()` while a task is running or assert terminal cancellation state.
4. **Large-file coverage is limited.** The 2 MiB test proves chunked hashing, not near-limit or concurrent mutation behavior.

### QA status

- Static source review: completed for the reviewed paths.
- Findings: 2 implementation hardening findings + 2 test/coverage gaps.
- Review decision: COMMENT only; no approval.
- PR #2 remains Draft / `needs_review`.
- No build, Qt test, Windows MSVC/MinGW test or Linux CI was executed. Do not mark the PR passed.

### Queue update

- `QQP-QA-001`: `needs_review`; findings delivered to PR #2. Next action belongs to the PR author: fix the two findings and add regression tests, then request another independent review with Windows and Linux CI evidence.
- Architect must not edit PR #2 files concurrently with the PR author. No changes were made to PR #2 branch or `develop`.


## 11. OAuth source review update

Additional read-only inspection covered `MSAStep.cpp`, `MSADeviceCodeStep.cpp`, the root Qt dependency declaration and Qt NetworkAuth 6.8+ behavior.

- QQPrisma requires Qt 6.8 or newer and links the `NetworkAuth` component.
- `MSAStep.cpp` uses `QOAuth2AuthorizationCodeFlow` without explicitly setting PKCE.
- Qt documents S256 as the default for this flow since Qt 6.8. Qt's implementation generates state, rejects missing/mismatched callback state, generates an S256 challenge and submits the corresponding verifier.
- Therefore the authorization-code path has source-level PKCE/state protection through Qt defaults, but QQPrisma should set S256 explicitly to make the security requirement visible and regression-testable.
- `MSADeviceCodeStep.cpp` is a separate device-code grant; PKCE is not its mechanism. Device-code polling/error handling remains to be reviewed.
- No live OAuth flow was run; this is not runtime verification.

References:
- https://doc.qt.io/qt-6.8/qoauth2authorizationcodeflow.html
- https://github.com/qt/qtnetworkauth/blob/dev/src/oauth/qoauth2authorizationcodeflow.cpp

### Queue update
- `QQP-SEC-002`: source review advanced. The authorization-code flow's inherited Qt PKCE/state behavior is confirmed at source level; explicit S256 configuration and device-code flow review remain assigned to Runtime Engineer.


## 12. Task tracking adapter limitation

A GitHub Issue creation attempt for `QQP-SEC-001` returned HTTP 410: “Issues has been disabled in this repository.” No issue was created. The durable task queue therefore remains in this versioned checkpoint and PR #4; do not retry issue creation unless repository settings change.


## 13. Restore update — 2026-12-18 (supersedes earlier PR/queue snapshot above)

### Fresh GitHub state

- Canonical repository: mexicanohair2/QQprisma; default branch: develop.
- develop HEAD remains ca9f06ffbd768a261913b4b8791a84550c901584.
- The root CMakeLists.txt still sets CMAKE_CXX_STANDARD 23. The product brief's C++20 statement remains unresolved; no standard change was made.
- Branches verified:
  - architecture/functional-matrix-contract-20261218: advanced by the contract and checkpoint documentation commits recorded in PR #4; use the live branch head rather than a self-referential SHA stored inside this checkpoint.
  - feature/qqprisma-system-features: ce2057d768b9e8bd04cea4f1df14f2248efcd9e5.
  - feature/content-lifecycle-foundation: ae39b06cdd5c2c58e17a41f26eaa69c39712d8ba.
  - runtime/runtime-baseline-audit-20261218: 900d400086fcfaecb4f74ed961f9a3868c1c59b3.
  - docs/hybrid-reference-direction-20261218: 94e698196919d4293acb9b2112e73ea0599523ab.
  - docs/source-security-audit-20261218: 8f3637721482a7b1f60c56f1c231ca4f36423bbd.
  - adapt/qqprisma-branding-source-map-20261218: cc8b21b5923c0c8a8326799b95efa50f26747b66.
- PR #4 now has 11 commits ahead of develop and 0 behind. Other branch comparisons at restore: PR #2 70 ahead / 0 behind; PR #5 7 ahead / 0 behind; PR #6 6 ahead / 0 behind; PR #7 1 ahead / 0 behind.
- All seven open PRs (#1–#7) are Draft. None was merged, closed, retargeted or modified during restore except the documentation update on PR #4's existing branch.
- PR #1 remains Bedrock-only and out of current Java scope. Do not modify it.
- PR #2 has 8 changed paths: Instance DNA source/header, tests, two CMake registrations and three docs.
- PR #3 remains the source/license/security audit documentation PR.
- PR #4 contains the functional matrix, shared contract and this checkpoint.
- PR #5 contains Content & Lifecycle contract/provider-import audit documentation only.
- PR #6 contains Runtime baseline/authentication audit and checkpoint documentation only.
- PR #7 contains product-reference direction documentation only.

### CI and execution verification

- GitHub Actions workflow runs queried for develop and the current feature PR heads returned no runs.
- Combined commit statuses for develop and PR #2, #4, #5, #6 and #7 returned no status entries.
- No local checkout, Qt SDK, Windows runner, PowerShell runtime or Windows Minecraft installation is available in this session.
- No CMake configure, compilation, CTest, OAuth transaction, DPAPI call or game launch was executed.
- Empty CI/status results are NOT TESTED, not PASS.
- Repository metadata confirms GitHub Issues remain disabled. The Markdown checkpoint and PRs remain the available durable tracking records.
- No persistent scheduler, worker service, independent QA daemon or autonomous execution without an active session has been implemented or verified.

### Master architecture decision — QQP-SEC-001

The shared functional contract was updated to version 0.2 on this branch.

- Master approved DPAPI CurrentUser as the Windows protected-store architecture for implementation.
- Windows Credential Manager generic credentials were not selected because the 2560-byte credential-blob ceiling constrains the complete token bundle.
- The selected design uses a platform-neutral SecretStore boundary and a Windows DPAPI adapter, current-user scope, CRYPTPROTECT_UI_FORBIDDEN, no CRYPTPROTECT_LOCAL_MACHINE, a generated random secretRef, versioned ciphertext records and atomic ciphertext replacement.
- The API contract covers complete-bundle write/replace, read and delete; typed errors; safe migration; no plaintext fallback; no secrets in generic JSON/logs/backups/exports/diagnostics; and best-effort memory zeroization.
- Runtime Engineer owns account persistence/authentication integration and migration orchestration. Architect owns the shared SecretStore interface, typed error contract, adapter design and shared CMake/test coordination.
- Runtime and Content engineers must acknowledge the updated contract and declare file ownership before it is treated as the fully shared implementation authority.
- This is an approved architecture decision only. No SecretStore code exists yet; no DPAPI behavior or migration has been tested.

### Additional source-level security findings from PR #6 audit

- Authorization-code flow uses Qt NetworkAuth 6.8+ whose QOAuth2AuthorizationCodeFlow defaults to PKCE S256 and validates callback state. Application code does not explicitly pin S256; Runtime should set it explicitly and test the request/callback behavior.
- Device-code grant is separate and needs its own polling/error/HTTPS review.
- Runtime audit reports OAuth error handlers currently log raw response bodies. This must be sanitized before release; never log raw provider response payloads.
- No live OAuth transaction or security test was run.

### Content/provider audit findings from PR #5

- Existing Modrinth and Flame/CurseForge adapters, pack import/export tasks, dependency task, mod inventory and world/log parsing foundations were identified.
- Dedicated backup catalogue/retention, config history, persistent mod sets, confidence-scored diagnosis and a generic dependency operation planner were not confirmed in the inspected tree; this is not proof that no partial utility exists.
- The audit notes that the current CMake source contains a CurseForge key identified upstream as Prism-specific. It must not be shipped in a QQPrisma derivative. A QQPrisma-owned credential path and provider-terms review are release prerequisites. Do not copy or reuse the inherited key.
- PR #5 is documentation/audit only; no provider code or import/export behavior has been changed or tested.

### Current task queue

| Task ID | Title | Priority | Owner | Status | Next action |
|---|---|---:|---|---|---|
| QQP-SEC-001 | DPAPI-backed protected token persistence | P0 | Architect + Runtime | queued | Runtime acknowledges contract, declares exact files, then opens an implementation branch. |
| QQP-SEC-002 | OAuth hardening and diagnostic redaction | P0 | Runtime | in_progress | Explicitly pin S256, review device-code flow and replace raw response-body logging with redacted safe diagnostics; add focused tests. |
| QQP-CONT-001 | Provider/dependency/import-export audit | P0 | Content | needs_review | Review PR #5 audit, verify source mappings and acknowledge shared contract; no implementation claim. |
| QQP-CONT-002 | Replace inherited Prism-only CurseForge credential path | P0 | Content + Architect | blocked | Define QQ-owned credential configuration and release behavior; never reuse inherited credential. |
| QQP-QA-001 | Independent Instance DNA PR #2 review | P1 | Architect / independent QA | needs_review | Author must fix path-prefix and bounded-read findings, add cancellation/mutation tests, then request review with CI evidence. |
| QQP-CI-001 | Windows MSVC + MinGW build and CTest | P0 | Architect / CI owner | blocked | No workflow runs, statuses, local runner or workflow-dispatch action available in this session. |
| QQP-ARCH-001 | Resolve C++20 brief vs C++23 source baseline | P1 | Architect + project owner | blocked | Audit C++23 feature use and Prism upstream requirements; obtain owner decision before changing CMake. |
| QQP-DOC-001 | Shared contract acknowledgement | P1 | Architect + Runtime + Content | needs_review | PR #4 v0.2 is Master-approved; both workstreams must acknowledge boundaries and file ownership. |
| QQP-PROD-001 | Verify hybrid product reference requirements | P2 | Architect + product owner | queued | PR #7 records references; Dawn product/version/source is still unspecified, so do not guess window dimensions. |

### Next execution order

1. Runtime acknowledges PR #4 v0.2 and declares the exact account/authentication files for QQP-SEC-001/002.
2. Runtime implements protected persistence and OAuth redaction on a dedicated branch without overlapping Content or Architect-owned files.
3. Content acknowledges the contract and continues its provider/import audit without editing Runtime or shared CMake files.
4. PR #2 author addresses the independent review findings; Architect re-reviews only after a new commit and test evidence.
5. Obtain actual Windows MSVC and MinGW CI results before treating P0 security work or PR #2 as verified.
6. Keep PRs Draft and do not merge without explicit user approval.



### Direct source re-verification — Runtime and provider security

The Master re-fetched the following files from develop after reading PR #6 and PR #5:

- launcher/minecraft/auth/steps/MSAStep.cpp, blob SHA 51a5e5ce0c420ec97c3643cf17b0c52d0cdf4293:
  - Lines 87–90: the custom out-of-band OAuth reply handler logs reply->readAll() on request failure.
  - Lines 104–107: the HTTP server OAuth reply handler independently logs reply->readAll() on request failure.
  - The authorization-code flow constructs QOAuth2AuthorizationCodeFlow and does not explicitly call setPkceMethod() in the inspected source.
- launcher/minecraft/auth/steps/MSADeviceCodeStep.cpp, blob SHA 2b4b27e06df0ae334203a56d8c1ade025186fb18:
  - Device-code polling is a separate grant. The inspected error paths log error identifiers and network error strings, not the complete response body. Continue checking polling interval, expiration, cancellation, HTTPS and secret lifetime before closing QQP-SEC-002.
- CMakeLists.txt, blob SHA 80a78b670e68e6811034a0290a965750a4dc87aa:
  - Lines 280–282 explicitly say the embedded CurseForge key is issued specifically for Prism Launcher and must be changed for derivative work. This independently confirms QQP-CONT-002. Do not copy or reuse that key.

These are source-level findings only. No OAuth request, provider request, secret-storage call, build or test was executed.


## 14. Restore and independent review update — 2026-12-18 17:22 UTC

### Repository identity and live state

- Project remains QQPrisma; canonical repository mexicanohair2/QQprisma; default/product branch develop.
- Repository metadata confirms public, writable fork of PrismLauncher/PrismLauncher, GPL-3.0, Issues disabled, default branch develop.
- develop HEAD remains ca9f06ffbd768a261913b4b8791a84550c901584.
- Architecture branch architecture/functional-matrix-contract-20261218 remains 13 commits ahead / 0 behind. Its compare lists exactly the three architecture/documentation files already owned by this branch.
- Runtime branch runtime/oauth-log-redaction-20261218 advanced during this restore while the review was in progress. Latest observed head: ffa3e3aca34284129b478069cf84ddc7e9c96cb2, 16 commits ahead / 0 behind, 9 changed paths (8 source files plus the runtime checkpoint). Treat this as a concurrently active Runtime branch; re-fetch its head before any subsequent review.
- Other observed branch heads: Content feature/content-lifecycle-foundation = 38bc3b7d41ea7498139064dd1a432cfbe056f73f; Runtime audit runtime/runtime-baseline-audit-20261218 = 900d400086fcfaecb4f74ed961f9a3868c1c59b3; Instance DNA feature/qqprisma-system-features = ce2057d768b9e8bd04cea4f1df14f2248efcd9e5.
- Open PRs #1–#8 are all Draft and target develop. No PR was merged or closed. PR #1 remains Bedrock-only and out of Java scope.
- GitHub Actions query still returns zero workflow runs. No check-run/status evidence was available. No build, CTest, OAuth integration or Windows runtime test was executed.

### QQP-SEC-002 — Runtime OAuth log redaction

PR #8: https://github.com/mexicanohair2/QQprisma/pull/8

- Latest observed head ffa3e3aca34284129b478069cf84ddc7e9c96cb2.
- Compare: 16 commits ahead / 0 behind; nine changed paths:
  - launcher/minecraft/auth/Parsers.cpp
  - launcher/minecraft/auth/steps/EntitlementsStep.cpp
  - launcher/minecraft/auth/steps/LauncherLoginStep.cpp
  - launcher/minecraft/auth/steps/MSADeviceCodeStep.cpp
  - launcher/minecraft/auth/steps/MSAStep.cpp
  - launcher/minecraft/auth/steps/MinecraftProfileStep.cpp
  - launcher/minecraft/auth/steps/XboxAuthorizationStep.cpp
  - launcher/minecraft/auth/steps/XboxUserStep.cpp
  - docs/architecture/runtime/OAUTH_LOG_REDACTION_CHECKPOINT.md
- Independent static review re-fetched all eight changed source files at the latest observed head. It found no remaining logging of raw response byte arrays, parsed OAuth error_description or provider error strings in the touched chain. Json::requireDocument(...).error() contains parser-generated status/offset/reason rather than the original response bytes.
- COMMENT reviews were submitted (not approvals): review IDs 6414919893 (earlier head; superseded by later pushes) and 6414941020 (latest observed head). The latest review found no clear source-level blocker but requires refreshed PR description/checkpoint because both still list only the original two source files. They must document all eight source files and nine total paths, including the new Parsers.cpp change.
- Regression tests, Windows MSVC build and CTest remain unverified. PR #8 remains Draft / needs_review. Do not treat log redaction as complete authentication security: plaintext token persistence remains P0, and explicit PKCE S256 pinning remains outstanding.

### QQP-QA-001 — Instance DNA PR #2 re-check

- Current PR #2 head remains ce2057d768b9e8bd04cea4f1df14f2248efcd9e5; compare remains 70 ahead / 0 behind with eight changed paths.
- Re-fetched launcher/qqsystems/InstanceDNA.cpp (blob 7fc33c239140d88b4223466cc70a7c35489f47a0) and tests/InstanceDNA_test.cpp (blob a4aad03eaa93595b92a48d75b046d5dee75fd479).
- Both prior independent QA defects remain present:
  1. isSafeRelativePath() still relies on host-dependent QDir::isAbsolutePath() and normalization; no cross-platform drive/UNC/device-prefix rejection is visible.
  2. hashFile() still reads chunks until EOF without enforcing expectedSize or a running byte budget; post-read metadata checks happen after reading.
- Test file still has only the synchronous cancellation callback test and 2 MiB chunked hashing test; no running-task abort/terminal-state test or concurrent-growth regression test was found.
- Existing COMMENT review on PR #2 remains applicable. No source fix or test evidence was found; keep needs_review and do not approve.

### Updated task queue

| Task ID | Title | Priority | Owner | Status | Next action |
|---|---|---:|---|---|---|
| QQP-SEC-001 | DPAPI protected token persistence + safe legacy migration | P0 | Architect + Runtime | queued / blocked on ownership handoff | Runtime must acknowledge contract v0.2 and declare exact account/auth integration files; then implement on a separate branch. |
| QQP-SEC-002 | OAuth log redaction | P0 | Runtime + Architect QA | needs_review | Runtime must refresh PR #8 description/checkpoint for the 9 actual paths, add feasible regression coverage and obtain Windows CI. |
| QQP-CONT-001 | Provider/dependency/import-export audit | P0 | Content | needs_review | Review latest PR #5 audit and acknowledge contract; source/provider implementation is not yet verified. |
| QQP-CONT-002 | Replace inherited Prism-only CurseForge credential path | P0 | Content + Architect | blocked | Define QQ-owned credential configuration and safe missing-key behavior; never reuse inherited credential. |
| QQP-QA-001 | Instance DNA path and bounded-read fixes | P1 | Architect / author | needs_review | Fix both confirmed source defects and add cross-platform, concurrent-growth and task-abort tests; then request re-review. |
| QQP-CI-001 | Windows MSVC + MinGW build and CTest | P0 | CI owner / project owner | blocked | No workflow runs, check-runs, local Windows runner or dispatch action available in this session. |
| QQP-ARCH-001 | C++20 brief vs C++23 source baseline | P1 | Architect + project owner | blocked | Audit C++23 feature use and upstream requirement; obtain owner decision before changing CMake. |
| QQP-DOC-001 | Shared contract acknowledgement | P1 | Architect + Runtime + Content | needs_review | Contract v0.2 and DPAPI architecture decision are recorded; both workstreams still need to acknowledge ownership boundaries. |
| QQP-PROD-001 | Hybrid product-reference requirements | P2 | Architect + project owner | queued | Product/version/source remain unspecified; do not infer dimensions or UI behavior. |

### Autonomous execution and tool capability

- The repository contains .github/workflows/build.yml with Windows MSVC and MinGW build/test jobs, but no Actions runs have been recorded for the inspected branches.
- The connected GitHub toolset exposes repository/branch/PR/file/status reads and feature-branch documentation/source writes. No workflow-dispatch action was found.
- No local compiler, Qt SDK, Windows runner, PowerShell, or game installation is available in this session.
- No project-owned durable task queue, worker adapter, scheduler, restart recovery service, independent QA daemon or autonomous execution without an open session has been implemented or verified.
- Current durable state remains Markdown checkpoints and GitHub PRs. Do not claim always-on autonomy.

### Next execution order

1. Runtime updates PR #8's stale description/checkpoint and provides feasible regression coverage plus Windows CI evidence.
2. Runtime declares exact account persistence/authentication file ownership for QQP-SEC-001; only then should shared SecretStore implementation begin.
3. Content acknowledges contract v0.2 and resolves the QQ-owned CurseForge credential design.
4. PR #2 author fixes path-prefix validation and read-budget enforcement; add abort and concurrent-mutation tests; Architect repeats independent review.
5. Obtain real Windows MSVC/MinGW build and CTest results. Do not merge any Draft PR without explicit user approval.


## 15. Workstream refresh — PR #8, #9 and Content acknowledgement (2026-12-18 17:24 UTC)

### Live branch and PR deltas

- Architecture branch current head before this checkpoint update: 4499ac87d1874e63724b821fe126f0af9ebd0b59; compare is 14 ahead / 0 behind, still exactly the three owned documentation paths.
- Content branch head: 2d654b48905d7f83852804aef13186956cbe4011; compare 9 ahead / 0 behind, two documentation paths. The latest one-commit update adds dependency traversal design constraints and Content acknowledgement evidence.
- Runtime OAuth redaction branch head: 8fb3c6973293cbf5c8a2b3076815158462cb43e0; compare 18 ahead / 0 behind, eight source files plus one checkpoint. Two commits after ffa3 changed only the Runtime checkpoint; the PR description and checkpoint now enumerate all nine paths and accurately record three COMMENTED reviews. A follow-up COMMENT review 6414965064 confirms the documentation refresh. Source changes remain statically reviewed; no build/test evidence.
- New Runtime branch: runtime/java-checker-env-log-redaction-20261218, head 1cfb20e62fc3335002d13f1dc1a76871b4a7be9a; compare 2 ahead / 0 behind, two paths. Existing Draft PR #9 was discovered after the initial create-PR attempt returned 422 because it already existed.
- PR #9 independent static review submitted as COMMENT review 6414973759. The patch removes explicit QProcess environment and host system environment dumps from JavaChecker::error(FailedToStart), preserving the existing process error diagnostic and Result errorLog assignment. No Java discovery/launch behavior changed in the diff. No compiler, CMake, unit test, CTest or Windows runtime test was executed.
- PR #5 Content branch current head 2d654b48905d7f83852804aef13186956cbe4011; compare 9 ahead / 0 behind. A follow-up Master COMMENT review 6414979245 covers the new dependency-planner constraints and verified Content acknowledgement. The PR body still incorrectly says 6 commits ahead; the Content contract header still says pending Master review although Master review is now recorded. Runtime acknowledgement remains outstanding.
- PR #4 now has verified Content acknowledgement comment 7847976385. It accepts the ownership boundaries and proposes five new DependencyPlanner files only, subject to Architect confirmation. This satisfies the Content acknowledgement gate; it does not authorize shared CMake/test registration or existing shared-header edits.
- All open PRs #1–#9 remain Draft; none is merged. The new PR #9 is included in the live PR inventory. GitHub Actions still returns zero workflow runs.

### Updated queue disposition

| Task ID | Title | Priority | Owner | Status | Next action |
|---|---|---:|---|---|---|
| QQP-SEC-001 | DPAPI protected token persistence + safe legacy migration | P0 | Architect + Runtime | blocked / queued | Runtime acknowledgement of contract v0.2 and exact account/auth file ownership are still required. |
| QQP-SEC-002 | OAuth log redaction across Microsoft/Xbox/Minecraft chain | P0 | Runtime + Architect QA | needs_review | Static review found no clear blocker; obtain Windows MSVC build/CTest and add regression coverage if practical. |
| QQP-SEC-003 | Java checker environment-log redaction | P1 | Runtime + Architect QA | needs_review | PR #9 static COMMENT review complete; obtain Windows build/CTest evidence. |
| QQP-CONT-001 | Provider/dependency/import-export audit | P0 | Content + Architect | needs_review | Content acknowledgement is complete; refresh PR body/status wording and wait for Runtime acknowledgement and concrete C++ API/file confirmation. |
| QQP-CONT-002 | Replace inherited Prism-only CurseForge credential path | P0 | Content + Architect | blocked | Owner must select QQ-owned credential/distribution model or fail-closed provider-disabled build. |
| QQP-QA-001 | Instance DNA path and bounded-read fixes | P1 | Architect / author | needs_review | Both defects still present at the latest inspected source SHA; author must fix and add cross-platform, concurrent-growth and task-abort tests. |
| QQP-CI-001 | Windows MSVC + MinGW build and CTest | P0 | CI owner / project owner | blocked | No workflow runs, check-runs, local Windows runner or dispatch action available. |
| QQP-ARCH-001 | C++20 brief vs C++23 source baseline | P1 | Architect + project owner | blocked | Audit C++23 feature use and Prism upstream requirement; obtain owner decision before changing CMake. |
| QQP-DOC-001 | Shared contract acknowledgement | P1 | Architect + Runtime + Content | in_progress | Content acknowledgement verified; Runtime acknowledgement still outstanding. |
| QQP-PROD-001 | Hybrid product-reference requirements | P2 | Architect + project owner | queued | Product/version/source remain unspecified; do not infer dimensions or UI behavior. |

### Review status and safety boundary

- PR #8 and #9 received COMMENT reviews only; neither was approved.
- PR #5 received COMMENT reviews only; no provider/content code implementation was reviewed or accepted.
- PR #2's previously submitted independent review remains applicable; its two P1 findings remain present in source.
- No changes were made to develop, main, production data, Bedrock code or another repository.
- No build, CTest, live OAuth, provider API, archive fuzz, Java runtime or Minecraft launch test was executed.
- No permanent scheduler, worker service, independent QA daemon or autonomous execution without an active chat exists. Current durable state is this versioned checkpoint and GitHub PRs.


## 16. Master API confirmation and next implementation handoff — 2026-12-18 17:26 UTC

### DependencyPlanner — implementation gate satisfied

Master inspected the live develop source and confirmed:

- launcher/Result.h defines Result<T, E = QString> as std::expected<T, E> and includes <expected>.
- Root CMakeLists.txt explicitly sets CMAKE_CXX_STANDARD 23 and CMAKE_CXX_STANDARD_REQUIRED true.
- ModPlatform::Dependency, DependencyType, ResourceProvider and IndexedVersion are existing value types in launcher/modplatform/ModIndex.h.
- ResourceAPI already exposes DependencySearchArgs and getDependencyVersion(); no second provider network client is needed.
- Existing GetModDependenciesTask remains an asynchronous UI-oriented fetch task; the new planner is a separate pure graph/planning layer.
- tests/CMakeLists.txt uses the *_test.cpp naming convention and TEST_SOURCES registration.

The shared contract was extended with section 8, including concrete C++ data types, signatures, graph semantics, deterministic ordering, compatibility behavior, budget rules, diagnostics and fixture test matrix.

**Master approves the first Content implementation window in exactly five new files:**

1. launcher/modplatform/DependencyPlan.h
2. launcher/modplatform/DependencyPlan.cpp
3. launcher/modplatform/DependencyPlanner.h
4. launcher/modplatform/DependencyPlanner.cpp
5. tests/DependencyPlanner_test.cpp

All five paths were checked against the current Content branch tree at 2d654b48905d7f83852804aef13186956cbe4011 and were absent. The Content proposal's tests/tst_DependencyPlanner.cpp was corrected to tests/DependencyPlanner_test.cpp to match the repository harness.

Content may implement these five new files on its isolated branch. Architect retains launcher/CMakeLists.txt source registration, tests/CMakeLists.txt test registration, shared headers/types, PathPolicy/ArchivePolicy and OperationPlan/OperationJournal/transaction infrastructure. Any required edit outside the five new files must be raised for ownership coordination before editing. This is API/file-ownership approval only; no implementation, build, tests or merge is claimed.

Comments recording the handoff were posted to PR #4 and PR #5 (comment IDs 7848138508 and 7848139226).

### C++20 vs C++23 — source evidence

The conflict is now confirmed beyond the root CMake setting:

- Root CMakeLists.txt sets CMAKE_CXX_STANDARD 23.
- launcher/Result.h includes <expected> and aliases Result<T> to std::expected<T, E>, which is a C++23 standard-library facility.
- The current shared Content contract and source APIs use this Result alias.

Therefore, the checked source tree is currently C++23-dependent. A C++20 downgrade is not a harmless CMake edit; it would require replacing/backporting the Result abstraction and auditing every use across the fork. Keep C++23 as the verified build baseline until the project owner explicitly decides whether the product passport should be updated or a broader C++20 port is required. No CMake standard change was made.

### Live workstream state at handoff

- PR #4 architecture branch was advanced with the contract addendum; re-fetch its live head and compare before relying on any stored SHA.
- PR #5 Content branch is 9 commits ahead / 0 behind. Content acknowledgement is verified; Master COMMENT review 6414979245 is recorded. PR body still says 6 commits ahead and the contract header still says pending Master review; Content was asked to correct both. Runtime acknowledgement remains outstanding.
- PR #8 OAuth redaction branch is 18 commits ahead / 0 behind at head 8fb3c6973293cbf5c8a2b3076815158462cb43e0. Its source diff has eight files and the checkpoint/PR body now lists all nine paths. Three static COMMENT reviews are recorded; no build/CTest/OAuth integration evidence.
- PR #9 Java checker environment-log redaction branch is 2 commits ahead / 0 behind at head 1cfb20e62fc3335002d13f1dc1a76871b4a7be9a. Static COMMENT review 6414973759 is recorded; no build/CTest/Windows runtime evidence.
- PR #2 Instance DNA still has both previously reported source defects and no added regression tests.
- GitHub Actions still returns zero workflow runs. No local Windows/Qt runner or workflow-dispatch action is available.

### Immediate next action

Content can begin the five-file DependencyPlanner implementation now. Runtime still needs to acknowledge contract v0.2 and declare exact account/authentication file ownership before QQP-SEC-001 implementation. Architect will review new Content files and handle CMake/test registration after the implementation arrives. Continue to keep all PRs Draft and do not merge without explicit user approval.


## 17. Live-state restore — 2026-12-18 (current session)

### Repository and pull-request inventory

- Repository identity re-confirmed: `mexicanohair2/QQprisma`; default/working base remains `develop`.
- `develop` HEAD is still `ca9f06ffbd768a261913b4b8791a84550c901584`.
- Open PRs #1–#9 were fetched individually. All nine are open Draft PRs; none is merged.
- At the start of this restore, PR #4 head was `4d2549b910fec201c722997cce351126408c7c2e`; it compared as 17 ahead / 0 behind, exactly the three Master-owned documentation files. This checkpoint refresh is the subsequent Master-owned documentation commit.
- PR #5 Content branch remains 9 ahead / 0 behind with exactly two documentation files. Its current PR body still incorrectly says 6 commits ahead. The Content contract still contains older wording referring to the shared contract as a proposal/pending Master approval in places; the five-file implementation authorization is now in PR #4 section 8 and handoff comments. Content should reconcile its stale metadata/document wording before treating the documents as final.
- PR #6 Runtime baseline audit remains documentation-only, 6 ahead / 0 behind. No Runtime acknowledgement of contract v0.2 or exact account/authentication file ownership was found in PR #4 comments during this restore.
- PR #8 remains 18 ahead / 0 behind with eight source files and one checkpoint; static COMMENT reviews are recorded, but no build/CTest/OAuth integration evidence exists.
- PR #9 remains 2 ahead / 0 behind with one source file and one checkpoint; static COMMENT review is recorded, but no build/CTest/Windows runtime evidence exists.
- PR #2 remains 70 ahead / 0 behind with Instance DNA source/tests. Previously recorded cross-platform path and bounded-read findings remain open pending author changes and re-review.
- New branch `adapt/qqprisma-branding-source-map-20261218` was discovered: 5 ahead / 0 behind, two documentation-only files (`docs/BRANDING_ADAPTATION_SOURCE_MAP.md`, `docs/DEPENDENCY_SUBMODULE_LICENSE_AUDIT.md`). It is a separate branding/source-map workstream; Master did not edit or take ownership of it. It records unresolved identity, credential and asset-license decisions; no application code changes are present.

### DependencyPlanner handoff re-check

- All five approved Content implementation paths were checked on the live Content branch and are still absent:
  - `launcher/modplatform/DependencyPlan.h`
  - `launcher/modplatform/DependencyPlan.cpp`
  - `launcher/modplatform/DependencyPlanner.h`
  - `launcher/modplatform/DependencyPlanner.cpp`
  - `tests/DependencyPlanner_test.cpp`
- Therefore, implementation has not started at the latest fetched Content branch state. The API/file-ownership gate is approved, but no implementation or tests are claimed.
- Runtime acknowledgement remains outstanding for the shared contract/DPAPI workstream. QQP-SEC-001 stays blocked; do not start shared SecretStore implementation before the agreed Runtime file ownership is explicit.

### CI and independent verification

- Combined commit-status lookups for `develop`, PR #2, #4, #5, #6, #8 and #9 heads returned empty status-check arrays.
- Commit workflow-run lookup for the current `develop` SHA returned zero runs. Prior checkpoint evidence also records zero workflow runs for inspected PR heads.
- This is no CI evidence, not a passing CI result. No local Windows/Qt compiler or test runner is available in this session; no build or CTest was executed.

### Queue refresh

| Task ID | Title | Priority | Status | Current next action |
|---|---|---:|---|---|
| QQP-SEC-001 | DPAPI protected token persistence + safe legacy migration | P0 | blocked | Obtain Runtime acknowledgement of contract v0.2 and exact account/auth file ownership. |
| QQP-SEC-002 | OAuth log redaction | P0 | needs_review | Static reviews recorded; obtain Windows MSVC build/CTest and focused regression evidence. |
| QQP-SEC-003 | Java checker environment-log redaction | P1 | needs_review | Static review recorded; obtain Windows build/CTest. |
| QQP-CONT-001 | DependencyPlanner first implementation | P0 | queued / awaiting Content | Five-file implementation boundary approved; Content must push implementation and tests on its isolated branch. |
| QQP-CONT-002 | Replace inherited Prism-only CurseForge credential path | P0 | blocked | Requires QQ-owned credential/distribution decision or fail-closed provider-disabled build. |
| QQP-QA-001 | Instance DNA path and bounded-read fixes | P1 | needs_review | Author must fix cross-platform path validation and enforce byte budget during reads; add concurrent-growth and task-abort tests. |
| QQP-CI-001 | Windows MSVC + MinGW build and CTest | P0 | blocked | No workflow runs/status checks or local Windows runner available; obtain external CI execution. |
| QQP-ARCH-001 | C++20 brief vs C++23 source baseline | P1 | blocked | Source requires C++23; project owner decision remains required. |
| QQP-DOC-001 | Shared contract acknowledgement | P1 | in_progress | Content acknowledgement is present; Runtime acknowledgement remains missing. |
| QQP-PROD-001 | Hybrid product-reference requirements | P2 | queued | Product/version/source and owner decisions remain unspecified. |

### Restore safety statement

- No changes were made to `develop`, `main`, Bedrock PR #1, production data, or another repository.
- No PR was merged, closed, or marked ready.
- No source code, CMake, credentials, or runtime settings were changed.
- This section is a factual checkpoint update on the Master architecture branch only.


## 18. Additional Runtime branch discovered during final restore check

- A new branch appeared in the live branch list after the initial inventory: `runtime/java-runtime-fallback-20261218`.
- Compare to `develop`: 1 commit ahead / 0 behind; exactly one modified source file: `launcher/minecraft/launch/AutoInstallJava.cpp`.
- Static source comparison shows the Java runtime download failure handler now removes the failed partial installation, emits a generic warning and advances to the next compatible Java major instead of immediately failing the launch step with the raw download reason. The previous separate failed-signal connection to `tryNextMajorJava` was consolidated into this handler.
- This is a Runtime-owned source change. Master did not edit it, create a PR, or claim runtime correctness. No build, CTest, download failure simulation or Windows test was run.
- The branch is now represented by Draft PR #10: `https://github.com/mexicanohair2/QQprisma/pull/10`. The PR compares 3 commits ahead / 0 behind and contains exactly the source file plus its Runtime checkpoint. Its PR description records the implementation root cause and accurately states that build/tests have not run.
- Master independently inspected the implementation commit and `Task::emitFailed()` in `develop`, confirming that the child task enters Failed before emitting `failed`; the former parent failure callback therefore prevented the later fallback callback from passing the parent's running-state guard. The new handler cleans the partial runtime, logs a fixed warning and tries the next compatible major while the parent remains running.
- Master submitted a non-approval COMMENT review on PR #10 (review ID `6415254757`). No obvious static blocker was found in the focused diff. Focused regression tests are still required for next-major fallback, partial-download cleanup, abort/cancellation and exhaustion of compatible majors. No build, CTest, Java metadata integration or Windows runtime test was run.
- Treat PR #10 as `needs_review`; keep Draft and do not merge until the focused tests, Windows build/CTest and independent review are complete.


## 19. Live restore and execution — 2026-12-18 (20:44–20:47 local)

### Repository and PR restore

- Project identity remains QQPrisma: mexicanohair2/QQprisma; base branch develop remains ca9f06ffbd768a261913b4b8791a84550c901584.
- Open Draft PRs #1–#10 were fetched again; none is merged. PR #11 does not appear in the fetched inventory.
- PR #4 Master contract branch remains 21 commits ahead / 0 behind, with exactly three documentation files.
- PR #5 Content branch has materially advanced: 26 commits ahead / 0 behind, exactly seven paths (two docs + the five approved DependencyPlanner implementation/test files). Latest compare head: 88c5d79934e7f0be60d1a9b87bd5ba22f653648b.
- All five approved DependencyPlanner files are now present on Content's isolated branch. The current PR #5 body describes the implementation and verification limits accurately.
- PR #10 Java runtime fallback remains Draft, 3 commits ahead / 0 behind. No CI status checks are present for its implementation commit.

### DependencyPlanner independent QA — PR #5

- Master fetched and inspected all five implementation/test files and compared them with the shared contract and the actual ModIndex.h types on develop.
- Confirmed a blocking logic defect in launcher/modplatform/DependencyPlanner.cpp: compatibility diagnostics are generated for every input.nodes entry, although install selection is restricted to roots plus the REQUIRED dependency closure. Consequently, an unselected OPTIONAL or unrelated candidate with incompatible/unknown Minecraft or loader metadata can block the whole plan even though it is excluded from installOrder.
- A focused review comment was posted to PR #5 (comment ID 7848626623). It requests compatibility enforcement only for selected nodes (or non-blocking advisory diagnostics for unselected candidates) and regression tests for optional incompatible/unknown metadata vs selected REQUIRED metadata.
- Additional coverage requests were recorded for EMBEDDED/TOOL/INCLUDE/UNKNOWN preservation and declaration-target mismatch cases.
- Architect-owned CMake/test registration is still absent on develop; no build or CTest was run. The 19 test slots are source code only, not executed tests.
- PR #5 remains Draft and needs_review; no merge or implementation acceptance is claimed.

### ArchiveReader shared-infrastructure correction — PR #12

- Content's archive audit finding was independently confirmed against develop: ArchiveReader::parse(Result<bool> callback) previously returned success after any terminal readNextHeader() status, conflating ARCHIVE_EOF, callback early stop and parser errors.
- A separate Master-owned branch was created: master/archive-reader-header-status-20261218.
- Changed launcher/archive/ArchiveReader.cpp: retain terminal header status; accept only ARCHIVE_EOF as normal completion; preserve callback-requested early stop as success; propagate all other terminal statuses as an error.
- Added tests/ArchiveReader_test.cpp with source fixtures for clean EOF, callback early stop, truncated next header and truncated entry data; registered it in tests/CMakeLists.txt.
- Draft PR #12 created: https://github.com/mexicanohair2/QQprisma/pull/12; head 05c9dfc2ec51ad84acc30463a26e71c30413e7f9; compare 4 commits ahead / 0 behind; exactly three files.
- Source and test files plus CMake registration were fetched back from GitHub. No compiler, Qt build, CTest, archive fuzzing or Windows run was available. TAR fixture behavior is therefore unverified until executed.
- PR #12 remains Draft / needs_review; no merge requested. Existing secure extraction flags and path checks were not modified.
- The separate possible partial-current-entry cleanup gap remains unconfirmed and is not included in PR #12.

### Updated queue

| Task ID | Title | Priority | Status | Next action |
|---|---|---:|---|---|
| QQP-SEC-001 | DPAPI protected token persistence + safe legacy migration | P0 | blocked | Runtime must acknowledge contract v0.2 and list exact owned auth/account files. |
| QQP-SEC-002 | OAuth log redaction | P0 | needs_review | Obtain Windows MSVC build/CTest and focused regression evidence. |
| QQP-SEC-003 | Java checker environment-log redaction | P1 | needs_review | Obtain Windows build/CTest. |
| QQP-CONT-001 | DependencyPlanner | P0 | needs_review | Content fixes optional/unselected compatibility blocking and adds regression tests; Architect then coordinates CMake registration. |
| QQP-CONT-002 | Replace inherited Prism-only CurseForge credential path | P0 | blocked | Owner decision: QQ-owned credential/distribution model or fail-closed provider-disabled build. |
| QQP-QA-001 | Instance DNA path and bounded-read fixes | P1 | needs_review | Author fixes cross-platform paths and bounded reads; add concurrent-growth and task-abort tests. |
| QQP-ARCHIVE-001 | ArchiveReader terminal status propagation | P1 | needs_review | Run PR #12 Qt/CTest fixtures on Windows and Linux; independently review fixture behavior. |
| QQP-CI-001 | Windows MSVC + MinGW build and CTest | P0 | blocked | No workflow runs/status checks or local Windows runner available. |
| QQP-ARCH-001 | C++20 brief vs C++23 source baseline | P1 | blocked | Owner decision remains required. |
| QQP-DOC-001 | Shared contract acknowledgement | P1 | in_progress | Content acknowledgement is present; Runtime acknowledgement still outstanding. |
| QQP-PROD-001 | Hybrid product-reference requirements | P2 | queued | Product/version/source and owner decisions remain unspecified. |

### Session safety and limits

- No changes were made to develop, main, Bedrock PR #1, credentials, production data or another repository.
- Changes are isolated to the Master architecture documentation branch and the new Master archive-fix branch.
- No PR was merged or marked ready. No test/build pass is claimed.


## 20. Archive fixture sanity check — 2026-12-18

- Used the available system libarchive 3.7.4 shared library through its C API to exercise the exact TAR byte layouts generated by the new ArchiveReader test fixture helpers.
- Valid TAR: first header returned ARCHIVE_OK, data skip returned ARCHIVE_OK, next header returned ARCHIVE_EOF.
- Truncated next header: first entry parsed and skipped; next header returned ARCHIVE_FATAL with "Truncated tar archive".
- Truncated entry data: first header parsed; data skip returned ARCHIVE_FATAL with "Truncated input file".
- This is a focused fixture-format sanity check against libarchive itself. It is not a build or execution of the project's C++/Qt test executable, and does not replace CTest or Windows CI.
- PR #12 description was updated to distinguish this verified fixture behavior from the still-unrun Qt test suite.


## 21. Live restore and additional ArchiveReader correction — 2026-12-18 (latest session)

### Repository and open PR inventory

- Project: QQPrisma; repository: `mexicanohair2/QQprisma`; base branch: `develop`.
- `develop` HEAD remains `ca9f06ffbd768a261913b4b8791a84550c901584`.
- Live open PR inventory now includes PRs #1–#12. All fetched PRs remain open Draft; no merge was performed.
- PR #4 remains the Master architecture/checkpoint branch, 23 commits ahead / 0 behind before this checkpoint update.
- PR #5 Content branch advanced to `a2f13c1507f8935b9d27e71c905889455644b5dc`, 29 commits ahead / 0 behind, exactly seven changed paths (two docs + five approved DependencyPlanner files).
- PR #11 now exists as a Runtime documentation-only audit of Java compatibility aggregation. It identifies concatenation of Java major lists from active component patches as an unresolved semantic question, not a confirmed launch defect. No build, CTest, live metadata integration or Minecraft launch test is claimed.
- PR #12 ArchiveReader branch has been extended; latest commit after this checkpoint entry is recorded in its live PR. It remains Draft.

### DependencyPlanner — current independent QA

- Re-fetched all five approved Content implementation/test files at PR #5 head `a2f13c1507f8935b9d27e71c905889455644b5dc`.
- The previously reported blocking compatibility defect remains present in `launcher/modplatform/DependencyPlanner.cpp`: the compatibility loop still iterates over every `input.nodes` entry rather than the selected roots + REQUIRED dependency closure.
- The current optional-dependency test only uses compatible metadata and therefore does not catch the defect. No regression test exists for an incompatible or unknown-metadata OPTIONAL/unselected candidate.
- Required-root incompatibility and unknown metadata tests exist; they verify that selected root candidates block.
- No corrective source change has been observed. The earlier focused review comment remains applicable; PR #5 stays Draft / needs_review. Architect-owned CMake registration is still not present on `develop`; no build or CTest was run.

### ArchiveReader — expanded correction on PR #12

- A second unchecked terminal-header path was found in `ArchiveReader::goToFile()`: the previous loop treated every non-`ARCHIVE_OK` status as normal search exhaustion and returned `File not found`, hiding malformed/truncated archive errors.
- Extended the Master-owned PR #12 branch to retain `headerStatus`, return `File not found` only for `ARCHIVE_EOF`, and propagate other statuses as a failed `Result` with the libarchive error.
- Added two Qt source regression tests:
  - clean archive EOF when the requested file is absent still returns `File not found`;
  - truncated next header during a missing-file lookup returns an archive-header error, not `File not found`.
- Latest changed files remain exactly three: `launcher/archive/ArchiveReader.cpp`, `tests/ArchiveReader_test.cpp`, `tests/CMakeLists.txt`.
- Latest source/test blobs were fetched back from GitHub and inspected. Branch compare is 6 commits ahead / 0 behind at commit `2e5360174fae459858ef7105ae0160ad2a009956`.
- The libarchive 3.7.4 C API fixture sanity check from section 20 still applies to the fixture byte layouts. The two new `goToFile()` test assertions have not been executed in the project Qt test executable.
- No Qt build, CTest, Windows runtime or CI run is available. PR #12 remains Draft / needs_review; do not merge without user approval.

### CI and verification limits

- Latest inspected PR #4, #5, #10, #11 and #12 commit status arrays were empty; workflow-run lookups returned no runs for inspected heads.
- This is absence of CI evidence, not a passing CI result.
- Local environment still has libarchive 3.7.4 but no discoverable Qt6Core package and no Windows runner. No application build or CTest is claimed.

### Queue refresh

| Task ID | Title | Priority | Status | Next action |
|---|---|---:|---|---|
| QQP-SEC-001 | DPAPI protected token persistence + safe legacy migration | P0 | blocked | Runtime acknowledgement of contract v0.2 and exact account/auth file ownership still required. |
| QQP-SEC-002 | OAuth log redaction | P0 | needs_review | Obtain Windows MSVC build/CTest and focused regression evidence. |
| QQP-SEC-003 | Java checker environment-log redaction | P1 | needs_review | Obtain Windows build/CTest. |
| QQP-CONT-001 | DependencyPlanner | P0 | needs_review | Content fixes selected-closure compatibility blocking and adds OPTIONAL incompatible/unknown regression tests; Architect then handles CMake registration. |
| QQP-CONT-002 | Replace inherited Prism-only CurseForge credential path | P0 | blocked | Owner decision: QQ-owned credential/distribution model or fail-closed provider-disabled build. |
| QQP-QA-001 | Instance DNA path and bounded-read fixes | P1 | needs_review | Fix platform-independent path validation and enforce byte budget during reads; add concurrent-growth and task-abort tests. |
| QQP-ARCHIVE-001 | ArchiveReader terminal status propagation | P1 | needs_review | Run all six Qt ArchiveReader tests via CTest on Windows and Linux; inspect any failures. |
| QQP-CI-001 | Windows MSVC + MinGW build and CTest | P0 | blocked | No workflow runs/status checks or local Windows runner available. |
| QQP-ARCH-001 | C++20 brief vs C++23 source baseline | P1 | blocked | Owner decision remains required; current source uses C++23 `std::expected`. |
| QQP-DOC-001 | Shared contract acknowledgement | P1 | in_progress | Content acknowledgement is present; Runtime acknowledgement remains outstanding. |
| QQP-PROD-001 | Hybrid product-reference requirements | P2 | queued | Product/version/source and owner decisions remain unspecified. |

### Safety

- No changes to `develop`, `main`, Bedrock PR #1, credentials, production data or another repository.
- No PR merged, closed or marked ready.
- PR #12 changes are isolated to the Master-owned branch; PR #5 Content files were inspected only.


## 22. DependencyPlanner compatibility contract clarification — 2026-12-18

- Content replied on PR #5 that its all-node compatibility loop follows the literal shared-contract rule in section 8.4.5: every supplied node receives compatibility validation, and incompatible/unknown metadata is blocking.
- Master re-read the complete contract and confirms this is correct. The earlier independent QA statement that an unselected OPTIONAL candidate must not block was inconsistent with the approved contract and is withdrawn as a code defect.
- The contract was clarified in this Master branch: every node deliberately supplied in `input.nodes`, including OPTIONAL-only and nodes outside the selected REQUIRED install closure, must pass compatibility preflight. OPTIONAL controls automatic installation only; it does not exempt a supplied candidate from compatibility validation.
- Callers must pass a deliberate candidate set and must not mix unrelated search results into the planner input. If product requirements later prefer non-blocking optional suggestions, that is a semantic contract change requiring owner approval and updated tests, not an implementation-only adjustment.
- PR #5 current source behavior is consistent with the clarified rule. Request Content to add regression tests proving: incompatible OPTIONAL candidate blocks with `IncompatibleArtifact`; unknown OPTIONAL candidate blocks with `UnknownCompatibility`; OPTIONAL candidate remains excluded from `installOrder`. Existing selected REQUIRED incompatibility/unknown tests remain valid.
- Previous Master comment 7848626623 on PR #5 was corrected to withdraw the false-positive finding. No Content source files were changed by Master.
- Latest PR #5 head at this review: `a2f13c1507f8935b9d27e71c905889455644b5dc`, 29 commits ahead / 0 behind. No build/CTest/CI evidence exists.


## 23. Final verification pass — 2026-12-18

### ArchiveReader fixture verification

- Re-ran the generated clean TAR and truncated-next-header TAR byte layouts through the system libarchive 3.7.4 C API.
- Clean missing-file search: first header `ARCHIVE_OK`, entry skip `ARCHIVE_OK`, terminal header `ARCHIVE_EOF`; the corrected `goToFile()` path therefore returns the normal `File not found` result.
- Truncated-header missing-file search: first header `ARCHIVE_OK`, entry skip `ARCHIVE_OK`, terminal header `ARCHIVE_FATAL` with `Truncated tar archive`; the corrected `goToFile()` path now propagates an archive-header error.
- This is C API fixture verification, not execution of the project Qt tests. No C++ build or CTest is claimed.

### Instance DNA re-check — PR #2

- Re-fetched `launcher/qqsystems/InstanceDNA.cpp` and `tests/InstanceDNA_test.cpp` from the live branch `feature/qqprisma-system-features`.
- Branch remains at `ce2057d768b9e8bd04cea4f1df14f2248efcd9e5`, 70 commits ahead / 0 behind, with no new commits since the prior review.
- Static findings remain: `isSafeRelativePath()` relies on host-dependent `QDir::isAbsolutePath()`; hashing reads chunks until EOF without enforcing the expected/remaining byte budget during the read loop. Existing size/mtime recheck occurs after hashing and does not cap bytes read while a file grows.
- Test source still has synchronous cancellation coverage but no demonstrated task-level abort/final cancelled-state test or concurrent-growth/near-limit read test. No build/CTest/CI evidence was returned.
- No PR #2 source files were changed by Master. Existing independent QA findings remain open.

### Current branch/checkpoint facts

- PR #12 latest head remains `2e5360174fae459858ef7105ae0160ad2a009956`, 6 commits ahead / 0 behind, exactly three changed paths. Its PR body now lists all six regression test slots and accurately separates libarchive C API fixture checks from unrun Qt/CTest.
- Master contract branch now includes sections 21–23 and the explicit all-supplied-node compatibility rule in section 8.4.5.
- `develop` remains `ca9f06ffbd768a261913b4b8791a84550c901584`. No main/develop merge or production action occurred.
- All inspected CI status arrays/workflow-run queries remain empty; no passing CI is claimed.


## 24. Concurrent workstream restore — 2026-12-18 (latest live heads)

### Content / DependencyPlanner

- PR #5 advanced after the previous checkpoint to `be8c79ebdca4b9c0313b5d27199f156b14d9d7cf`, 32 commits ahead / 0 behind. The five approved implementation paths remain the only source/test paths; the other two changed paths are Content documentation.
- Test source now contains 26 slots and added explicit preservation coverage for EMBEDDED, INCLUDE and UNKNOWN declarations. It still has no incompatible-OPTIONAL or unknown-OPTIONAL preflight regression tests.
- The all-node compatibility loop remains present and is consistent with the clarified shared contract rule. The earlier Master false-positive QA comment was corrected; the current request is test coverage, not a semantic code change.
- PR #5 body still contains an outdated "Master QA raised a compatibility-scope concern" blocker paragraph. A comment asks Content to update this stale status after the contract clarification.
- No build, CTest, CI or provider integration evidence exists for this head. PR remains Draft / needs_review.

### Runtime workstreams

- PR #8 advanced to `759f8bf9e4086856fb456f773f3f089a1bfe2124`, 20 commits ahead / 0 behind. Its latest implementation commit explicitly calls `setPkceMethod(QOAuth2AuthorizationCodeFlow::PkceMethod::S256)` before `grant()`. The repository CMake requires Qt 6.8, which supports the API. This is static source verification only; no OAuth exchange, build, CTest or Windows runtime test was run.
- PR #10 advanced to `7a07df5678710558ef540fdc474ab86b57ac99c7`, 5 commits ahead / 0 behind. Latest change is checkpoint documentation only; the previously reviewed AutoInstallJava implementation is unchanged. No focused regression test, build or Windows runtime evidence exists.
- PR #11 advanced to `0a8ca916b475075bf9d6949a7b36a850c91e9821`, 2 commits ahead / 0 behind. Runtime added a finite snapshot of representative official Forge/NeoForge/Fabric/Quilt metadata profiles. No Java compatibility fields were found in the inspected loader profiles; the audit correctly concludes this is not evidence for changing append semantics. Third-party/custom metadata remains unverified. No build/CTest/live launch test was run.
- PR #9 remains at `1cfb20e62fc3335002d13f1dc1a76871b4a7be9a`, 2 commits ahead / 0 behind. PR #8/#9 status checks and workflow-run lookups return no results.
- Runtime has still not acknowledged the shared contract v0.2 or posted the exact account/authentication file ownership list. QQP-SEC-001 remains blocked.

### Current task priorities

- P0: DPAPI SecretStore integration remains blocked on Runtime ownership acknowledgement.
- P0: CurseForge credential replacement remains blocked on owner credential/distribution decision.
- P0: Windows MSVC/MinGW CI remains blocked; no workflow runs/status checks or Windows runner.
- P0: DependencyPlanner implementation is present; current work is to add tests for the clarified all-supplied-node compatibility preflight and complete independent review.
- P1: ArchiveReader correction remains needs_review pending real Qt/CTest on Windows and Linux.
- P1: Instance DNA findings remain open on PR #2; branch head is unchanged and no source fix was observed.

### Safety

- No changes to `develop`, `main`, Bedrock PR #1, credentials, production data or another repository.
- No PR merged, closed or marked ready.
- PR #4 remains the only Master-owned architecture/checkpoint branch; PR #12 remains the isolated Master-owned ArchiveReader fix branch.


## 25. Session restore and current live verification — 2026-12-18

### Identity and base
- Project: QQPrisma.
- Repository: `mexicanohair2/QQprisma`.
- Working/base branch: `develop`.
- Confirmed `develop` is still exactly `ca9f06ffbd768a261913b4b8791a84550c901584`; compare against the expected base is identical (0 ahead / 0 behind).
- The current open PR inventory contains #1–#12; all are Draft and none is merged. Bedrock PR #1 remains out of scope and untouched.

### Current branch heads and compare counts
| PR | Head SHA | Ahead / behind | Current note |
|---|---|---:|---|
| #2 | `ce2057d768b9e8bd04cea4f1df14f2248efcd9e5` | 70 / 0 | Instance DNA; prior path-safety and bounded-read QA findings remain open. |
| #4 | `06d9432e1e13418065dd88e8a618230ffea466d4` before this checkpoint commit | 28 / 0 | Master architecture contract/checkpoint. |
| #5 | `be8c79ebdca4b9c0313b5d27199f156b14d9d7cf` | 32 / 0 | DependencyPlanner; five implementation/test paths plus two Content docs. |
| #8 | `be73c4fbf764bc1c23991d9459f313b2db17afff` | 21 / 0 | OAuth log redaction; nine changed paths. |
| #9 | `1cfb20e62fc3335002d13f1dc1a76871b4a7be9a` | 2 / 0 | Java checker environment-log redaction. |
| #10 | `58721ead367c5b78af3f48d02177e01653adf4ee` | 6 / 0 | Java runtime fallback; implementation plus Runtime checkpoint. |
| #11 | `0a8ca916b475075bf9d6949a7b36a850c91e9821` | 2 / 0 | Loader Java compatibility aggregation audit. |
| #12 | `2e5360174fae459858ef7105ae0160ad2a009956` | 6 / 0 | ArchiveReader terminal status propagation; exactly three changed paths. |

### Independent Master QA this session

**PR #5 — DependencyPlanner**
- Re-fetched `DependencyPlanner.cpp`, `DependencyPlanner_test.cpp`, the shared contract and the Content lifecycle contract from their live branches.
- Shared contract section 8.4.5 explicitly requires compatibility preflight for every node supplied in `input.nodes`; OPTIONAL candidates are not exempt. The implementation's all-node compatibility loop is therefore consistent with the approved contract. The previous false-positive QA finding remains withdrawn.
- Current test source still has only the compatible OPTIONAL preservation case. It does not yet test an incompatible OPTIONAL candidate or an unknown-metadata OPTIONAL candidate. Requested regression tests remain pending; these should assert a blocking diagnostic while confirming the OPTIONAL node is absent from `installOrder`.
- The PR body still contains stale wording that says the Master compatibility-scope concern conflicts with the contract. A correction request is already posted; no Content source files were edited.
- Current PR #5 status checks and workflow runs are empty. No build/CTest evidence.

**PR #12 — ArchiveReader**
- Re-fetched `ArchiveReader.cpp`, `ArchiveReader_test.cpp`, and `tests/CMakeLists.txt` from the Master-owned branch.
- Confirmed both `parse()` and `goToFile()` distinguish `ARCHIVE_EOF` from other terminal header statuses. Callback-requested early stop remains successful.
- Six Qt test slots are present and `ArchiveReader_test.cpp` is registered in the test CMake file.
- Static review found no new blocking defect in the changed control flow. This is source review only; Qt/CTest remains unrun.
- PR #12 status checks and workflow runs are empty.

**PR #10 — AutoInstallJava**
- Re-fetched the latest implementation and Runtime checkpoint. Current branch compare is 6 commits ahead / 0 behind; implementation path is still `launcher/minecraft/launch/AutoInstallJava.cpp`.
- Failure callback now removes the partial runtime, logs a safe warning and invokes `tryNextMajorJava()` while the parent task remains running. The existing `tryNextMajorJava()` running-state guard is retained.
- Runtime checkpoint explicitly records that focused regression tests are blocked pending Architect approval of a narrow test seam and shared test-registration ownership. No tests were added or run.
- PR #10 status checks and workflow runs are empty.

**CI evidence**
- Queried current PR #5, #8, #9, #10 and #12 heads. Combined status arrays and pull_request workflow-run arrays are empty for all queried commits.
- This is no CI evidence; no passing CI/build/CTest is claimed.

### Queue after this restore
| Task ID | Priority | Status | Next action |
|---|---:|---|---|
| QQP-SEC-001 DPAPI SecretStore | P0 | blocked | Runtime contract v0.2 acknowledgement and exact account/auth file ownership list. |
| QQP-CONT-002 CurseForge credential model | P0 | blocked | Owner decision on QQ-owned credential/distribution or fail-closed provider-disabled build. |
| QQP-CI-001 Windows MSVC/MinGW CI | P0 | blocked | Need a real Windows runner/workflow and actual build/CTest evidence. |
| QQP-CONT-001 DependencyPlanner | P0 | needs_review | Content adds incompatible/unknown OPTIONAL preflight tests and cleans stale PR description; Architect later coordinates CMake registration. |
| QQP-SEC-002 OAuth redaction | P0 | needs_review | Independent Windows build/CTest and focused OAuth tests; PKCE S256 is source-confirmed only. |
| QQP-ARCHIVE-001 ArchiveReader | P1 | needs_review | Run the six Qt tests on Windows and Linux; C API fixture checks do not replace this. |
| QQP-QA-001 Instance DNA | P1 | needs_review | Fix platform-independent path validation and enforce byte budget during reads; add active task-abort and concurrent-growth tests. |
| QQP-SEC-003 Java checker redaction | P1 | needs_review | Windows build/CTest. |
| QQP-RUNTIME-001 Java fallback | P1 | needs_review | Architect-approved test seam, focused fallback tests and Windows build/CTest. |
| QQP-ARCH-001 C++20 vs C++23 | P1 | blocked | Owner decision; source currently requires C++23 `std::expected`. |
| QQP-DOC-001 Shared contract acknowledgement | P1 | in_progress | Content acknowledgement is present; Runtime acknowledgement remains outstanding. |
| QQP-PROD-001 Hybrid product reference | P2 | queued | Product/version/source requirements remain unspecified. |

### Scope and safety
- No files on `develop` or `main` were changed.
- No PR was merged, closed or marked ready.
- No secrets, production data, Bedrock code or external repository were touched.
- Master changed only the architecture/checkpoint documentation on its own PR #4 branch during this session.

## 26. Live restore and DependencyPlanner QA refresh — 2026-12-18

### Identity and repository state
- Project remains QQPrisma; repository mexicanohair2/QQprisma; default/work branch develop.
- Repository search confirms the exact repository and default branch.
- PR base SHA remains develop = ca9f06ffbd768a261913b4b8791a84550c901584; PR #5 compare confirms 35 commits ahead / 0 behind. No develop update was observed.
- Open PR inventory is #1–#12; all are Draft and unmerged. PR #1 Bedrock remains outside Master scope and untouched.

### Current Master and Content heads
- PR #4 Master branch architecture/functional-matrix-contract-20261218: HEAD d26de7131c8495acbfead60be9c03ebfb9773d0c, 29 ahead / 0 behind before this checkpoint refresh; exactly three documentation paths.
- PR #5 Content branch feature/content-lifecycle-foundation: HEAD faaaf6efae391283f57bd4a5a3cc51e0caa05ecf, 35 ahead / 0 behind; exactly seven paths (two docs + five DependencyPlanner implementation/test files).
- PR #12 ArchiveReader branch remains 2e5360174fae459858ef7105ae0160ad2a009956, 6 ahead / 0 behind; exactly three paths.

### PR #5 — independent DependencyPlanner review
- Re-fetched live DependencyPlanner.cpp (blob afea2e7961331bde3e03cc7487e8b1b80429622f) and DependencyPlanner_test.cpp (blob dace76a1871ef71736af8eb89b8669b891bd9ff8) at the current Content branch.
- Confirmed the implementation preflights compatibility for every deliberately supplied input.nodes candidate. This matches shared contract section 8.4.5; OPTIONAL candidates are not exempt from compatibility preflight.
- Confirmed 28 Qt test slots in the test source. It now includes:
  - compatible OPTIONAL preservation without adding the optional candidate to installOrder;
  - incompatible OPTIONAL candidate produces blocking IncompatibleArtifact, while the candidate remains absent from installOrder;
  - unknown-metadata OPTIONAL candidate produces blocking UnknownCompatibility, while the candidate remains absent from installOrder.
- The previously recorded checkpoint statement that these two OPTIONAL regression tests were still missing is stale and is superseded by this section.
- Static review found the all-supplied-node compatibility loop and the new regression assertions consistent with the approved contract. This is source review only.
- PR #5 body still says tests are not registered because tests/CMakeLists.txt is Architect-owned. No shared CMake registration change is included in the seven-file PR scope.
- Compare confirms 35 ahead / 0 behind and exactly seven changed paths. No build, CTest, provider integration, Windows CI or dynamic execution is claimed. Independent QA remains needs_review pending coordinated test registration and actual execution.

### Runtime contract acknowledgement
- Re-fetched PR #6 discussion. It contains Master requests for Runtime to acknowledge shared contract v0.2 and identify the exact Runtime-owned account/authentication file list.
- No Runtime acknowledgement or ownership list was present in the returned PR #6 comments. QQP-SEC-001 DPAPI SecretStore remains blocked; no account/authentication source changes were made.

### CI and verification
- Queried GitHub Actions pull_request workflow runs for the currently recorded heads of PR #2, #4, #5, #8, #9, #10, #11 and #12. Each returned an empty workflow-run list.
- No CI pass, Qt build or CTest pass is claimed. Prior local environment limitation remains: Qt6Core is not installed/discoverable; no local QQPrisma checkout or Windows runner is available.
- Static source review and GitHub metadata checks are the only verification performed in this refresh.

### Queue corrections
| Task ID | Priority | Status | Next action |
|---|---:|---|---|
| QQP-CONT-001 DependencyPlanner | P0 | needs_review | Master coordinates test registration only after confirming current CMake ownership; obtain actual Qt build/CTest and independent runtime evidence. OPTIONAL preflight regression source cases are now present. |
| QQP-SEC-001 DPAPI SecretStore | P0 | blocked | Runtime must acknowledge contract v0.2 and post exact account/authentication file ownership. |
| QQP-CONT-002 CurseForge credential model | P0 | blocked | Owner decision remains required: QQ-owned credential/distribution or fail-closed provider-disabled build. |
| QQP-CI-001 Windows MSVC/MinGW CI | P0 | blocked | Obtain a real Windows runner/workflow and actual build/CTest evidence. |
| QQP-SEC-002 OAuth redaction | P0 | needs_review | Focused tests and Windows build/CTest; source review does not establish runtime correctness. |
| QQP-ARCHIVE-001 ArchiveReader | P1 | needs_review | Run six Qt tests on Windows and Linux; C API fixture checks are not a substitute. |
| QQP-QA-001 Instance DNA | P1 | needs_review | Recheck path safety/bounded reads and task-abort/concurrent-growth coverage; obtain Windows test evidence. |
| QQP-SEC-003 Java checker redaction | P1 | needs_review | Windows build/CTest. |
| QQP-RUNTIME-001 Java fallback | P1 | needs_review | Architect-approved test seam, focused fallback tests and Windows build/CTest. |
| QQP-ARCH-001 C++20 vs C++23 | P1 | blocked | Owner decision; source currently requires C++23 std::expected. |
| QQP-DOC-001 Shared contract acknowledgement | P1 | in_progress | Content acknowledgement is present; Runtime acknowledgement remains outstanding. |
| QQP-PROD-001 Hybrid product reference | P2 | queued | Product/version/source and owner decisions remain unspecified. |

### Scope and safety
- No changes to develop, main, Bedrock PR #1, production or any other repository.
- No PR merged, closed or marked ready.
- This refresh updates only the Master-owned checkpoint on PR #4 branch.

## 27. Instance DNA re-review — 2026-12-18

### PR #2 current source verification
- Re-fetched launcher/qqsystems/InstanceDNA.cpp at branch feature/qqprisma-system-features; blob 7fc33c239140d88b4223466cc70a7c35489f47a0.
- Re-fetched tests/InstanceDNA_test.cpp at the same branch; blob a4aad03eaa93595b92a48d75b046d5dee75fd479.
- Current PR #2 HEAD remains ce2057d768b9e8bd04cea4f1df14f2248efcd9e5.
- P1 path finding remains: isSafeRelativePath() relies on QDir::isAbsolutePath() plus normalization and does not explicitly reject Windows drive-qualified, UNC/device or alternate-separator absolute forms independent of the host OS.
- P1 bounded-read finding remains: hashFile() reads until EOF without enforcing expectedSize or the remaining maxTotalBytes budget inside the read loop. The later file size/mtime comparison occurs only after the additional bytes may already have been read.
- Test gaps remain: cancellationStopsCapture() invokes the synchronous callback rather than demonstrating active InstanceDNATask::abort() and terminal cancelled state; the 2 MiB test proves chunked hashing but not concurrent growth/overrun behavior. The Windows junction test is authored but unexecuted.
- Posted a current-head re-review comment on PR #2: comment ID 7849990496. It reiterates the two source-confirmed P1 findings, test gaps and required corrections. No source files on PR #2 were edited.
- PR #2 remains Draft / needs_review. No build, CTest, Windows runtime or CI pass is claimed.

### Scope
- No changes to develop, main, Bedrock PR #1, production or any repository other than the Master-owned QQPrisma checkpoint branch.
- No PR merged, closed or marked ready.
## 28. Live restore and PR head drift — 2026-12-18

### Repository and PR inventory
- Reconfirmed the installed repository search result for QQPrisma with default branch develop. Branch search confirms develop and the Master branch architecture/functional-matrix-contract-20261218.
- Re-fetched open PR inventory #1–#12. All twelve remain open Draft; none is merged. PR #1 Bedrock remains explicitly outside Master scope.
- develop base SHA remains ca9f06ffbd768a261913b4b8791a84550c901584 across all inspected PR metadata.
- Current Master PR #4 HEAD remains d28ed6fec94a4415176f3396c697d1547a485482 (31 commits ahead / 0 behind was last compared after section 27).

### Current PR head changes since checkpoint section 27
| PR | Branch | Current HEAD | Ahead/behind metadata |
|---|---|---|---|
| #2 | feature/qqprisma-system-features | ce2057d768b9e8bd04cea4f1df14f2248efcd9e5 | 70 commits; base develop |
| #4 | architecture/functional-matrix-contract-20261218 | d28ed6fec94a4415176f3396c697d1547a485482 | 31 commits; base develop |
| #5 | feature/content-lifecycle-foundation | 9fc4c6b4b8a200a4726177bd6054d993886a7305 | 37 commits; base develop |
| #6 | runtime/runtime-baseline-audit-20261218 | 900d400086fcfaecb4f74ed961f9a3868c1c59b3 | 6 commits; base develop |
| #8 | runtime/oauth-log-redaction-20261218 | c0bf3597c86ada01b8c6c672c6d0205ba8bbb625 | 24 commits; base develop |
| #9 | runtime/java-checker-env-log-redaction-20261218 | 1cfb20e62fc3335002d13f1dc1a76871b4a7be9a | 2 commits; base develop |
| #10 | runtime/java-runtime-fallback-20261218 | 0510c57a756e38dce0756ffb02b766cff9886415 | 20 commits; base develop |
| #11 | runtime/loader-java-compatibility-audit-20261218 | 0a8ca916b475075bf9d6949a7b36a850c91e9821 | 2 commits; base develop |
| #12 | master/archive-reader-header-status-20261218 | 2e5360174fae459858ef7105ae0160ad2a009956 | 6 commits; base develop |

### PR #5 current review refresh
- PR #5 advanced from the previously checkpointed head faaaf6efae391283f57bd4a5a3cc51e0caa05ecf to 9fc4c6b4b8a200a4726177bd6054d993886a7305 (37 commits, 7 changed files).
- Re-fetched current DependencyPlanner_test.cpp; blob remains dace76a1871ef71736af8eb89b8669b891bd9ff8. It still contains 28 Qt test slots and explicit compatible, incompatible and unknown-metadata OPTIONAL candidate cases.
- PR #5 body now accurately records 28 test slots and the ownership split: Architect retains shared CMake/test registration. The test source remains outside the shared CMake registration in this PR.
- Re-fetched current DependencyPlanner.cpp; blob remains afea2e7961331bde3e03cc7487e8b1b80429622f. Static conclusions from section 26 remain unchanged.
- PR #5 remains Draft / needs_review. No build, CTest, provider integration, Windows CI or dynamic execution is claimed.

### PR #2 and PR #12 source recheck
- PR #2 HEAD and InstanceDNA.cpp blob remain unchanged from section 27: ce2057d768b9e8bd04cea4f1df14f2248efcd9e5 and 7fc33c239140d88b4223466cc70a7c35489f47a0. The path validation and in-loop bounded-read findings remain open; current review comment 7849990496 is the handoff. No PR #2 source edits by Master.
- PR #12 ArchiveReader.cpp blob remains f2d188f36bc3f50341bb0b8903d4fb554b575942 and test blob remains 22fd50c677dc8975aaa9a6a17e867ed0257ce56b. Static review still sees explicit distinction between ARCHIVE_EOF, callback stop and terminal header error, plus six Qt test slots. No Qt build/CTest run.

### Runtime branches and acknowledgements
- PR #8 advanced to HEAD c0bf3597c86ada01b8c6c672c6d0205ba8bbb625 (24 commits). Its current PR body still describes raw OAuth response/error diagnostic redaction, but explicitly lists PKCE and callback/state tests as outstanding; no test/build evidence is claimed.
- PR #10 advanced to HEAD 0510c57a756e38dce0756ffb02b766cff9886415 (20 commits). Current PR body still describes partial runtime cleanup and trying the next compatible Java major; no focused tests/build evidence is claimed.
- Re-fetched PR #6 discussion. The latest visible comments remain Master architecture approval and requests for Runtime to acknowledge contract v0.2 and list exact account/authentication-owned files. No acknowledgement/ownership list was present in the returned comments. DPAPI SecretStore remains blocked.

### Test registration and execution
- Re-fetched develop tests/CMakeLists.txt (blob 6bd5fc43bdc8304e118e04c6472abb71ec431c13); it contains no DependencyPlanner, InstanceDNA or ArchiveReader test registration. This is expected because their source branches have not been integrated into develop.
- Architect retains shared CMake/test registration ownership. Do not register test sources against develop before their implementation files are present; coordinate registration on the integration branch after source integration, avoiding a broken develop build or conflicting CMake edits.
- No new Qt build, CTest, Windows run or CI status was obtained in this refresh. Existing environment limitation remains: Qt6Core is unavailable locally and no local project checkout/Windows runner exists.

### Scope and next action
- No source implementation changed. Only this Master-owned checkpoint is refreshed.
- No changes to develop, main, Bedrock PR #1, production or other repositories. No PR merged, closed or marked ready.
- Next actionable Master step: wait for explicit Runtime ownership acknowledgement on PR #6; meanwhile maintain independent review of new branch heads and prepare one coordinated shared test-registration change when implementation branches are ready for integration.

## 29. Live restore, Runtime acknowledgement and staged-update handoff — 2026-12-18

### Repository identity and live PR inventory
- Repository: `mexicanohair2/QQprisma`; default branch: `develop`.
- All inspected PRs target `develop` at base SHA `ca9f06ffbd768a261913b4b8791a84550c901584`.
- Open PR inventory now includes #1–#13. Every inspected PR is open, Draft and unmerged. PR #1 Bedrock remains outside Master scope and untouched.
- PR #13 adds `docs/development/ASTRA_CHATGPT_SHARED_WORK_PROTOCOL.md` on `coordination/astra-chatgpt-github-protocol-20261218`, HEAD `d3573c8777389cda00dd65870bad2fe2c3085c8c`. The 100-line protocol was fetched back (blob `376a70fa613e188fd61c0b6d120bc79ebf9672a1`) and statically reviewed. It correctly treats GitHub-published artifacts as the shared source of truth, prohibits overlapping file ownership and unauthorized merges, and distinguishes static review from actual build/test evidence. Its statement that 12 PRs were visible is a creation-time baseline, not a current inventory claim.

### Current branch heads and CI evidence
- PR #2: `ce2057d768b9e8bd04cea4f1df14f2248efcd9e5`; the two P1 path-validation and bounded-read findings remain open.
- PR #4 before this checkpoint update: `53de4af41f9dc2be4364c9b4e59ed63d088ddc32`, 32 ahead / 0 behind.
- PR #5: `d0732f0a6e47f9106f14e216fd16526d4f44ef73`, 39 ahead / 0 behind, exactly seven changed paths. Current `DependencyPlanner.cpp` blob remains `afea2e7961331bde3e03cc7487e8b1b80429622f`; test blob remains `dace76a1871ef71736af8eb89b8669b891bd9ff8`. The test file contains 28 Qt test slots, including compatible, incompatible and unknown-metadata OPTIONAL candidate cases. Shared test registration remains Architect-owned and is not included in this branch.
- PR #6: `900d400086fcfaecb4f74ed961f9a3868c1c59b3`.
- PR #8: `c0bf3597c86ada01b8c6c672c6d0205ba8bbb625`.
- PR #9: `1cfb20e62fc3335002d13f1dc1a76871b4a7be9a`.
- PR #10: `00c4f4c6708f9b8b183f61523ba1bd5548212b38`, 22 ahead / 0 behind, exactly two changed paths. Current `AutoInstallJava.cpp` blob: `1a2c9411f5842d79f404931d2e7dfea1142cf5a2`; Runtime checkpoint blob: `06158cf06f97bb438034b13f1149fedcf84eab7c`.
- PR #11: `0a8ca916b475075bf9d6949a7b36a850c91e9821`.
- PR #12: `2e5360174fae459858ef7105ae0160ad2a009956`.
- PR #13: `d3573c8777389cda00dd65870bad2fe2c3085c8c`.
- GitHub Actions `pull_request` workflow-run lookup returned an empty list for all ten heads #2, #4, #5, #6, #8, #9, #10, #11, #12 and #13. Combined commit-status arrays for #4, #5, #10 and #13 were also empty. No CI pass, Qt build or CTest pass is claimed.

### Runtime acknowledgement — QQP-SEC-001 and shared contract v0.2
- Runtime Engineer explicitly acknowledged contract v0.2 in PR #4 comment `7850216353` (2026-12-18 18:51 UTC). This supersedes section 28's statement that Runtime acknowledgement was outstanding.
- Runtime's initial ownership scope: `launcher/minecraft/launch/AutoInstallJava.*`, `launcher/java/**`, `launcher/minecraft/auth/**`, and specific launch/session files only when a concrete lifecycle requirement is identified. Exact paths must still be declared before each implementation.
- Runtime did not claim Architect-owned shared headers, global models or CMake/test registration. Runtime requested the exact staged-replacement/OperationPlan/OperationJournal usage contract, a deterministic AutoInstallJava test seam and a single owner for test registration.
- Queue correction: `QQP-SEC-001 DPAPI SecretStore` is no longer blocked on contract acknowledgement. It is `in_progress`, pending Architect publication of the concrete shared SecretStore API/file boundary and Runtime's exact per-change account integration paths. The acknowledgement itself does not implement or test protected storage.

### PR #10 — current P1 data-preservation risk and architecture response
- Current source was re-fetched from PR #10. It continues to pass a destination path into `ManifestDownloadTask` and `ArchiveDownloadTask`, and the failure-cleanup path still contains recursive deletion. PR #10's own checkpoint documents that the destination may be the existing runtime during automatic update.
- The current `develop` tree contains no `OperationPlan`, `OperationJournal` or dedicated directory-replacement transaction implementation. These were previously architectural names, not reusable code.
- Existing `FS::move()` is not approved as an atomic commit primitive: it attempts `std::filesystem::rename` and may fall back to copy followed by deletion.
- Architect added section 9 to `QQPRISMA_FUNCTIONAL_CONTRACT.md` on the Master branch. It requires unique same-volume staging, validation before promotion, durable journal phases, preservation of the old runtime until validation/selection succeeds, strict rename-only commit, rollback/recovery, safe cancellation boundaries and no automatic deletion of the last usable runtime. It explicitly does not claim that the transaction API or implementation already exists.
- Architect contract update commit: `d003fd9dd8e9dc5f0e49b1183308444e4d84c633`; new contract blob: `fa1f6f72f59689c9ea76e2c43a0fa1790fe593a0`.
- PR #10 remains Draft / needs_review. No Runtime source changes, tests, build, CTest, Java download or Windows execution were performed by Master.

### Updated queue
| Task ID | Priority | Status | Next action |
|---|---:|---|---|
| QQP-SEC-001 DPAPI SecretStore | P0 | in_progress | Architect publishes exact shared SecretStore header/API and file ownership; Runtime declares exact account integration paths before implementation. |
| QQP-CONT-002 CurseForge credential model | P0 | blocked | Owner decision: QQ-owned credential/distribution or fail-closed provider-disabled build. |
| QQP-CI-001 Windows MSVC/MinGW CI | P0 | blocked | Obtain a real Windows runner/workflow and actual build/CTest evidence. |
| QQP-CONT-001 DependencyPlanner | P0 | needs_review | Coordinate shared CMake/test registration after source integration; obtain Qt build/CTest and independent runtime evidence. |
| QQP-SEC-002 OAuth redaction | P0 | needs_review | Focused PKCE/callback tests and Windows build/CTest. |
| QQP-ARCHIVE-001 ArchiveReader | P1 | needs_review | Run six Qt tests on Windows and Linux; C API fixture checks are not a substitute. |
| QQP-QA-001 Instance DNA | P1 | needs_review | Fix platform-independent path validation and in-loop byte budget; add active task-abort and concurrent-growth tests. |
| QQP-SEC-003 Java checker redaction | P1 | needs_review | Windows build/CTest. |
| QQP-RUNTIME-001 Java fallback | P1 | needs_review | Implement the Architect-owned staged replacement/journal boundary after API review; approve a deterministic test seam and register focused tests. |
| QQP-ARCH-001 C++20 vs C++23 | P1 | blocked | Owner decision; source currently requires C++23 `std::expected`. |
| QQP-DOC-001 Shared contract acknowledgement | P1 | completed | Content and Runtime have acknowledged contract v0.2; implementation gates remain tracked separately. |
| QQP-PROD-001 Hybrid product reference | P2 | queued | Product/version/source and owner decisions remain unspecified. |

### Scope and execution limits
- Only Master-owned architecture/checkpoint documentation on PR #4 is changed in this update.
- No changes to `develop`, `main`, Bedrock PR #1, production or any other repository.
- No PR merged, closed or marked ready.
- No local Qt build, CTest, Windows runtime or CI pass is claimed. The previously recorded local environment limitation (Qt6Core unavailable and no local checkout/Windows runner) remains unverified in this session.
- No persistent worker, scheduler or background coordinator has been implemented. PR #13 is a collaboration protocol, not an autonomous execution service.

### Next Architect action
Publish the exact shared transaction and SecretStore API/file ownership after mapping the existing Prism filesystem/task abstractions. For Java fallback, do not approve in-place cleanup or `FS::move()` as a substitute for staged replacement. Keep PR #10 Draft until the existing-runtime preservation tests, deterministic fallback tests and platform build evidence exist.


## 30. OAuth redaction independent static re-review — 2026-12-18

- Re-fetched all eight changed authentication source files on PR #8 at HEAD `c0bf3597c86ada01b8c6c672c6d0205ba8bbb625`; current compare is 25 commits ahead / 0 behind, with exactly eight source files plus the Runtime checkpoint (nine paths).
- Static inspection found no raw HTTP response-body logging or provider-controlled OAuth `error_description` forwarded into logs in the reviewed paths.
- Remaining `MSAStep` and `MSADeviceCodeStep` warnings use fixed messages. Remaining `QNetworkReply::error()` diagnostics report the enum/code rather than free-form `errorString()`. `Json::requireDocument/requireObject` error strings contain parser offset/reason metadata, not response payload bytes.
- Posted a Master COMMENT review anchored to the exact PR #8 head: review ID `6416751411`. No source changes were made by Master.
- This is static source review only. No log-capture regression tests, OAuth PKCE/callback/state tests, build, CTest, live Microsoft authentication or Windows runtime test were run. PR #8 correctly keeps PKCE and callback/state tests outstanding; remain Draft / needs_review.


## 31. Live restore and SecretStore PR #14 review — 2026-12-18

### Repository and open PR inventory
- Canonical repository: `mexicanohair2/QQprisma`; default branch: `develop` at `ca9f06ffbd768a261913b4b8791a84550c901584`.
- Fresh GitHub PR search returned 14 open pull requests (#1–#14); all are Draft/open. None is merged.
- PR #1 remains the Bedrock-specific branch and is outside the current Java Edition scope; it remains untouched.
- PR #14 is a new Architect-owned implementation branch: `security/windows-dpapi-secret-store-20261218`, HEAD `9bd3a8d7acb19d8db058e849a8224526bfe16157`, 12 commits ahead / 0 behind, seven changed paths.
- PR #5 advanced to HEAD `4cf6925c66032d27e254a36f614e1a904eace455`, 42 commits ahead / 0 behind, seven changed paths. Its latest update adds Content audit section 21 for managed-update transaction requirements; no C++ source or shared CMake changed in that update.
- PR #4 was at HEAD `f883d3ed14ebe6d87bf8f3e2f6b2e004e868d4e9`, 35 commits ahead / 0 behind, immediately before this checkpoint refresh. Its three changed paths remain the functional matrix, shared contract and this checkpoint.
- PR #10 current HEAD remains `00c4f4c6708f9b8b183f61523ba1bd5548212b38`, 22 commits ahead / 0 behind, exactly two paths. The existing-runtime data-preservation risk remains documented in section 29 and is not resolved by the current fallback patch.

### PR #14 — SecretStore static review
- Current PR scope: `launcher/security/SecretStore.h`, `launcher/security/WindowsDPAPISecretStore.h/.cpp`, `tests/SecretStore_test.cpp`, launcher/test CMake registration and an implementation checkpoint.
- Static review confirms the narrow opaque-payload API, typed errors, generated UUID references, DPAPI CurrentUser calls without machine scope, `CRYPTPROTECT_UI_FORBIDDEN`, bounded versioned envelope, UUID-derived record path, QSaveFile replacement with direct-write fallback disabled, fixed safe errors, and explicit unsupported-platform failure.
- `SecretStoreResult<void>` is compatible with the repository's `Result<T,E> = std::expected<T,E>` alias.
- Master submitted a COMMENT-only review on exact HEAD `9bd3a8d7acb19d8db058e849a8224526bfe16157`, review ID `6416869215`.
- **P2 integrity/isolation finding:** both `CryptProtectData` and `CryptUnprotectData` currently receive null optional entropy. The UUID reference selects the filename but is not cryptographically bound to the payload. Copying a valid ciphertext record from reference A to reference B therefore allows `read(B)` to return A's secret bundle. Recommended mitigation: use a canonical UUID plus fixed domain-separation prefix as DPAPI optional entropy on both operations, and add a Windows record-swap regression test. The review asks the author to either implement this or document an explicit threat-model decision.
- PR #14 modifies shared `launcher/CMakeLists.txt` and `tests/CMakeLists.txt`. Those files also have active work on other Draft branches (notably PR #2 and PR #12); coordinate the eventual integration and resolve any overlapping hunks before merge. The GitHub mergeability fields observed during this restore were inconsistent across connector responses; no mergeability conclusion is asserted.
- PR #14 body states Runtime acknowledgement remains outstanding. The Master checkpoint already records Runtime's contract v0.2 acknowledgement on PR #4 comment `7850216353`; the outstanding work is account persistence integration and legacy migration, not the acknowledgement itself.
- AccountData/MinecraftAccount/AccountList integration, legacy `accounts.json` migration, logout/deletion wiring and backup/export exclusion are not implemented in PR #14. Plaintext token persistence on `develop` therefore remains a P0 release blocker.

### CI and execution evidence
- GitHub Actions `pull_request` workflow-run lookup and combined status lookup for PR #14 exact HEAD `9bd3a8d7acb19d8db058e849a8224526bfe16157` both returned empty results.
- The same workflow-run and combined-status lookups returned empty arrays for the inspected exact heads of PRs #2, #4, #5, #6, #8, #9, #10, #11, #12 and #13.
- These are missing CI/status records, not passing checks. No CMake configure, compilation, CTest, MSVC/MinGW build, DPAPI runtime, cross-user or failure-injection test was run.
- The local environment limitations remain: no local QQPrisma checkout or Qt6 development package and no Windows runner are available in this session.

### Queue update
| Task ID | Priority | Status | Next action |
|---|---:|---|---|
| QQP-SEC-001a SecretStore primitive | P0 | needs_review | Resolve PR #14's record-reference binding finding; obtain Windows MSVC/MinGW build and CTest evidence; coordinate shared CMake integration with PR #2/#12. |
| QQP-SEC-001b Account token migration | P0 | blocked | Runtime must declare exact AccountData/MinecraftAccount/AccountList integration paths, wire complete-bundle read/write/delete and safe legacy migration; no plaintext fallback. |
| QQP-RUNTIME-001 Java fallback | P1 | needs_review | Preserve the prior usable runtime via the Architect-owned staged transaction/journal API before fallback cleanup; add deterministic failure/cancellation/rollback tests. |
| QQP-CONT-001 DependencyPlanner | P0 | needs_review | PR #5 now 42 commits ahead; Architect coordinates shared test registration only after confirming the implementation branch and integration order; run Qt build/CTest. |
| QQP-QA-001 Instance DNA | P1 | needs_review | Existing path-validation and in-loop bounded-read findings remain open; add active abort and concurrent-growth tests. |
| QQP-ARCHIVE-001 ArchiveReader | P1 | needs_review | Execute registered Qt tests on Windows and Linux; static review and libarchive fixture checks do not replace application CTest. |
| QQP-CI-001 Windows CI | P0 | blocked | Obtain actual Windows MSVC and MinGW runner evidence for the current PR heads. |

### Scope and next action
- Only the Master-owned architecture checkpoint on PR #4 is updated by this section.
- No application source, CMake, `develop`, `main`, Bedrock PR #1, production or other repository was modified.
- No PR was merged, closed or marked ready.
- Next Architect action: complete the independent PR #14 review and coordinate the shared CMake/test-registration integration boundary. Keep account migration blocked until Runtime declares exact paths and no-plaintext-fallback behavior is implemented and tested.

---

## 31. Live restore and execution checkpoint — 2026-12-18

This section supersedes earlier queue entries where they conflict with the current state below. It does not claim that any PR has been merged.

### Identity and repository state
- Project: QQPrisma — Windows-first Minecraft Java Edition.
- Repository: mexicanohair2/QQprisma.
- Base branch: develop.
- Live develop HEAD re-read from GitHub: ca9f06ffbd768a261913b4b8791a84550c901584.
- Open PR count re-read: 14 (#1–#14); all are Draft and unmerged.
- GitHub Actions workflow .github/workflows/build.yml exists and has pull_request and workflow_dispatch triggers. The Actions runs endpoint currently returns zero runs. No workflow-dispatch action is exposed by the connected GitHub toolset in this session.
- No local Qt/Windows build environment or command execution is available through this session.

### Shared protocol and contract
- PR #13 protocol was read from its actual branch. GitHub is the shared source of truth; Astra and ChatGPT work independently; no overlapping file edits without coordination.
- Functional Contract v0.2 was read from PR #4. Master Architect owns SecretStore API, error model, security policy and shared CMake/test integration. Runtime owns account persistence and migration.
- The contract explicitly selects DPAPI CurrentUser and prohibits plaintext fallback.

### Current P0: protected Microsoft token persistence
- Re-read AccountData.cpp, AccountData.h, AccountList.cpp, and MinecraftAccount.h from develop.
- Confirmed tokenToJSONV3() writes token, refresh_token and extra values into JSON; AccountList::saveList() persists the account array via QSaveFile. Atomic replacement is not encryption.
- Status: BLOCKED for release; existing accounts.json persistence remains plaintext on develop.

### PR #14 — SecretStore adapter
- PR: https://github.com/mexicanohair2/QQprisma/pull/14
- Branch: security/windows-dpapi-secret-store-20261218.
- Current branch HEAD: ec09e094c46710f75c6746083d8a63183f5341de.
- Current compare against develop: 14 commits ahead / 0 behind; PR open, Draft, unmerged; GitHub reports mergeable against develop.
- Added shared SecretStore interface and Windows DPAPI CurrentUser adapter.
- Registered source/header in launcher/CMakeLists.txt.
- Registered SecretStore_test.cpp in tests/CMakeLists.txt.
- Added conditional Crypt32 linkage to Launcher_logic on Windows.
- Added tests for malformed UUID references, payload size limit, unsupported platform behavior, Windows DPAPI round-trip, missing/corrupt/unsupported-version records, ciphertext tampering, and deletion.
- Static source re-read confirms CRYPTPROTECT_UI_FORBIDDEN, no CRYPTPROTECT_LOCAL_MACHINE, UUID-derived paths, versioned bounded envelope, QSaveFile and disabled direct-write fallback.
- Static CMake registration re-read completed. No configure/build/CTest/DPAPI execution/cross-user test has run. Status: IMPLEMENTED, UNVERIFIED.
- Runtime handoff with exact account integration file ownership and migration acceptance criteria posted to PR #6. Runtime must implement in a separate branch; Architect must not edit Runtime-owned account files.
- Architect static review posted to PR #14. Remaining QA: actual MSVC/MinGW builds and tests, cross-user behavior, and error mapping for DPAPI tamper failures.

### Security PR static re-verification
- PR #8: re-fetched all eight changed auth source files from current Runtime branch. No raw response-body log statements, provider-controlled OAuth error-description log forwarding, or QNetworkReply::errorString() logging found in those paths; explicit PKCE S256 remains. COMMENT review posted. No log-capture tests, OAuth callback/state tests, build or runtime execution.
- PR #9: re-fetched JavaChecker.cpp; both process/host environment dump statements are absent. COMMENT review posted. No build or runtime execution.
- Both remain Draft / needs_review, not independently approved.

### Shared CMake coordination
- PR #14 CMake insertions were placed at distinct anchors from PR #1 (Bedrock), PR #2 (Instance DNA), and PR #12 (ArchiveReader).
- Coordination comments were posted on #1, #2 and #12 asking those workers to keep their existing CMake hunks unchanged.
- GitHub currently reports PR #1, #2, #12 and #14 individually mergeable against develop; this is not a combined-branch merge or build test.

### Current queue
| Task | Priority | Owner | Status | Next action |
|---|---:|---|---|---|
| QQP-SEC-001 SecretStore adapter | P0 | Architect | implemented, unverified | Obtain Windows MSVC/MinGW build and run registered tests. |
| QQP-SEC-001A Account persistence migration | P0 | Runtime | blocked / handoff sent | Runtime declares exact paths and implements AccountData/MinecraftAccount/AccountList integration, idempotent migration, read-back and no-plaintext tests. |
| QQP-SEC-002 OAuth redaction | P0 | Runtime | needs_review | Add log-capture and PKCE/callback/state regression tests; obtain Windows CI. |
| QQP-SEC-003 Java checker environment redaction | P1 | Runtime | needs_review | Windows build/CTest and focused regression test. |
| QQP-QA-001 Instance DNA | P1 | Systems | needs_review | Recheck latest source and close outstanding platform/task-runner validation. |
| QQP-ARCHIVE-001 ArchiveReader | P1 | Architect/QA | needs_review | Verify source and execute registered tests on Windows/Linux. |
| QQP-RUNTIME-001 Java fallback | P1 | Runtime + Architect | needs_review | Preserve old runtime during staged replacement; verify failure/cancel recovery. |
| QQP-CONT-001 Content & Lifecycle | P1 | Content | needs_review | Continue source review; keep provider API credentials and distribution constraints fail-closed. |
| QQP-CI-001 Windows CI evidence | P0 | Architect/CI | blocked | Workflow exists but zero runs observed; connected GitHub tools expose no workflow dispatch. |
| QQP-ARCH-001 C++ standard | P1 | Architect | blocked | Baseline is C++23; do not silently downgrade to C++20. |

### Session verification boundaries
- Verified: repository identity, develop SHA, open PR metadata, branch refs, protocol/contract text, current PR #14 diff and CMake registration, source-level OAuth/Java redaction patterns.
- Not run: CMake configure, C++ compile, unit tests, CTest, Windows runtime, Minecraft launch, live OAuth, DPAPI tests.
- No PR merged; no release or deployment; no develop/main mutation.
- No persistent scheduler/worker system exists. PR #13 is a collaboration protocol, not a background orchestrator.

### Next execution step
Continue Runtime/Architect coordination for account migration, then obtain actual Windows CI evidence for PR #14. Do not mark the P0 token-persistence task complete until the JSON read-back proves that no token or token-extra values remain and protected-store read-back succeeds.

---

## 32. SecretStore record-binding finding resolution — 2026-12-18

This section supersedes the earlier open P2 ciphertext/reference-substitution finding recorded in section 31 of this checkpoint.

- Earlier finding: DPAPI optional entropy was null, so a valid encrypted record copied from secretRef A to secretRef B could be read under B. This was a real source-level isolation gap.
- Fixed in PR #14 by deriving domain-separated optional entropy from the canonical lowercase UUID secret reference and passing the same DATA_BLOB to both CryptProtectData and CryptUnprotectData.
- Added Windows regression test rejectsCiphertextCopiedToAnotherSecretReference(), which copies the encrypted record from one UUID filename over another and asserts that reading under the destination UUID fails.
- Relevant commits: 07810c59ee44321d1f4d4891b135eeaab6fdb58a (DPAPI reference binding), 663db33e36e777645ce1aa11c1f75dc93e2889d9 (cross-reference regression test), and cc7ce61aed34f155b1ac23d5021b07fe41b7355c (implementation checkpoint update).
- Fetch-back from the PR branch confirms the entropy helper, both DPAPI call arguments, and the Windows regression test are present.
- The earlier static finding is therefore addressed in source. It is not runtime-verified: the test has not been compiled or executed on Windows, and cross-user behavior remains untested.
- PR #14 remains Draft, open and unmerged. Current branch HEAD at this update: cc7ce61aed34f155b1ac23d5021b07fe41b7355c; 17 commits ahead / 0 behind develop.
- P0 account persistence migration remains separate and unresolved: AccountData/AccountList still serialize tokens into accounts.json on develop until Runtime integrates the protected store and proves no plaintext fields remain.

### Updated disposition
- SecretStore adapter: IMPLEMENTED, UNVERIFIED; source-level record/reference binding gap addressed; Windows build/CTest and cross-user QA still required.
- Account token persistence migration: BLOCKED for release pending Runtime implementation and migration verification.
- No PR merge, release, production change or develop/main write was performed.