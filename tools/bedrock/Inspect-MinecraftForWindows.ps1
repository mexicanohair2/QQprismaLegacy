# Read-only diagnostic for identifying the current user's registered Minecraft app entry.
# This script does not launch applications, modify packages, or access game/user data.
# Run in Windows PowerShell 5.1 or later.

$ErrorActionPreference = 'Stop'
$appsFolderParsingName = 'shell:::{4234d49b-0245-4df3-b780-3893943456e1}'

try {
    $shell = New-Object -ComObject Shell.Application
    $appsFolder = $shell.NameSpace($appsFolderParsingName)

    if ($null -eq $appsFolder) {
        throw 'Windows Shell did not return the AppsFolder namespace.'
    }

    $entries = @(
        $appsFolder.Items() | Where-Object {
            $_.Name -match '(?i)minecraft'
        }
    )
}
catch {
    Write-Error ("AppsFolder enumeration failed: {0}" -f $_.Exception.Message)
    exit 1
}

$packages = @()
$packageQueryAvailable = $null -ne (Get-Command Get-AppxPackage -ErrorAction SilentlyContinue)

if ($packageQueryAvailable) {
    try {
        # No -AllUsers flag: query only packages registered for the current user.
        $packages = @(Get-AppxPackage -Name '*Minecraft*' -ErrorAction Stop)
    }
    catch {
        Write-Warning ("Get-AppxPackage query failed: {0}" -f $_.Exception.Message)
    }
}
else {
    Write-Warning 'Get-AppxPackage is unavailable in this PowerShell session.'
}

$results = @(
    foreach ($entry in $entries) {
        $aumid = [string]$entry.Path
        $packageFamilyName = ''
        $packageRelativeApplicationId = ''

        # Parse only for diagnostic display. Production code should call
        # ParseApplicationUserModelId and check its return code.
        if ($aumid -match '^(?<family>[^!]+)!(?<app>.+)$') {
            $packageFamilyName = $Matches.family
            $packageRelativeApplicationId = $Matches.app
        }

        $matchingPackages = @(
            $packages | Where-Object {
                $_.PackageFamilyName -and
                $_.PackageFamilyName -ieq $packageFamilyName
            }
        )

        [pscustomobject]@{
            DisplayName = [string]$entry.Name
            AUMID = $aumid
            PackageFamilyNameFromAUMID = $packageFamilyName
            PackageRelativeApplicationId = $packageRelativeApplicationId
            MatchingCurrentUserPackage = ($matchingPackages.Count -gt 0)
            MatchingPackageFullNames = (@($matchingPackages | ForEach-Object { $_.PackageFullName }) -join '; ')
        }
    }
)

if ($results.Count -eq 0) {
    Write-Output 'No AppsFolder entries with Minecraft in the display name were found.'
}
else {
    $results | Format-List
}

if (-not $packageQueryAvailable) {
    Write-Output 'Package cross-check was skipped because Get-AppxPackage was unavailable.'
}
elseif ($packages.Count -eq 0) {
    Write-Output 'No current-user Appx packages matching *Minecraft* were returned.'
}
