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

## Verified source-code reconnaissance — 2026-12-18

The following source map was checked against `feature/qqprisma-native-bedrock`. These are existing Prism code paths; no implementation files have been changed yet.

| Concern | Existing source | Verified responsibility |
|---|---|---|
| Main window | `launcher/ui/MainWindow.h/.cpp` | Owns the central instance view, selected Java instance, toolbars, actions, selection state, and launch actions. |
| Main-window layout | `launcher/ui/MainWindow.ui` | Declares the central widget and `horizontalLayout`, plus the main, news, and instance toolbars. |
| Java instance model | `launcher/InstanceList.h/.cpp` | A `QAbstractListModel` storing `MinecraftInstance` objects; it is not a suitable container for Bedrock installations. |
| Instance filtering/sorting | `launcher/ui/instanceview/InstanceProxyModel.h/.cpp` | Sorts and filters rows by Java instance properties, including Minecraft version and mod loaders. |
| Instance presentation | `launcher/ui/instanceview/InstanceView.h/.cpp` | Custom item view with grouped layout, selection, drag/drop, and group-collapse behavior. |
| Instance drawing | `launcher/ui/instanceview/InstanceDelegate.h/.cpp` | Draws entries by reading `BaseInstance` data and instance-specific roles. |
| Application services | `launcher/Application.h/.cpp` | Exposes `InstanceList`, settings, accounts, and the Java `launch(MinecraftInstance*)` entry point. |
| Desktop/OS integration | `launcher/DesktopServices.h/.cpp` | Existing platform wrapper; Windows declarations already include Win32/WinRT headers. |
| Build registration | `launcher/CMakeLists.txt` | Separates core, Java, launcher/UI and platform-specific source lists. New Bedrock files must be registered in the correct source list. |

### Verified Java interaction path

- `MainWindow` constructs `InstanceView`, connects it to `InstanceProxyModel`, and uses `APPLICATION->instances()` as the source model.
- Selecting a row resolves its ID back to `MinecraftInstance` and stores it in `m_selectedInstance`.
- Double-click activation calls `APPLICATION->launch(inst)`.
- The toolbar Launch action calls `APPLICATION->launch(m_selectedInstance)`.
- These paths are Java-specific and must remain intact.

### Architectural consequences

1. Do not add Bedrock objects to `InstanceList`: its storage, roles, proxy model and delegate assume Minecraft/Java instance types.
2. Do not route Bedrock through `Application::launch(MinecraftInstance*)`.
3. Keep the current Java view/model/selection path intact. Add a separate Bedrock model/service and a separate Bedrock selection state.
4. The current `InstanceView`, `InstanceProxyModel` and `InstanceDelegate` are not drop-in generic widgets: their implementation reads instance-specific types and roles. Reuse their visual conventions first; only extract shared presentation primitives if a narrow, tested refactor is justified.
5. A main-window edition switch must explicitly gate Java-only toolbar actions and must not let stale Java selection state trigger a Bedrock action.
6. The current central layout is a plain horizontal layout containing the Java view. A stacked central content host (or equivalent controlled container) is a plausible integration point, but its final shape should be chosen after inspecting all layout/state restore behavior.

### Immediate implementation sequence

1. Define and test the platform-neutral Bedrock service/result contract without changing Java classes.
2. Implement Windows detection and app activation behind that contract; verify package/AUMID discovery on a real Windows machine before hard-coding assumptions.
3. Add a dedicated Bedrock presentation model/view with honest Installed / NotInstalled / Unknown states.
4. Integrate edition navigation into `MainWindow` while preserving the existing Java model, Java selected-instance state, and launch route.
5. Add regression tests for Java selection/launch routing and Bedrock detection/activation error handling.
6. Run the full project build and tests on Windows; use CI for other available build targets.

### Verification limits at this checkpoint

- Repository comparison confirmed the Bedrock branch was 1 commit ahead of `develop`, 0 behind, and that its only difference at the start of this reconnaissance was the architecture document.
- No Bedrock implementation source files were present in that branch delta.
- No open Bedrock pull request was found.
- The connected GitHub integration did not return push workflow runs or combined status entries for the checked `develop` commit. This is not evidence that the branch has passed CI.
- Source files were inspected remotely. No local Qt build, unit tests, Windows package detection, or real Bedrock launch was run.
- The exact Windows package identity/AUMID remains a target-machine verification item.

This reconnaissance section records verified code structure, not a claim of implemented functionality.


## Implementation checkpoint — platform-neutral service contract

Implemented on 2026-12-18 in the dedicated Bedrock feature branch.

### Files added

