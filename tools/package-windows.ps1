[CmdletBinding()]
param(
    [ValidateSet('vs2026', 'vs2022')]
    [string]$Toolchain = 'vs2026',
    [string]$PackageName = "TakeItEasy-$(Get-Date -Format yyyyMMdd)-win32",
    [string]$VisualStudioRoot = '',
    [string]$BuildDirectory = '',
    [string]$OutputDirectory = ''
)

$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$build = if ($BuildDirectory) { (Resolve-Path -LiteralPath $BuildDirectory).Path } else { Join-Path $projectRoot "build/$Toolchain-win32" }
$cache = Join-Path $build "CMakeCache.txt"
if (-not (Test-Path $cache)) { throw 'CMake cache missing. Build Release first.' }
$match = Select-String -LiteralPath $cache -Pattern '^RESTAURANT_APP_OUTPUT_SUBDIR:STRING=(.+)$' | Select-Object -First 1
$subdir = if ($match) { $match.Matches[0].Groups[1].Value } else { 'TakeItEasy' }
$release = Join-Path $build "bin/$subdir/Release"
if (-not (Test-Path (Join-Path $release 'TakeItEasy.exe'))) {
    throw "Release executable not found: $release"
}

$dist = if ($OutputDirectory) { [IO.Path]::GetFullPath($OutputDirectory) } else { Join-Path $projectRoot 'dist' }
$taskPackageDir = Join-Path $dist $PackageName
$zip = Join-Path $dist "$PackageName.zip"
if ((Test-Path $taskPackageDir) -or (Test-Path $zip)) {
    throw "Package output already exists: $PackageName. Choose another -PackageName."
}
New-Item -ItemType Directory -Path $taskPackageDir -Force | Out-Null
Copy-Item -LiteralPath (Join-Path $release 'TakeItEasy.exe') -Destination $taskPackageDir
# DLLs reachable from the Win32 game import table. Cocos also copies unused
# network and decoders, including the old Debug uv.dll; do not package those.
foreach ($dll in @('glew32.dll','zlib1.dll')) {
    Copy-Item -LiteralPath (Join-Path $release $dll) -Destination $taskPackageDir
}

# 应用本地 CRT DLL，目标机器无需先安装 Visual Studio 或 VC++ 运行库。
$vsRoot = $VisualStudioRoot
if (-not $vsRoot) {
    $instanceLine = (Select-String -LiteralPath $cache -Pattern 'CMAKE_GENERATOR_INSTANCE' | Select-Object -First 1).Line
    if (-not $instanceLine) { throw "Visual Studio instance missing from CMake cache: $cache" }
    $vsRoot = $instanceLine.Substring($instanceLine.IndexOf('=') + 1).Trim()
}
$redistRoot = Join-Path $vsRoot 'VC\Redist\MSVC'
$crt = Get-ChildItem -LiteralPath $redistRoot -Directory | Sort-Object Name -Descending | ForEach-Object {
    Get-ChildItem -LiteralPath (Join-Path $_.FullName 'x86') -Directory -Filter 'Microsoft.VC*.CRT' -ErrorAction SilentlyContinue |
        Select-Object -First 1 -ExpandProperty FullName
} | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $crt) { throw 'x86 VC++ runtime DLLs not found in Visual Studio redist.' }
Get-ChildItem -LiteralPath $crt -Filter '*.dll' -File | ForEach-Object {
    Copy-Item -LiteralPath $_.FullName -Destination $taskPackageDir
}

# 只带运行所需的正式地图及图片，排除地图备份和历史资源。
Write-Output "Staging package: $taskPackageDir"
$taskResourceDir = [System.IO.Path]::Combine($taskPackageDir, 'Resources')
Write-Output "Preparing resources: $taskResourceDir"
$sourceResources = Join-Path $release 'Resources'
$files = @('maps/level_01_opening_day.tmx', 'maps/level_02_lunch_rush.tmx',
    'maps/level_03_bakery.tmx', 'maps/level_04_moving_kitchen.tmx', 'maps/level_05_takeaway.tmx')
$folders = @(
    'assets\ui',
    'assets\characters',
    'assets\slopbot-cooking',
    'assets\audio',
    'assets\selected\style_test',
    'assets\selected\formal_maps',
    'assets\selected\food_states',
    'assets/selected/expansion',
    'assets\third_party\corner_cafe\source'
)
foreach ($relative in $files) {
    $source = Join-Path $sourceResources $relative
    if (-not (Test-Path $source)) { throw "Required map missing: $source" }
    $target = Join-Path $taskResourceDir $relative
    New-Item -ItemType Directory -Path (Split-Path -Parent $target) -Force | Out-Null
    Copy-Item -LiteralPath $source -Destination $target
}
foreach ($relative in $folders) {
    $source = Join-Path $sourceResources $relative
    if (-not (Test-Path $source)) { throw "Required resource directory missing: $source" }
    $target = Join-Path $taskResourceDir $relative
    New-Item -ItemType Directory -Path (Split-Path -Parent $target) -Force | Out-Null
    Copy-Item -LiteralPath $source -Destination $target -Recurse
}

Copy-Item -LiteralPath (Join-Path $projectRoot 'resources/assets/README.md') -Destination (Join-Path $taskResourceDir 'assets/README.md')
$licenses = Join-Path $taskResourceDir 'licenses'
New-Item -ItemType Directory -Path $licenses -Force | Out-Null
Copy-Item -LiteralPath (Join-Path $projectRoot 'external/cocos2d-x/licenses') -Destination (Join-Path $licenses 'cocos2d-x') -Recurse
$instructions = @'
轻松小厨（Take It Easy）— Windows x86

Run TakeItEasy.exe from this folder. Keep the Resources folder and DLLs beside it.
Windows 10/11 x64 with a working OpenGL graphics driver is expected.
The x86 VC++ runtime is included. No Visual Studio installation is required.
Custom levels and audio settings are stored in the per-user writable directory
(normally %LOCALAPPDATA%/TakeItEasy), not in Resources.

Art used inside this game is credited in Resources/assets/slopbot-cooking/LICENSE.txt
and Resources/assets/third_party/corner_cafe/source/LICENSE.txt.
Audio credits are in Resources/assets/audio/LICENSE.txt; engine notices are in
Resources/licenses/cocos2d-x.
'@
Set-Content -LiteralPath (Join-Path $taskPackageDir 'RUN.txt') -Value $instructions -Encoding UTF8
Compress-Archive -Path (Join-Path $taskPackageDir '*') -DestinationPath $zip -CompressionLevel Optimal
Write-Output "Folder: $taskPackageDir"
Write-Output "ZIP: $zip"
