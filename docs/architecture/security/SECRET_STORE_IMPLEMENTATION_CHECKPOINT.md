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
- DPAPI calls use CRYPTPROTECT_UI_FORBIDDEN, do not request machine scope, and bind ciphertext to the canonical secret UUID using fixed domain-separated optional entropy.
- Unsupported platforms return an explicit Unavailable result.
- Error messages are fixed safe messages; secret payloads and raw DPAPI error details are not logged or returned.
- tests/SecretStore_test.cpp: platform-gated tests for UUID validation, size bounds, unsupported-platform behavior, DPAPI round-trip, missing/corrupt records, unsupported versions, ciphertext tampering, and removal.

## Explicitly not implemented

- AccountData / MinecraftAccount / AccountList integration.
- Legacy accounts.json migration.
- Account logout/deletion orchestration.
- Backup/export/Instance DNA exclusion wiring.
- Runtime acknowledgement of Functional Contract v0.2.
- Build and test sources are registered in CMake on this branch. The Crypt32 Windows system library is linked conditionally for the DPAPI adapter.
- Actual CMake configure/build and test execution remain pending.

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


## CMake integration update

- Registered security/SecretStore.h, security/WindowsDPAPISecretStore.h, and security/WindowsDPAPISecretStore.cpp in launcher/CMakeLists.txt.
- Added SecretStore_test.cpp to the existing LauncherTests source list in tests/CMakeLists.txt, so the standard CTest registration loop creates the SecretStore test entry.
- Added conditional Crypt32 linkage to Launcher_logic under if(WIN32).
- Insertions were placed at distinct anchors from current PR #1, #2 and #12 hunks: CORE_SOURCES after Handle.h, TEST_SOURCES after Task_test.cpp, and Windows system linkage adjacent to the existing WindowsApp link.
- The PR branches still need a fresh conflict check after any subsequent updates; no merge was performed.
- CMake source registration has been re-read from this branch. This is static verification only, not a configure/build or test result.


- Windows tamper regression test added in commit 0d1ca229e54fd951262db16bf6b8a20801de2748; it flips a byte in the DPAPI ciphertext and asserts that read fails. Source has been fetched back; execution remains unverified.


## Record-reference binding hardening

- Static review found that DPAPI optional entropy was initially null, so a valid encrypted record copied from reference A to reference B could be decrypted through B. Filename validation alone did not bind the ciphertext to the reference.
- Fixed in commit 07810c59ee44321d1f4d4891b135eeaab6fdb58a: both CryptProtectData and CryptUnprotectData now use the same domain-separated entropy derived from the canonical lowercase UUID reference.
- Added Windows regression test rejectsCiphertextCopiedToAnotherSecretReference() in commit 663db33e36e777645ce1aa11c1f75dc93e2889d9.
- Source and test files require another fetch-back verification. The regression test has not been compiled or run; the security property is source-reviewed only.
