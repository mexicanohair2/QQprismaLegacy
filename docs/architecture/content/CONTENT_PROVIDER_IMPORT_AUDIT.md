# QQPrisma — Provider, Dependency and Import/Export Source Audit

**Status:** source audit checkpoint v0.2; documentation-only audit update  
**Baseline:** develop at `ca9f06ffbd768a261913b4b8791a84550c901584`  
**Workstream:** Content & Lifecycle  
**Scope:** Modrinth, CurseForge/Flame, dependency retrieval, modpack import/export and archive safety  
**Reference:** shared functional contract v0.2 on Draft PR #4; Master contract review and Runtime acknowledgement are recorded, but PR #4 remains unmerged

## 1. Executive findings

The current Prism-derived baseline already has functional provider adapters and several import/export paths. The immediate gap is not “no mod manager”; it is the absence of a unified, preflighted content transaction that turns provider metadata into an explainable, complete plan and commits only after validation and confirmation.

Highest-priority findings:

1. `ResourceAPI` already defines common search/version/dependency contracts and provider implementations for Modrinth and Flame. Extend this abstraction; do not create a second provider registry.
2. `GetModDependenciesTask` is an existing asynchronous dependency fetcher, not a strict resolver. It filters to REQUIRED dependencies, skips optional/incompatible/embedded/tool/include types, has a fixed recursion budget of 20, and removes unresolved dependencies after warnings. That behavior does not satisfy the requested “block if required dependency is unresolved” preflight invariant.
3. Compatibility checks in the current task treat empty version metadata and empty loader metadata as permissive. For a strict new plan, missing metadata must be represented as unknown and require an explicit policy rather than silently proving compatibility.
4. `InstanceImportTask` currently recognizes Modrinth, Flame/CurseForge, Technic and MultiMC formats. ATLauncher and GDLauncher are not handled by this importer.
5. ZIP extraction already includes path-containment checks and link-target checks in the archive writer path. However, the inspected extraction flow does not establish hard limits for archive entry count, total expanded bytes, per-file bytes or nesting depth. These must be added through Master-owned ArchivePolicy, not a private competing implementation.
6. Existing import extracts into a staging path and then dispatches to format processors. A complete user-facing immutable preview and explicit conflict/overwrite plan were not confirmed in this source pass.
7. No source changes, CMake edits, test registration or runtime claims are made by this audit.

## 2. Provider capability map

| Capability | Modrinth | CurseForge / Flame | Current assessment |
|---|---|---|---|
| Provider abstraction | `ModrinthAPI : ResourceAPI` | `FlameAPI : ResourceAPI` | Shared `ResourceAPI` already exposes search, versions, dependency version, project metadata and categories. |
| Search | `searchProjects(SearchArgs)` | `searchProjects(SearchArgs)` | Reuse shared arguments: resource type, offset, search, sorting, loaders, MC versions, side, categories and disclosure filters. |
| Project metadata | `getProject`, `getProjects` | `getProject`, `getProjects`, optional extra info | Normalize provider IDs; do not assume project/file identifiers are interchangeable. |
| Version lookup | `getVersionsURL`, hash-based current/latest version helpers | `getVersionsURL`, latest-version helper and file lookup helpers | Existing primitives; test filtering and provider-specific semantics before claiming parity. |
| Dependency lookup | `getDependencyURL` through ResourceAPI | `getDependencyURL` through ResourceAPI | Current dependency task selects provider by each dependency's provider field. |
| Hash metadata | `IndexedVersion.hashType/hash` | `IndexedVersion.hashType/hash` | Verify declared hash when available; absence is unknown, not integrity success. |
| Loader / game metadata | `IndexedVersion.loaders/mcVersion` | Same plus side metadata | Unknown/empty metadata needs explicit unknown state in strict resolver. |
| Modpack index | `ModrinthPackIndex` | `FlamePackIndex` | Parsing entry points exist; manifest conformance and threat tests still required. |
| API credentials | No key requirement identified in inspected adapter header | Requires provider-approved key/credential path for protected endpoints | Do not embed Prism-owned credentials. No bypass of denied/private files. |
| Rate-limit/error behavior | Requires fixture and runtime verification | Requires fixture and runtime verification | Not established by header presence alone. |

### Existing API source entry points

- `launcher/modplatform/ResourceAPI.h`
- `launcher/modplatform/ModIndex.h`
- `launcher/modplatform/modrinth/ModrinthAPI.h`
- `launcher/modplatform/flame/FlameAPI.h`
- `launcher/modplatform/modrinth/ModrinthPackIndex.h`
- `launcher/modplatform/flame/FlamePackIndex.h`

## 3. Dependency resolver gap analysis

### Confirmed current behavior

In `launcher/minecraft/mod/tasks/GetModDependenciesTask.cpp`:

- Captures the selected instance's Minecraft version and supported loader set.
- Reads existing mod metadata and filenames from resource models.
- Selects Modrinth or Flame API according to provider identity.
- Filters dependency declarations to `DependencyType::REQUIRED`.
- Deduplicates known dependencies by provider/project or provider/version.
- Recursively adds child dependency tasks through a SequentialTask structure.
- Uses a fixed depth budget of 20.
- Has special Fabric/Quilt override handling.
- Checks local installation partly by metadata identity and partly by a permissive normalized filename comparison.

### Gaps against QQPrisma acceptance requirements

| Requirement | Current source behavior | Required change |
|---|---|---|
| Required dependency resolution | Failed lookups are warned and removed from the candidate list | Strict planning mode must return unresolved required nodes and block the install plan. |
| Optional dependencies | Non-REQUIRED types are skipped | Surface as optional suggestions; require explicit selection/policy. |
| Incompatibility declarations | Not incorporated into the current traversal | Add explicit conflict/incompatibility edges and block unresolved conflicts. |
| Embedded/tool/include semantics | Skipped by the current REQUIRED-only filter | Preserve type metadata; define policy per type instead of treating all as irrelevant. |
| Transitive graph | Recursive task expansion exists | Build an explicit graph with visited identities, provenance and deterministic ordering. |
| Cycles | Duplicate loaded dependencies are skipped | Add explicit cycle detection and a diagnostic path; do not rely solely on de-duplication. |
| Maximum depth | Hard-coded 20 | Configurable bounded limit with a distinct limit-exceeded result. |
| Unknown MC/loader metadata | Empty version/loader metadata is accepted by the current compatibility predicate | Represent unknown separately; do not report proven compatibility. |
| Filename collision | Lax filename matching is used as an installed heuristic | Use provider/project/file identity first; filename is only a warning-level fallback. |
| Atomic bulk install | Not part of this task's contract | Produce immutable operation plan before any content mutation. |
| Deterministic plan | No persisted plan/provenance contract found | Stable ordering, exact file IDs, hashes, source URLs/hosts and reasons per node. |

**Important:** this audit does not claim the existing task is broken for its current UI workflow. It concludes that its current behavior is insufficient as the sole correctness gate for the stricter QQPrisma bulk-install contract.

### Proposed boundary

Implement a Content-owned `DependencyPlanner` (shared contract name) as a pure planning layer over normalized provider records and an installed inventory snapshot. It should return:
- selected root projects and exact version/file IDs;
- graph nodes and typed dependency edges;
- installed nodes already satisfying constraints;
- optional suggestions kept separate from required closure;
- unresolved required nodes;
- incompatible/conflicting nodes;
- unknown metadata requiring user choice;
- stable ordered download/install operations;
- provenance and explanation for every decision.

