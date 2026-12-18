# QQPrisma — 16Launcher Functional Matrix

**Audit date:** 2026-12-18  
**Repository:** mexicanohair2/QQprisma  
**Baseline:** develop at ca9f06ffbd768a261913b4b8791a84550c901584  
**Target:** Windows first; Minecraft Java Edition only  
**Reference implementation:** https://github.com/launcherdev11/rust-launcher  
**Official feature catalogue:** https://16-launcher.ru/ru/  
**Status:** source-level inventory; no claim of successful build or runtime verification.

## 1. Evidence and status vocabulary

Three kinds of evidence are kept separate:

1. **Official-site claim** — advertised by 16Launcher. This is not proof of implementation quality or security.
2. **Source entry point** — the corresponding service/command/module is visible in the public Rust source. A complete behavioral review of every implementation is not yet complete.
3. **Prism Core source** — the corresponding class, task, model or provider is present in QQPrisma develop. Presence does not prove every user flow is exposed or reliable.

Statuses:
- **CORE** — substantial reusable Prism mechanism confirmed in source.
- **PARTIAL** — useful primitives exist, but the complete workflow/contract is not established.
- **GAP** — no matching implementation was confirmed in inspected source paths.
- **CLAIM ONLY** — 16Launcher site advertises it; source behavior has not been independently verified.
- **QQ BRANCH** — QQ-specific work exists on a non-develop feature branch and is not part of the baseline.
- **NOT TESTED** — source presence only; build, runtime, Windows behavior or integration tests were not run.

The official catalogue advertises 12 sections and 54 features. It is a discovery checklist, not a requirement to clone every feature. QQPrisma retains C++/Qt/CMake and Prism Core; Rust/Tauri/React/CSS implementation details are not to be ported.

## 2. Baseline restore

### Git and repository

- develop is based at ca9f06ffbd768a261913b4b8791a84550c901584.
- Open Draft PR #2 contains QQ Systems / Instance DNA work. Its feature branch currently compares as 70 commits ahead, 0 behind develop. It is not merged and is not part of the baseline.
- Open Draft PR #3 contains a source/security audit document only.
- PR #1 and feature/qqprisma-native-bedrock are Bedrock work. Bedrock is outside the approved scope; do not extend, integrate or count it as a product deliverable.
- A separate branding/source-map branch exists; it is documentation only.
- GitHub Actions workflow definitions exist, including .github/workflows/build.yml, with Windows build matrix entries and CTest stages. The Actions run lookup returned no runs for the previously inspected working head. This is not a passing CI result.
- No local CMake configure, build, CTest or Windows runtime test was executed in this audit.

### Stack discrepancy

The request specifies C++20, but the current CMakeLists.txt sets CMAKE_CXX_STANDARD 23. Do not silently downgrade the project. First identify whether C++23 is required by the current Prism baseline or QQ-specific code, then make an explicit compatibility decision.

### Confirmed Prism Core building blocks

- Instance registry/state: launcher/InstanceList.*, BaseInstance.*, minecraft/MinecraftInstance.*.
- Instance creation/copy/import: VanillaInstanceCreationTask.*, InstanceCopyTask.*, InstanceImportTask.*, archive tasks.
- Game versions/loaders: BaseVersionList.*, minecraft/Component.*, PackProfile.*, ModLoaderType.*, ComponentUpdateTask.*, MinecraftLoadAndCheck.*.
- Java: java/JavaInstall.*, JavaInstallList.*, JavaChecker.*, JavaUtils.*, Java download tasks.
- Authentication: minecraft/auth/AccountList.*, MinecraftAccount.*, AccountData.*, AuthFlow.*, Microsoft/Xbox/Minecraft profile steps; offline account factory.
- Launch: LaunchController.*, minecraft/LaunchProfile.*, launch/LaunchTask.*, launch steps, LoggedProcess.*.
- Downloads/integrity: NetJob.*, ChecksumValidator.*, AssetUpdateTask.*, library/folder update tasks.
- Mods/resources: modplatform/ModIndex.h, Modrinth and Flame provider trees, GetModDependenciesTask.*, resource/mod folder models and parsers.
- Worlds: minecraft/World.*, WorldList.*, WorldTasks.*.
- Tests: Qt test executable and CTest registration in tests/CMakeLists.txt.

