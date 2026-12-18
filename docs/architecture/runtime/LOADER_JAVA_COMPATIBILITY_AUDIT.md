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

## Upstream provider metadata snapshot (2026-12-18)

Inspected the generated upstream Prism metadata in the public `PrismLauncher/meta-launcher` repository, which is the metadata layout consumed by the Prism-style component pipeline.

### Current representative component profiles

| Provider component | Selected profile | Minecraft requirement | Java compatibility fields |
|---|---|---|---|
| Forge | `net.minecraftforge/68.0.0.json` | `26.4.1` | No `compatibleJavaMajors`, `compatibleJavaName`, or `javaVersion` |
| NeoForge | `net.neoforged/26.4.1.3-beta.json` | `26.4.1` | No such fields |
| Fabric Loader | `net.fabricmc.fabric-loader/0.20.1.json` | Requires `net.fabricmc.intermediary` | No such fields |
| Quilt Loader | `org.quiltmc.quilt-loader/0.31.0-beta.6.json` | Requires `net.fabricmc.intermediary` | No such fields |

The same absence was checked for representative Forge and NeoForge profiles targeting older supported game versions:

| Provider | Loader profile | Minecraft version | Java compatibility fields |
|---|---|---|---|
| Forge | `52.1.21` | `1.21.1` | Absent |
| Forge | `47.4.29` | `1.20.1` | Absent |
| NeoForge | `21.1.268` | `1.21.1` | Absent |
| NeoForge | `47.1.106` | `1.20.1` | Absent |

For comparison, the corresponding Minecraft component profiles do carry the Java requirements:
- `net.minecraft/1.21.1.json`: `compatibleJavaMajors: [21]`, `compatibleJavaName: java-runtime-delta`.
- `net.minecraft/1.20.1.json`: `compatibleJavaMajors: [17]`, `compatibleJavaName: java-runtime-gamma`.

### Snapshot provenance

All profile files below were fetched from the default branch of `PrismLauncher/meta-launcher`; the values are Git blob SHAs returned by GitHub.

| Path | Blob SHA |
|---|---|
| `net.minecraftforge/index.json` | `7c0754cd4c6055469db973c65a117c569b94dc68` |
| `net.neoforged/index.json` | `9fd9cc1d78e20e9dab72763b8632fe1705939d22` |
| `net.fabricmc.fabric-loader/index.json` | `d71fab52f092b29086586558b15850922edab9de` |
| `org.quiltmc.quilt-loader/index.json` | `ff7bd60cfbbe7a278c07109e7b490817e1206034` |
| `net.minecraftforge/68.0.0.json` | `c26c43ae9861c7bc3261d010ef80965978e160e3` |
| `net.neoforged/26.4.1.3-beta.json` | `7fa6cfccf0895ff5697ff3b1241e0304d231e1c8` |
| `net.fabricmc.fabric-loader/0.20.1.json` | `4c947a672ff406d45fb67980cc90e382e9b81979` |
| `org.quiltmc.quilt-loader/0.31.0-beta.6.json` | `3b4305a2080ce29fdc896852ddcd9a2bd2e92ae0` |
| `net.minecraftforge/52.1.21.json` | `325a1e55d0d325dc2d192152e3e1fb074dc44f21` |
| `net.minecraftforge/47.4.29.json` | `5edc3bd7a392563fb95983dbc2db24a8e3db1eea` |
| `net.neoforged/21.1.268.json` | `294a8da1f29d0099613e7f57d9ac403fc08125da` |
| `net.neoforged/47.1.106.json` | `a2d48d2d35b26fc1b358544e7ea875da77368b3f` |
| `net.minecraft/1.21.1.json` | `c472a63ef80277fe487ec3bb50d8ee302184d586` |
| `net.minecraft/1.20.1.json` | `dd6d219631a093055f2ac23555d806ec0d10091f` |

## Finding

**Potential compatibility aggregation ambiguity; not a confirmed current upstream loader defect.**

The component patch format supports Java compatibility metadata, including for non-Minecraft components. The launch profile currently combines multiple `compatibleJavaMajors` lists by concatenation. If two active component patches express disjoint requirements, the resulting list is their union, not their intersection.

However, the provider snapshot now inspected does **not** show Forge, NeoForge, Fabric Loader or Quilt Loader declaring `compatibleJavaMajors`, `compatibleJavaName`, or a `javaVersion` field in the representative current profiles. The inspected older Forge/NeoForge profiles show the same absence. The Java requirement is supplied by the Minecraft component in the checked cases.

This evidence removes the original assumption that current official loader metadata is known to publish competing Java constraints. It does not prove that no historical version, alternate metadata server, third-party component, or future provider release can publish them. No disjoint Java-major lists were observed in the inspected official snapshots.

**Conclusion:** do not change append semantics based on this audit. There is no evidence in the checked official provider payloads that justifies switching to intersection, union normalization, or priority override. Treat third-party component declarations as a separate contract question.

## Additional observations

- `ModLoaderType` registers NeoForge, Forge, Fabric and Quilt as metadata-backed components.
- `InstallLoaderDialog` selects component versions constrained by Minecraft parent version and loader minimum game version; it does not perform a separate Java runtime compatibility check.
- Loader component patches are loaded through the common component/profile pipeline, so Java fields in those patches would flow into the launch profile if present.
- Existing `MojangVersionFormat_test.cpp` exercises JSON round-trip behavior using legacy 1.9 fixtures. Those fixtures do not contain `compatibleJavaMajors` or `compatibleJavaName`.
- No dedicated test was found for merging Java compatibility constraints from multiple active component patches.

## Validation performed

- Fetched and inspected the Runtime source paths listed above from `develop`.
- Confirmed the component-to-launch-profile application path and append behavior.
- Confirmed the loader installer UI itself does not run a Java compatibility check.
- Fetched the four official component indexes and selected component profiles from `PrismLauncher/meta-launcher`.
- Scanned the selected profile contents for `compatibleJavaMajors`, `compatibleJavaName`, and `javaVersion`; none were present in the inspected loader profiles.
- Compared representative Forge/NeoForge 1.20.1 and 1.21.1 profiles with the corresponding Minecraft component Java fields.
- No build, CTest, live runtime launch test, or custom metadata-server test was run.

## Risks and limitations

- This is a finite snapshot, not an exhaustive scan of every historical loader version or every possible metadata server.
- Third-party component patches can still contribute Java compatibility fields and trigger the append-semantics ambiguity.
- No policy change is justified until a concrete provider payload with multiple Java constraints and the intended aggregation contract are established.

## Next action

Keep this audit documentation-only and unmerged. If a third-party provider or custom metadata server is added to QQPrisma's supported scope, capture its exact version profiles and define the compatibility aggregation contract before changing runtime behavior.