It must not download or write files. The existing provider adapters remain responsible for metadata retrieval. The Master-owned OperationPlan/OperationJournal and ArchivePolicy are consumed when available.

## 4. Import and migration support

### Confirmed current importer

`launcher/InstanceImportTask.h/.cpp` recognizes:
- Modrinth (`modrinth.index.json`);
- Flame / CurseForge (`manifest.json`);
- Technic (`bin/modpack.jar` or `bin/version.json`);
- MultiMC (`instance.cfg`, including a detected root prefix);
- generic ZIP as an archive input only when a recognized layout is found.

The importer downloads remote archives into the existing metacache path, detects format, extracts into its staging path, then delegates to format-specific processors.

### Not confirmed in this importer

- ATLauncher;
- GDLauncher;
- general Prism-to-Prism migration as a distinct compatibility/report flow;
- read-only preflight preview listing every imported file and overwrite collision;
- explicit unknown-format diagnostic report;
- guarantee that all original source metadata remains untouched for every processor failure path.

These are audit gaps, not proof that no support exists elsewhere in the repository.

### Migration design requirements

- Source is read-only and never deleted or rewritten.
- Detect source format and schema version before copying.
- Generate preview: source identity, target instance, MC version, loader, mods, configs, worlds, ignored files and warnings.
- Unknown fields are retained when safe or reported; do not silently discard them.
- Stage to a new destination; never overwrite an existing instance without explicit preview and confirmation.
- Keep a recovery journal if import fails after partial destination creation.
- Reject symlink/reparse-point escapes and special archive entries.
- Never execute imported scripts, installers or JAR files during migration.

## 5. Archive and export threat model

### Existing protections observed

- `ExtractZipTask` extracts into a supplied output directory and checks the computed target path is within the target root.
- `ArchiveReader::File::writeFile` checks link targets against the extraction root when a root is supplied.
- Extraction tracks written paths and removes tracked files after an extraction error.
- Cancellation is polled during archive entry processing.
- `ExportToZipTask` supports explicit include/exclude inputs and removes its output archive after failure/cancellation.
- Import uses a staging directory before format-specific processing.

### Security controls not established by this source audit

- hard archive entry-count limit;
- total expanded-byte limit;
- per-entry expanded-byte limit;
- nesting-depth and path-length limits;
- duplicate normalized path rejection;
- explicit Windows reparse-point policy for all filesystem operations;
- canonical-path recheck immediately before each write;
- TOCTOU-resistant exclusive file creation;
- checksum manifest verification for every imported file;
- disk-space preflight;
- export preview contract and exact manifest-to-archive verification.

### Ownership and design

These are cross-module filesystem/archive rules. Under the proposed shared contract, Master owns `PathPolicy`, `ArchivePolicy`, `OperationPlan` and `OperationJournal`. Content must not independently add competing global helpers or redefine extraction semantics.

Content's responsibility is to provide pack-specific validation rules, expected file manifests, compatibility checks, export selections and operation previews through those shared primitives.

## 6. Proposed content transaction flow

1. **Inspect:** parse source/provider metadata without writing to the instance.
2. **Resolve:** build dependency graph and compatibility result.
3. **Plan:** generate immutable operation plan containing exact file IDs, URLs/allowed hosts, sizes, hashes, destination-relative paths, conflicts and rollback material.
4. **Preview:** show additions, replacements, removals, optional dependencies, unknown metadata and estimated disk use.
5. **Confirm:** require explicit user approval for the plan.
6. **Stage:** download/extract only into a private staging root; do not execute payloads.
7. **Verify:** enforce ArchivePolicy, allowed source policy, size and checksum checks; revalidate compatibility.
8. **Commit:** use Master-owned transaction/journal primitives and existing Task cancellation semantics.
9. **Recover:** preserve old files and recovery metadata until verification succeeds; report NeedsUserAction if rollback cannot complete.

No service should mutate the active instance while a game session owns it unless Runtime exposes an approved lock/safe-point contract.

## 7. Priority and next implementation steps

### P0 — contract / shared ownership
- Master confirms PR #4 shared contract and assigns ownership of shared path/archive/transaction primitives.
- Runtime confirms instance-busy/safe-point API and launch-session event shape.
- Resolve provider credential path for CurseForge without shipping upstream Prism key.

### P1 — content planning correctness
- Add strict DependencyPlanner result model without modifying ResourceAPI or shared ModIndex models.
- Build fixture-driven tests for required missing dependency, optional dependency, incompatibility, cycle, duplicate provider identity, unknown MC/loader metadata and depth limit.
- Keep existing GetModDependenciesTask behavior intact until the new planner has tests and an agreed integration point.

### P1 — archive policy integration
- Obtain Master-owned ArchivePolicy API.
- Add archive fixture tests for traversal, absolute paths, drive/UNC paths, symlink/hardlink escapes, duplicate normalized paths, entry-count/expanded-size limits and cancellation cleanup.
- Do not edit `launcher/CMakeLists.txt` or `tests/CMakeLists.txt` without Master coordination.

### P2 — import/export preview and migration
- Add format capability report for Prism/MultiMC, Technic, Modrinth and CurseForge.
- Investigate ATLauncher/GDLauncher layouts separately.
- Add import preview, source-preservation tests and export manifest verification.

## 8. Verification record

- Source files were fetched from the `develop` ref listed above.
- Source-level findings are documented with exact paths and behavior.
- No code was changed.
- No build, CTest, Windows runtime, archive fuzzing or provider integration tests were run.
- All security gaps above are review/test requirements, not a claim of an exploitable vulnerability.



## 9. CurseForge credential provenance — focused source verification

**Baseline:** `develop` at `ca9f06ffbd768a261913b4b8791a84550c901584`  
**Status:** source-level finding; no credential value reproduced here and no runtime request was made.

### Verified source chain

1. Root `CMakeLists.txt` defines `Launcher_CURSEFORGE_API_KEY` with a non-empty default. The adjacent source comment explicitly states that the key was issued specifically for Prism Launcher and must be changed for derivative work.
2. `buildconfig/BuildConfig.cpp.in` assigns that CMake value to `BuildConfig.FLAME_API_KEY`; `buildconfig/BuildConfig.h` exposes the field.
3. `Application::getFlameAPIKey()` first reads the `FlameKeyOverride` setting and otherwise returns `BuildConfig.FLAME_API_KEY`.
4. `ApiHeaderProxy::headers()` adds the `x-api-key` header for the exact CurseForge API host and the configured Forge CDN download host when Flame support is enabled.
5. `Request::executeTask()` applies registered header proxies to each outgoing request. The redirect path re-enters request execution, where the proxy evaluates the new request host again.
6. `FlameAPI` calls the common `Net::ApiRequest` helpers, which enable the API-header proxy.

### Finding and impact

A default QQPrisma build configured without an explicit replacement still inherits the Prism-issued CurseForge key through the CMake cache default and generated BuildConfig. The runtime override is a fallback override mechanism; its existence does not remove the inherited default. This is a confirmed derivative-build credential provenance issue, not a speculative search result.

The inspected host gate is explicit: the key is attached only when the request host matches the configured CurseForge API host or the configured Forge CDN host. This source review does not establish whether every provider endpoint, redirect, or current CurseForge policy is correct; no live request was made.

### Required disposition before release