## 3. Functional matrix

| # | Function | 16Launcher advertised behavior | Prism Core evidence / QQ status | Priority | Dependencies, direction, tests and risks |
|---:|---|---|---|---|---|
| 1 | Minecraft versions | Vanilla releases, old alpha and snapshots; custom JAR | **CORE** — version lists, Mojang version parsing, metadata and vanilla creation tasks. Inherited on develop. | P0 | Preserve version metadata model. Test manifest parsing, snapshots, legacy versions, missing metadata, corrupted downloads and offline/network failures. |
| 2 | Fabric / Forge / NeoForge / Quilt | Select loader build and stable/beta/alpha channel | **CORE/PARTIAL** — loader type and component/profile update framework exist; verify each installer and channel separately. | P0 | Runtime Engineer owns loader installation. Test supported MC/Java matrix, installer failure, invalid build, repeated install and repair. |
| 3 | Java Runtime | Download required Java, detect installed runtimes, manual path | **CORE** — JavaInstall, JavaInstallList, JavaChecker, Java metadata and downloader sources exist. | P0 | Runtime Engineer. Test Java compatibility by MC version, invalid executable, path with spaces, missing runtime, corrupt archive, checksum mismatch and cancellation. |
| 4 | JVM arguments and memory | Per-instance memory, custom JVM args, validation and presets | **CORE/PARTIAL** — instance settings and Java argument generation exist; full validator/preset UX not established by this source pass. | P0 | Runtime Engineer. Parse rather than execute arguments; test malformed flags, bounds, conflicting flags, quoting and platform-specific arguments. |
| 5 | Instance management | Isolated versions, mods, folders and settings; groups, pinning and list/grid | **CORE** — InstanceList, BaseInstance, MinecraftInstance and settings infrastructure exist. Exact UI parity not compared. | P0 | Runtime Engineer owns lifecycle core; architect owns shared model. Test discovery, rename, copy, duplicate IDs, missing metadata, deletion staging and concurrent operations. |
| 6 | Launch, stop and continue | Launch/stop, continue last world/server, window settings, proxy | **CORE/PARTIAL** — LaunchController, LaunchTask, launch steps, MinecraftTarget and LoggedProcess exist. Continue-target and proxy parity need audit. | P0 | Runtime Engineer. Test process start/exit, cancellation, child-process cleanup, target resolution, account expiry and crash during launch. |
| 7 | Accounts and authentication | Microsoft, Ely.by and offline; multiple accounts and per-instance account | **PARTIAL / SECURITY BLOCKER** — Microsoft device/browser OAuth, Xbox, entitlement and profile steps plus offline accounts exist. Ely.by not confirmed. AccountData serializes access and refresh token values into JSON; AccountList writes the account file via QSaveFile. No OS secret-store encryption was found in the inspected path. | P0 | Runtime Engineer owns flow; architect owns secret-store contract. Block release auth persistence until Windows Credential Manager/DPAPI-backed storage is implemented and tested. No plaintext fallback. Verify OAuth PKCE and redirect/state validation; redact logs. |
| 8 | Game-file integrity and repair | Check files and redownload damaged files; selective removal of game/loader | **CORE/PARTIAL** — checksum validators and version/asset/library update tasks exist. Complete user-facing repair plan with selective removal and rollback not verified. | P0 | Runtime Engineer. Test wrong hashes, truncated files, stale metadata, interrupted download, disk-full, retry, atomic replacement and restore. |
| 9 | Modrinth catalogue | Search, browse and install mods/content | **CORE** — Modrinth provider source and modplatform interfaces exist in Prism. Rust source exports Modrinth catalogue/download/dependency commands. | P0 | Content Engineer. Verify API pagination, rate limits, file selection, game version/loader filters, hashes, redirects and cancellation. |
| 10 | CurseForge catalogue | Search, browse and install content | **CORE/PARTIAL** — Prism Flame provider is present; ModIndex declares MODRINTH and FLAME. Inherited CurseForge credential/configuration is not suitable for derivative release. | P0 | Content Engineer. Obtain QQPrisma-owned approved API registration/key; never ship Prism-owned credential. Test API denial, attribution, file approval, hash and provider outages. |
| 11 | Mod dependencies | Resolve and install required dependencies automatically | **CORE/PARTIAL** — GetModDependenciesTask handles required dependency traversal, loader filtering, provider-specific lookup and depth warnings. | P0 | Content Engineer. Test cycles, duplicate nodes, optional/incompatible/embedded types, missing dependency, provider mismatch, max depth and deterministic plan. |
| 12 | Mod conflict detection | Detect duplicate mods, wrong loader, missing dependencies and suggest fixes | **PARTIAL/GAP** — dependency resolver and local mod parsing exist; complete conflict-analysis service and safe resolution plan not confirmed. | P1 | Content Engineer. Build read-only diagnostics first. Test duplicate IDs, incompatible versions/loaders, side mismatch, dependency cycles and false positives. Never auto-disable/delete without confirmation. |
| 13 | Batch install/update | Install multiple mods, update all or selected items, rollback failed update | **PARTIAL** — task framework and dependency orchestration exist; full batch update transaction and rollback not confirmed. | P1 | Content Engineer. Plan all changes before writes; stage downloads, verify, atomically swap and retain previous files. Test partial failure, cancellation and rollback. |
| 14 | Mod update rollback | Restore previous version after unsuccessful update | **GAP** — no dedicated versioned mod rollback service confirmed. | P1 | Content Engineer. Depends on transactional content store/update journal. Test process crash between stage/swap, corrupted prior file and rollback idempotence. |
| 15 | Mod sets / presets | Save reusable mod sets and apply to another instance with compatible versions | **GAP** — no equivalent reusable mod-set model confirmed in inspected Prism paths. | P1 | Content Engineer. Model immutable set manifest, provider/version constraints and dependency closure. Test cross-loader/version compatibility and missing content. |
| 16 | Modpack import/export | Modrinth .mrpack, CurseForge packs, ZIP export and preview | **CORE/PARTIAL** — InstanceImportTask recognizes MultiMC, Technic, Flame and Modrinth pack flows; archive extract/export tasks exist. Export preview and complete CurseForge round-trip require audit. | P0 | Content Engineer. Harden archive extraction: traversal, symlink entries, zip bombs, file/size/count limits, URL validation and trust policy. Test malformed manifests and partial imports. |
| 17 | External launcher migration | Import Prism, MultiMC, ATLauncher, GDLauncher and CurseForge instances | **PARTIAL** — MultiMC, Technic, Flame and Modrinth import paths confirmed. ATLauncher/GDLauncher not confirmed. Prism-to-Prism migration needs deduplication and path collision handling. | P0 | Content Engineer. Inventory source formats and preserve worlds/configs. Test duplicate names, invalid source, symbolic links, missing JARs, traversal and interrupted migration. |
| 18 | Full instance backup | Backup instance, preview contents/size, restore as a new instance | **PARTIAL** — InstanceCopyTask, archive writer/export tasks exist; complete versioned backup catalogue/restore-as-new not confirmed. | P1 | Content Engineer. Use staged archive + manifest + checksums. Test large files, disk-full, corruption, traversal, restore collision and interrupted restore. |
| 19 | World backup | Manual/automatic backups after play | **PARTIAL** — World metadata/list and import/copy/delete tasks exist; dedicated backup history/retention not confirmed. | P1 | Content Engineer. Snapshot only after game process is stopped or use a consistent snapshot strategy. Test active-world rejection, corrupt archive, restore-as-new and retention. |
| 20 | World tools | World list, details, import/copy/delete, chunk map and selective chunk deletion | **PARTIAL** — World/WorldList/WorldTasks and world-save parsing exist; chunk map and selective chunk deletion not confirmed. | P1 | Content Engineer. Keep chunk deletion behind explicit preview and confirmation. Test region bounds, dimension mapping, backup-before-change and recovery. |
| 21 | Config editor and history | Search/edit TOML configs and view file revisions | **GAP/PARTIAL** — config files are instance data; dedicated safe config-history service not confirmed. | P1 | Content Engineer. Add atomic writes, parser validation and revision snapshots. Test malformed TOML, encoding, concurrent edits, crash during save and restore. |
| 22 | Logs and crash diagnostics | Console filters, crash analysis and suggested one-click fixes | **PARTIAL** — LogModel, XmlLogs and launch logging exist; automated root-cause analysis and safe fix planner not confirmed. | P1 | Content Engineer owns diagnostics input; architect owns privacy boundary. Local-only by default; upload only after explicit consent. Test redaction, huge logs, malformed reports and false diagnoses. |
| 23 | Launch history and playtime | Last 40 runs, exit code, duration, total instance hours | **PARTIAL** — BaseInstance tracks playtime/last launch state; durable per-run history with exit code and duration not confirmed. | P1 | Runtime Engineer owns session lifecycle. Test clean exit, crash, forced termination, clock change, duplicate session and persistence failure. |
| 24 | Server-pack creation | Build server from an instance with server core, Java, memory, properties and mods | **GAP** — no server-pack builder confirmed in Prism Core. | P2 | Content Engineer. Define client/server side metadata and licensing. Test server-side filtering, missing dependencies, config transfer and reproducible export. |
| 25 | File synchronization / rooms | Sync instance content and play together through public/private rooms | **CLAIM ONLY / GAP** — advertised by 16Launcher; no equivalent Prism Core synchronization service confirmed. | P2 | Architect first: threat model, authorization, conflict resolution, bandwidth limits and explicit sharing consent. No automatic world or account-data upload. |
| 26 | Discord Rich Presence | Show game/version/session status in Discord | **GAP** — no Prism RPC implementation confirmed in inspected source paths. | P2 | Architect after P0/P1. Privacy toggle, minimum disclosed metadata, disconnect and shutdown tests. |
| 27 | Skins and capes | Skin preview, upload, library and cape selection | **PARTIAL** — Prism skin requests/models/lists and auth skin retrieval exist. Upload, third-party skin services and cape management need verification. | P2 | Runtime Engineer for identity/profile boundaries; test account ownership, API errors, caching and no token leakage. |
| 28 | Theme and layout customization | Accent palettes, background, layout, CSS themes and split view | **CLAIM ONLY / UI OUT OF SCOPE FOR THIS MATRIX** — 16Launcher advertises these. Prism Qt UI/theming requires separate audit; do not port CSS/React. | P2 | UI owner only after core is stable. Preserve Qt-native architecture and accessibility; test scaling, keyboard navigation and performance. |
| 29 | Shortcuts, hotkeys and tray | Command palette, shortcuts, tray, autostart and desktop shortcuts | **PARTIAL** — Prism has shortcut and platform integration primitives; exact parity not established. | P2 | Architect/UI owner. Test Windows startup policy, duplicate shortcuts, keyboard conflicts and uninstall cleanup. |
| 30 | Self-updater | Automatically update launcher | **PARTIAL/RELEASE BLOCKER** — CMake baseline currently disables updater by default; QQPrisma signed update channel and rollback policy are not configured. | P1 | Architect/Runtime Engineer. Require signed metadata/artifacts, HTTPS, signature verification, staged install, rollback and anti-downgrade policy. |
| 31 | Account isolation per instance | Assign a specific account to an instance | **PARTIAL** — MinecraftInstance and account model exist; user-facing stable per-instance binding requires verification. | P1 | Runtime Engineer. Test account removal/refresh, offline transition and no cross-instance token leakage. |
| 32 | Settings/data backup | Export/import launcher settings and restore | **GAP/PARTIAL** — generic archive infrastructure exists; complete settings backup contract not confirmed. | P1 | Architect + Content Engineer. Exclude secrets by default; encrypt any explicitly included sensitive data. Test schema migration and corrupted restore. |
| 33 | Instance DNA / change comparison | QQ Systems extension, not a core 16Launcher catalogue item | **QQ BRANCH** — PR #2 contains a read-only Instance DNA manifest, SHA-256 file records, typed metadata, compare/parser and task adapter. It is not merged to develop; tests are authored but not executed. | P1 | Architect owns shared schema. Re-review current branch head; test real Prism task runner, Windows reparse points, cancellation and category-root enforcement. No restore/history/UI yet. |

