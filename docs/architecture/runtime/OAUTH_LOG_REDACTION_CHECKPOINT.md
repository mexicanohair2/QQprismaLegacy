# QQPrisma Runtime — OAuth Diagnostic Redaction Checkpoint

**Snapshot date:** 2026-12-18
**Project:** QQPrisma
**Repository:** mexicanohair2/QQprisma
**Base:** develop / ca9f06ffbd768a261913b4b8791a84550c901584
**Feature branch:** runtime/oauth-log-redaction-20261218
**PR:** #8 — https://github.com/mexicanohair2/QQprisma/pull/8
**Current PR HEAD at this snapshot:** be73c4fbf764bc1c23991d9459f313b2db17afff
**Latest source implementation commit:** f07919d7d4a9df8db83f442c9de6a6db22f4d627
**Status:** needs_review; PR remains Draft and unmerged

## Scope and changes

This Runtime-owned change hardens Microsoft/Xbox/Minecraft authentication diagnostics.

Eight source files are changed:
- `launcher/minecraft/auth/steps/MSAStep.cpp`
- `launcher/minecraft/auth/steps/MSADeviceCodeStep.cpp`
- `launcher/minecraft/auth/steps/XboxUserStep.cpp`
- `launcher/minecraft/auth/steps/XboxAuthorizationStep.cpp`
- `launcher/minecraft/auth/steps/LauncherLoginStep.cpp`
- `launcher/minecraft/auth/steps/EntitlementsStep.cpp`
- `launcher/minecraft/auth/steps/MinecraftProfileStep.cpp`
- `launcher/minecraft/auth/Parsers.cpp`

The ninth changed path is this checkpoint.

Changes remove raw HTTP response-body logging, avoid forwarding provider-controlled OAuth error descriptions, and replace reviewed provider/network error details in authentication diagnostics with fixed safe messages. Authentication state transitions, endpoints, scopes, token parsing/storage and retry behavior were intended to remain unchanged.

The authorization-code flow in `MSAStep.cpp` explicitly calls `setPkceMethod(QOAuth2AuthorizationCodeFlow::PkceMethod::S256)`. The repository requires Qt 6.8+, where this API is available.

## Verification snapshot

- All eight source files were previously fetched back from the feature branch and statically inspected.
- Current `MSAStep.cpp` was fetched again; explicit PKCE S256 configuration is present.
- Compare against `develop`: 21 commits ahead / 0 behind; exactly nine changed paths (eight source files plus this checkpoint).
- PR #8 is open, Draft, unmerged; latest GitHub metadata reports `mergeable: true`.
- Four review submissions are present; all are `COMMENTED` by `mexicanohair2`, so none is an independent approval.
- GitHub Actions lookup for exact PR HEAD `be73c4fbf764bc1c23991d9459f313b2db17afff` returned zero workflow runs.
- No local CMake configure, compilation, CTest, live OAuth exchange, redirect/state integration test or Windows runtime test was run.

## Risks and limitations

- This is focused logging hardening, not a complete authentication security fix.
- Plaintext Microsoft token persistence in AccountData/AccountList remains a release blocker under QQP-SEC-001. SecretStore is Architect-owned; Runtime must consume the approved contract and must not add a parallel store or plaintext fallback.
- Other application logging outside these eight source files may still expose sensitive information.
- Explicit PKCE S256 is source-verified only; callback/state and live authorization-code exchange behavior remain untested.
- No shared API, CMake/test registration, `develop`, `main`, Bedrock or other workstream files were changed.

## Next action

Obtain independent review and Windows MSVC build/CTest evidence. Coordinate focused OAuth logging/PKCE regression tests through the Architect-owned test integration boundary. Keep Draft and unmerged; no merge authorization is implied.

## Checkpoint refresh commit

This refresh was committed as `996279c67b28b061de9a2b8d97926c3790617afd`. Immediately before that documentation commit, the PR head was `be73c4fbf764bc1c23991d9459f313b2db17afff`; the commit above is now the branch head. The comparison remains 22 commits ahead / 0 behind, with the same nine changed paths. The Actions lookup for the new exact head returned zero workflow runs. A prior fetch_pr snapshot reported `mergeable: false`, but the direct GitHub PR REST endpoint subsequently reported `mergeable: true` and `mergeable_state: clean`. Prefer the direct endpoint's latest state; mergeability is recalculated by GitHub.


## Independent static re-verification — 2026-12-18 22:05 UTC+03

- PR source head checked: `c0bf3597c86ada01b8c6c672c6d0205ba8bbb625`; branch remains separate from `develop`.
- Re-fetched `launcher/minecraft/auth/steps/MSAStep.cpp` from the PR branch and performed an independent static pattern check.
- Re-fetched `launcher/minecraft/auth/steps/MSADeviceCodeStep.cpp` from the PR branch and performed an independent static pattern check.
- Re-fetched `launcher/minecraft/auth/steps/XboxUserStep.cpp` from the PR branch and performed an independent static pattern check.
- Re-fetched `launcher/minecraft/auth/steps/XboxAuthorizationStep.cpp` from the PR branch and performed an independent static pattern check.
- Re-fetched `launcher/minecraft/auth/steps/LauncherLoginStep.cpp` from the PR branch and performed an independent static pattern check.
- Re-fetched `launcher/minecraft/auth/steps/EntitlementsStep.cpp` from the PR branch and performed an independent static pattern check.
- Re-fetched `launcher/minecraft/auth/steps/MinecraftProfileStep.cpp` from the PR branch and performed an independent static pattern check.
- Re-fetched `launcher/minecraft/auth/Parsers.cpp` from the PR branch and performed an independent static pattern check.
- OAuth branch: all eight files were checked for raw HTTP response debug output, provider-controlled error descriptions in log calls, and token-like debug output. No raw response/provider-description logging match was found. One broad token-keyword pattern matched ordinary user-facing authorization text in `XboxAuthorizationStep.cpp`; inspection confirmed it is a normal progress message and does not print a token or response payload.
- OAuth branch: explicit `QOAuth2AuthorizationCodeFlow::PkceMethod::S256` call is present in `MSAStep.cpp`.
- Java Checker branch: both process-environment dump patterns are absent from `JavaChecker.cpp`.
- These are static source inspections only. No compiler, CMake, unit tests, CTest, live OAuth, or Windows execution was run. Independent QA remains `needs_review`.
- Exact-head GitHub Actions lookup for this PR source SHA returned zero pull_request workflow runs.
- No C++ source, shared API, CMake, `develop`, `main`, or production file was modified by this audit.


## Independent Runtime static re-check — 2026-12-18 22:20 UTC+03

- Re-fetched all eight changed authentication source files from this branch: MSAStep.cpp, MSADeviceCodeStep.cpp, XboxUserStep.cpp, XboxAuthorizationStep.cpp, LauncherLoginStep.cpp, EntitlementsStep.cpp, MinecraftProfileStep.cpp, and Parsers.cpp.
- Pattern checks found no raw HTTP response debug output, provider error-description/errorString logging, or direct access/refresh/ID-token debug output in the inspected source files.
- Reconfirmed explicit PKCE S256 configuration in MSAStep.cpp.
- Current branch head: `5dae916099826979de548e97a5cc36065827a04d`; compare remains 25 ahead / 0 behind. Exact-head pull_request Actions lookup returned zero workflow runs.
- Static inspection only. No compiler, CMake, unit tests, CTest, live OAuth, callback/state, or Windows execution. Independent platform QA remains pending; keep Draft.
