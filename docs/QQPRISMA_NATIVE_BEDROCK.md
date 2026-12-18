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

### Verification limits at the reconnaissance baseline

At the time this source-code reconnaissance was first written, the service implementation had not yet been added. That historical baseline is superseded by the implementation checkpoint below. The current branch/PR/CI state is recorded in the latest session checkpoint at the end of this document.

The source map above records verified code structure, not a claim that the Windows adapter or edition UI is implemented. No local Qt build, Windows package detection, or real Bedrock launch was performed during that reconnaissance.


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


## Windows deployment and discovery research — 2026-12-18

### Verified deployment model

A fresh read of `.github/actions/package/windows/action.yml` confirms that the current Windows delivery action:
- installs the regular application files with CMake;
- creates a portable package by copying the installed files and installing the portable component;
- creates the installer with NSIS (`makensis`).

No MSIX packaging step appears in this action. Do not assume the desktop executable has package identity or can declare the `packageQuery` capability.

### Candidate: Shell AppsFolder enumeration

Microsoft's current AUMID guidance documents a way to enumerate Start-menu applications through the Shell AppsFolder namespace. Its PowerShell example uses the Shell automation object, opens the AppsFolder namespace with the documented parsing name `shell:::{4234d49b-0245-4df3-b780-3893943456e1}`, enumerates its items, and reads each item's `Path` as the AUMID. The same guidance explains that AUMIDs identify installed applications independently of their installation path and display name.

The underlying Shell namespace also exposes documented native enumeration primitives:
- `IShellFolder::EnumObjects` returns an `IEnumIDList` enumerator.
- `IEnumIDList` exposes item PIDLs.
- `SHGetPropertyStoreFromIDList` can retrieve an item's property store from a PIDL.
- `System.AppUserModel.ID` is the documented AUMID property.

This makes Shell AppsFolder a credible discovery candidate for an unpackaged desktop app, without requiring `PackageManager.FindPackagesForUser`. However, the documentation reviewed so far does not prove that the exact native PIDL/property-store route returns the same AUMID for Minecraft for Windows on every supported Windows configuration. The Microsoft PowerShell example is evidence for the AppsFolder discovery concept, not a substitute for testing the native implementation.

### Decision and remaining proof

- Keep `PackageManager.FindPackagesForUser` rejected as the default path until `packageQuery` capability behavior is demonstrated in the real NSIS/portable runtime.
- Investigate a native Shell AppsFolder implementation or a carefully isolated Shell automation adapter. Do not add a dependency on Qt ActiveQt without first confirming that the project already builds and ships it on supported Windows toolchains.
- Read the AUMID from the registered Shell item; do not construct one from a package-family-name guess.
- Do not select Minecraft solely by a localized display label. Validate a stable identifier and handle zero, one, or multiple matches explicitly.
- Use `IApplicationActivationManager::ActivateApplication` only after discovery has produced the verified AUMID; activation failure must remain distinct from NotInstalled.
- Validate on a real Windows target with the official Store/Xbox Minecraft for Windows app both present and absent. This runtime validation has not been performed.

### Current blocker

The discovery candidate is now concrete enough to prototype, but the Windows adapter remains blocked on native COM implementation review and target-machine validation. No Windows adapter source has been written.

References:
- Microsoft AUMID discovery guidance: https://learn.microsoft.com/en-us/windows/configuration/find-the-application-user-model-id-of-an-installed-app
- Microsoft `IShellFolder`: https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nn-shobjidl_core-ishellfolder
- Microsoft `IShellFolder::EnumObjects`: https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nf-shobjidl_core-ishellfolder-enumobjects
- Microsoft `IEnumIDList`: https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nn-shobjidl_core-ienumidlist
- Microsoft `SHGetPropertyStoreFromIDList`: https://learn.microsoft.com/en-us/windows/desktop/api/Shobjidl_core/nf-shobjidl_core-shgetpropertystorefromidlist
- Microsoft `System.AppUserModel.ID`: https://learn.microsoft.com/en-us/windows/desktop/properties/props-system-appusermodel-id
- Microsoft `IApplicationActivationManager::ActivateApplication`: https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nf-shobjidl_core-iapplicationactivationmanager-activateapplication

## Latest GitHub restoration checkpoint — 2026-12-18

Repository: `mexicanohair2/QQPrisma` (fork of Prism Launcher).
Working branch: `feature/qqprisma-native-bedrock`.
Base branch: `develop`.

Verified remote state:
- `develop`: `ca9f06ffbd768a261913b4b8791a84550c901584`.
- Working branch HEAD at the initial restoration: `3dcd216e5dcef46a8f16e3631cf8340532dd8e96` (superseded by the latest checkpoint below).
- Compare at the initial restoration: 9 commits ahead, 0 behind; merge base equals `develop` (superseded by the latest checkpoint below).
- Delta at the initial restoration: `docs/QQPRISMA_NATIVE_BEDROCK.md`, `launcher/CMakeLists.txt`, `launcher/bedrock/BedrockLauncherService.h`, `tests/BedrockLauncherService_test.cpp`, and `tests/CMakeLists.txt` (the read-only Windows diagnostic script was added afterward).
- PR #1 is open, Draft, unmerged, and targets `develop`: https://github.com/mexicanohair2/QQPrisma/pull/1
- GitHub reports the PR as mergeable, but this is not a substitute for CI or independent review.
- No push workflow runs were returned for the current HEAD. Commit status is `pending` with zero status entries. No CI pass is claimed.
- PR review list and conversation comments are currently empty.
- `develop` has not been modified by this work.

Current implementation state:
- Platform-neutral service contract and focused Qt test are present and registered in CMake.
- The test has not been executed in this session.
- No Windows adapter, edition selector, or real Bedrock launch is implemented.
- Independent QA: `needs_review`.
- The local environment available to this session has no Windows runtime; Windows detection/activation cannot be validated here.

Next action:
1. Review the native Shell COM discovery route against the project's Windows toolchains and existing COM conventions.
2. If the code-level approach is sound, prepare a small isolated adapter prototype on the feature branch with no UI integration.
3. Require Windows runtime evidence before treating detection/launch as implemented.
4. Keep PR #1 Draft and do not merge without explicit approval.

## Follow-up Win32 package validation research — 2026-12-18

A second official Win32 API review found a useful validation step for an AUMID discovered through AppsFolder:

- `ParseApplicationUserModelId` splits a discovered AUMID into its package family name and package-relative application ID (PRAID).
- `GetPackagesByPackageFamily` queries packages with a specified package family name for the current user. Microsoft documents it as a desktop-app API in `appmodel.h`, linked from `Kernel32.lib`, with Windows 8 minimum support.
- Unlike the previously investigated WinRT `PackageManager.FindPackagesForUser` page, the reviewed Win32 API reference does not document a `packageQuery` capability requirement. Do not overstate this as proof of every runtime policy; verify it in the real NSIS/portable process.

This yields a more defensible candidate sequence:

1. Enumerate current-user Start-menu application entries through the documented Shell AppsFolder mechanism.
2. Read the AUMID from the registered Shell item (the Microsoft AUMID guide demonstrates the item `Path` value).
3. Parse that AUMID with `ParseApplicationUserModelId`; do not manually split or construct identity strings.
4. Validate that the returned package family is present for the current user with `GetPackagesByPackageFamily`.
5. Only then pass the exact discovered AUMID to `IApplicationActivationManager::ActivateApplication`.

The package query API is a validation step, not a discovery mechanism by itself: `GetPackagesByPackageFamily` requires a package family name as input. The AUMID discovery step remains necessary, and the exact Minecraft entry still needs stable-identity validation on a target machine.

### Existing project integration observations

- `launcher/DesktopServices.cpp` already uses `winrt::create_instance<IShellLink>(CLSID_ShellLink)` and `winrt::check_hresult` for a Windows Shell COM object.
- `launcher/DesktopServices.h` includes `shlobj.h` and `winrt/base.h`.
- `Launcher_logic` already links `WindowsApp`; its MinGW setup checks for C++/WinRT headers and can use the existing vcpkg C++/WinRT package path.
- No existing AppsFolder enumeration or `IApplicationActivationManager` implementation was found in the inspected DesktopServices sources.
- No Qt ActiveQt dependency is currently established by the inspected code. Do not introduce QAxObject solely for this feature.

This makes a native Shell/COM adapter consistent with the project's existing Windows integration style, but does not establish that it compiles or works until built and exercised on Windows.

References:
- Microsoft `ParseApplicationUserModelId`: https://learn.microsoft.com/en-us/windows/win32/api/appmodel/nf-appmodel-parseapplicationusermodelid
- Microsoft `GetPackagesByPackageFamily`: https://learn.microsoft.com/en-us/windows/win32/api/appmodel/nf-appmodel-getpackagesbypackagefamily
- Microsoft Package query API index: https://learn.microsoft.com/en-us/windows/win32/appxpkg/functions
- Microsoft AUMID discovery guidance: https://learn.microsoft.com/en-us/windows/configuration/find-the-application-user-model-id-of-an-installed-app
- Existing project COM precedent: `launcher/DesktopServices.cpp` and `launcher/DesktopServices.h`



## Diagnostic script checkpoint — 2026-12-18

Added `tools/bedrock/Inspect-MinecraftForWindows.ps1` on the feature branch.

Purpose and safety:
- Read-only inspection of the current user's Shell AppsFolder entries whose display names contain Minecraft.
- Prints each matching Shell item's `Path` as the candidate AUMID and parses its package-family portion for display only.
- Optionally cross-checks the family name against `Get-AppxPackage -Name '*Minecraft*'` for the current user; it does not use `-AllUsers`.
- Does not launch applications, modify package state, access game files, or change user data.
- It is a diagnostic aid only. Production code must use `ParseApplicationUserModelId` and check API return codes rather than parsing the AUMID string manually.
- The script has been read back from GitHub and statically inspected for its intended read-only behavior. It has not been executed in Windows PowerShell, so syntax/runtime validation remains outstanding.

Latest remote state after adding the script:
- Working branch HEAD: `8c4c99eea9ebe7ee550dcf6e7a6982e3379d2117`.
- `develop` remains `ca9f06ffbd768a261913b4b8791a84550c901584`.
- Compare: 12 commits ahead, 0 behind.
- Changed paths from `develop`: `docs/QQPRISMA_NATIVE_BEDROCK.md`, `launcher/CMakeLists.txt`, `launcher/bedrock/BedrockLauncherService.h`, `tests/BedrockLauncherService_test.cpp`, `tests/CMakeLists.txt`, and `tools/bedrock/Inspect-MinecraftForWindows.ps1`.
- PR #1 remains open, Draft, unmerged, and points to this HEAD.
- No push workflow runs were returned for this HEAD.
- No Windows runtime or PowerShell test was run.
- Independent QA remains `needs_review`.

Next action: run the diagnostic script on a Windows machine with Minecraft for Windows installed (and, if possible, on a machine without it), then use the observed AUMID/package-family evidence to finish the adapter design. Only the Minecraft-filtered output is needed.


## Session restoration — 2026-12-18 (latest verified)

This section supersedes any earlier "latest remote state" values above.

Repository identity:
- Project: QQPrisma native Bedrock integration in Prism Launcher.
- Repository: `mexicanohair2/QQPrisma`.
- Working branch: `feature/qqprisma-native-bedrock`.
- Base branch: `develop`.
- Scope: official Minecraft for Windows discovery and activation only; no third-party launchers, Store/Xbox/licensing bypass, package download, or arbitrary executable launch.

Verified GitHub state:
- Working branch HEAD: `ee2447da9c4a38948db80f5dc9eea206b297fa9b`.
- `develop` HEAD: `ca9f06ffbd768a261913b4b8791a84550c901584`.
- Compare: 13 commits ahead, 0 behind; merge base is `develop`.
- Six changed paths relative to `develop`: `docs/QQPRISMA_NATIVE_BEDROCK.md`, `launcher/CMakeLists.txt`, `launcher/bedrock/BedrockLauncherService.h`, `tests/BedrockLauncherService_test.cpp`, `tests/CMakeLists.txt`, and `tools/bedrock/Inspect-MinecraftForWindows.ps1`.
- PR #1: open, Draft, unmerged; head is this branch and base is `develop`. GitHub currently reports mergeable, which does not establish build/test success.
- The repository's `.github/workflows/build.yml` is configured for `pull_request`, but GitHub returned no workflow runs for this HEAD for either `pull_request` or `push`.
- Commit status is `pending` with zero status entries. No CI pass is claimed.
- The GitHub Actions workflow listing endpoint was rejected by the connected GitHub tool as an unsupported URL; the workflow file itself was read successfully.
- `develop` has not been changed.