## 4. Initial priority decision

### P0 — reliable and safe Java gameplay

1. Preserve and validate existing version, loader, Java, instance and launch mechanisms.
2. Close authentication secret-storage gap before shipping persistent Microsoft login.
3. Establish deterministic repair and download integrity behavior.
4. Harden import/export and archive extraction.
5. Verify Modrinth and CurseForge provider behavior, dependency resolution and API compliance.

### P1 — content and lifecycle workflows

1. Dependency/conflict analysis and transactional bulk updates.
2. Mod sets, migration coverage and rollback.
3. Instance/world backup and restore.
4. Configuration history and safe editor.
5. Structured diagnostics and per-run history.
6. QQ Systems Instance DNA only after independent review and execution evidence.

### P2 — expansion

Server packs, chunk map/editing, sync/rooms, Discord RPC, skins/capes, advanced theme/layout and convenience automation. Do not start P2 while P0 is unstable.

## 5. Confirmed security findings

- AccountData.cpp writes token and refresh-token values into JSON fields.
- AccountList.cpp persists the account JSON through QSaveFile; atomic replacement is useful for file integrity but is not encryption or OS secret storage.
- The inspected flow uses Microsoft device/browser OAuth and Xbox/Minecraft service steps. PKCE and full redirect/state hardening were not established in this audit.
- Root CMake configuration contains inherited upstream integration identifiers/credentials. The inherited CurseForge key is explicitly described by upstream as Prism-specific. Do not ship derivative builds using Prism-owned credentials; replace with QQPrisma-owned approved registrations or disable the integration.
- Existing checksum verification is useful for integrity but is not a malware verdict or proof of publisher trust.
- Import code tracks a trustedSource input and uses archive extraction; QQPrisma needs one enforceable archive safety policy across all import paths.

