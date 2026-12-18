# QQPrisma Runtime Loader Java Compatibility Audit

**Date:** 2026-12-18
**Repository:** mexicanohair2/QQprisma
**Base branch:** develop
**Base SHA:** ca9f06ffbd768a261913b4b8791a84550c901584
**Feature branch:** runtime/loader-java-compatibility-audit-20261218
**Status:** needs_review

## Scope

Read-only audit of how Java compatibility requirements from Minecraft and installed loader components reach the launch-time Java selector. No runtime policy or shared API was changed.

## Confirmed source flow

1. `OneSixVersionFormat::versionFileFromJson()` parses component patch files through the common version-file parser.
2. `VersionFile::applyTo()` applies `compatibleJavaMajors` and `compatibleJavaName` to the launch profile for every component patch.
3. `PackProfile::getProfile()` iterates the component list and calls `applyTo()` on each component's version file.
4. `LaunchProfile::applyCompatibleJavaMajors()` appends every incoming list to `m_compatibleJavaMajors`; it does not intersect or otherwise reconcile multiple component constraints.
5. `AutoInstallJava::executeTask()` uses the resulting list to search pinned Java paths, detected installations and Mojang-managed Java downloads.

Relevant source paths:
- `launcher/minecraft/OneSixVersionFormat.cpp`
- `launcher/minecraft/VersionFile.cpp`
- `launcher/minecraft/PackProfile.cpp`
- `launcher/minecraft/LaunchProfile.cpp`
- `launcher/minecraft/launch/AutoInstallJava.cpp`
- `launcher/minecraft/ModLoaderType.cpp`
- `launcher/ui/dialogs/InstallLoaderDialog.cpp`

## Finding

**Potential compatibility aggregation ambiguity; not yet a confirmed runtime defect.**

The component patch format supports Java compatibility metadata, including for non-Minecraft components. The launch profile currently combines multiple `compatibleJavaMajors` lists by concatenation. If two active component patches express disjoint requirements, the resulting list is their union, not their intersection. The selector may therefore consider a Java major permitted by one component even if another component excludes it.

The code audit did not establish that the currently configured Forge, NeoForge, Fabric, or Quilt metadata providers actually publish these fields, nor did it establish the intended contract for multiple component patches. No external metadata snapshot was available in this repository checkout. Therefore this finding is recorded as a contract question, not as proof that any specific loader currently launches with an incompatible Java runtime.

## Additional observations

- `ModLoaderType` registers NeoForge, Forge, Fabric and Quilt as metadata-backed components.
- `InstallLoaderDialog` selects component versions constrained by Minecraft parent version and loader minimum game version; it does not perform a separate Java runtime compatibility check.
- Loader component patches are loaded through the common component/profile pipeline, so Java fields in those patches would flow into the launch profile.
- Existing `MojangVersionFormat_test.cpp` exercises JSON round-trip behavior using legacy 1.9 fixtures. Those fixtures do not contain `compatibleJavaMajors` or `compatibleJavaName`.
- No dedicated test was found for merging Java compatibility constraints from multiple active component patches.

## Recommended next verification

1. Obtain representative current version metadata for supported loader providers (Forge, NeoForge, Fabric, Quilt) and inspect whether their patch payloads set Java compatibility fields.
2. Establish the upstream metadata contract: whether multiple values represent alternatives, cumulative constraints, or a priority override.
3. Add focused tests for component ordering and multiple Java requirement declarations only after the intended semantics are confirmed.
4. Do not replace append with intersection, union normalization, or priority semantics until that contract is approved.

## Validation performed

- Fetched the listed source files from `develop` and inspected the relevant call paths.
- Confirmed the component-to-launch-profile application path and append behavior.
- Confirmed the loader installer UI itself does not run a Java compatibility check.
- Confirmed existing Mojang version format tests use fixtures without Java compatibility fields.
- No build, CTest, live metadata integration test, or Minecraft launch test was run.

## Next action

Review the metadata contract and inspect representative provider payloads. Keep this audit documentation-only and unmerged until the semantics are agreed.
