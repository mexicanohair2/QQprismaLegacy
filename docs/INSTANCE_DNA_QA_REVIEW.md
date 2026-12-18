# Instance DNA v1 — Independent QA Review

Date: 2026-12-18
Repository: `mexicanohair2/QQprisma`
Reviewed branch: `feature/qqprisma-system-features`
Reviewed source baseline: `f9fc4384d542aa17c183d88b895baedb9434bb3e`
Scope: static source review only. No local build or test execution was available.

## Executive result

**Status: needs_review — not ready to mark complete.**

The first implementation is present and registered in the launcher and Qt test source lists. The current implementation is a useful prototype for deterministic SHA-256 file manifests, but it does not yet satisfy the agreed Instance DNA v1 contract. The highest-risk issue is that it recursively scans almost the entire instance root and excludes a blacklist, whereas the approved design requires a narrow allowlist. This can fingerprint files outside the intended product scope and may include user-specific or sensitive instance data.

No source changes were made by this QA review.

## Findings

### P1 — Scan scope is a blacklist, not the approved allowlist

Files:
- `launcher/qqsystems/InstanceDNA.cpp`
- `tests/InstanceDNA_test.cpp`

The implementation starts a recursive `QDirIterator` at `instanceRoot` and includes every regular file except a set of excluded path components. This still includes paths such as `instance.cfg`, `libraries/`, `versions/`, arbitrary files, and all configuration trees not explicitly excluded. The current test explicitly expects `config/mod.toml` to be fingerprinted.

The v1 contract instead limits the scan to explicitly approved component and resource roots: mods, jar mods, resource packs, shader packs and texture packs. Config files are excluded unless the user explicitly selects them. Worlds, account/session data, logs, caches, screenshots, downloaded assets and arbitrary user documents must not be included by default.

**Required fix:** replace the single-root recursive API with an explicit list of typed scan roots supplied by a trusted caller (eventually MinecraftInstance accessors). Validate each root against the canonical instance root. Add tests proving that unlisted paths are never scanned.

### P1 — Metadata is caller-supplied and does not guarantee component identity

Files:
- `launcher/qqsystems/InstanceDNA.h`
- `launcher/qqsystems/InstanceDNA.cpp`

The manifest accepts a generic `QJsonObject metadata` from the caller. The implementation does not itself read BaseInstance UUID, PackProfile component IDs/versions/enabled state, Minecraft version, or Java version. It therefore cannot guarantee that the resulting fingerprint represents the components described in the product requirements. It also permits arbitrary metadata keys/values to be included in the fingerprint, with no schema-level privacy filtering.

**Required fix:** introduce a typed metadata input/builder sourced from BaseInstance, MinecraftInstance and PackProfile. Whitelist the fields serialized into the canonical payload. Keep absolute paths, credentials, account/session values and localized display text out of the manifest.

### P1 — Cancellation and background execution are absent

Files:
- `launcher/qqsystems/InstanceDNA.h`
- `launcher/qqsystems/InstanceDNA.cpp`

The scan is synchronous and has no cancellation token/callback. A large instance can occupy the calling thread for a long time. The project already has a Task abstraction; DNA should expose a cancellable task or a well-defined worker-compatible API, with cancellation checked between files and hash chunks.

**Required fix:** add bounded-chunk cancellation and run scans through the existing task infrastructure before connecting the service to UI.

### P1 — Required comparison API is missing

The v1 contract requires comparison of two manifests and classification of added, removed and changed component/artifact records. The current public API only creates and serializes a manifest.

**Required fix:** add a deterministic comparison result type and tests for additions, removals, content changes and unchanged manifests.

### P2 — Symlink/reparse-point policy is incomplete

The implementation uses `QDir::NoSymLinks`, `QFileInfo::isSymLink()` and canonical-path containment. This is a useful baseline, but the code does not explicitly detect Windows reparse points/junctions, nor does it record warnings when links are omitted. The v1 contract requires fail-closed handling where link detection is uncertain and a warning/omission record for skipped links.

**Required fix:** verify Qt behavior for junctions on supported Qt/Windows versions; if needed, add a Windows reparse-point check. Add tests for file links, directory links and a path escaping the approved root.

### P2 — Concurrent modification detection is best-effort

`hashFile` compares size and last-modified time before/after hashing. This detects common changes but does not prove that the file remained unchanged: same-size writes within timestamp resolution can evade this check, and the post-read check uses the path rather than validating the identity of the opened file.

**Required fix:** document the guarantee as best-effort unless stable file identity/locking is added. At minimum compare canonical path and all available stable metadata before/after. Do not claim a fully atomic point-in-time snapshot.

### P2 — Manifest fields differ from the approved v1 schema

The current manifest omits `capturedAtUtc`, category labels, structured warnings and typed Java/component metadata. The timestamp must remain outside the canonical digest. The current JSON uses generic metadata and file path only.

**Required fix:** align the schema with the contract before promising export/import compatibility; version any incompatible schema change.

### P2 — Test coverage is incomplete

Existing tests cover sorted deterministic output, content change, a few excluded directory names, invalid root/limits, empty instance ID and JSON serialization. They do not yet cover:
- explicit allowlist boundaries;
- symlink/reparse-point exclusion and escape attempts;
- read errors;
- cancellation;
- concurrent file modification;
- comparison behavior;
- metadata privacy/whitelisting;
- files larger than the hash chunk;
- canonical digest stability when metadata input ordering differs.

The current test expecting default inclusion of `config/mod.toml` should be changed to reflect the allowlist contract.

## Positive findings

- SHA-256 is streamed in 1 MiB chunks rather than loading whole files into memory.
- A non-empty instance ID and positive scan limits are enforced.
- File-count and total-byte caps prevent unbounded work.
- Read errors and common concurrent changes fail the scan rather than publishing a partial digest.
- Artifact records are sorted before serialization.
- Fingerprint is computed from a compact JSON payload without adding the fingerprint field recursively.
- `launcher/CMakeLists.txt` registers the QQ Systems source files.
- `tests/CMakeLists.txt` registers `InstanceDNA_test.cpp`.

## Parallel Bedrock integration

The system-features branch and Bedrock PR both modify `launcher/CMakeLists.txt` and `tests/CMakeLists.txt`. The current additions appear in distinct list positions:
- QQ Systems adds `qqsystems/InstanceDNA.h/.cpp` and `InstanceDNA_test.cpp`.
- Bedrock adds `bedrock/BedrockLauncherService.h` and `BedrockLauncherService_test.cpp`.

This looks mechanically mergeable, but no combined merge or CI build was performed. Preserve both sets of entries during integration. At the time of this review, GitHub reported Bedrock PR #1 as open Draft and mergeable; this does not prove the combined QQ Systems branch has been built.

## Verification state

- GitHub source review: completed.
- Qt test source registration: verified.
- Local CMake configure/build: not run.
- Qt tests: not run.
- GitHub Actions runs: none returned by the repository Actions runs endpoint at the time checked.
- Commit status query: no status entries; not a passing result.
- Windows runtime/reparse-point tests: not run.
- Independent QA status: **needs_review**.

## Recommended next actions

1. Correct scan scope to explicit approved roots; remove the default whole-instance scan.
2. Build typed, privacy-filtered metadata from Prism APIs.
3. Add cancellable background execution and manifest comparison.
4. Expand Qt tests for allowlist, path safety, interruption and comparison.
5. Re-fetch both CMake files from the latest Bedrock branch and preserve both workstreams' registrations in a coordinated integration.
6. Run CMake configure, compile and Qt tests on CI or a real build host before marking Instance DNA complete.