Current work state:
- Platform-neutral Bedrock service interface and Qt test source are present and registered.
- Read-only AppsFolder diagnostic script is present and was fetched back successfully.
- Script has not been executed in PowerShell; CMake configure/build and Qt tests have not run.
- No Windows adapter, edition selector, or actual Bedrock activation is implemented.
- No task queue/coordinator or always-on worker infrastructure exists in this project checkpoint; none was added merely to satisfy the generic orchestration template.
- Independent QA: `needs_review`.

Next action:
1. Obtain the Minecraft-filtered output from `tools/bedrock/Inspect-MinecraftForWindows.ps1` on a real Windows system.
2. In parallel, obtain a CI run for the current PR head (or run the existing Build workflow manually if repository permissions allow); inspect the actual Windows build/test matrix result.
3. Only after the Windows AUMID and package-family identity are confirmed, implement the native Shell/COM discovery and activation adapter on this feature branch.
4. Keep PR #1 Draft and do not merge without explicit user approval.


## Session restoration — 2026-12-18 (superseding checkpoint)

This entry supersedes the earlier restoration block above. The previous checkpoint's HEAD was stale; the branch itself had not changed, but the documentation checkpoint commit had advanced.

### Verified repository state
- Project: QQPrisma native Bedrock integration in Prism Launcher.
- Repository: `mexicanohair2/QQPrisma`.
- Working branch: `feature/qqprisma-native-bedrock`.
- Base branch: `develop`.
- Working branch HEAD: `348a383117f6e8b5b6ef413619c546047a4d07c8`.
- `develop` HEAD: `ca9f06ffbd768a261913b4b8791a84550c901584`.
- Compare: 14 commits ahead, 0 behind; six changed paths relative to `develop`.
- PR #1 remains open, Draft, unmerged; head matches the working branch and base is `develop`.
- Commit status is `pending` with zero status entries. No workflow runs were returned for this SHA for either `push` or `pull_request`.
- `.github/workflows/build.yml` contains both `pull_request` and `workflow_dispatch` triggers. The connected GitHub integration exposes no workflow-dispatch action; its generic fetch operation is GET-only. Thus no manual run was started.
- `develop` has not been modified.

### New source verification
Microsoft's current documentation explicitly demonstrates the exact Shell AppsFolder method used by the diagnostic script:
- Namespace: `shell:::{4234d49b-0245-4df3-b780-3893943456e1}`.
- Enumerate `Shell.Application.NameSpace(...).Items()`.
- Filter the visible app name and read `item.Path` as its AUMID.

Official reference: https://learn.microsoft.com/en-us/windows/configuration/store/find-aumid

This confirms the script's AUMID retrieval approach is based on a documented Windows method; it does not prove which AUMID is installed on a particular user's machine. The script's optional `Get-AppxPackage -Name '*Minecraft*'` cross-check is current-user scoped because it does not pass `-AllUsers`.

Additional official API references:
- `IApplicationActivationManager::ActivateApplication`: https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nf-shobjidl_core-iapplicationactivationmanager-activateapplication
- `ParseApplicationUserModelId`: https://learn.microsoft.com/en-us/windows/win32/api/appmodel/nf-appmodel-parseapplicationusermodelid
- Package query API: https://learn.microsoft.com/en-us/windows/win32/appxpkg/functions

### Current implementation and validation
- Platform-neutral Bedrock service interface exists at `launcher/bedrock/BedrockLauncherService.h`.
- Fake Qt tests exist at `tests/BedrockLauncherService_test.cpp` and are registered in CMake.
- Read-only AppsFolder diagnostic exists at `tools/bedrock/Inspect-MinecraftForWindows.ps1`.
- The script's AUMID discovery method now has direct official-documentation support, but the script has not been executed in Windows PowerShell.
- CMake configure/build, Qt tests, Windows runtime, and actual app activation remain untested.
- No Windows adapter or edition-selection UI is implemented.
- No persistent coordinator/task queue/always-on worker exists in this project; none has been created.
- Independent QA: `needs_review`.

### Next actions
1. Run the existing diagnostic script on Windows with Minecraft for Windows installed and capture only the Minecraft-related output.
2. Obtain a real CI run for PR #1 using GitHub's Actions UI (workflow_dispatch is already configured) or the next normal PR-triggered run; inspect Windows build and CTest results.
3. After the AUMID and package-family identity are confirmed, implement the native adapter with strict package-family/PRAID matching and documented activation.
4. Keep PR #1 Draft. Do not merge or modify `develop` without explicit approval.


## Session restoration — 2026-12-18 (latest verified)

This entry supersedes the earlier restoration entries. Values below were read from GitHub immediately before this documentation update.

### Repository state
- Project: QQPrisma native Bedrock integration in Prism Launcher.
- Repository: `mexicanohair2/QQPrisma`.
- Working branch: `feature/qqprisma-native-bedrock`.
- Base branch: `develop`.
- Branch HEAD before this checkpoint update: `fa85a7cb343f55d10a2557e260713f167cb7b4a4`.
- `develop` HEAD: `ca9f06ffbd768a261913b4b8791a84550c901584`.
- Compare: 15 commits ahead, 0 behind; six changed paths relative to `develop`.
- PR #1: open, Draft, unmerged; head matches the working branch and base is `develop`.
- `develop` remains unchanged.

### CI and workflow status
- For HEAD `fa85a7c...`, GitHub returned zero Actions workflow runs for `push` and `pull_request`.
- Commit status: `pending`, zero status entries.
- Check runs: zero. Check suites: zero.
- The repository contains `.github/workflows/build.yml` with `pull_request` and `workflow_dispatch` triggers.
- The connected GitHub integration does not expose a workflow-dispatch action. Its generic GitHub fetch is GET-only. The workflow metadata endpoint returned HTTP 404 through the connector, so workflow enabled/disabled state could not be confirmed through this integration.
- CI is therefore unexecuted, not passed or failed.