- `launcher/bedrock/BedrockLauncherService.h`
  - Platform-neutral `BedrockLauncherService` interface.
  - Detection states: `Installed`, `NotInstalled`, `Unknown`.
  - Launch outcomes: `Started`, `NotInstalled`, `ActivationFailed`, `UnsupportedPlatform`.
  - Both result structures carry a diagnostic string without requiring UI code to inspect platform APIs.
  - No Win32, WinRT, registry, package identity, or Java instance dependencies.

- `tests/BedrockLauncherService_test.cpp`
  - Fake implementation verifies that every declared detection and launch state can pass through the service boundary.
  - Verifies diagnostic preservation for unknown detection and activation failure.

### Build registration

- Added the service header to `CORE_SOURCES` in `launcher/CMakeLists.txt`.
- Added the focused test to `TEST_SOURCES` in `tests/CMakeLists.txt`.

### Verification status

- GitHub file reads confirmed all four implementation/build files and the test source are present on this branch.
- The branch compare against `develop` confirms the expected file delta.
- No GitHub Actions workflow runs were returned for the branch at verification time.
- No local CMake configure/build or Qt test execution was available in this session. The new test is registered but remains unexecuted.
- Independent QA status: `needs_review`.

### Next task

Implement the Windows adapter behind this contract. Before writing activation code, verify the target Windows SDK/API choices and determine the installed Minecraft for Windows package identity/AUMID on an actual target machine. Do not hard-code an assumed package identity. Until Windows runtime access is available, keep package detection/activation as an explicitly unverified task.


## Windows activation API research — 2026-12-18

Official Microsoft documentation reviewed before implementing the Windows adapter:

- `PackageManager.FindPackagesForUser("")` enumerates packages for the current user when the user SID argument is empty. The API documents a `packageQuery` capability requirement. This must be validated for QQPrisma's actual desktop packaging/runtime context before relying on it.
- `AppListEntry` exposes `DisplayInfo`, `AppUserModelId`, and `LaunchAsync()`. The AUMID is supplied by the registered app entry rather than assembled from an assumed constant.
- `IApplicationActivationManager::ActivateApplication` activates a Windows Store app by its AUMID in the current session. It is a documented alternative if the WinRT app-entry activation path is unsuitable.

References:
- https://learn.microsoft.com/en-us/uwp/api/windows.management.deployment.packagemanager.findpackagesforuser
- https://learn.microsoft.com/en-us/uwp/api/windows.applicationmodel.core.applistentry
- https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nf-shobjidl_core-iapplicationactivationmanager-activateapplication

No activation mechanism has been selected or implemented yet. Package enumeration permissions, the real Minecraft for Windows package identity, its app entry/AUMID, and launch behavior still require verification on the target Windows installation. Do not select an app based only on a guessed package name or a localized display label.

### Review handoff

- Draft PR: https://github.com/mexicanohair2/QQprisma/pull/1
- Base: `develop`
- Head: `feature/qqprisma-native-bedrock`
- PR is open and unmerged.
- Independent QA remains `needs_review`; no workflow run or combined status was returned after opening the draft PR.


## Windows deployment constraint — 2026-12-18

A follow-up inspection of `.github/actions/package/windows/action.yml` confirms that the current Windows delivery pipeline produces:
- a regular installed package using NSIS (`makensis`);
- a portable package assembled from the installed files.

No MSIX packaging step was found in the inspected Windows packaging action.

This changes the API assessment:

- Microsoft documents `PackageManager.FindPackagesForUser` as requiring the `packageQuery` app capability.
- Because QQPrisma's inspected Windows distribution is currently NSIS/portable rather than MSIX, do not assume that this capability can be declared or used by the ordinary desktop build.
- Therefore `FindPackagesForUser` is not accepted as the implementation choice until its availability and permission behavior are demonstrated in the actual deployment context.
- `AppListEntry` exposes the registered app's AUMID and `LaunchAsync()`, but the discovery route to a matching entry from this unpackaged desktop application still needs to be established.
- The adapter must not fall back to a guessed AUMID, arbitrary executable path, or a display-name-only match.

### Updated blocker

Windows adapter implementation is blocked pending a supported discovery mechanism compatible with the existing NSIS/portable desktop deployment and validation on a target Windows installation. The platform-neutral service contract remains usable and unchanged.

References:
- Windows packaging implementation: `.github/actions/package/windows/action.yml`
- Microsoft `FindPackagesForUser`: https://learn.microsoft.com/en-us/uwp/api/windows.management.deployment.packagemanager.findpackagesforuser
- Microsoft `AppListEntry`: https://learn.microsoft.com/en-us/uwp/api/windows.applicationmodel.core.applistentry
