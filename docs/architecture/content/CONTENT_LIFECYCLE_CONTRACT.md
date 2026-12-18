# QQPrisma Content & Lifecycle Contract

**Status:** engineering draft v0.1; pending Master and Runtime Engineer review  
**Target branch:** feature/content-lifecycle-foundation  
**Scope:** Minecraft Java Edition, Windows-first, Qt 6, existing Prism Launcher Core

## 1. Purpose and boundaries

This document defines the content and user-data lifecycle layer. It extends Prism Core; it does not introduce another instance registry, game launcher, Java runtime manager, or process supervisor.

Runtime owns instance identity, game version/loader profile, launch lifecycle, Java selection, and process management. Content services operate only on a Runtime-resolved InstanceId and a constrained instance filesystem capability. They must not discover or mutate runtime internals independently.

The referenced docs/architecture/QQPRISMA_FUNCTIONAL_CONTRACT.md was not found on the audited develop branch. Runtime integration signatures are therefore proposals only and require agreement with Master and Runtime Engineer. No shared Runtime API is changed by this draft.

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

### Lifecycle

Mutating operations follow:
Created → Validating → Planning → AwaitingConfirmation → Executing → Verifying → Committed.

Terminal alternatives: Rejected, Cancelled, Failed, RolledBack, NeedsRecovery.

Planning is side-effect free. The UI receives a complete preview before confirmation. Execution stages writes or journals them; existing files are preserved before replacement. Cancellation must leave the original state or a recoverable journal. No automatic destructive fix is allowed.

Common errors: invalid input, unsupported format, provider/network failure, missing API key, rate limit, malformed metadata, checksum mismatch, incompatible target, missing dependency, conflict, permission denied, insufficient space, archive limit exceeded, path escape, symlink rejected, cancelled and recovery required.

### Events

Proposed instance-scoped events: ContentPlanReady, ContentOperationStarted, ContentOperationProgress, ContentOperationCommitted, ContentOperationCancelled, ContentOperationFailed, ModInventoryChanged, ModSetChanged, BackupCreated, BackupVerified, BackupRestored, WorldInventoryChanged, ConfigVersionCreated, LogAnalysisCompleted and ServerPackPreviewReady. Event transport is Runtime contract required; do not introduce a second application-wide event bus without approval.

## 4. Service contracts

### ModRepositoryService
Responsibility: provider-neutral catalog facade. Inputs: resource type, search/filter/sort/page, Minecraft version, loader and side. Outputs: normalized project summaries, provider provenance, supported filters and pagination. States/errors: loading, ready, empty, partial metadata, rate-limited, unavailable, failed. Events: catalog result telemetry only. Dependencies: ModrinthService, CurseForgeService, ResourceAPI. Tests: provider mapping, pagination, filters, missing metadata and provider failure.

### ModrinthService
Responsibility: documented Modrinth API adapter for search, project/version details, files, hashes, dependencies and update metadata. Inputs: project/version IDs and target compatibility. Outputs: normalized records retaining provider IDs and declared hashes. Errors: API/rate-limit errors, malformed JSON, unsupported project/file, absent or invalid hash. Dependencies: existing ModrinthAPI, network tasks and JSON helpers. Tests: API fixtures, filters, hash verification, malformed responses and cancellation.

### CurseForgeService
Responsibility: documented CurseForge API adapter for catalog, file metadata, dependencies, update lookup and supported manifests. Inputs: project/file IDs, filters, target compatibility and secure credential provider. Outputs: normalized metadata and download descriptors with source attribution. Errors: missing key, unauthorized, rate limited, forbidden file, unavailable endpoint and malformed manifest. Dependencies: existing Flame API and manifest code. Tests: missing key, redacted diagnostics, rate limiting, forbidden downloads and manifest parsing. Never bypass API restrictions or embed credentials in client code.

### DependencyResolver
Responsibility: compute an explainable dependency graph and deterministic install plan. Inputs: selected project/version records, target Minecraft version, loader set, installed inventory and required/optional/conflict declarations. Outputs: resolved graph, exact selected versions, conflicts, unresolved nodes, provenance and ordered plan. States/errors: unresolved, ambiguous, cyclic, conflicting, unsupported constraint or insufficient metadata. Events: ContentPlanReady or resolution failure. Dependencies: provider adapters and installed inventory. Tests: transitive/optional dependencies, cycles, duplicate identities, wrong loader, incompatible game version and conflicting constraints. Any unresolved required dependency or conflict blocks installation.

### ModManager
Responsibility: inventory and transactional install/remove/enable/disable/update/rollback. Inputs: instance capability, selected file records, approved plan and confirmation. Outputs: inventory and operation journal. Errors: duplicate, invalid file, unsafe path, busy instance, permission/space failure, checksum mismatch or rollback failure. Events: operation lifecycle and ModInventoryChanged. Dependencies: Resource/ModFolderModel, DependencyResolver, providers and filesystem transaction helper. Tests: single/bulk install, duplicate, toggle, update, rollback, cancellation and low disk. Never delete a mod merely because it appears in a crash log.