### Source/test review
- Re-read `tests/CMakeLists.txt`, `launcher/CMakeLists.txt`, the service header, and the focused test source from the current branch.
- The focused test is added to the existing `TEST_SOURCES` list; the existing CMake test-source-list mechanism renames each Qt-generated test entry point to its filename-derived function symbol.
- The service header is listed in `CORE_SOURCES`; tests link the existing `Launcher_logic` target, consistent with the existing test target structure.
- This is a static source review only. No compiler, CMake configure, linker, or Qt test execution was available in this session.
- The test currently validates pass-through of the abstract contract using a fake implementation. It does not validate Windows discovery or activation.
- No Windows adapter or edition-selection UI exists.

### Active task
- Task: validate the actual current-user Minecraft for Windows AUMID/package identity, then implement the native adapter.
- Status: `blocked` pending real Windows diagnostic output.
- Dependency: run `tools/bedrock/Inspect-MinecraftForWindows.ps1` on a Windows machine with Minecraft for Windows installed. Send only the Minecraft-filtered output.
- CI validation is a parallel blocker; trigger the existing Build workflow from GitHub Actions UI or obtain the next PR-triggered run, then inspect Windows build and CTest jobs.
- Independent QA: `needs_review`.
- No coordinator/task queue/always-on worker infrastructure exists in this project. None was added.

### Safety boundary
Do not guess or hardcode the Minecraft AUMID/package family. Do not launch arbitrary executables, alter Store/Xbox registration, download packages, bypass licensing/authentication, or touch game/user data. Keep PR #1 Draft and do not merge without explicit approval.



## Session restoration — 2026-12-18 (current verified state)

This entry supersedes all earlier remote-state values in this document.

### Repository and PR
- Repository: `mexicanohair2/QQPrisma` (GitHub API canonicalized display casing as `QQprisma`).
- Default/base branch: `develop`.
- Working branch: `feature/qqprisma-native-bedrock`.
- Working branch HEAD before this checkpoint commit: `94cf032fbac5dddd53768c8f27bc112bb2a7f391`.
- `develop` HEAD: `ca9f06ffbd768a261913b4b8791a84550c901584`.
- Compare: 16 commits ahead, 0 behind; merge base is `develop`.
- Six changed paths relative to `develop`: this checkpoint, `launcher/CMakeLists.txt`, `launcher/bedrock/BedrockLauncherService.h`, `tests/BedrockLauncherService_test.cpp`, `tests/CMakeLists.txt`, and `tools/bedrock/Inspect-MinecraftForWindows.ps1`.
- PR #1 is open, Draft, unmerged; head is `94cf032fbac5dddd53768c8f27bc112bb2a7f391`, base is `develop`. GitHub reports mergeable, which is not evidence of build or test success.
- `develop` remains unchanged.

### CI status
- GitHub Actions workflow runs for this HEAD: zero for `pull_request`, zero for `push`.
- Combined commit status endpoint returned zero status entries.
- `.github/workflows/build.yml` was re-read from `develop`; it defines `pull_request` and `workflow_dispatch` triggers and build/test matrix jobs including Windows.
- No workflow was started in this session. CI is unexecuted, not passed or failed.
- The connected GitHub toolset has no workflow-dispatch action; do not claim a manual run was triggered.

### Static source review
- Re-read the service interface, fake Qt test, both CMake registration files, and the diagnostic PowerShell script from the current branch.
- The service interface remains platform-neutral and does not depend on Windows APIs or Java instance types.
- The Qt test covers forwarding of all declared detection/launch enum states and diagnostic strings through a fake implementation. It does not exercise a concrete Windows adapter.
- The test remains registered in the existing `TEST_SOURCES` / `create_test_sourcelist` mechanism and linked through `Launcher_logic` plus Qt Test.
- The PowerShell script remains read-only by inspection and scopes `Get-AppxPackage` to the current user (no `-AllUsers`); it has not been executed.
- Static review only: no CMake configure, compilation, linking, Qt test execution, PowerShell runtime, or Windows activation was performed.

### Active tasks and blockers
1. **P1 — Windows identity discovery:** blocked until the diagnostic script is run on a real Windows machine with Minecraft for Windows installed and its Minecraft-filtered output is supplied.
2. **P1 — Build/CI validation:** blocked until an actual Build workflow run is available; inspect Windows build and CTest jobs rather than infer success from PR metadata.
3. **P2 — Native Windows adapter:** do not implement guessed package identity/AUMID matching before the target-machine evidence exists.
- No edition selector, Windows adapter, or Bedrock launch activation is implemented.
- Independent QA: `needs_review`.
- No persistent coordinator/task queue/scheduler/always-on worker exists in this project. None was added without an architectural need.

### Safety boundary
Do not guess or hardcode the Minecraft AUMID/package family. Do not launch arbitrary executables, alter Store/Xbox registration, download packages, bypass licensing/authentication, or access/modify game saves. Keep PR #1 Draft. Do not merge or modify `develop` without explicit approval.


## Session restoration — 2026-12-18 (orchestrator v2)

This entry supersedes all earlier remote-state values above. It was checked against GitHub immediately before this commit.

### Project passport
- Project: QQPrisma — native Bedrock integration into the existing Prism-derived launcher.
- Repository: `mexicanohair2/QQPrisma`.
- Stack: C++ / Qt 6 / CMake; Windows-first Bedrock detection and app activation.
- Working branch: `feature/qqprisma-native-bedrock`.
- Base branch: `develop`.
- Mission: keep the existing Java workflow intact and add an independent Bedrock detection/activation path inside the same launcher UI.
- Restrictions: no external launcher, no Java-instance masquerade, no guessed AUMID/package identity, no Store/Xbox/licensing bypass, no game-data modification, no merge or develop changes without approval.
- Environment: GitHub repository read/write API is available. This session has no checked-out working tree, CMake toolchain, Qt runtime, or Windows runtime.

### Verified GitHub state
- Working branch HEAD before this checkpoint update: `559b54f35c58b8a729f011b90df52ca45b5f2a87`.
- Its parent is `94cf032fbac5dddd53768c8f27bc112bb2a7f391`.
- `develop` HEAD: `ca9f06ffbd768a261913b4b8791a84550c901584`.
- Compare: 17 commits ahead, 0 behind; merge base is `develop`.
- Changed paths relative to `develop`: `docs/QQPRISMA_NATIVE_BEDROCK.md`, `launcher/CMakeLists.txt`, `launcher/bedrock/BedrockLauncherService.h`, `tests/BedrockLauncherService_test.cpp`, `tests/CMakeLists.txt`, `tools/bedrock/Inspect-MinecraftForWindows.ps1`.
- PR #1 remains open, Draft, unmerged, and targets `develop`: https://github.com/mexicanohair2/QQPrisma/pull/1
- GitHub PR metadata reports head `559b54f35c58b8a729f011b90df52ca45b5f2a87`.
- Actions workflow run listing returned zero runs; commit status is pending with zero status entries. CI is unexecuted, not passed or failed.
- No `CHECKPOINT.md` exists at the branch root; this document is the existing checkpoint and is being continued rather than creating duplicate state.
- `develop` was not modified.

