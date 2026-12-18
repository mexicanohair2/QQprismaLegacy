# QQPrisma Branding Adaptation — Source Map

**Date:** 2026-12-18  
**Repository:** `mexicanohair2/QQprisma`  
**Base branch:** `develop`  
**Base commit:** `ca9f06ffbd768a261913b4b8791a84550c901584`  
**Working branch:** `adapt/qqprisma-branding-source-map-20261218`  
**Scope:** source-level branding inventory and safe adaptation preparation. No application behavior is changed in this checkpoint.

## 1. Verified project identity

- Product: QQPrisma
- Target platform scope: Java Edition only.
- Technical base: Prism Launcher / MultiMC lineage.
- Stack observed in repository: C++ and Qt, configured with CMake.
- The current chat owns third-party source adaptation and rebranding only.
- Changes to unrelated feature work, Bedrock, other repositories, `develop`, and production are out of scope.

## 2. Live repository state at audit time

- `develop` HEAD: `ca9f06ffbd768a261913b4b8791a84550c901584`.
- Open PR #1: Bedrock service contract — unrelated; do not modify.
- Open PR #2: Instance DNA manifest — unrelated; do not modify.
- Open PR #3: preliminary source/security audit — separate documentation work; do not modify its files.
- GitHub Actions workflow files exist under `.github/workflows/` (including build, clang-tidy, CodeQL, release and other upstream workflows).
- Actions API returned zero workflow runs at the time of this check. This is not evidence that workflow definitions are absent.
- The repository's default branch is `develop`; no change to it was made.

## 3. Confirmed branding configuration

### 3.1 Central identity source

File: `program_info/CMakeLists.txt`

Current upstream-derived values observed:

- `Launcher_CommonName = PrismLauncher`
- `Launcher_DisplayName = Prism Launcher`
- `Launcher_AppID = org.prismlauncher.PrismLauncher`
- `Launcher_Domain = prismlauncher.org`
- `Launcher_Git = https://github.com/PrismLauncher/PrismLauncher`
- `Launcher_ENVName = PRISMLAUNCHER`
- `Launcher_Authors = MultiMC & Prism Launcher Contributors`
- copyright string attributes Prism, PolyMC and MultiMC contributors.

This file is the primary configuration point for product identity. Adapt it centrally rather than scattering literal replacements across the codebase.

### 3.2 Build configuration

File: `CMakeLists.txt`

Confirmed upstream-derived settings include:

- `Launcher_APP_BINARY_NAME` defaults to `prismlauncher`.
- Prism website URLs are configured for news, wiki, help and login callback.
- updater repository points to Prism Launcher.
- metadata endpoint points to Prism.
- bug tracker, translations, Matrix, Discord and subreddit links point to Prism.
- the Microsoft identity client ID is inherited from Prism.
- the CurseForge API key is explicitly documented upstream as Prism-specific and must be replaced for derivative projects.

Do not ship QQPrisma builds with Prism's registered Microsoft or CurseForge application credentials. A valid QQPrisma registration and terms review are prerequisites for enabling the corresponding integrations. Do not invent credentials or place secrets in source.

### 3.3 User-visible metadata

Files confirmed:

- `program_info/org.prismlauncher.PrismLauncher.desktop.in`
- `program_info/org.prismlauncher.PrismLauncher.metainfo.xml.in`
- `program_info/README.md`

The desktop template inherits the configured display name but retains Prism-specific URL scheme text. The AppStream template contains Prism product name, developer ID/name, Prism screenshots, Prism URLs, and upstream product description. The README still calls the directory Prism Launcher program info.

### 3.4 Resource and packaging identity

The `program_info/` directory contains Prism-named SVG, PNG, ICO, ICNS, icon bundle, resource collection, Windows resource, manifest, man-page and installer templates. Renaming generated filenames must be coordinated with the CMake variables and packaging scripts; do not rename files in isolation.

The resource collection template `program_info/prismlauncher.qrc.in` uses the configured AppID for the SVG resource.

### 3.5 Existing feature code

The application source includes Prism Core mechanisms for instance management, Java runtime handling, authentication, downloads, mod platforms, updates, archives, settings and UI. Preserve these mechanisms unless a specific defect or architectural conflict is demonstrated. Do not fork duplicate managers merely to rebrand them.

## 4. Adaptation plan and order

### Phase A — identity contract (P0)

1. Confirm official QQPrisma homepage/domain, support contact, community links and translation destination.
2. Select a stable reverse-DNS AppID after domain/namespace ownership is clear.
3. Set the QQPrisma common/display name, binary name and environment prefix centrally.
4. Keep copyright and third-party attribution intact; add QQPrisma contributor attribution only for original QQPrisma changes.
5. Define a product-owned URL scheme and test OS registration before removing compatibility handling.