### ModSetService
Responsibility: save, compare, validate, apply and transfer named mod sets. Inputs: mod-set document, target compatibility and version-selection policy. Outputs: diff, exact compatible version mapping, unresolved entries and operation plan. Errors: invalid schema, unavailable version, ambiguous selection or incompatible target. Events: ModSetChanged and operation lifecycle. Dependencies: repository, resolver and manager. Tests: save/load, compare, loader mismatch, unavailable versions and rollback. Auto-selection is allowed only when metadata proves compatibility.

### ModpackService
Responsibility: inspect, validate, import and export Modrinth mrpack, supported CurseForge manifests and explicitly supported ZIP layouts. Inputs: archive, target and export selection. Outputs: read-only preview, file list, estimated size, missing downloads and warnings. Errors: unsupported format, malformed manifest, unsafe entry, size/count limit or checksum mismatch. Events: operation lifecycle. Dependencies: existing pack indexes, archive reader/writer, resolver, ImportService and ExportService. Tests: valid/invalid mrpack, CurseForge variants, ZIP, traversal, symlink, size limits and preview/archive consistency. Import never silently overwrites an instance.

### ImportService
Responsibility: detect and stage supported launcher/pack formats without modifying source data. Inputs: source, format detection, destination name and options. Outputs: detected format, compatibility report, preview, staged import and warnings. Errors: unknown format, partial source, unreadable file, collision and unsupported version. Events: operation lifecycle. Dependencies: existing InstanceImportTask adapters and Runtime-approved instance creation boundary. Tests: Prism, MultiMC, ATLauncher, GDLauncher and CurseForge layouts, partial archives and source preservation. Original source remains read-only.

### ExportService
Responsibility: produce a user-visible preview and supported archives. Inputs: instance capability, format, include/exclude selection and destination. Outputs: exact manifest, size estimate, omissions/warnings and archive checksum. Errors: unsupported entry, read error, low disk, cancellation and verification failure. Events: operation lifecycle. Dependencies: existing export tasks and ModpackService. Tests: preview/archive consistency, exclusions, integrity and cancellation cleanup.

### BackupService
Responsibility: versioned instance/world backups, verification, restore and retention. Inputs: instance/world identity, policy, destination and restore mode. Outputs: manifest, hashes, size, timestamp, verification status and restore plan. Errors: in-use source, low disk, corruption, missing files, retention conflict and restore failure. Events: BackupCreated, BackupVerified and BackupRestored. Dependencies: Runtime safe-point/lock contract and filesystem transaction helper. Tests: manual/automatic backup, before-update backup, verification, restore, restore-as-new, retention caps, low disk and cancellation. Retention never removes the last verified recovery point; restore requires preview and confirmation.

### WorldService
Responsibility: enumerate worlds, read metadata, copy, back up and restore. Inputs: instance identity, Runtime-resolved world identity and operation request. Outputs: metadata, size, modification time, availability and plan. Errors: invalid world, in-use, incomplete metadata, unsafe link and restore failure. Events: WorldInventoryChanged and backup events. Dependencies: existing World/WorldList/WorldTasks and BackupService. Tests: valid/invalid worlds, folder/ZIP, backup/restore and symlink escape. Chunk deletion is out of initial scope; future work requires format-specific analysis, preview and explicit confirmation.

### ConfigService
Responsibility: constrained config discovery, read/write, search, TOML validation, diff and version history. Inputs: instance-relative path, text, format and restore version. Outputs: content, diagnostics, diff and immutable history record. Errors: path escape, unsupported encoding, parse error, oversized file, permission error and concurrent modification. Events: ConfigVersionCreated and operation lifecycle. Dependencies: Runtime instance-root capability and approved TOML parser/history storage. Tests: valid/invalid TOML, traversal, symlink escape, history, diff, restore and concurrent update. No arbitrary absolute-path access.

### LogAnalyzer
Responsibility: diagnose logs/crash reports with deterministic rules, evidence and calibrated confidence. Inputs: user-selected log/report, recent launch metadata and optional installed inventory. Outputs: finding, exact evidence span, confidence, likely cause, alternatives and reversible fix suggestion. Errors: unsupported/truncated format, no evidence, ambiguity and parse failure. Events: LogAnalysisCompleted. Dependencies: existing LogParser and launch history; no network upload by default. Tests: known mod/dependency/Java/loader/memory cases, false positives, truncated/plain-text logs and evidence offsets. Separate observed facts from inference.

### ServerPackService
Responsibility: prepare a local server-pack export from a compatible client instance. Inputs: source instance, selected server core/version, Java requirement, memory, server properties and server-compatible mods. Outputs: preview, missing-component report and export. Errors: unsupported core, client-only mod, incompatible Java, missing artifact and invalid property. Events: ServerPackPreviewReady and export lifecycle. Dependencies: repository, resolver, exporter and Runtime Java metadata. Tests: server compatibility, client-only exclusion, missing core, invalid properties and preview consistency. Export only; never start a server or network listener.

