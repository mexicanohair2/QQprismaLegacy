# QQPrisma — Hybrid Product Reference Direction

**Date:** 2026-12-18  
**Repository:** mexicanohair2/QQprisma  
**Base:** develop  
**Product target:** Windows first; Minecraft Java Edition  
**Status:** product direction / requirements baseline; not an implementation claim.

## 1. Product principle

QQPrisma is a distinct launcher, not a reskin or a direct clone of any reference product. Reuse Prism Core where appropriate, preserve its working runtime foundations, and implement QQ-owned modules behind clear contracts. Reference products provide examples of user experience or feature behavior; they do not authorize copying protected assets, branding, source code, or proprietary services.

## 2. Reference map

| Reference | Adopted direction | Boundary |
|---|---|---|
| Prism Launcher | Primary usability benchmark: clear workflows, predictable instance management, low-friction setup and reliable everyday operation. | Preserve useful Prism Core behavior; do not rewrite stable runtime code for cosmetic reasons. |
| Modrinth | Initial information architecture and content-discovery interaction model while QQPrisma's own interface is being developed. | Use as a temporary UX reference, not as a permanent visual clone. Respect Modrinth branding and API terms. |
| Lunar Client | Visual quality benchmark: polished composition, coherent styling, considered motion and presentation. | Translate the quality bar into QQPrisma's own identity and Qt implementation. |
| Millida | Wardrobe feature reference: browsing, selecting, previewing, equipping and managing cosmetic/outfit items. | Exact feature parity and data model require a separate behavior audit; no copying of assets or service implementation. |
| 16Launcher | Additional benchmark for visual polish and interface usability, alongside its separately researched functional ideas. | Evaluate each feature and visual pattern independently; official marketing claims are not proof of implementation quality. |
| Badlion Client | Mod-management reference: discover, organize, enable/disable, configure and maintain client-side mods. | QQPrisma needs its own mod catalogue, compatibility model, permission boundaries and safe change/rollback flow. |
| Dawn | Initial application-window geometry benchmark: overall window height, width and proportions. | Exact target dimensions are intentionally unset until the precise Dawn product/version and target screenshot or source are identified and measured. Do not guess pixel values. |

## 3. Initial hybrid experience

The first hybrid milestone should prioritize:
1. Prism-level clarity and dependable launcher workflows.
2. A Modrinth-informed content/instance information architecture as a temporary starting point.
3. A stable initial window frame whose width, height, minimum size and scaling behavior are documented from the verified Dawn reference.
4. A foundation for a QQ-owned wardrobe module inspired by Millida's user-facing workflow.
5. A foundation for a QQ-owned mod-management module informed by Badlion's capabilities.
6. A polished but distinct visual language informed by Lunar and 16Launcher.

The initial milestone must not present unfinished modules as functional. If a module is not implemented, its state must be explicit and it must not expose inert controls as completed features.

## 4. Window geometry acceptance criteria

Before choosing numeric dimensions, identify the exact Dawn reference. Then record:
- reference product/version and source URL;
- reference screenshot dimensions and application-window bounds;
- measured initial width and height in logical pixels;
- minimum supported width and height;
- title-bar and client-area distinction;
- behavior at 100%, 125%, 150% and 200% display scaling;
- behavior on a smaller supported display and maximized state.

Do not hard-code screenshot pixel dimensions as logical Qt dimensions without accounting for DPI scaling. Keep window geometry configurable and testable.

## 5. Architecture and implementation boundaries

- Keep the existing C++/Qt/CMake and Prism Core stack.
- Runtime/instance lifecycle remains a single canonical subsystem.
- Mod management belongs to the Content & Lifecycle domain; do not duplicate Java, account, version or launch managers.
- Wardrobe/cosmetics must be a separate domain with explicit ownership of item metadata, preview/equip state and persistence. It must not be coupled to Minecraft authentication secrets.
- UI may consume domain APIs but must not own filesystem mutation or provider authentication logic.
- All downloads require source validation and integrity checks where available.
- Destructive or broad changes require a preview, confirmation and recoverable rollback.
- No automatic execution of scripts from downloaded content; no automatic upload of logs or personal data.

## 6. Phasing

### Hybrid foundation
- Preserve and validate Prism runtime/instance workflows.
- Establish initial window geometry from the verified Dawn reference.
- Define navigation/content structure using Modrinth as a temporary UX reference.
- Define API contracts for mod management and wardrobe without pretending the modules are complete.

### Functional integration
- Implement mod discovery and safe lifecycle operations.
- Implement wardrobe catalogue, preview and equip flows after source/asset/licensing review.
- Add conflict/dependency analysis, rollback and persistence.
- Integrate the distinct QQ visual identity without changing runtime behavior.

### Own interface
- Replace temporary Modrinth-informed information architecture with QQPrisma's own interaction design.
- Retain the proven usability principles, not copied layouts or assets.
- Verify keyboard navigation, accessibility, DPI scaling, responsiveness and performance.

## 7. Acceptance and verification

A hybrid milestone is not complete until:
- existing instance creation, import, Java selection and launch workflows still work;
- mod operations are backed by real services and tests;
- wardrobe actions persist correctly and are isolated from account secrets;
- window geometry is verified against the identified Dawn reference and tested at multiple DPI scales;
- no placeholder control is represented as implemented;
- Windows build and CTest evidence are attached to the relevant implementation PR.

This document records product direction only. It does not claim that a hybrid application build, wardrobe, mod manager, or UI redesign has already been implemented.