### Additional source review
- `launcher/DesktopServices.h/.cpp` was re-read. Its Windows-specific code uses C++/WinRT COM helpers for creating `IShellLink`; it does not currently implement AppsFolder enumeration or application activation.
- `launcher/CMakeLists.txt` already contains Windows-specific build/link configuration, including `WindowsApp`, and Windows compile definitions. This is useful infrastructure but does not prove a proposed Shell COM implementation compiles.
- `tests/CMakeLists.txt` confirms the contract test is included in the existing Qt test executable and CTest registration pattern.
- `.github/workflows/build.yml` contains `pull_request` and `workflow_dispatch` triggers and Windows build matrix jobs. No run exists for this branch HEAD.
- Windows package action uses the regular CMake install/package flow; no MSIX packaging step was found. Do not assume package identity or `packageQuery` capability.
- The diagnostic PowerShell script remains read-only by source inspection and current-user scoped. It has not been run on Windows.

### Implementation state
- Present: platform-neutral `BedrockLauncherService` contract, fake Qt contract test, CMake registrations, read-only Windows AppsFolder/AUMID diagnostic script, architecture documentation.
- Absent: concrete Windows detection adapter, verified Minecraft package/AUMID match, app activation implementation, Bedrock view/model, Java/Bedrock edition selector.
- Tests: source registered; no CMake configure, compilation, linking, Qt test execution, PowerShell execution, or Windows runtime test has been performed.
- Independent QA: `needs_review`.

### Active queue
1. **P1 — Obtain target-machine identity evidence.** Run `tools/bedrock/Inspect-MinecraftForWindows.ps1` on Windows with Minecraft for Windows installed. Capture only the Minecraft-related output. This remains a hard dependency for stable identity matching.
2. **P1 — Obtain CI evidence.** Trigger the existing Build workflow from GitHub Actions UI or wait for an available PR run; inspect Windows build and CTest jobs. The connected GitHub integration has no workflow-dispatch action, so this session cannot trigger it.
3. **P2 — Implement native Windows adapter.** Start only after package/AUMID evidence is available. Keep detection and activation behind `BedrockLauncherService`; distinguish NotInstalled from Unknown/ActivationFailed.
4. **P2 — Add Bedrock presentation and edition navigation.** After service behavior is testable; preserve the current Java model, selected-instance state, and Java launch route.

### Tools and autonomy
- GitHub connector read/write is available for this repository.
- No Windows runtime, local build environment, workflow-dispatch action, or independent QA worker is available in this session.
- No persistent task queue, coordinator, scheduler, or always-on worker exists in QQPrisma. None was created: adding generic orchestration infrastructure is outside the current Bedrock integration's immediate scope and would distract from the product milestone.

### Safety and release boundary
Keep PR #1 Draft. Do not merge, change `develop`, trigger production deployment, guess Minecraft identity, launch arbitrary executables, alter Store/Xbox state, or touch Bedrock user data.

## Orchestrator restoration — 2026-12-18

### Identity and scope
- Project: QQPrisma native Bedrock integration in Prism Launcher.
- Repository: `mexicanohair2/QQPrisma` (GitHub API canonical name: `mexicanohair2/QQprisma`).
- Working branch: `feature/qqprisma-native-bedrock`.
- Base branch: `develop`.
- Scope remains limited to native integration of the official Minecraft for Windows application; Java launch behavior must remain unchanged.
- No other QQ project or repository is in scope.

### Remote state verified during this session
- PR #1 is open, Draft, and unmerged; head branch is `feature/qqprisma-native-bedrock`.
- PR head before this checkpoint: `559b54f35c58b8a729f011b90df52ca45b5f2a87`.
- Base/develop HEAD: `ca9f06ffbd768a261913b4b8791a84550c901584`.
- Compare: 17 commits ahead, 0 behind; merge base is `develop`.
- Changed paths: this document, `launcher/CMakeLists.txt`, `launcher/bedrock/BedrockLauncherService.h`, `tests/BedrockLauncherService_test.cpp`, `tests/CMakeLists.txt`, and `tools/bedrock/Inspect-MinecraftForWindows.ps1`.
- PR remains mergeable according to GitHub metadata; this is not build or test evidence.
- `develop` has not been modified.

### Additional source audit
- Re-read the current Bedrock service contract, fake Qt test, CMake registration, diagnostic PowerShell script, `MainWindow.h/.cpp`, `MainWindow.ui`, and `DesktopServices.h/.cpp`.
- MainWindow's current central UI is a single Java instance view hosted by the central widget layout; Java selection and launch actions are stored and routed through Java-specific state.
- DesktopServices already contains a Windows Shell COM precedent, but no Bedrock AppsFolder enumeration or application activation adapter is present.
- The diagnostic script enumerates current-user AppsFolder items by Minecraft display-name substring and cross-checks current-user Appx packages. It is read-only by inspection; it has not been run in Windows PowerShell.
- The script's display-name filter is diagnostic only and is not sufficient production identity validation: similarly named Minecraft applications may appear. Production detection must validate the discovered AUMID's package family and application identity before activation.
- The fake Qt test verifies result forwarding through a fake implementation; it does not test a concrete Windows adapter, app activation, or Java regression behavior.

### CI and environment
- GitHub Actions workflow runs for this PR head: zero for `pull_request` and zero for `push`.
- Combined commit status returned zero status entries.
- `.github/workflows/build.yml` defines `pull_request` and `workflow_dispatch` triggers and includes Windows MSVC and MinGW build/test matrix jobs.
- The connected GitHub toolset exposes no workflow-dispatch action. No workflow was started.
- No Windows runtime, CMake configure/build, linker, or Qt test execution was available in this session.
- CI and all executable tests remain unexecuted, not passed.