- Do not ship the inherited Prism-issued key in QQPrisma artifacts.
- Master/owner must select an approved QQ-owned CurseForge credential and distribution model, or a supported user-supplied-key flow; verify current CurseForge terms and rate-limit requirements before implementation.
- Make the QQ build configuration fail closed when no approved key is configured, or explicitly disable CurseForge capability for that build. Do not silently fall back to the Prism key.
- Keep the key out of source control, public logs, diagnostics and error messages. Treat a compiled desktop API key as extractable; do not describe it as a securely hidden secret.
- Any change to root `CMakeLists.txt`, shared BuildConfig, provider capability flags or settings UI requires Master file-ownership coordination. No such code change was made in this Content branch.

### Evidence paths and line anchors

- `CMakeLists.txt`: lines 277–280 — derivative-work notice and Prism-specific default.
- `buildconfig/BuildConfig.cpp.in`: line 91 — CMake substitution into BuildConfig.
- `buildconfig/BuildConfig.h`: lines 130–133 — FLAME_API_KEY field.
- `launcher/Application.cpp`: lines 1924–1933 — override then BuildConfig fallback.
- `launcher/net/ApiHeaderProxy.h`: lines 48–56 — host-gated x-api-key header.
- `launcher/net/Request.cpp`: lines 117–167 — per-request header-proxy application.
- `launcher/modplatform/flame/FlameAPI.cpp`: provider requests use Net::ApiRequest.

### Verification boundary

- Source files fetched from the stated `develop` SHA: verified.
- Build-time value flow and request-header flow: verified by source inspection.
- No key value copied into this document.
- No CMake, BuildConfig, API-header, provider or settings code changed.
- No build, CI, provider request or live API-key validation was run.


## 10. Dependency traversal — second source pass (develop baseline)

**Baseline:** `develop` at `ca9f06ffbd768a261913b4b8791a84550c901584`.  
**Files re-read:** `GetModDependenciesTask.h/.cpp`, `ModIndex.h`, `ResourceAPI.h`.  
**Status:** source-level behavior map; no runtime or provider request executed.

### Existing model and provider boundary

- `ModPlatform::Dependency` stores `addonId`, `DependencyType` and a provider-specific `version` field.
- Dependency types currently include REQUIRED, OPTIONAL, INCOMPATIBLE, EMBEDDED, TOOL, INCLUDE and UNKNOWN.
- `IndexedVersion` carries provider project/file IDs, Minecraft versions, loaders, file name, hash type/hash, dependency list and a side field used by Flame.
- `ResourceAPI` already exposes provider-specific dependency-version lookup through `getDependencyVersion(DependencySearchArgs, Callback)`, plus project metadata lookup. Do not create a second HTTP/provider client for graph planning.
- The current provider enum distinguishes MODRINTH and FLAME. Identity must therefore be provider-scoped; the same string ID from different providers is not the same project.

### Existing `GetModDependenciesTask` behavior

1. Captures the selected instance's Minecraft version and supported mod loaders.
2. Collects metadata and filenames from the mod folder and other resource lists.
3. Accepts a selected version when its version constraints match, but treats empty Minecraft/loader metadata permissively.
4. Traverses only REQUIRED dependency declarations.
5. Applies a hard-coded Fabric/Quilt override table for known provider IDs.
6. De-duplicates mostly by provider + project ID, with a special provider + version key when a dependency has no project ID.
7. Uses provider lookup tasks recursively through Prism's existing SequentialTask/task framework.
8. Uses a recursion budget initialized to 20; when it reaches zero, the dependency is removed with a warning.
9. Treats provider lookup failure or unresolved project metadata as a warning and removes the dependency candidate, rather than producing a strict, complete install-plan failure.
10. Uses normalized filename comparisons as an additional local/selected-installed heuristic. This is useful UI assistance but is not a sufficiently strong identity proof for a deterministic bulk transaction.

These behaviors are suitable context for the current UI task, but they do not by themselves constitute a strict, immutable dependency plan suitable for preview-and-commit.

### DependencyPlanner design constraints (proposal; no public C++ signatures claimed)

The first planner should be a deterministic, read-only graph builder over already-resolved provider metadata. Provider networking and Prism Task orchestration remain outside the pure graph core.

- **Node identity:** provider + project ID when present; otherwise provider + exact version/file ID. Never de-duplicate across providers by a bare string ID.
- **Selected artifact:** preserve the exact selected version/file identity, hash algorithm/value, loader and Minecraft compatibility metadata, filename and source provider.
- **Edges:** preserve original dependency type and provider-specific requested ID/version. Do not collapse OPTIONAL, INCOMPATIBLE, EMBEDDED, TOOL, INCLUDE or UNKNOWN into REQUIRED.
- **Required resolution:** a missing, failed, ambiguous or incompatible REQUIRED dependency must produce a blocking diagnostic; it must not silently disappear from an executable plan.
- **Unknown compatibility:** missing Minecraft/loader metadata is UNKNOWN, not implicitly COMPATIBLE. The caller may present a review warning; the planner must not silently certify it.
- **Installed inventory:** provider/project/file metadata is authoritative when available. Filename similarity is a hint only and must not satisfy a required edge without an explicit, explainable policy.
- **Cycles:** detect graph cycles explicitly and return the involved node identities/edges. Do not recurse until a magic depth limit and silently omit nodes. A cycle must block a linear install order unless the transaction contract explicitly supports grouped atomic installation.
- **Budgets:** use explicit node/edge/depth/network budgets. Exceeding any budget returns an incomplete/non-executable result with a typed diagnostic.
- **Ordering:** produce a stable topological order for acyclic required edges, with deterministic tie-breaking by provider and canonical ID.
- **Output:** immutable candidate plan plus diagnostics and provenance. The planner itself must not write, delete, download or mutate instance files.
- **Cancellation:** provider/task orchestration owns cancellation; the pure graph builder must be bounded and deterministic.

### Minimum fixture matrix before implementation can be accepted

- single required dependency; transitive chain; shared transitive dependency; duplicate declaration.
- same project ID in different providers; file-only dependency with empty project ID.
- required missing project/version; provider network error; malformed provider metadata.
- compatible, incompatible and unknown Minecraft version; compatible, incompatible and unknown loader.
- OPTIONAL and INCOMPATIBLE declarations preserved without accidental auto-install.
- EMBEDDED, TOOL, INCLUDE and UNKNOWN preserved for explicit provider-policy handling.
- Fabric/Quilt override mapping and unknown override target.
- direct cycle; longer cycle; shared-node cycle; self-loop.
- installed exact provider identity vs filename-only fuzzy match.
- max nodes, max edges, max depth and cancellation.
- repeat the same fixture with reordered provider responses and assert byte-for-byte deterministic plan serialization.

**Implementation gate:** the shared PR #4 v0.2 contract is Master-approved as architecture direction and has now been acknowledged by Content in PR #4. Exact shared result/error types, service signatures, source ownership and CMake/test registration still require Architect confirmation. The proposed isolated new-file list is recorded in the PR #4 Content acknowledgement; no shared headers or existing CMake files are claimed.

## 11. Content workstream acknowledgement and current blockers