**Release gate:** no plaintext token fallback, no log upload without consent, no unknown script execution, no unbounded archive extraction, no unverified binaries and no irreversible automatic deletion.

## 6. Open audit items

- Full source-level behavioral review of 16Launcher modules for every advertised function; site catalogue is not proof of internals.
- Exact 16Launcher version/tag to use as frozen comparison baseline.
- Windows runtime verification for OAuth/secret store, Java discovery, loader installers, archive safety and reparse points.
- Complete audit of Prism update/repair semantics, mod conflict coverage, settings export, skin upload, shortcuts and updater.
- Build/test results for current QQ Systems PR #2.
- Explicit C++20 vs current C++23 decision.

## 7. Source references

- 16Launcher official feature catalogue: https://16-launcher.ru/ru/
- 16Launcher Rust source repository: https://github.com/launcherdev11/rust-launcher
- 16Launcher backend entry point: https://github.com/launcherdev11/rust-launcher/blob/main/src-tauri/src/lib.rs
- QQPrisma develop CMake: https://github.com/mexicanohair2/QQprisma/blob/develop/CMakeLists.txt
- QQPrisma launcher source registration: https://github.com/mexicanohair2/QQprisma/blob/develop/launcher/CMakeLists.txt
- QQPrisma tests registration: https://github.com/mexicanohair2/QQprisma/blob/develop/tests/CMakeLists.txt
- QQPrisma AccountData: https://github.com/mexicanohair2/QQprisma/blob/develop/launcher/minecraft/auth/AccountData.cpp
- QQPrisma AccountList: https://github.com/mexicanohair2/QQprisma/blob/develop/launcher/minecraft/auth/AccountList.cpp
- QQ Systems Draft PR #2: https://github.com/mexicanohair2/QQprisma/pull/2

