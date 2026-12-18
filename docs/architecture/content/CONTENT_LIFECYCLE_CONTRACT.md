# QQPrisma Content & Lifecycle Contract

**Status:** engineering draft v0.2; Master contract review recorded and Runtime Engineer acknowledgement recorded on PR #4; shared contract remains Draft/unmerged  
**Target branch:** feature/content-lifecycle-foundation  
**Scope:** Minecraft Java Edition, Windows-first, Qt 6, existing Prism Launcher Core

## 1. Purpose and boundaries

This document defines the content and user-data lifecycle layer. It extends Prism Core; it does not introduce another instance registry, game launcher, Java runtime manager, or process supervisor.

Runtime owns instance identity, game version/loader profile, launch lifecycle, Java selection, and process management. Content services operate only on a Runtime-resolved InstanceId and a constrained instance filesystem capability. They must not discover or mutate runtime internals independently.

The referenced docs/architecture/QQPRISMA_FUNCTIONAL_CONTRACT.md is present on the separate Draft PR #4 branch (contract v0.2) but is not yet merged into develop. Runtime integration signatures in this Content document remain proposals unless they match the actual shared headers and approved APIs. Runtime has acknowledged the ownership boundaries; that acknowledgement does not authorize Content to edit Runtime/shared files.

## 2. Existing implementation inventory

The audited develop tree already contains:
- Modrinth API, project search, version/hash/update helpers, pack index and export tasks under launcher/modplatform/modrinth.
- CurseForge provider code under launcher/modplatform/flame, including API, file resolution, manifests, install/update and export tasks. Flame is the existing internal provider name.
- Resource/mod models and local parse/update tasks under launcher/minecraft/mod. Resource already tracks file path, enabled state, metadata, provider and compatibility issues.
- GetModDependenciesTask, which resolves required dependencies for selected indexed versions and checks Minecraft/loader compatibility. This is not yet a complete transactional resolver contract.
- InstanceImportTask, archive ZIP tasks, Modrinth/Flame pack tasks and export dialogs.
- World, WorldList, WorldTasks and world-save parsing.
- LogParser, launch log model, log view and XML log tests. LogParser normalizes entries; it is not a root-cause analyzer.

Dedicated services for backup catalogs/retention, config history/restore, persistent mod sets, confidence-scored diagnosis and a generic dependency operation planner were not found in the audited tree. Absence of a dedicated service does not prove that no partial utility exists; targeted code search is still required.

## 3. Shared operation contract

### Domain identity

Provider identities are namespaced: modrinth:<project-id>, curseforge:<project-id>, local:<stable-fingerprint>. Project identity and provider file/version identity are distinct from a local filename. Records include name, provider IDs, version, loader set, Minecraft constraints, dependency declarations, declared hashes, resolved local path, enabled state and update state. Unknown metadata remains unknown; it is never treated as compatible.

### Task lifecycle and signals

