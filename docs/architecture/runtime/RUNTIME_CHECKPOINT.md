# QQPrisma Runtime Workstream Checkpoint

**Checkpoint date:** 2026-12-18  
**Project:** QQPrisma  
**Repository:** mexicanohair2/QQprisma  
**Base branch:** develop  
**Base SHA:** ca9f06ffbd768a261913b4b8791a84550c901584  
**Runtime branch:** runtime/runtime-baseline-audit-20261218  
**Audit source commit:** b616b5b9efd0f53358b8159997c301c29504cac3  
**Pull request:** https://github.com/mexicanohair2/QQprisma/pull/6  
**Status:** needs_review

## Current task

Complete the initial Runtime source audit and document the authentication persistence blocker, Java compatibility policy, launch/stop behavior, Continue Target gap, and integrity/repair boundaries.

## Confirmed result

- Prism Core already provides canonical instance, version/component, Java, account, launch, process, task and download/checksum primitives.
- Runtime additions must reuse these systems; parallel managers are prohibited.
- Microsoft account token, refresh-token and token extra-map values are serialized into the account-list JSON path through AccountData::saveState and AccountList::saveList. This does not meet QQPrisma's OS-protected secret-store requirement.
- Qt 6.8 documents S256 as the default PKCE method, but the inspected application code does not pin it explicitly and the OAuth exchange/callback behavior is not integration-tested.
- OAuth reply handlers log raw response bodies on errors; sanitize before release.
- Java compatibility is metadata-driven through compatibleJavaMajors and the existing AutoInstallJava / VerifyJavaInstall path.
- LaunchController and LaunchTask already manage the game lifecycle; LoggedProcess tracks process state and exit code.
- BaseInstance stores launch time and playtime, but no first-class persisted last world/server Continue Target was confirmed.
- Existing update tasks verify/download assets and libraries, but a complete selective repair and rollback workflow was not confirmed.

## Changed files

- docs/architecture/runtime/RUNTIME_BASELINE_AUDIT.md
- docs/architecture/runtime/RUNTIME_CHECKPOINT.md

No application code, shared API, CMake files, test registration, develop/main, Bedrock or Content-owned files changed.

## Verification

- Audit document fetched back from GitHub after commit.
- PR changed-file list and branch comparison checked.
- No GitHub Actions run or combined status was available for the audit commit.
- No local CMake configure, build, CTest, OAuth integration test or Windows runtime test was executed.
- Independent QA is still pending; status remains needs_review.

## Blockers and ownership

1. Master Architect approval is required for the shared SecretStore interface, Windows adapter, migration policy and error semantics.
2. Master Architect approval is required before changing shared target/event models or shared CMake/test integration.
3. Runtime implementation must not introduce plaintext fallback when protected storage is unavailable.

## Next ready action

After Master approval, open a separate Runtime implementation branch for the approved SecretStore integration and focused tests. Until then, keep the current PR documentation-only and do not merge it without explicit authorization.