### Queue and next actions
1. **P1 — Windows identity evidence:** blocked until `tools/bedrock/Inspect-MinecraftForWindows.ps1` is run on a real Windows machine and the Minecraft-filtered output is available.
2. **P1 — Build/test evidence:** obtain a normal PR-triggered run or dispatch the existing Build workflow through GitHub Actions UI; inspect Windows build and CTest jobs.
3. **P2 — Native Windows adapter:** after identity evidence, implement package/AUMID validation and documented app activation behind `BedrockLauncherService`; do not guess package identifiers.
4. **P2 — Bedrock presentation and edition navigation:** begin only after the service adapter has a testable implementation; preserve the Java view/model/selection/launch path.
- No task queue, scheduler, persistent worker, or always-on coordinator exists in this project. The current task state remains in this checkpoint document and GitHub PR; do not claim a permanent autonomous worker.
- Independent QA: `needs_review`.
- PR #1 remains Draft. Do not merge or modify `develop` without explicit approval.



## Orchestrator restoration — 2026-12-18 (latest remote verification)

### Current GitHub state
- Working branch HEAD at restoration: `041dfe544a083f604fdb9b32e032e84f8237fe41`.
- `develop` HEAD remains `ca9f06ffbd768a261913b4b8791a84550c901584`.
- PR #1: open, Draft, unmerged; head matches the working branch and base is `develop`.
- GitHub compare reports 19 commits ahead, 0 behind; merge base remains `develop`.
- Changed paths remain the same six paths: this checkpoint, `launcher/CMakeLists.txt`, `launcher/bedrock/BedrockLauncherService.h`, `tests/BedrockLauncherService_test.cpp`, `tests/CMakeLists.txt`, and `tools/bedrock/Inspect-MinecraftForWindows.ps1`.
- `develop` was not modified.

### Latest CI and workflow inspection
- Workflow runs for HEAD `041dfe5...`: zero for both `push` and `pull_request`.
- Combined commit status contains zero status entries.
- Re-read `.github/workflows/build.yml` from the working branch. It declares `pull_request` and `workflow_dispatch` triggers and includes Windows MSVC and MinGW build/test jobs.
- Attempted the read-only GitHub Actions workflow metadata endpoint for `build.yml`; GitHub returned HTTP 404. This does not establish whether Actions is disabled, whether the workflow is registered, or whether the connector can access that endpoint. Do not infer a cause.
- The connected GitHub tools expose no workflow-dispatch action. No CI run was started. CI remains unexecuted, not passed or failed.

### Latest static review
- Re-read the current Bedrock service interface, fake Qt contract test, launcher/test CMake files, diagnostic PowerShell script, and Build workflow.
- No Windows adapter or UI changes are present in the six-file diff.
- The test still exercises only a fake implementation of the platform-neutral contract; it does not validate package discovery or app activation.
- No compiler, CMake configure, linker, Qt test, PowerShell runtime, or Windows activation test was executed.

### Active blockers and next action
1. **P1 — Windows identity evidence:** still blocked pending Minecraft-filtered output from `tools/bedrock/Inspect-MinecraftForWindows.ps1` run on an actual Windows machine with Minecraft for Windows installed.
2. **P1 — CI evidence:** still blocked pending a real Actions run. The workflow metadata endpoint returned 404 and no dispatch action is available through the connected toolset; check the repository's Actions page or provide the run URL/results.
3. **P2 — Native Windows adapter:** wait for verified package family/AUMID evidence; do not guess identity.
4. **P2 — Edition UI:** remains downstream of a testable adapter and must preserve Java state and launch routing.
- Independent QA remains `needs_review`.
- No task queue, scheduler, persistent worker, or always-on coordinator has been implemented.
- PR #1 remains Draft; no merge or `develop` modification is authorized.


## Orchestrator restoration — 2026-12-18 (latest remote verification after repeated restore)

### Project identity
- Project: QQPrisma native Minecraft for Windows / Bedrock integration.
- Repository: `mexicanohair2/QQPrisma` (GitHub canonical display: `mexicanohair2/QQprisma`).
- Working branch: `feature/qqprisma-native-bedrock`.
- Base branch: `develop`.
- Scope: official, already-installed Minecraft for Windows app detection and activation only. Preserve the Java Edition path. No other QQ project is in scope.

### Remote state revalidated
- Working branch HEAD: `f21b6b56d3d9366e611b013c3c8d219be38ae576`.
- `develop` HEAD: `ca9f06ffbd768a261913b4b8791a84550c901584`.
- PR #1: open, Draft, unmerged; base `develop`; head matches the working branch; GitHub metadata says mergeable.
- Compare: 20 commits ahead, 0 behind; merge base is `develop`.
- Changed files remain exactly:
  1. `docs/QQPRISMA_NATIVE_BEDROCK.md`
  2. `launcher/CMakeLists.txt`
  3. `launcher/bedrock/BedrockLauncherService.h`
  4. `tests/BedrockLauncherService_test.cpp`
  5. `tests/CMakeLists.txt`
  6. `tools/bedrock/Inspect-MinecraftForWindows.ps1`
- `develop` was not modified.

### CI state
- Commit workflow-runs query returned zero `pull_request` runs and zero `push` runs for HEAD `f21b6b5...`.
- Direct Actions runs API query filtered by `head_sha` also returned `total_count: 0`.
- Combined commit status returned an empty statuses array.
- The current branch's `.github/workflows/build.yml` was read successfully. It declares `pull_request`, `workflow_dispatch`, `merge_group`, and `workflow_call`; its build matrix includes Windows MSVC and MinGW plus CTest.
- The individual workflow metadata endpoint `GET /repos/{owner}/{repo}/actions/workflows/build.yml` returned HTTP 404. Cause is unknown; do not infer Actions is disabled or the workflow is absent.
- The connected GitHub toolset has no workflow-dispatch action. No workflow was started.
- CI is unexecuted, not passed or failed.

### Source/test re-audit
- Re-read `tests/BedrockLauncherService_test.cpp`: it exercises the platform-neutral contract through a fake service and verifies all declared detection/launch outcomes plus diagnostic preservation.
- Re-read `tests/CMakeLists.txt`: the test is in `TEST_SOURCES`, included in the existing filename-derived test-driver registration, linked through `Launcher_logic` and Qt Test, and registered with CTest.
- Re-read `tools/bedrock/Inspect-MinecraftForWindows.ps1`: read-only current-user AppsFolder enumeration and optional current-user Appx package cross-check; no launch or package mutation commands.
- Re-read `.github/workflows/build.yml`: actual workflow build steps configure with CMake, build, and run CTest.
- These are static source inspections only. No CMake configure, compilation, link, Qt test, PowerShell runtime, or Windows app activation was executed.

