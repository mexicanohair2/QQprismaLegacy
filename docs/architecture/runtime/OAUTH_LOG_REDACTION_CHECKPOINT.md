# QQPrisma Runtime OAuth Log-Redaction Checkpoint

**Date:** 2026-12-18  
**Repository:** mexicanohair2/QQprisma  
**Base branch:** develop  
**Base SHA:** ca9f06ffbd768a261913b4b8791a84550c901584  
**Feature branch:** runtime/oauth-log-redaction-20261218  
**Source implementation commits:** cebb3d617801895bf20ffe833144cd5f9aaa5f44; 8fa878bc95b522ff530cf013b823ac736d537367  
**Status:** needs_review

## Task

Remove provider-controlled OAuth failure payloads and descriptions from logs and task diagnostics in both Microsoft authorization-code and device-code flows.

## Change

- Both OAuth reply-handler overrides now emit a fixed diagnostic that explicitly omits the response body.
- The authorization-code OAuth error signal no longer logs or forwards provider-supplied error strings/descriptions; it emits a fixed user-safe message.
- Device-code authorization and token-polling failures no longer log or forward provider-supplied error descriptions; they emit a fixed user-safe message.
- OAuth flow, endpoints, scopes, token handling, callback handling and account persistence are otherwise unchanged.

## Changed files

- launcher/minecraft/auth/steps/MSAStep.cpp
- launcher/minecraft/auth/steps/MSADeviceCodeStep.cpp

## Verification

- Source fetched back from GitHub after commit.
- Compared against develop: feature branch remains isolated and contains only the two Runtime source changes and this checkpoint.
- Static inspection confirms both authorization-code reply handlers no longer log `reply->readAll()`, the authorization-code error signal no longer logs/forwards provider error strings, and device-code failure branches no longer log/forward provider error descriptions.
- No local compiler, CMake configure, unit test, OAuth integration test or Windows runtime test was available/executed.
- Independent QA is pending. Status remains needs_review.

## Risks and limitations

- This closes the observed provider-response/error-description logging paths in MSAStep.cpp and MSADeviceCodeStep.cpp. Other OAuth/authentication logging paths require separate audit.
- This does not fix plaintext token persistence in AccountData/AccountList.
- This does not establish PKCE, callback/state, or live OAuth behavior as tested.
- No shared API, CMake, test registration, develop/main or other workstream files changed.

## Next action

Independent review and Windows CI/build/test. Keep the change unmerged until review; do not treat it as a complete authentication security fix.