---

**Audit conclusion:** QQPrisma already inherits a broad, functional Prism Core foundation. The correct strategy is to verify, harden and extend existing mechanisms—not recreate a second launcher core. The first critical issue is secure account-token persistence; the next is testable P0 behavior on Windows.


## 8. 16Launcher source spot-check (implementation evidence)

The public Rust repository was inspected at source snapshot commit
da1990e480b24a9290b6a35acd8a12ba2dc012d5. This is a source spot-check, not a full security or quality certification.

| Capability | Source path / observed behavior | Evidence status |
|---|---|---|
| Microsoft OAuth | src-tauri/src/services/auth/microsoft.rs generates a PKCE verifier and S256 challenge, binds OAuth state to a pending session and validates callback state before exchanging the authorization code. | **SOURCE VERIFIED** for PKCE/state implementation at inspected snapshot; secure token persistence still requires separate review. |
| Modrinth dependency download | src-tauri/src/services/modrinth/mod.rs calls a required-dependency collector, indexes already-installed content and downloads selected files with expected SHA-1 metadata where available. | **SOURCE VERIFIED** for a dependency-aware download entry point; full graph correctness/rate-limit behavior not audited. |
| Game-file integrity | src-tauri/src/services/game/integrity.rs resolves version metadata and compares local version/client/library files against available SHA-1 values. | **SOURCE VERIFIED** for version-file integrity checking; SHA-1 is legacy metadata compatibility, not a modern security signature. |
| World backups | src-tauri/src/services/game/worlds/backups.rs creates ZIP snapshots, skips symlink entries, writes through a temporary archive then renames, refuses restore while the game is running, makes a safety backup and restores through a staging directory with rename/rollback handling. | **SOURCE VERIFIED** for the main backup/restore flow; full archive resource-limit and Windows filesystem behavior still require dedicated review. |
| Instance backups | src-tauri/src/services/game/profile_backups.rs creates/list/deletes backups and restores as a new profile; the inspected restore path checks that extracted paths remain under the destination and rejects parent traversal. | **SOURCE VERIFIED** for a profile backup workflow; full hostile-archive limits and all failure paths not audited. |
| Server packs | src-tauri/src/services/game/server_pack.rs contains server-core selection/download, optional SHA-1 verification, server-pack configuration and ZIP export of selected content. | **SOURCE VERIFIED** for a server-pack subsystem; provider/core trust policy and end-to-end behavior not fully audited. |