- Content acknowledgement of PR #4 v0.2 was posted as a top-level PR #4 comment. It accepts the Content/Runtime/Architect ownership boundaries and explicitly limits the first implementation window to new DependencyPlanner-owned files, subject to Architect confirmation.
- The acknowledgement is not merge approval and does not authorize edits to shared CMake/test registration, Runtime account/authentication files, `develop`, `main` or Bedrock work.
- The CurseForge credential finding in section 9 remains a release blocker. The Prism-specific inherited default must not ship in QQPrisma. A QQ-owned approved credential/distribution decision or explicit disabled-provider build behavior is required; no key was copied or changed.
- No DependencyPlanner source code has been created. No CMake/test registration has been changed. No provider request, build, CTest or Windows runtime test has been executed.
- Independent QA status remains `needs_review`.


## 12. DependencyPlanner implementation checkpoint

**Implementation branch:** `feature/content-lifecycle-foundation`  
**Contract authority:** PR #4, section 8, Master API confirmation  
**Implementation scope:** exactly the five approved new Content-owned files.

### Implemented files

- `launcher/modplatform/DependencyPlan.h`
- `launcher/modplatform/DependencyPlan.cpp`
- `launcher/modplatform/DependencyPlanner.h`
- `launcher/modplatform/DependencyPlanner.cpp`
- `tests/DependencyPlanner_test.cpp`

### Implemented behavior

- Uses the existing global `Result<T>` and the existing `ModPlatform::IndexedVersion`, `Dependency`, `ResourceProvider` and `ModLoaderType` types.
- Creates provider-scoped, unambiguous node IDs from a JSON-array identity encoded as Base64URL. Artifact identity requires a file ID or provider version ID; project-only records are rejected.
- Validates node identity against provider metadata, root/source/target references, provider boundary, exact declared project/version target, duplicate edges and positive limits.
- Builds only the roots' REQUIRED dependency closure for installation. OPTIONAL edges remain in the returned graph but do not enter the install order.
- Preserves INCOMPATIBLE, EMBEDDED, TOOL, INCLUDE and UNKNOWN declarations. A selected/installed incompatible target blocks; unclassified types produce a blocking diagnostic.
- Distinguishes compatible, incompatible and unknown Minecraft/loader metadata. Unknown metadata is not certified as compatible.
- Detects REQUIRED cycles, unresolved required edges and node/edge/depth budget exhaustion.
- Uses deterministic Kahn topological ordering (dependency before dependent), excludes already-installed nodes, and sorts returned nodes, edges and diagnostics.
- The planner is pure: it performs no provider requests, task creation, filesystem access or content mutation.

### Test coverage added

The Qt test source contains fixtures for provider-scoped and file-only identity, invalid identity, required ordering, shared transitive dependencies, optional preservation, unresolved required dependencies, direct/self/transitive cycles, incompatible and unknown compatibility, incompatible selected/installed declarations, unclassified types, installed dependencies, node/edge/depth budgets, duplicate node/edge identities, missing references, exact declaration-to-target validation, deterministic ordering and invalid limits. There are currently 26 test slots; this is source coverage only, not an executed test result. Coverage also explicitly checks preservation of EMBEDDED, INCLUDE and UNKNOWN declarations.

### Verification boundary

- Five approved paths were confirmed absent before creation on the Content branch.
- All five files were created on the isolated Content branch; no existing source/header, CMake file, shared type or Runtime file was edited.
- The source and test files were fetched back from GitHub after writes for content inspection.
- **Not tested:** no local compiler/Qt environment is available in this session; the test file is not registered in `tests/CMakeLists.txt` because registration is Architect-owned; no build, CTest, Windows CI or provider integration run has been observed.
- Independent QA status: `needs_review`.
- Architect must review the five files and add source/test registration in the coordinated shared CMake change before the test executable can run.
- Runtime acknowledgement of PR #4's shared contract remains outstanding.
- The inherited Prism CurseForge credential finding in section 9 remains an independent release blocker; this implementation does not change credentials or provider behavior.

No merge, production change, `develop` change, shared-file edit or provider request was performed.


## 13. Archive reader second-pass findings — develop source audit

**Baseline:** `develop` at `ca9f06ffbd768a261913b4b8791a84550c901584`.  
**Scope:** source inspection only; no malformed archive was executed and no runtime exploitability is claimed.

### Finding A — archive header/read errors can be reported as successful parsing

**Status:** confirmed control-flow defect; P1 correctness/reliability concern.

In `launcher/archive/ArchiveReader.cpp`, `ArchiveReader::parse(const std::function<Result<bool>(File*)>&)` loops while `readNextHeader() == ARCHIVE_OK`, then closes the archive and returns success. The loop does not retain or inspect the terminal libarchive status. Consequently, normal end-of-archive and a non-EOF header/read error both leave the loop through the same path. The callback's intentional `shouldStop` path also exits the loop, so it must be distinguished explicitly from a parser failure in any fix.

Impact path:
- `ArchiveReader::collectFiles()` uses this parser and can accept a partial file list after a read/header error.
- `ExtractZipTask::extractZip()` uses the same parser for extraction and treats a successful `Result` as completed extraction.
- A truncated/corrupt archive may therefore be reported as parsed/extracted successfully after only a prefix of its entries was processed. Import can continue with an incomplete staging tree. The separate `ArchiveReader::goToFile()` lookup loop has the same unchecked terminal-header condition; a read error can be collapsed into the ordinary `File not found` result instead of a parser error.

**Required fix proposal (not implemented):**
- Capture each `archive_read_next_header()` status explicitly.
- Treat `ARCHIVE_EOF` as normal completion.
- Preserve callback-requested early stop as a distinct successful exit.
- Propagate other terminal statuses with a safe archive error.
- Add fixtures for valid EOF, callback early-stop, truncated header stream and corrupted data stream; assert that only EOF/intentional stop succeeds.

Evidence: `launcher/archive/ArchiveReader.cpp`: `ArchiveReader::parse()` lines 227–247 (`while (readNextHeader() == ARCHIVE_OK)` followed by unconditional success) and `ArchiveReader::goToFile()` lines 95–115 (same loop followed by `File not found`).

### Finding B — extraction rollback does not explicitly track the currently failing entry

**Status:** cleanup gap requiring runtime confirmation; not classified as a proven data-loss vulnerability.

In `launcher/archive/ExtractZipTask.cpp`, a target path is appended to the `extracted` cleanup list only after `f->writeFile(...)` succeeds. If the disk writer creates/truncates a destination and then fails while copying its data, the current path is not in the cleanup list. The caller removes only previously completed paths with `FS::removeFiles(extracted)`. Whether libarchive itself removes every partially written current file on each failure mode was not established by this source inspection.

**Required test/fix proposal (not implemented):**
- Use a failing writer/fixture that errors after destination creation and after partial data.
- Verify that both the current partial entry and previously written entries are removed.
- Keep cleanup scoped to the staging root and avoid deleting pre-existing user files.

Evidence: `launcher/archive/ExtractZipTask.cpp` (write call followed by `extracted.append`; error path removes only `extracted`).

### Remaining archive-policy verification gaps

The second pass reconfirmed that `ArchiveWriter::createDiskWriter()` enables libarchive's `ARCHIVE_EXTRACT_SECURE_NODOTDOT` and `ARCHIVE_EXTRACT_SECURE_SYMLINKS`, and `ArchiveReader::File::writeFile()` performs an additional symlink/hardlink root check. These are meaningful protections and must be preserved.