### Phase B — credentials and service endpoints (P0)

1. Register a QQPrisma Microsoft identity application and configure redirect URIs.
2. Obtain a derivative-project CurseForge API key under the current API terms.
3. Decide whether Imgur integration is retained; if retained, use an appropriately registered client ID.
4. Replace Prism updater, metadata, bug tracker, docs and community endpoints only after QQPrisma equivalents exist.
5. Never reuse Prism-owned application credentials or silently point QQPrisma users at Prism infrastructure.

### Phase C — metadata and assets (P1)

1. Replace AppStream/desktop text and screenshots with QQPrisma-owned material.
2. Create original QQPrisma icon assets in the agreed burgundy/plum/cherry/graphite identity.
3. Update generated resource, installer and packaging names as one coordinated change.
4. Review all licenses for inherited icon assets before retaining, modifying or replacing them.
5. Keep GPL and other required notices and preserve source attribution.

### Phase D — verification (P0/P1)

1. Search generated packages and source for remaining user-facing Prism product branding.
2. Verify that retained Prism references are only attribution, technical provenance, upstream compatibility, or license notices.
3. Build on supported Windows/Linux/macOS CI runners where available.
4. Verify AppID, executable, desktop registration, protocol handlers, update channel, metadata and authentication redirects.
5. Review the final diff independently before opening a PR against `develop`.

## 5. Decisions and blockers

The following values are not confirmed and must not be fabricated:

- Official QQPrisma website/domain.
- Reverse-DNS application identifier namespace.
- QQPrisma support, bug-tracker, community, and translation URLs.
- Microsoft identity app registration and redirect configuration.
- CurseForge derivative API key.
- Whether Imgur upload integration is retained.
- Final QQPrisma logo/icon artwork and its source/license record.

Until these are supplied or officially created, use no fake endpoints or credentials. The product name and executable/environment labels can be prepared independently, but a complete packaging rebrand must wait for the identity contract.

## 6. Scope exclusions

- No changes to `develop`, production, PR #1, PR #2 or PR #3.
- No Bedrock implementation.
- No replacement of Prism Core instance/auth/download/update mechanisms.
- No copying of closed-source client code or unverified source archives.
- No claims of a successful build, malware scan, or independent QA from source inspection alone.

## 7. Checkpoint status

- Repository identity and base commit verified.
- Primary branding configuration files inspected.
- Inherited Prism credentials and service endpoints identified.
- Dedicated branch created from the verified `develop` commit.
- This document is an inventory/checkpoint only; no application code or assets were changed.
- Build/tests were not run because no build environment was provisioned in this session.

**Next task:** obtain the unresolved QQPrisma identity decisions, then implement the central identity and metadata rebrand in a separate, reviewable change set.

## 8. License and CI findings from follow-up inspection

### 8.1 License boundaries

- Root `LICENSE` contains GNU GPL version 3. This governs the project code under the repository's stated licensing, subject to file-specific notices and exceptions.
- `program_info/LICENSE` explicitly states that it applies only to logos and branding in that directory and identifies CC BY-SA 4.0. Modified or derivative branding assets from this directory must be handled under the applicable attribution/share-alike requirements; do not assume the code license replaces this asset license.
- The tree contains 216 paths under `launcher/resources/multimc/`, including legacy MultiMC UI icons. No dedicated license file was identified in that directory by the repository tree scan. Their precise provenance and license coverage remain unverified. Do not treat the `program_info/LICENSE` as covering these files and do not replace or redistribute them as original QQPrisma artwork without a separate rights review.
- The `libraries/libnbtplusplus` submodule points to the PrismLauncher organization; `cmake/vcpkg` points to Microsoft's vcpkg repository. Their pinned commits and individual license inventories must be included in the dependency/SBOM pass.

### 8.2 CI clarification

The repository does contain workflow definitions, including `.github/workflows/build.yml`. The Build workflow is configured for pull requests and includes configure, build and CTest stages across Linux, Windows and macOS runners. However, the Actions API returned zero workflow runs at the time of this audit. Therefore:
- CI definitions exist;
- no executed run was available to verify;
- this branch has not been built or tested by CI yet.

## 9. Updated next actions

1. Confirm official identity values and required app registrations.
2. Perform a per-file rights review of `program_info/` and `launcher/resources/multimc/`.
3. Inspect the complete generated-name/resource dependency chain before changing file names.
4. Implement only the central product identity in a dedicated code change after blockers are resolved.
5. Open a PR only when the implementation and its verification evidence are ready.
