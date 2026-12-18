# QQPrisma — Windows DPAPI SecretStore implementation checkpoint

Date: 2026-12-18
Repository: mexicanohair2/QQprisma
Base: develop @ ca9f06ffbd768a261913b4b8791a84550c901584
Branch: security/windows-dpapi-secret-store-20261218
Scope: Architect-owned SecretStore primitive only

## Implemented in this branch

- launcher/security/SecretStore.h: narrow opaque-payload contract, typed error codes, and UUID secret-reference generation.
- launcher/security/WindowsDPAPISecretStore.h/.cpp: Windows CurrentUser DPAPI adapter.
- Versioned bounded record envelope, strict UUID-derived filenames, and QSaveFile atomic replacement with direct-write fallback disabled.
- DPAPI calls use CRYPTPROTECT_UI_FORBIDDEN and do not request machine scope.
- Unsupported platforms return an explicit Unavailable result.
- Error messages are fixed safe messages; secret payloads and raw DPAPI error details are not logged or returned.
- tests/SecretStore_test.cpp: platform-gated tests for UUID validation, size bounds, unsupported-platform behavior, DPAPI round-trip, missing/corrupt records, unsupported versions, and removal.

## Explicitly not implemented

- AccountData / MinecraftAccount / AccountList integration.
- Legacy accounts.json migration.
- Account logout/deletion orchestration.
- Backup/export/Instance DNA exclusion wiring.
- Runtime acknowledgement of Functional Contract v0.2.
- Build/test registration and actual execution are pending coordinated shared-CMake review.

These are intentionally separate from the primitive. Runtime owns account persistence and migration; Architect owns the shared SecretStore interface, Windows adapter, and shared build/test integration.

## Verification

- Source files are committed to this feature branch and require static review.
- No local Windows SDK, CMake configure, MSVC/MinGW compilation, CTest, DPAPI runtime test, or cross-user test has been executed in this session.
- Do not treat this implementation as release-ready until Windows CI and the account migration suite pass.


## Live branch refresh

- Current implementation commit before this documentation refresh: dce148d0865cfe9ad2b35b614312fdaf0e1dffc6.
- PR #14 is open, Draft, unmerged; branch compares 6 commits ahead / 0 behind develop.
- Exact changed paths: this checkpoint, SecretStore.h, WindowsDPAPISecretStore.h/.cpp, and SecretStore_test.cpp.
- The implementation remains unregistered in CMake pending shared-CMake coordination with active PRs #1, #2 and #12.
- No build, test, DPAPI runtime, migration, or Windows verification is claimed.