The inspected reader/extractor still has no explicit per-archive counters or limits for entry count, cumulative expanded bytes, per-entry expanded bytes, nesting depth or path length. `collectFiles()` stores the complete filename list, and `File::readAll()` accumulates an entry in memory without a size cap. Duplicate normalized-path rejection is not established. A complete Windows reparse-point/canonical-path policy and TOCTOU-resistant exclusive creation are also not established by these files.

These are unverified controls / test requirements, not proof that each condition is exploitable. The shared `ArchivePolicy` and `PathPolicy` remain Architect-owned; Content must not add competing helpers or modify shared archive files under this implementation window.

### Verification boundary

- Re-read the current `develop` versions of `ArchiveReader.cpp`, `ExtractZipTask.cpp`, `ArchiveWriter.cpp`, `ExportToZipTask.cpp`, `InstanceImportTask.cpp` and relevant `FileSystem.cpp` helpers.
- Confirmed source-level parser status handling and extraction cleanup ordering.
- Confirmed existing libarchive secure extraction flags; no claim that path traversal protections are absent.
- No archive fuzzing, crafted archive execution, unit test, build, CTest or Windows runtime test was run.
- No source code was changed. The parser/rollback findings are handed to Architect because shared archive implementation and ArchivePolicy are Architect-owned.


## 14. Provider download URL logging — security review handoff

**Baseline:** `develop` at `ca9f06ffbd768a261913b4b8791a84550c901584`.  
**Scope:** source inspection only; no provider request was made and no real signed URL was captured.

### Finding — raw provider download URLs are written to application logs

**Status:** confirmed raw-URL logging; sensitivity depends on provider URL contents. Treat as a P1 security/privacy hardening item until URL query/token behavior is verified.

Source observations:

- `launcher/modplatform/modrinth/ModrinthInstanceCreationTask.cpp`, `parseManifest()`: each manifest `downloads` entry is emitted directly through `qWarning() << download.toString()`. The malformed-URL diagnostic also formats the full URL into a `qDebug()` message, and the download scheduling path logs the selected URL.
- `launcher/modplatform/flame/FlameInstanceCreationTask.cpp`: the download scheduling path logs `result.version.downloadUrl` directly through `qDebug()` before creating the download request.

These values originate in pack/provider metadata. The source inspection does not establish that every URL contains a secret, but provider/CDN URLs can carry temporary query parameters or signed access tokens. Logging the complete value can therefore disclose credentials or reusable download capabilities in local logs and any later-shared diagnostic bundle. This conflicts with the shared contract's rule that signed URLs and authorization material must not appear in logs or diagnostics.

**Required owner/action:**
- Runtime/Architect coordination is not required for the Content-owned provider files themselves, but any shared logging/redaction helper must remain Architect-owned.
- Replace full URL logging with a safe descriptor: provider, host, sanitized path or artifact ID, and outcome; omit userinfo, query and fragment.
- Ensure malformed-URL diagnostics never interpolate the raw URL.
- Add a test using a URL containing synthetic query credentials and assert that captured log output contains neither the query value nor the fragment.
- Review other provider adapters and download error paths for equivalent raw-URL logging.

**Evidence inspected:**
- `launcher/modplatform/modrinth/ModrinthInstanceCreationTask.cpp` around manifest download parsing and request scheduling.
- `launcher/modplatform/flame/FlameInstanceCreationTask.cpp` around download scheduling.

**Verification limits:** no actual signed URL, network request, log capture test, build or Windows runtime test was performed. No provider source was changed in this audit pass.

## 15. DependencyPlanner OPTIONAL compatibility regression checkpoint

**Updated:** 2026-12-18  
**Implementation branch:** `feature/content-lifecycle-foundation`

The shared contract clarification in PR #4 section 8.4.5 is now reflected in regression coverage: every deliberately supplied candidate node must pass compatibility preflight, including nodes referenced only by OPTIONAL edges. OPTIONAL edges remain suggestions and do not add their target nodes to the automatic `installOrder`.

Two tests were added to `tests/DependencyPlanner_test.cpp`:

- `optionalIncompatibleCandidateBlocksPreflight`: an OPTIONAL candidate with an explicit Minecraft-version mismatch produces a blocking `IncompatibleArtifact` diagnostic; the optional edge remains represented and the candidate is not installed.
- `optionalUnknownCompatibilityBlocksPreflight`: an OPTIONAL candidate with missing Minecraft-version metadata produces a blocking `UnknownCompatibility` diagnostic; the optional edge remains represented and the candidate is not installed.

The test source now contains 28 Qt test slots. These additions are source-level only. The project C++/Qt test executable, CTest, Windows build/runtime and CI have not been run. Architect still owns CMake/test registration. PR #5 remains Draft and requires independent review.

## 16. Additional provider response-body logging findings

**Baseline:** `develop` at `ca9f06ffbd768a261913b4b8791a84550c901584`.  
**Scope:** static source inspection only. No provider request, real credential capture, build or log-capture test was performed.

The shared contract's diagnostics rule in PR #4 section 8.4.5 / planner safety requirements states that raw provider response bodies must not appear in diagnostics. A wider provider pass found additional direct response logging:

| File | Source location | Observed behavior | Assessment |
|---|---:|---|---|
| `launcher/modplatform/ftb/FTBPackInstallTask.cpp` | 124–125 | On FTB manifest parse failure, logs the complete response `QByteArray`. | Confirmed raw provider-response logging. The payload schema may include file/download metadata; whether it contains reusable credentials was not tested. |
| `launcher/modplatform/flame/FlamePackExportTask.cpp` | 185–186, 285–286 | Logs complete CurseForge response bodies when fingerprint or project response parsing fails. | Confirmed raw provider-response logging. |
| `launcher/modplatform/flame/FlamePackExportTask.cpp` | 225, 319 | Logs parsed response documents after local parsing errors. | Potential metadata disclosure; the exact serialized fields depend on the response schema. Avoid dumping full documents. |

**Reviewed and not classified as raw secret disclosure:**
- `launcher/modplatform/flame/FlameAPI.cpp` logs request JSON bodies containing addon/file ID arrays on failed requests. The inspected bodies contain identifiers only; no credential field was observed. This still creates noisy diagnostics and should not be expanded to include request headers or secrets.
- `launcher/modplatform/technic/SingleZipPackInstallTask.cpp` places the source URL in task status text. This is user-visible status, not a confirmed application log sink in the inspected code; query/fragment exposure should be evaluated separately, not conflated with the logging findings.
- FTB's parsed download URL is passed into a download object but the inspected FTB install path did not directly log that URL.

**Recommended remediation:**
1. Replace raw response/document dumps with a stable error category, provider name, request/operation identifier and safe correlation ID.
2. Keep parser diagnostics limited to schema path/type and safe error text; do not include raw JSON values or full response bytes.
3. Add log-capture tests with synthetic response fields containing token-like strings and signed URL query/fragment values; assert those values are absent.
4. Audit other provider parse-failure branches and error callbacks for response-body dumps.
5. Keep any shared redaction/logging helper under Architect ownership; do not add a competing Content-wide logging subsystem.

**Ownership gate:** these findings touch existing provider source files, outside the five-file DependencyPlanner implementation window explicitly approved in PR #4. Content has not modified those files. Request Architect/Master to approve an exact provider-file remediation scope (or assign the changes to another owner) before editing them.

**Verification boundary:** source files were fetched from `develop` and the listed statements were confirmed. No live provider responses, signed URLs or real credentials were observed. No tests, build, CTest or Windows runtime verification was run. QA remains `needs_review`.


