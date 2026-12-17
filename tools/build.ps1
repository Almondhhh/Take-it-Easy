[CmdletBinding()]
param(
    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Debug',

    [ValidateSet('vs2026', 'vs2022')]
    [string]$Toolchain = 'vs2026'
)

$ErrorActionPreference = 'Stop'
$ProjectRoot = Split-Path -Parent $PSScriptRoot
$Preset = "$Toolchain-$($Configuration.ToLowerInvariant())"

function Resolve-CMake {
    $Command = Get-Command cmake -ErrorAction SilentlyContinue
    if ($Command) { return $Command.Source }

    $VsWhere = 'C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe'
    if (-not (Test-Path $VsWhere)) {
        throw 'CMake was not found and vswhere.exe is unavailable.'
    }

    $VersionRange = if ($Toolchain -eq 'vs2026') { '[18.0,19.0)' } else { '[17.0,18.0)' }
    $InstallPath = & $VsWhere -latest -products * -version $VersionRange `
        -requires Microsoft.VisualStudio.Component.VC.CMake.Project `
        -property installationPath
    if (-not $InstallPath) {
        throw "The selected Visual Studio instance does not include CMake: $Toolchain"
    }

    $BundledCMake = Join-Path $InstallPath `
        'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
    if (-not (Test-Path $BundledCMake)) {
        throw "Visual Studio CMake executable not found: $BundledCMake"
    }
    return $BundledCMake
}

$CMake = Resolve-CMake
$CTest = Join-Path (Split-Path $CMake) 'ctest.exe'

Push-Location $ProjectRoot
try {
    & $CMake --preset $Toolchain '-DCMAKE_POLICY_VERSION_MINIMUM=3.10'
    if ($LASTEXITCODE -ne 0) { throw 'CMake configure failed.' }

    # VS2026 on the reference machine can stall when MSBuild runs projects concurrently.
    & $CMake --build --preset $Preset --parallel 1
    if ($LASTEXITCODE -ne 0) { throw 'Build failed.' }

    & $CTest --preset $Preset
    if ($LASTEXITCODE -ne 0) { throw 'Tests failed.' }
}
finally {
    Pop-Location
}