### Architectural lessons for QQPrisma

- Treat PKCE plus callback-state validation as a minimum OAuth pattern; implement it through Qt/C++ and the QQPrisma account domain rather than importing Rust code.
- Plan dependency graphs before writing files. Preserve provider IDs, version constraints and file hashes in the plan.
- For world restore, stop the game first, create a safety snapshot, extract into staging, then swap with a rollback path.
- For backup/import, validate every normalized archive path and enforce limits on entry count, nesting, per-file size and total expanded bytes. Path containment alone does not prevent ZIP bombs or resource exhaustion.
- For server packs, explicitly model client-only/server-only content and verify downloaded server binaries before installation.
- The source repository is GPL-3.0; this project uses it as a behavioral reference. No Rust/Tauri/React code or UI assets are being copied into QQPrisma.

Source links at the inspected snapshot:
- https://github.com/launcherdev11/rust-launcher/blob/da1990e480b24a9290b6a35acd8a12ba2dc012d5/src-tauri/src/services/auth/microsoft.rs
- https://github.com/launcherdev11/rust-launcher/blob/da1990e480b24a9290b6a35acd8a12ba2dc012d5/src-tauri/src/services/modrinth/mod.rs
- https://github.com/launcherdev11/rust-launcher/blob/da1990e480b24a9290b6a35acd8a12ba2dc012d5/src-tauri/src/services/game/integrity.rs
- https://github.com/launcherdev11/rust-launcher/blob/da1990e480b24a9290b6a35acd8a12ba2dc012d5/src-tauri/src/services/game/worlds/backups.rs
- https://github.com/launcherdev11/rust-launcher/blob/da1990e480b24a9290b6a35acd8a12ba2dc012d5/src-tauri/src/services/game/profile_backups.rs
- https://github.com/launcherdev11/rust-launcher/blob/da1990e480b24a9290b6a35acd8a12ba2dc012d5/src-tauri/src/services/game/server_pack.rs