## 17. Third-pass provider diagnostics audit

**Baseline:** `develop` at `ca9f06ffbd768a261913b4b8791a84550c901584`.  
**Scope:** static source inspection only. No provider request, real credential capture, build or log-capture test was performed.

A third pass across ATLauncher, Technic/Solder, Modrinth and Flame found further direct URL/response logging beyond sections 14 and 16.

| File | Source location | Observed behavior | Assessment |
|---|---:|---|---|
| `launcher/modplatform/atlauncher/ATLPackInstallTask.cpp` | 812 | Logs the complete resolved mod download URL with `qDebug() << "Will download" << url`. | Confirmed raw provider URL logging. Whether any URL includes signed query parameters was not established. |
| `launcher/modplatform/technic/SolderPackInstallTask.cpp` | 92–93 | On Solder pack-build parse failure, logs the complete response `QByteArray`. | Confirmed raw provider-response logging. |
| `launcher/modplatform/modrinth/ModrinthAPI.cpp` | 398–399 | On category response parse failure, logs the complete response `QByteArray`. | Confirmed raw provider-response logging; category metadata is not assumed to contain credentials, but raw payload logging violates the diagnostics boundary. |
| `launcher/modplatform/flame/FlameAPI.cpp` | 51–52 | On changelog response parse failure, logs the complete response `QByteArray`. | Confirmed raw provider-response logging. |
| `launcher/modplatform/flame/FlameAPI.cpp` | 347–348 | On category response parse failure, logs the complete response `QByteArray`. | Confirmed raw provider-response logging. |

**Reviewed and not newly classified:**
- `FlameAPI.cpp` lines 86 and 109 log request JSON bodies for `getProjects()` and `getFiles()`; the inspected request bodies contain addon/file ID arrays only. These are request bodies, not provider response dumps, and no credential field was observed.
- `ATLPackInstallTask.cpp` also logs local extraction/config paths and mod filenames. This pass did not establish those values as authentication material; path privacy should be reviewed separately from signed-URL handling.
- Packwiz metadata parse diagnostics log local metadata paths and parser errors; no raw provider response body sink was identified in the inspected `Packwiz.cpp` paths.

**Recommended remediation:** apply the same narrow policy in section 16: log provider/operation/error category and safe correlation identifiers only; never dump raw response bytes/documents or complete download URLs. For URL diagnostics, omit userinfo, query and fragment. Add regression tests using synthetic response bodies and URLs containing token-like query values.

**Ownership gate:** these findings touch existing provider source files outside the approved five-file DependencyPlanner window. The existing request for Architect/Master approval to remediate the four files listed in the latest PR #4/#5 handoff remains unanswered in the inspected discussion. No provider source was edited. This section is documentation-only and does not expand Content's source ownership.

**Verification boundary:** the listed source statements were fetched from the pinned `develop` baseline and checked in context. No live provider responses, signed URLs or real credentials were observed. No tests, build, CTest or Windows runtime verification was run. Independent QA remains `needs_review`.


## 18. Fourth-pass provider response diagnostics inventory

**Baseline:** `develop` at `ca9f06ffbd768a261913b4b8791a84550c901584`.  
**Scope:** static inspection of remaining provider adapter call paths. This inventory does not imply that every logged value contains a credential; it identifies response material that should not be emitted wholesale under the shared diagnostics contract.

| File | Source locations | Observed behavior |
|---|---:|---|
| `launcher/modplatform/EnsureMetadataTask.cpp` | 241–242, 315–316, 364–365, 464–465 | Logs complete Modrinth/Flame API response byte arrays after parse failures. |
| `launcher/modplatform/EnsureMetadataTask.cpp` | 263–264, 374–375, 406–407, 472–493 | Logs parsed response objects/entry arrays when nested metadata parsing fails. These are provider response-derived documents, not safe error summaries. |
| `launcher/modplatform/ResourceAPI.cpp` | 33–34, 106–107 | Logs complete response byte arrays for project-version and dependency-version parse failures. |
| `launcher/modplatform/flame/FileResolvingTask.cpp` | 142–143, 205–206 | Logs complete Modrinth/CurseForge response byte arrays after parsing failures. |
| `launcher/modplatform/flame/FileResolvingTask.cpp` | 163–164, 243–244 | Logs parsed response-derived entries/documents when an alternative/file record fails validation. |
| `launcher/modplatform/flame/FlameCheckUpdate.cpp` | 77–78, 158–159 | Logs complete CurseForge response byte arrays after update/project parsing failures. |
| `launcher/modplatform/flame/FlameCheckUpdate.cpp` | 182–183 | Logs a parsed response document when a nested resource parse fails. |
| `launcher/modplatform/modrinth/ModrinthCheckUpdate.cpp` | 131–132 | Logs the complete Modrinth version response byte array after parsing failure. |

These are additional instances of the same raw-response/response-document logging pattern already recorded in sections 16–17. The source inspection did not establish that the specific payloads contain access tokens, signed URLs or other reusable credentials. Nevertheless, complete response dumps can disclose private pack metadata, identifiers, download references or other provider-returned data and make later diagnostic sharing unsafe.

**Reviewed separately:** `launcher/modplatform/legacy_ftb/PackFetchTask.cpp` logs two fixed legacy CDN metadata endpoint URLs (lines 53 and 59). The inspected values are built from configured static CDN paths rather than per-artifact signed download URLs; this was not classified as a credential-bearing URL finding. This does not establish that all legacy FTB error paths are safe.

**Remediation guidance:** remove raw response byte/object dumps from all listed branches. Preserve useful diagnostics through provider name, operation, parser/schema field, error category and a non-secret correlation identifier. Do not serialize arbitrary response values into error messages. Add focused log-capture tests once Architect confirms an approved test seam and registration path.

**Ownership and verification:** all findings are on the pinned `develop` baseline. These files are existing provider/runtime integration code outside the five-file DependencyPlanner approval. No such source files were changed. No live provider responses, real credentials, tests, build, CTest or Windows runtime verification were performed. The exact provider remediation scope remains pending Architect/Master approval. QA remains `needs_review`.


## 19. Fifth-pass import, update and export lifecycle audit

**Baseline:** `develop` at `ca9f06ffbd768a261913b4b8791a84550c901584`.  
**Scope:** static source inspection of existing Modrinth/Flame update flows, shared instance task completion and pack export. No update was executed and no filesystem failure was injected.

### Finding A — Modrinth old-manifest parse failure is not handled by the caller

**Status:** confirmed error-propagation/control-flow defect; P1 review item.

In `launcher/modplatform/modrinth/ModrinthInstanceCreationTask.cpp`, the existing-instance update path calls:

```cpp
parseManifest(oldIndexPath, oldFiles, false, false);
```

and ignores the returned `bool`. The parser emits a task failure and returns `false` when the old index cannot be parsed. The caller nevertheless continues into duplicate matching, old-file deletion scheduling and the new instance creation/update path.

This means an invalid or partially readable previous index is not treated as a hard precondition failure by the update caller. The old-file inventory can be incomplete, so stale-file reconciliation may be incomplete; more importantly, the caller can continue after the parser has already reported failure.

**Required remediation:** check the return value and stop the update path before any further side effects when the old managed index cannot be parsed. Define an explicit user-confirmed recovery path if backward compatibility requires continuing without an old index. Add a regression test with a malformed old index that proves no deletion scheduling or update continuation occurs after parse failure.