## 5. Archive and filesystem security

Enforce configurable hard limits for compressed/expanded size, entry count, path length and nesting depth. Reject absolute paths, drive prefixes, UNC paths, parent traversal, duplicate normalized paths, special files and symlinks unless a separately reviewed policy permits them. Validate every destination against the canonical staging root immediately before writing. Do not follow links during extraction. Do not trust archive extensions or provider labels. Verify declared checksums where available and calculate local SHA-256 for managed files. Use exclusive staging and never overwrite an untracked file.

Do not execute scripts, installers, JARs or other payloads during import. A mod archive remains untrusted data even when obtained from a known catalog.

## 6. Licensing and provider secrets

Use documented APIs and honor rate limits, file availability and provider terms. CurseForge credentials must come from an approved secret/config mechanism and must never be committed or logged. The current upstream-derived CMake file contains a CurseForge key described by the upstream README as specific to Prism Launcher. It is unsuitable for a QQPrisma release; do not ship it. A QQPrisma-owned credential path is a release prerequisite. Preserve provider attribution and license metadata; redistribution must follow provider and file terms.

## 7. Runtime integration requirements

Written agreement is required for: InstanceId lookup/lifetime; instance-root filesystem capability; instance busy/lock and safe-point behavior; launch completion event and exit metadata for post-session backup; task progress/cancellation/error conventions; Java metadata for server-pack validation; and event delivery. Content services must not create another Instance Manager, Launch Manager, Java manager or process supervisor.

## 8. Delivery sequence

0. Contract alignment: obtain the missing functional contract, review Runtime boundaries with Master, reconcile C++23 versus requested C++20, and resolve the provider-key release blocker.
1. Safe foundations: operation journal, path sandbox, archive limits, hash verification and focused tests.
2. Content graph: provider normalization, dependency resolver, mod inventory and transactional single/bulk operations.
3. Packs and migration: mod sets, Modrinth/CurseForge previews and supported launcher migrations.
4. User data: instance/world backups, retention, config history and restore.
5. Diagnosis and server export: evidence-based LogAnalyzer and non-running server-pack export.

The 24 acceptance scenarios from the engineering brief remain mandatory. A test is passed only after execution in CI or a reproducible local build. Source inspection is not a test result.

## 9. Current blockers and decisions

- docs/architecture/QQPRISMA_FUNCTIONAL_CONTRACT.md is absent on audited develop.
- Runtime Engineer/Master API agreement is not available in the repository.
- The repository still contains upstream Prism Launcher branding and product text.
- CMake configures C++23 and source uses C++23 facilities, conflicting with the requested C++20 baseline.
- The upstream-specific CurseForge key must not ship in QQPrisma.
- This draft does not claim that any new feature has been implemented or tested.

## 10. Reference implementation study (workflow patterns only)

The 16Launcher public site describes user-facing workflows for mod catalog/dependency installation, bulk content updates and rollback, mod sets, post-session world backups, config history/TOML validation, launch-history-based diagnostics, pack migration and export previews. The Rust/Tauri source was inspected for behavior patterns only; no Rust, Tauri or React implementation is being ported.

Observed reference patterns worth independently adapting to Qt/C++:

- Dependency traversal uses a visited-version set and a version cache to avoid repeated resolution, traverses required dependencies transitively, and deduplicates download targets. QQPrisma must extend this with explicit optional-dependency policy, conflict constraints, provenance and a preflight plan before any writes.
- Config editing uses allowlisted roots and extensions, bounded recursion/file counts/edit sizes, atomic writes, optimistic modification-time checks and a bounded history. QQPrisma should retain these safeguards but strengthen canonical-path/symlink checks and use content hashes for concurrency and history integrity.
- Log collection bounds input size, prioritizes recent crash reports, filters stale reports against the latest session and distinguishes JVM crash logs from normal game logs. QQPrisma must add evidence-linked rules, confidence levels and false-positive tests; log collection itself is not diagnosis.
- Profile/world backups use manifests, temporary archive paths, backup categories and retention caps. World backup code skips symlinks and uses a constrained path join. QQPrisma must add explicit preflight space checks, per-file hashes, archive verification, restore preview, transactional restore and retention guarantees before treating a backup as verified.
- External migration detects known launcher layouts, copies into a newly created destination and attempts cleanup on failed copy. QQPrisma must preserve the source, produce a preview/report, avoid copying links outside the source root and never silently delete a partially imported destination without a recovery record.
- Server-pack generation inspects mod metadata and excludes known client-only content by default. A static list alone is not authoritative; QQPrisma must combine provider/environment metadata with a reviewable exception list and report uncertain classification.

The reference code is not treated as a security authority or a compatibility specification. Each adapted workflow requires an independent Qt implementation, threat review and tests. No source code was copied from the reference repository.