Follow the proposed cross-module contract in `docs/architecture/QQPRISMA_FUNCTIONAL_CONTRACT.md` (currently present on the separate Draft PR #4 branch, not yet merged). Use Prism's existing `Task`, `SequentialTask`, `ConcurrentTask` and `Task::State`; do not introduce a parallel operation-state enum or task manager.

State mapping:
- `Inactive`: created, not scheduled.
- `Running`: executing.
- `Succeeded`: requested work committed successfully.
- `Failed`: operation failed with a safe actionable reason.
- `AbortedByUser`: cancellation accepted and cleanup reached a safe terminal point.

Reuse the existing Task signals: `started`, `progress`, `status`, `details`, `stepProgress`, `warningLogged`, `succeeded`, `failed`, `aborted`, `finished`, and `abortStatusChanged`. In particular, `finished()` is terminal, not success. Cancellation is cooperative; disable cancellation during a non-interruptible commit section and preserve staging/recovery data if cleanup fails.

Domain-specific result data may express outcomes such as `NoChanges`, `PartiallyRecovered` or `NeedsUserAction`, but must not contradict Task state.

### Errors

Use existing `Result<T>` / `std::expected` conventions at service boundaries where practical. Map failures to the shared categories: `InvalidInput`, `NotFound`, `PermissionDenied`, `NetworkFailure`, `ProviderFailure`, `IntegrityFailure`, `Incompatible`, `StorageFailure`, `Cancelled`, `Conflict`, `SecurityViolation`, and `InternalError`. UI receives a stable category, safe message and optional remediation hint. Never expose tokens, authorization headers or signed URLs.

### Events

Runtime owns launch/session events; Content consumes them through the shared EventContract. Content-specific signals/events must reuse existing Qt/Task patterns and be proposed to Master before introducing shared event types. Do not introduce a second application-wide event bus.

## 4. Service contracts

### ModRepositoryService
Maps to shared-contract `ContentProviderService`; this is a proposed internal decomposition, not an additional provider manager. Responsibility: provider-neutral catalog facade. Inputs: resource type, search/filter/sort/page, Minecraft version, loader and side. Outputs: normalized project summaries, provider provenance, supported filters and pagination. States/errors: loading, ready, empty, partial metadata, rate-limited, unavailable, failed. Events: catalog result telemetry only. Dependencies: ModrinthService, CurseForgeService, ResourceAPI. Tests: provider mapping, pagination, filters, missing metadata and provider failure.

### ModrinthService
Responsibility: documented Modrinth API adapter for search, project/version details, files, hashes, dependencies and update metadata. Inputs: project/version IDs and target compatibility. Outputs: normalized records retaining provider IDs and declared hashes. Errors: API/rate-limit errors, malformed JSON, unsupported project/file, absent or invalid hash. Dependencies: existing ModrinthAPI, network tasks and JSON helpers. Tests: API fixtures, filters, hash verification, malformed responses and cancellation.

### CurseForgeService
Responsibility: documented CurseForge API adapter for catalog, file metadata, dependencies, update lookup and supported manifests. Inputs: project/file IDs, filters, target compatibility and secure credential provider. Outputs: normalized metadata and download descriptors with source attribution. Errors: missing key, unauthorized, rate limited, forbidden file, unavailable endpoint and malformed manifest. Dependencies: existing Flame API and manifest code. Tests: missing key, redacted diagnostics, rate limiting, forbidden downloads and manifest parsing. Never bypass API restrictions or embed credentials in client code.

### DependencyResolver
Maps to shared-contract `DependencyPlanner`; `ConflictAnalyzer` remains a read-only diagnostic boundary. Responsibility: compute an explainable dependency graph and deterministic install plan. Inputs: selected project/version records, target Minecraft version, loader set, installed inventory and required/optional/conflict declarations. Outputs: resolved graph, exact selected versions, conflicts, unresolved nodes, provenance and ordered plan. States/errors: unresolved, ambiguous, cyclic, conflicting, unsupported constraint or insufficient metadata. Events: logical outcomes only; concrete event types require Master approval. Dependencies: provider adapters and installed inventory. Tests: transitive/optional dependencies, cycles, duplicate identities, wrong loader, incompatible game version and conflicting constraints. Any unresolved required dependency or conflict blocks installation.

### ModManager
Uses shared-contract `ContentTransactionService` and existing Resource/ModFolderModel primitives; it must not create a second transaction engine. Responsibility: inventory and transactional install/remove/enable/disable/update/rollback. Inputs: instance capability, selected file records, approved plan and confirmation. Outputs: inventory and operation journal. Errors: duplicate, invalid file, unsafe path, busy instance, permission/space failure, checksum mismatch or rollback failure. Events: operation lifecycle and inventory-change notification through approved Task/Qt patterns; no new shared event type without Master approval. Dependencies: Resource/ModFolderModel, DependencyResolver, providers and filesystem transaction helper. Tests: single/bulk install, duplicate, toggle, update, rollback, cancellation and low disk. Never delete a mod merely because it appears in a crash log.

### ModSetService
Responsibility: save, compare, validate, apply and transfer named mod sets. Inputs: mod-set document, target compatibility and version-selection policy. Outputs: diff, exact compatible version mapping, unresolved entries and operation plan. Errors: invalid schema, unavailable version, ambiguous selection or incompatible target. Events: operation lifecycle; ModSetChanged is a logical notification pending Master approval. Dependencies: repository, resolver and manager. Tests: save/load, compare, loader mismatch, unavailable versions and rollback. Auto-selection is allowed only when metadata proves compatibility.

### ModpackService
Responsibility: inspect, validate, import and export Modrinth mrpack, supported CurseForge manifests and explicitly supported ZIP layouts. Inputs: archive, target and export selection. Outputs: read-only preview, file list, estimated size, missing downloads and warnings. Errors: unsupported format, malformed manifest, unsafe entry, size/count limit or checksum mismatch. Events: operation lifecycle. Dependencies: existing pack indexes, archive reader/writer, resolver, ImportService and ExportService. Tests: valid/invalid mrpack, CurseForge variants, ZIP, traversal, symlink, size limits and preview/archive consistency. Import never silently overwrites an instance.

### ImportService
Responsibility: detect and stage supported launcher/pack formats without modifying source data. Inputs: source, format detection, destination name and options. Outputs: detected format, compatibility report, preview, staged import and warnings. Errors: unknown format, partial source, unreadable file, collision and unsupported version. Events: operation lifecycle. Dependencies: existing InstanceImportTask adapters and Runtime-approved instance creation boundary. Tests: Prism, MultiMC, ATLauncher, GDLauncher and CurseForge layouts, partial archives and source preservation. Original source remains read-only.

### ExportService
Responsibility: produce a user-visible preview and supported archives. Inputs: instance capability, format, include/exclude selection and destination. Outputs: exact manifest, size estimate, omissions/warnings and archive checksum. Errors: unsupported entry, read error, low disk, cancellation and verification failure. Events: operation lifecycle. Dependencies: existing export tasks and ModpackService. Tests: preview/archive consistency, exclusions, integrity and cancellation cleanup.

### BackupService
Responsibility: versioned instance/world backups, verification, restore and retention. Inputs: instance/world identity, policy, destination and restore mode. Outputs: manifest, hashes, size, timestamp, verification status and restore plan. Errors: in-use source, low disk, corruption, missing files, retention conflict and restore failure. Events: backup lifecycle notifications through approved Task/Qt patterns; names here are logical outcomes, not approved shared event types. Dependencies: Runtime safe-point/lock contract and filesystem transaction helper. Tests: manual/automatic backup, before-update backup, verification, restore, restore-as-new, retention caps, low disk and cancellation. Retention never removes the last verified recovery point; restore requires preview and confirmation.

### WorldService
Responsibility: enumerate worlds, read metadata, copy, back up and restore. Inputs: instance identity, Runtime-resolved world identity and operation request. Outputs: metadata, size, modification time, availability and plan. Errors: invalid world, in-use, incomplete metadata, unsafe link and restore failure. Events: world/backup lifecycle notifications through approved Task/Qt patterns; concrete shared event types require Master approval. Dependencies: existing World/WorldList/WorldTasks and BackupService. Tests: valid/invalid worlds, folder/ZIP, backup/restore and symlink escape. Chunk deletion is out of initial scope; future work requires format-specific analysis, preview and explicit confirmation.

### ConfigService
Responsibility: constrained config discovery, read/write, search, TOML validation, diff and version history. Inputs: instance-relative path, text, format and restore version. Outputs: content, diagnostics, diff and immutable history record. Errors: path escape, unsupported encoding, parse error, oversized file, permission error and concurrent modification. Events: operation lifecycle; ConfigVersionCreated is a logical notification pending Master approval. Dependencies: Runtime instance-root capability and approved TOML parser/history storage. Tests: valid/invalid TOML, traversal, symlink escape, history, diff, restore and concurrent update. No arbitrary absolute-path access.

### LogAnalyzer
Responsibility: diagnose logs/crash reports with deterministic rules, evidence and calibrated confidence. Inputs: user-selected log/report, recent launch metadata and optional installed inventory. Outputs: finding, exact evidence span, confidence, likely cause, alternatives and reversible fix suggestion. Errors: unsupported/truncated format, no evidence, ambiguity and parse failure. Events: analysis completion through approved Task/Qt patterns; no new shared event type without Master approval. Dependencies: existing LogParser and launch history; no network upload by default. Tests: known mod/dependency/Java/loader/memory cases, false positives, truncated/plain-text logs and evidence offsets. Separate observed facts from inference.

### ServerPackService
Responsibility: prepare a local server-pack export from a compatible client instance. Inputs: source instance, selected server core/version, Java requirement, memory, server properties and server-compatible mods. Outputs: preview, missing-component report and export. Errors: unsupported core, client-only mod, incompatible Java, missing artifact and invalid property. Events: preview/export lifecycle through approved Task/Qt patterns; concrete shared event types require Master approval. Dependencies: repository, resolver, exporter and Runtime Java metadata. Tests: server compatibility, client-only exclusion, missing core, invalid properties and preview consistency. Export only; never start a server or network listener.

## 5. Archive and filesystem security

Enforce configurable hard limits for compressed/expanded size, entry count, path length and nesting depth. Reject absolute paths, drive prefixes, UNC paths, parent traversal, duplicate normalized paths, special files and symlinks unless a separately reviewed policy permits them. Validate every destination against the canonical staging root immediately before writing. Do not follow links during extraction. Do not trust archive extensions or provider labels. Verify declared checksums where available and calculate local SHA-256 for managed files. Use exclusive staging and never overwrite an untracked file.

Do not execute scripts, installers, JARs or other payloads during import. A mod archive remains untrusted data even when obtained from a known catalog.

## 6. Licensing and provider secrets

Use documented APIs and honor rate limits, file availability and provider terms. CurseForge credentials must come from an approved secret/config mechanism and must never be committed or logged. The current upstream-derived CMake file contains a CurseForge key described by the upstream README as specific to Prism Launcher. It is unsuitable for a QQPrisma release; do not ship it. A QQPrisma-owned credential path is a release prerequisite. Preserve provider attribution and license metadata; redistribution must follow provider and file terms.

## 7. Mapping to the shared functional contract

The cross-module contract assigns shared primitives to Master Architect. This workstream consumes them and must not create parallel implementations.

| Shared boundary | Owner under shared contract | Content workstream action |
|---|---|---|
| Instance identity / instance registry | Runtime / Prism Core | Consume `MinecraftInstance` and existing instance identity; no new Instance Manager. |
| Task lifecycle and cancellation | Prism Core / Master coordination | Extend existing Task subclasses and signals. |
| PathPolicy / canonical containment | Master Architect | Consume approved helper; do not add a competing path-sandbox framework. |
| ArchivePolicy / bounded extraction | Master Architect | Integrate existing ArchiveReader/Writer and approved policy; do not independently redefine global archive rules. |
| OperationPlan / OperationJournal | Master Architect | Supply domain plan data and consume transaction primitives once approved. |
| EventContract / launch-session events | Runtime + Master | Subscribe to Runtime lifecycle; do not infer session end from log timestamps. |
| SecretStore | Master Architect | Use only approved provider credential boundary; never persist API secrets in generic JSON. |
| ContentProviderService / DependencyPlanner / ContentTransactionService | Content Engineer | Map these logical boundaries to existing Modrinth/Flame APIs and GetModDependenciesTask before adding new classes. |
| ModpackService / MigrationService | Content Engineer | Extend InstanceImportTask and existing pack-index/export paths. |
| BackupService / WorldService / ConfigHistoryService / DiagnosticsService | Content Engineer | New domain functionality where audit confirms a gap; use shared path and transaction primitives. |

### Current source map on develop

| Existing source | Confirmed responsibility / limitation |
|---|---|
| `launcher/modplatform/modrinth/ModrinthAPI.*` | Modrinth provider API adapter and existing project/version operations. |
| `launcher/modplatform/flame/FlameAPI.*` | Existing CurseForge/Flame provider integration; credentials and provider terms require separate release review. |
| `launcher/minecraft/mod/tasks/GetModDependenciesTask.*` | SequentialTask-based dependency retrieval; reads Minecraft version and loader compatibility, selects provider API by resource provider. Not yet proven to be a complete immutable resolver/transaction planner. |
| `launcher/minecraft/mod/Resource.*`, `Mod.*`, `ModFolderModel.*` | Existing local resource/mod models and inventory UI model; extend rather than duplicate. |
| `launcher/InstanceImportTask.*` | Existing import paths for MultiMC, Technic, Flame, Modrinth and ZIP. ATLauncher/GDLauncher migration is not established by this class. |
| `launcher/modplatform/modrinth/ModrinthPackIndex.*`, `launcher/modplatform/flame/FlamePackIndex.*` | Existing provider manifest parsing entry points. |
| `launcher/archive/ArchiveReader.*`, `ArchiveWriter.*`, `ExtractZipTask.*`, `ExportToZipTask.*` | Existing archive infrastructure; global safety policy belongs to Master. |
| `launcher/minecraft/World.*`, `WorldList.*`, `WorldTasks.*` | Existing world model and operations; no claim of backup/retention service. |
| `launcher/logs/LogParser.*` | Parses structured/plain/partial log records; does not itself diagnose root causes. |
| `tests/CMakeLists.txt` | Existing Qt LauncherTests source registry; shared CMake edits require Master coordination. |

Source-level inspection only; no build or runtime behavior is inferred from file presence.

## 8. Runtime integration requirements

Written agreement is required for: InstanceId lookup/lifetime; instance-root filesystem capability; instance busy/lock and safe-point behavior; launch completion event and exit metadata for post-session backup; task progress/cancellation/error conventions; Java metadata for server-pack validation; and event delivery. Content services must not create another Instance Manager, Launch Manager, Java manager or process supervisor.

## 9. Delivery sequence

0. Contract alignment: obtain the missing functional contract, review Runtime boundaries with Master, reconcile C++23 versus requested C++20, and resolve the provider-key release blocker.
1. Safe foundations: operation journal, path sandbox, archive limits, hash verification and focused tests.
2. Content graph: provider normalization, dependency resolver, mod inventory and transactional single/bulk operations.
3. Packs and migration: mod sets, Modrinth/CurseForge previews and supported launcher migrations.
4. User data: instance/world backups, retention, config history and restore.
5. Diagnosis and server export: evidence-based LogAnalyzer and non-running server-pack export.

The 24 acceptance scenarios from the engineering brief remain mandatory. A test is passed only after execution in CI or a reproducible local build. Source inspection is not a test result.

## 10. Current blockers and decisions

- The proposed shared functional contract is on Draft PR #4 branch `architecture/functional-matrix-contract-20261218`; it is not yet in develop. This document aligns to its current v0.1 proposal and remains subject to Master approval.
- Runtime launch/session event implementation and final Master approval remain pending; consume only agreed interfaces.
- The repository still contains upstream Prism Launcher branding and product text.
- CMake configures C++23 and source uses C++23 facilities, conflicting with the requested C++20 baseline.
- The upstream-specific CurseForge key must not ship in QQPrisma.
- This draft does not claim that any new feature has been implemented or tested.

## 11. Reference implementation study (workflow patterns only)

The 16Launcher public site describes user-facing workflows for mod catalog/dependency installation, bulk content updates and rollback, mod sets, post-session world backups, config history/TOML validation, launch-history-based diagnostics, pack migration and export previews. The Rust/Tauri source was inspected for behavior patterns only; no Rust, Tauri or React implementation is being ported.

Observed reference patterns worth independently adapting to Qt/C++:

- Dependency traversal uses a visited-version set and a version cache to avoid repeated resolution, traverses required dependencies transitively, and deduplicates download targets. QQPrisma must extend this with explicit optional-dependency policy, conflict constraints, provenance and a preflight plan before any writes.
- Config editing uses allowlisted roots and extensions, bounded recursion/file counts/edit sizes, atomic writes, optimistic modification-time checks and a bounded history. QQPrisma should retain these safeguards but strengthen canonical-path/symlink checks and use content hashes for concurrency and history integrity.
- Log collection bounds input size, prioritizes recent crash reports, filters stale reports against the latest session and distinguishes JVM crash logs from normal game logs. QQPrisma must add evidence-linked rules, confidence levels and false-positive tests; log collection itself is not diagnosis.
- Profile/world backups use manifests, temporary archive paths, backup categories and retention caps. World backup code skips symlinks and uses a constrained path join. QQPrisma must add explicit preflight space checks, per-file hashes, archive verification, restore preview, transactional restore and retention guarantees before treating a backup as verified.
- External migration detects known launcher layouts, copies into a newly created destination and attempts cleanup on failed copy. QQPrisma must preserve the source, produce a preview/report, avoid copying links outside the source root and never silently delete a partially imported destination without a recovery record.
- Server-pack generation inspects mod metadata and excludes known client-only content by default. A static list alone is not authoritative; QQPrisma must combine provider/environment metadata with a reviewable exception list and report uncertain classification.

The reference code is not treated as a security authority or a compatibility specification. Each adapted workflow requires an independent Qt implementation, threat review and tests. No source code was copied from the reference repository.


## 12. Checkpoint

- Project: QQPrisma (`mexicanohair2/QQprisma`).
- Workstream: Content & Lifecycle.
- Branch: `feature/content-lifecycle-foundation`.
- Base: `develop` = `ca9f06ffbd768a261913b4b8791a84550c901584`.
- Draft PR: #5 — https://github.com/mexicanohair2/QQprisma/pull/5.
- Current branch head at checkpoint creation: `1fb1510f665727b9e283bc7d0665298015db3b19` (checkpoint commit itself will advance the head).
- Deliverables: lifecycle contract aligned to proposed shared contract; provider/dependency/import/export source audit.
- Code/build/tests: no application code changed; no build or tests run.
- Next action: Master review and API ownership agreement, then implement the isolated Content-owned DependencyPlanner with fixture tests. No shared headers or CMake files without approval.
