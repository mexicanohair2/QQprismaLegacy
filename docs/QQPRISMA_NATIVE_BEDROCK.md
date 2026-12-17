# QQprisma — Native Bedrock integration

Status: architecture checkpoint / implementation pending Windows runtime verification.

## Product decision

QQprisma will provide one launcher interface with two edition choices:

- **Java Edition** — managed by the existing Prism-derived instance system.
- **Bedrock Edition** — launch the user's already-installed official Minecraft for Windows installation.

This is a QQprisma-owned integration. Do not embed, vendor, or depend on LeviLauncher, BedrockLauncher, or another third-party launcher for this first implementation.

## Scope for the first Bedrock milestone

1. Detect whether the official Minecraft for Windows app is registered and available to the current Windows user.
2. Report a clear state: installed, not installed, or detection/activation error.
3. Launch the installed app through a supported Windows app-activation mechanism (for example, its registered AppsFolder/AUMID activation), not by guessing an executable path.
4. Keep the Bedrock entry separate from Java instances. Do not treat Bedrock as a Java instance and do not pass it through Java, Forge, Fabric, NeoForge, or Quilt launch code.
5. If Bedrock is absent, show a helpful message and direct the user to the official Microsoft Store/Xbox installation route. Do not download game packages, request Microsoft credentials, or bypass Store licensing.
6. Keep Java as the default/unchanged path when no edition choice has been made.

## Proposed internal boundary

Create a small platform-specific service behind a platform-neutral interface. Suggested responsibilities:

- `BedrockAvailability`: Installed, NotInstalled, Unknown.
- `BedrockLaunchResult`: Started, NotInstalled, ActivationFailed, UnsupportedPlatform.
- `BedrockLauncherService`: detect availability and request launch.
- Windows implementation: query the current user's registered app/package information and activate the registered app using documented Windows APIs.
- Non-Windows implementation: return UnsupportedPlatform until a separately designed supported path exists.

The UI must depend on the interface, not on Windows registry/package details.

## Windows implementation constraints

- Verify the actual package identity and application user model ID (AUMID) on a real Windows installation; do not assume one fixed package family name across Store/Xbox builds.
- Prefer documented package enumeration / app activation APIs. If a shell activation route is used, validate it against the installed package and handle failure.
- Never assume that `Minecraft.exe` is directly executable with `CreateProcess`; Store-packaged apps may require app activation.
- Do not inspect or modify protected game package files.
- Do not alter Microsoft account state, tokens, entitlements, or licensing.
- Launch the app for the currently logged-in Windows user only.

## User experience

The edition selector should show two distinct choices:

- Java Edition — existing QQprisma / Prism instance workflow.
- Bedrock Edition — launch installed Minecraft for Windows.

For Bedrock, show installation status and a Launch action. If not installed, show a neutral installation notice with an official Store route. Do not display Java instance controls (loader, Java arguments, mod loader selection) for Bedrock.

## Profile and data safety

QQprisma may keep its own UI preferences per QQprisma user profile, but must not claim to isolate Bedrock worlds or saves unless the platform's actual storage/account model supports it. The first milestone must not move, rename, delete, or rewrite Bedrock user data.

## Acceptance checks for implementation

- [ ] Existing Java launch flow remains unchanged.
- [ ] Bedrock is not represented as a Java instance.
- [ ] Detection distinguishes absent installation from an activation/API error.
- [ ] Launch uses supported Windows app activation and is verified on the target PC.
- [ ] Missing installation produces guidance only; no automatic download.
- [ ] No Microsoft credentials, tokens, or licensing data are collected or modified.
- [ ] No Bedrock files or user saves are modified.
- [ ] Build and relevant tests pass on Windows.
- [ ] Unsupported platforms fail clearly without breaking Java functionality.

## Next implementation session

1. Inspect the existing application entry points and Qt service patterns before adding code.
2. Identify the installed Minecraft for Windows package/AUMID on the target PC.
3. Implement the platform-neutral service contract and Windows activation adapter.
4. Add focused tests for detection states and activation error handling.
5. Integrate the edition selector only after the service can be tested independently.

This document is an architecture checkpoint, not a claim that Bedrock detection or launching is already implemented or tested.
