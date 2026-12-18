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