**Evidence:** `launcher/modplatform/modrinth/ModrinthInstanceCreationTask.cpp`, existing-index branch around lines 90–101; `parseManifest()` failure path around lines 405–410.

### Finding B — update cleanup is not rollback-capable after partial deletion

**Status:** confirmed non-atomic cleanup behavior; P1 data-preservation/reliability concern.

Both provider update implementations use the same cleanup pattern after collecting old paths:

- `launcher/modplatform/flame/FlameInstanceCreationTask.cpp`, `finishInstall()`, around lines 842–864.
- `launcher/modplatform/modrinth/ModrinthInstanceCreationTask.cpp`, `finishInstall()`, around lines 549–572.

Each loops over `m_filesToRemove`, removes existing paths one by one, records whether any removal failed, and emits task failure after the loop if at least one removal failed. Files successfully removed earlier in the loop are not restored by this method. No rollback or recovery journal is invoked in these two methods.

**Impact:** if a later removal fails, the update reports failure after earlier old files have already been deleted. This is a partial-cleanup state, not an atomic commit. The source inspection does not establish how often filesystem removal fails or whether a higher layer can recover the deleted files.

**Required remediation:** coordinate with Architect on the shared `OperationPlan` / `OperationJournal` / staged-replacement API. Preserve old files or record reversible backup material until the update reaches its commit point. Add deterministic failure injection where one removal succeeds and a later removal fails; assert either full rollback or a durable recovery state. Content must not create a competing transaction coordinator.

### Finding C — Flame old-manifest parse failure is downgraded to a warning

**Status:** confirmed permissive fallback; P1/P2 policy decision.

In `FlameCreationTask::executeTask()`, failure to load the previous managed `manifest.json` is logged with `qWarning()`, after which the code continues using `oldPack.files` and performs update reconciliation. If the previous manifest cannot be parsed, the old-file inventory may be incomplete and stale-file cleanup can be skipped.

**Required decision:** either fail closed before update reconciliation or present an explicit recovery/continue choice that explains that the old file inventory is unavailable. Add a malformed-old-manifest fixture to verify the selected behavior.

**Evidence:** `launcher/modplatform/flame/FlameInstanceCreationTask.cpp`, old index handling around lines 166–178.

### Finding D — game-file subtask failure is surfaced as a warning but the parent task succeeds

**Status:** confirmed best-effort completion semantics; contract clarification needed, not automatically classified as a defect.

In `launcher/InstanceTask.cpp`, `downloadFiles()` displays a warning when the sequential Minecraft game-file task is unsuccessful, but then calls `emitSucceeded()` regardless. This makes the outer instance task terminal state successful even when its optional game-file subtask failed.

The code may intentionally treat this phase as best effort, but the result contract must distinguish “instance/content import succeeded with game-file warnings” from “all requested operations succeeded.” Consumers and QA must not interpret outer success as proof that every subtask completed successfully.

**Required decision:** document the phase as explicitly optional/best-effort and expose a structured warning/partial-success result, or propagate failure if the operation contract requires complete success. Add a test for a failed game-file subtask and assert the intended terminal state and warning behavior.

### Export path review

The Modrinth and Flame exporters both preserve files that cannot be resolved to provider metadata as local override files in the exported archive rather than silently dropping them from the file list. The ZIP export task deletes its output archive after cancellation or an export error. These are positive existing behaviors; no export correctness defect was confirmed in this pass.

Remaining export verification requirements:
- fixture-test manifest-to-archive completeness for resolved and unresolved files;
- verify exact relative paths, hashes and disabled-file semantics;
- inject read, compression and close failures and verify partial output removal;
- bound hashing memory for large files if the current read-all path remains in use;
- confirm the final archive is readable and its manifest matches the actual archive entries.

### Ownership and verification boundary

- Findings A and C concern existing provider update files; no source edits were made because the currently approved Content implementation window is limited to five new DependencyPlanner files.
- Finding B spans existing update cleanup and Architect-owned transaction infrastructure; implementation requires shared transaction API coordination.
- Finding D is in the shared instance task base and requires owner/contract coordination.
- Export review is source-level only.
- No malformed manifest, failed filesystem operation, update, export, build, CTest or Windows runtime test was executed.
- This section is a source audit and handoff, not proof of data loss in a live instance. Independent QA remains `needs_review`.


## 20. Sixth-pass transaction boundary audit — managed modpack update commit

**Baseline:** `develop` at `ca9f06ffbd768a261913b4b8791a84550c901584`.  
**Scope:** static call-chain inspection of `InstanceStaging`, `InstanceList::commitStagedInstance()`, `FS::overrideFolder()`, and the Flame/Modrinth update finish paths. No update was executed and no filesystem failure was injected.

### Confirmed architecture: staging exists, but update commit is a recursive overlay

The existing shared flow is:

1. `InstanceList::getStagedInstancePath()` creates a unique directory under the configured instance root's `.tmp/<key>`.
2. `InstanceStaging` passes that path into the provider creation task.
3. The provider task downloads/extracts the new pack content into that staging directory.
4. On child `succeeded()`, `InstanceStaging::commitWithRetry()` calls `InstanceList::commitStagedInstance()`.
5. For a new instance, commit uses `FS::move(staging, destination)`.
6. For an update, commit uses `FS::overrideFolder(destination, staging)`.

The update path is therefore not a directory-level atomic swap. `FS::overrideFolder()` ensures the destination exists and invokes recursive `std::filesystem::copy` with `overwrite_existing`. It copies into the live instance tree, overwriting matching files in place. The helper does not create a replacement sibling tree and rename it atomically.

**Evidence:**
- `launcher/InstanceList.cpp`: `getStagedInstancePath()`, `InstanceStaging::childSucceeded()`, `commitWithRetry()`, and `commitStagedInstance()` (approximately lines 1060–1160).
- `launcher/FileSystem.cpp`: `FS::overrideFolder()` uses recursive `copy_options::overwrite_existing` (approximately lines 1150–1175).
- `launcher/modplatform/flame/FlameInstanceCreationTask.cpp` and `launcher/modplatform/modrinth/ModrinthInstanceCreationTask.cpp`: `finishInstall()` remove scheduled old files before the wrapper's later staged commit (approximately lines 842–864 and 549–572 respectively).

### Finding E — old files are removed before the staged update commit

**Status:** confirmed ordering; P1 data-preservation risk.

Both provider `finishInstall()` methods delete `m_filesToRemove` from the existing instance after new provider files/metadata have been prepared, but before the child task reports success. The parent `InstanceStaging` only invokes `commitStagedInstance()` after child success.

Consequently, a later failure in the remaining child work or in the parent staged commit can occur after old files have already been deleted. In particular:
- Flame/Modrinth old conflicting files can already be removed before the staged directory is merged.
- `FS::overrideFolder()` can fail part-way through recursive copy; its boolean result is propagated to `commitStagedInstance()`, but the destination may already contain a mixture of overwritten and old files.
- There is no restoration of the pre-update files in the inspected provider finish methods or in `commitStagedInstance()`.

This confirms the update sequence is not transactionally rollback-safe at the inspected boundary. It does **not** establish that a specific user's instance has been damaged.

**Required Architect-owned remediation:** define a staged replacement/backup protocol that preserves the prior instance state through commit verification. Provider cleanup must be deferred or made reversible. The commit API must either perform an atomic same-volume swap where supported or persist enough recovery material to restore the prior tree after partial copy/rename failure. Do not implement a second journal/transaction coordinator in Content.