### Checkpoint consistency finding
- The previous tail of this document recorded branch HEAD `041dfe5...` and 19 commits ahead. That historical checkpoint was stale relative to the live branch.
- This section supersedes those older remote-state values and records the currently verified HEAD `f21b6b5...` and 20 commits ahead.
- Older checkpoint sections are retained as history, not treated as current state.

### Active tasks
1. **P1 — Windows identity evidence: blocked.** Obtain Minecraft-filtered output from `tools/bedrock/Inspect-MinecraftForWindows.ps1` on a real Windows machine with the official game installed. Do not guess the AUMID or package family.
2. **P1 — CI/build evidence: blocked.** Obtain a real PR workflow run through the repository Actions UI or a later available runner; inspect Windows build and CTest results. Current GitHub connector cannot dispatch workflows.
3. **P2 — Windows adapter: queued behind identity evidence.** Implement validated discovery and documented activation only after package identity is confirmed.
4. **P2 — edition UI: downstream.** Do not begin until the adapter has a testable implementation; preserve Java selection and launch routing.

- Independent QA: `needs_review`.
- No task queue, scheduler, persistent worker, or always-on coordinator exists in this project.
- PR #1 remains Draft. Do not merge or modify `develop` without explicit approval.


## Orchestrator restoration — 2026-12-18 (post-checkpoint commit verification)

### Final state after checkpoint commit
- The checkpoint update itself created commit `6a480677fce149c11058e24b5f15c54b57317dfe`.
- Working branch HEAD and PR #1 head were re-read and both match `6a480677fce149c11058e24b5f15c54b57317dfe`.
- `develop` remains `ca9f06ffbd768a261913b4b8791a84550c901584`.
- Compare now reports 21 commits ahead, 0 behind, with exactly the same six changed paths.
- PR #1 remains open, Draft, unmerged. Direct GitHub REST PR response reports `mergeable: true`, `mergeable_state: clean`. A separate PR metadata wrapper returned `mergeable: false` in the same verification cycle; this is a connector inconsistency. The direct REST payload is recorded, but no merge action was taken.
- Actions runs API filtered by the new head SHA returned `total_count: 0`; commit check-runs returned `total_count: 0`; combined commit statuses returned an empty list.
- No workflow was dispatched. CI remains unexecuted.
- The previous restoration subsection records the pre-checkpoint head `f21b6b5...`; this subsection supersedes it for current branch state.
- Independent QA remains `needs_review`; no local or Windows runtime tests were run.


## Orchestrator restoration — 2026-12-18 (current session)

### Project and branch identity
- Project: QQPrisma native Minecraft for Windows / Bedrock integration.
- Repository: `mexicanohair2/QQPrisma` (GitHub API canonical display: `mexicanohair2/QQprisma`).
- Working branch: `feature/qqprisma-native-bedrock`; base branch: `develop`.
- Scope remains limited to official, already-installed Minecraft for Windows detection and activation. Preserve the existing Java path. No other repository is in scope.

### Remote state verified before this checkpoint
- Working branch HEAD: `cc962e742afdc78be90142e65352b12333fa05be`.
- `develop` HEAD: `ca9f06ffbd768a261913b4b8791a84550c901584`.
- PR #1 is open, Draft, and unmerged; head/base refs match the two branches above.
- PR metadata currently reports `mergeable: true`; this is GitHub metadata only, not build or test evidence.
- Compare reports 22 commits ahead, 0 behind, with exactly six changed paths:
  - `docs/QQPRISMA_NATIVE_BEDROCK.md`
  - `launcher/CMakeLists.txt`
  - `launcher/bedrock/BedrockLauncherService.h`
  - `tests/BedrockLauncherService_test.cpp`
  - `tests/CMakeLists.txt`
  - `tools/bedrock/Inspect-MinecraftForWindows.ps1`
- `develop` was not modified.

### CI and test evidence
- The repository-level Actions runs endpoint returned `total_count: 0`; commit-filtered workflow queries returned no `pull_request` or `push` runs for HEAD `cc962e7...`.
- Commit check-runs returned `total_count: 0`; combined commit status returned an empty statuses array.
- The branch's `.github/workflows/build.yml` was re-read. It declares `pull_request`, `workflow_dispatch`, `merge_group`, and `workflow_call`; its matrix includes Windows MSVC and MinGW and runs CMake build plus CTest.
- The connected GitHub toolset has no workflow-dispatch action. A repository workflow-list endpoint was rejected by the connector; no workflow was started. Do not infer the reason Actions has no runs.
- Re-read the service contract, Qt test source, test CMake registration, root CMake configuration, and checkpoint. The test is registered in the existing filename-derived `create_test_sourcelist` mechanism and linked with `Launcher_logic` and Qt Test. This is static inspection only.
- No CMake configure, compilation, link, Qt test, PowerShell execution, Windows package discovery, or app activation was run. CI and executable tests remain unexecuted, not passed.
- Independent QA remains `needs_review`.

### Active blockers and next action
1. **P1 — Windows identity evidence: blocked.** Obtain the Minecraft-filtered output from `tools/bedrock/Inspect-MinecraftForWindows.ps1` run on an actual Windows machine with the official game installed. Do not guess the AUMID or package family.
2. **P1 — CI/build evidence: blocked.** Obtain a real Actions run from the repository Actions UI or a functioning runner; inspect Windows build and CTest results.
3. **P2 — Windows adapter: queued behind identity evidence.** Implement validated package/AUMID discovery and documented activation only after the actual package identity is confirmed.
4. **P2 — Edition UI: downstream.** Begin only after the adapter is testable; preserve Java selection and launch routing.

- No task queue, scheduler, persistent worker, or always-on coordinator exists in this project. The checkpoint and PR remain the current persistent task record.
- PR #1 remains Draft. Do not merge or modify `develop` without explicit approval.


## Orchestrator restoration — 2026-12-18 (checkpoint commit and final verification)

