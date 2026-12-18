# QQPrisma Runtime Authentication Diagnostic Redaction Checkpoint

**Date:** 2026-12-18  
**Repository:** mexicanohair2/QQprisma  
**Base branch:** develop  
**Base SHA:** ca9f06ffbd768a261913b4b8791a84550c901584  
**Feature branch:** runtime/oauth-log-redaction-20261218  
**Latest source implementation commit:** f07919d7d4a9df8db83f442c9de6a6db22f4d627  
**Status:** needs_review

## Task

Audit and redact sensitive/provider-controlled authentication response data and network error details from Microsoft/Xbox/Minecraft authentication diagnostics.

## Changes

- Microsoft authorization-code reply handlers no longer log raw HTTP response bodies.
- Authorization-code OAuth error callbacks no longer log or forward provider-controlled error strings/descriptions.
- Device-code authorization and polling failures no longer log or forward provider-controlled OAuth error descriptions.
- Device-code network failures no longer log or forward QNetworkReply::errorString().
- Xbox user, XSTS authorization, Minecraft launcher-login and Minecraft profile failure messages no longer forward QNetworkReply::errorString().
- Removed raw authentication response logging from XboxAuthorizationStep, LauncherLoginStep, EntitlementsStep and MinecraftProfileStep.
- Removed five raw response debug statements from Parsers.cpp, which covered Xbox tokens, Minecraft profile, Mojang session profile, entitlements and Mojang launcher-login responses.
- Preserved authentication state transitions, endpoints, scopes, token parsing/storage and retry behavior.
- Explicitly configured the Microsoft authorization-code flow to use `QOAuth2AuthorizationCodeFlow::PkceMethod::S256`; the project requires Qt 6.8+, where this API is available. The explicit setting pins the intended secure mode instead of relying only on the Qt default.

## Changed files

- launcher/minecraft/auth/steps/MSAStep.cpp
- launcher/minecraft/auth/steps/MSADeviceCodeStep.cpp
- launcher/minecraft/auth/steps/XboxUserStep.cpp
- launcher/minecraft/auth/steps/XboxAuthorizationStep.cpp
- launcher/minecraft/auth/steps/LauncherLoginStep.cpp
- launcher/minecraft/auth/steps/EntitlementsStep.cpp
- launcher/minecraft/auth/steps/MinecraftProfileStep.cpp
- launcher/minecraft/auth/Parsers.cpp

## Verification

- All eight source files fetched back from the feature branch after updates.
- Static inspection confirms raw response debug statements removed from the listed authentication steps and Parsers.cpp.
- Static inspection confirms the reviewed Microsoft/Xbox/Minecraft network failure messages no longer interpolate QNetworkReply::errorString().
- Static inspection confirms provider OAuth error descriptions are not forwarded in the reviewed authorization-code/device-code branches.
- Re-fetched `MSAStep.cpp` and confirmed the authorization-code flow explicitly sets PKCE S256 before `grant()` is used.
- Confirmed the repository's top-level CMake configuration requires Qt 6.8, the minimum version that provides `setPkceMethod()` and `PkceMethod::S256`.
- No local compiler, CMake configure, unit test, CTest, OAuth integration test or Windows runtime test was executed.
- Independent QA is pending; status remains needs_review.

## Independent review and CI status

- Four GitHub review submissions are recorded as `COMMENTED`; all are authored by `mexicanohair2`, so they are not independent reviewer approvals.
- Static reviewers reported no clear source-level blocker in the scoped redaction changes.
- Reviewers requested accurate scope/checkpoint documentation, focused regression coverage where practical, and Windows MSVC build plus CTest evidence. The scope and file list in this checkpoint and PR body have now been updated to all eight source files plus this checkpoint.
- GitHub Actions lookup for current PR head `759f8bf9e4086856fb456f773f3f089a1bfe2124` returned zero workflow runs.
- Latest GitHub compare against `develop`: 20 commits ahead, 0 behind; nine changed paths (eight source files plus this checkpoint).
- Latest PR metadata reports `mergeable: true`; this is only GitHub's mergeability calculation and does not replace review or test evidence.
- PR #8 remains Draft and `needs_review`; do not merge until required build/test evidence and approval are available.

## Risks and limitations

- This is a focused authentication logging/diagnostic hardening change, not a complete authentication security fix.
- Plaintext Microsoft token persistence in AccountData/AccountList remains a release blocker.
- Other logging outside the reviewed authentication source files may still expose sensitive data and requires a repository-wide audit.
- PKCE S256 is explicitly configured but has not been validated by a live authorization-code exchange or a focused OAuth integration test. Callback/state behavior also remains untested.
- No shared API, CMake, test registration, develop/main, Bedrock or other workstream files changed.

## Next action

Independent review and Windows CI/build/test. Keep the PR unmerged until review; do not treat this as a complete authentication security certification.