### Finding F — failed staged commit leaves recovery/cleanup state unspecified

**Status:** confirmed local control-flow gap; P1/P2 recovery concern.

When `commitStagedInstance()` returns false, `InstanceStaging::commitWithRetry()` retries with backoff. On exhausting retries it emits task failure, but the inspected failure branch does not delete the staging directory, move it to a named recovery location, or persist a recovery record. The child-failure and child-abort handlers do delete the staging path, but they are not called for a parent commit failure.

The commit failure leaves the staging directory without an explicit recovery record in this wrapper. A separate startup cleanup was located in `Application::launch()`: it recursively deletes the `.tmp` directory under the primary configured `InstanceDir`. This is cleanup, not recovery; it does not inspect a journal, compare the destination, or restore a partially overlaid instance. Also, `getStagedInstancePath(targetDir)` can create staging beneath a selected configured target directory, while the inspected startup sweep addresses only the primary `InstanceDir`; cleanup coverage for additional configured instance roots is therefore incomplete in the inspected code.

**Required remediation:** define a durable stale-staging policy: preserve the directory with a recovery marker and user-visible recovery option, or remove it only after proving the old destination is intact and no partial commit occurred. Add a deterministic test where commit fails after a partial destination write and verify both source staging and destination recovery behavior. Extend startup cleanup tests to every configured instance root, without deleting recovery-required staging.

### Finding G — staging cleanup is deferred to startup and only covers the primary instance root

**Status:** confirmed cleanup behavior; P2 lifecycle/recovery concern.

The update commit path calls recursive copy rather than move, and the success branch of `InstanceStaging::commitWithRetry()` emits success without deleting `m_stagingPath`. A later startup sweep in `Application::launch()` deletes `.tmp` under the primary configured `InstanceDir`. This explains cleanup for successful overrides under the primary root, but it is deferred until the next application startup. The sweep does not inspect whether a staging directory represents a completed update, a failed partial commit, or recoverable work. It also does not cover additional configured instance roots passed through `targetDir` in the inspected implementation.

**Required verification/remediation:** test cleanup across primary and additional configured instance roots. Before making startup cleanup more aggressive or broader, introduce Architect-owned recovery-state detection so recovery-required staging is not deleted as ordinary temporary data.

### Scope and ownership

- The findings touch Architect-owned `InstanceList` and `FileSystem` transaction/commit behavior plus existing provider task sequencing.
- No source code was modified.
- Content may implement provider-side changes only after Architect publishes the approved transaction API and assigns an explicit provider-file window.
- No shared path, filesystem, journal, transaction or CMake helper is introduced by this audit.

### Verification boundary

All findings are based on source inspection on the stated `develop` baseline. No fault injection, filesystem mutation, Windows test, build or CTest was performed. Independent QA remains `needs_review`.

## 21. Architect handoff — transactional managed-content update and recovery

**Status:** implementation requirements derived from the source audit and shared contract; no transaction API or implementation is claimed.  
**Related architecture:** PR #4, `docs/architecture/QQPRISMA_FUNCTIONAL_CONTRACT.md`, sections 7 and 9. Section 9 currently defines the Runtime/Java replacement direction; this section records the distinct Content/instance-update requirements.

### 21.1 Content-specific constraints

The existing provider update flow does not replace an entire instance in isolation. The live instance root also contains user-owned and unrelated state (for example worlds, saves, screenshots, resource packs, configuration and content not managed by the selected provider). A solution that swaps the entire instance directory using only the provider's partial staging tree would therefore risk deleting unrelated user data.

The current staging tree is a provider-produced partial overlay. Provider cleanup also removes scheduled old files before the parent staged commit. The current recursive overlay can partially modify the live destination. The transaction boundary must therefore cover both:
- installation/replacement of the provider-managed file set; and
- deferred removal of obsolete provider-managed files.

It must not claim ownership of or delete unrelated instance data.

### 21.2 Required transaction semantics

Architect should define one shared transaction contract, consumed by Content, with at least these semantics:

1. **Immutable preflight plan:** identify the target instance/root, provider identity, staged additions/replacements, obsolete managed paths, expected hashes/sizes where available, and every destructive operation. Reject duplicate, escaping, absolute, traversal, symlink/reparse-point and case-collision paths before mutation.
2. **Private same-volume staging:** download and extract only into a unique staging area beneath a validated root on the same volume as the target. Revalidate target identity and path containment immediately before commit.
3. **Preserve user data:** do not replace the whole instance root with the provider's partial staging tree. Preserve files outside the explicitly managed operation set.
4. **Preserve old managed files:** do not irreversibly delete obsolete/replaced files in provider `finishInstall()` before transaction commit. Keep backups or equivalent recoverable material until the new file set has been verified and the operation is durably complete.
5. **Commit and rollback:** use strict same-volume rename/replace primitives where supported. If the operation spans multiple file replacements and cannot be one atomic filesystem action, journal each transition and guarantee deterministic rollback or an explicit recovery-required state. Do not silently fall back to recursive copy/delete and call it atomic.
6. **Durable recovery:** persist a bounded, versioned journal before each destructive transition. On restart, reconcile incomplete operations using validated roots and recorded phases. Unknown, corrupt, stale or path-escaping records must fail closed; cleanup must never delete recovery-required material.
7. **Cancellation:** permit cancellation during provider network/download/staging phases. Once the non-interruptible commit sequence starts, expose cancellation as unavailable until commit or rollback finishes.
8. **Completion contract:** distinguish fully committed success, best-effort/partial success with structured warnings, ordinary failure with successful rollback, and recovery-required failure. A parent task must not report full success when requested destructive work remains incomplete.
9. **Cleanup:** delete backups/staging only after durable commit verification or after recovery has proved the previous state intact. Apply the same policy to every configured instance root, not only the primary root.

### 21.3 Architecture decision required before Content source edits

Architect must map the requirements above to the existing Prism `InstanceStaging`, `InstanceList`, filesystem/path abstractions and the shared `OperationPlan`/`OperationJournal` contract. Publish:
- exact public C++ API and typed result/error states;
- journal schema, phase transitions and recovery ownership;
- file ownership for shared transaction implementation and tests;
- the narrow provider integration files that Content may edit;
- the test seam and single owner for shared CMake/test registration.

Content must not create a second journal, transaction coordinator, path policy or recovery worker. Until this API and provider-file window are approved, the four provider logging/removal files and shared `InstanceList`/`FileSystem` sources remain unmodified by Content.

### 21.4 Required failure-injection evidence

The coordinated tests should include:
- failure during staging leaves the live instance unchanged;
- replacement failure after the first managed file transition restores every old file or reports recovery-required while retaining all recovery material;
- obsolete-file removal failure does not lose already-removed old files;
- process interruption at every journal phase is recovered deterministically after restart;
- unrelated user files, worlds and configuration remain byte-for-byte unchanged;
- cancellation before commit cleans or records staging safely; cancellation during commit is rejected until a terminal safe state;
- primary and additional configured instance roots are both recovered and cleaned safely;
- corrupt, stale, path-escaping and mismatched-target journal records never trigger arbitrary deletion.

**Verification boundary:** this is a design handoff based on static source inspection. No implementation, filesystem fault injection, update execution, build, CTest or Windows runtime test has been performed.