### Live GitHub state immediately before this checkpoint commit
- Repository: `mexicanohair2/QQprisma`; project: QQPrisma native Bedrock integration.
- Working branch `feature/qqprisma-native-bedrock` HEAD and PR #1 head: `490770eb2d8130a14769d370ee8fe504d3ed879f`.
- Base `develop` HEAD: `ca9f06ffbd768a261913b4b8791a84550c901584`.
- PR #1 remains open, Draft, unmerged. GitHub returned `mergeable: null`, `mergeable_state: unknown` after the latest checkpoint commit.
- Compare: 24 commits ahead, 0 behind; six changed paths remain unchanged.
- No changes were made to `develop`.
- This checkpoint update is committed separately; its resulting commit SHA is returned by GitHub and verified as the current branch/PR head after the write.

### CI workflow clarification
- The file `.github/workflows/build.yml` is present in the working branch (blob `48785b082757bf0ef8217f56df8d873d603cfcb2`).
- Its content was compared with the upstream PrismLauncher/PrismLauncher `develop` workflow; the fetched content matched. It declares `pull_request`, `merge_group`, `workflow_call`, and `workflow_dispatch`; the build job configures CMake, builds, and runs CTest.
- The GitHub Actions workflow metadata endpoint for `build.yml` returns HTTP 404 through the connected API, while the repository-level Actions runs endpoint returns zero runs. The cause remains unknown; this does not prove that the workflow file is absent or that Actions are disabled.
- No workflow-dispatch action is exposed by the connected GitHub toolset. No CI run was started. CI remains unexecuted.

### Source review and active blockers
- Re-read the read-only PowerShell diagnostic, the platform-neutral service header, the CMake test registration, and the checkpoint.
- Static review found no basis to invent a Minecraft package family or AUMID. The diagnostic script still requires execution on a real Windows machine with Minecraft for Windows installed.
- No PowerShell runtime, CMake configure, compilation, link, Qt test, Windows discovery, or activation was run.
- Windows identity evidence remains P1 blocked; CI/build evidence remains P1 blocked; Windows adapter and edition UI remain queued behind those prerequisites.
- Independent QA remains `needs_review`.
- No task queue, scheduler, persistent worker, or always-on coordinator exists in this project.
- PR #1 remains Draft. No merge or `develop` modification was performed.


## Orchestrator restoration — 2026-12-18 (live state and static QA)

### Live repository state
- Repository: `mexicanohair2/QQPrisma`; project scope remains native official Minecraft for Windows / Bedrock integration.
- Working branch: `feature/qqprisma-native-bedrock`.
- Working branch HEAD and PR #1 head: `0a3e5b532136742520a322dd1f557688bf707f88`.
- Base `develop` HEAD: `ca9f06ffbd768a261913b4b8791a84550c901584`.
- PR #1 is open, Draft, and unmerged. GitHub REST metadata currently reports `mergeable: true`, `mergeable_state: clean`; this is not CI/build evidence.
- Compare: 25 commits ahead, 0 behind. Six changed paths remain the same:
  - `docs/QQPRISMA_NATIVE_BEDROCK.md`
  - `launcher/CMakeLists.txt`
  - `launcher/bedrock/BedrockLauncherService.h`
  - `tests/BedrockLauncherService_test.cpp`
  - `tests/CMakeLists.txt`
  - `tools/bedrock/Inspect-MinecraftForWindows.ps1`
- `develop` remains unchanged.
- The latest branch commit is a documentation reconciliation commit whose parent is `490770eb2d8130a14769d370ee8fe504d3ed879f`; no implementation files changed in that commit.

### Current CI and local toolchain evidence
- Repository Actions runs endpoint: `total_count: 0`.
- HEAD `0a3e5b5...` check-runs endpoint: `total_count: 0`.
- The build workflow is confirmed present at `.github/workflows/build.yml` through the repository contents endpoint. It includes `pull_request`, `merge_group`, `workflow_call`, and `workflow_dispatch`; build steps configure CMake, build, and run CTest.
- The connected GitHub toolset exposes no workflow-dispatch action. Attempts to read Actions permissions endpoints were rejected by the connector URL allowlist (HTTP 400). The cause of the absence of runs remains unknown; do not infer Actions is disabled.
- Local environment inventory: CMake, Ninja, and a C++ compiler are present; PowerShell (`pwsh`) and Qt6 Core/Test development packages are absent. A full configure/build/Qt test cannot be run in this environment without installing the project toolchain; no installation or paid resource was initiated.
- No CMake configure, compilation, link, Qt test, PowerShell execution, Windows package discovery, or application activation was run.

### Static QA of current Bedrock contract/test registration
- Re-read `launcher/bedrock/BedrockLauncherService.h`: contract remains platform-neutral and preserves `Unknown` separately from `NotInstalled`.
- Re-read `tests/BedrockLauncherService_test.cpp`: fake implementation covers all three detection states, all four launch outcomes, and diagnostic propagation. It uses `QTEST_GUILESS_MAIN`.
- Re-read `tests/CMakeLists.txt`: the test is in `TEST_SOURCES`; the existing filename-derived `main=<test-stem>` compile definition, `create_test_sourcelist`, `LauncherTests` target, Qt Test linkage, and `add_test` loop apply to it.
- Re-read root `CMakeLists.txt`: `BUILD_TESTING` defaults ON and conditionally adds `tests/`.
- Re-read `launcher/CMakeLists.txt`: the contract header is included in `CORE_SOURCES`; `Launcher_logic` already links `WindowsApp` conditionally on Windows. This is static source consistency only, not proof of a successful build.
- The PowerShell diagnostic source remains read-only. Its actual syntax/runtime behavior and package results remain unverified.

### Task state and next actions
1. **P1 — Windows identity evidence: blocked.** Obtain output from `tools/bedrock/Inspect-MinecraftForWindows.ps1` on a real Windows system with official Minecraft for Windows installed. Do not invent a package family or AUMID.
2. **P1 — CI/build evidence: blocked.** Obtain an actual Actions/runner build and CTest result. Current evidence is zero runs and zero check-runs.
3. **P2 — Windows adapter: queued behind identity evidence.** Implement only after confirming the real current-user package family and AUMID.
4. **P2 — Edition UI: downstream.** Preserve Java selection and launch paths; begin after the adapter is testable.
- Independent QA remains `needs_review`.
- No task queue, coordinator, scheduler, persistent worker, or always-on infrastructure exists in QQPrisma. The existing project checkpoint and PR are the current durable task record.
- PR #1 remains Draft. No merge, production deployment, or `develop` change was performed.
