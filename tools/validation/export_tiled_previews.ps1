[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$candidates = @(
    (Join-Path $root 'build/tiled-portable/Tiled-1.12.2_Windows-10+_x86_64/SourceDir/PFiles/Tiled/tmxrasterizer.exe'),
    'C:\Program Files\Tiled\tmxrasterizer.exe'
)
$rasterizer = $candidates | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $rasterizer) { throw 'Tiled tmxrasterizer.exe was not found.' }

$outDir = Join-Path $root 'docs/acceptance'
New-Item -ItemType Directory -Path $outDir -Force | Out-Null
foreach ($entry in @(
    @('level_01_opening_day.tmx', 'v23_level1_tiled.png'),
    @('level_02_lunch_rush.tmx', 'v23_level2_tiled.png')
)) {
    $source = Join-Path (Join-Path $root 'resources/maps') $entry[0]
    $destination = Join-Path $outDir $entry[1]
    & $rasterizer $source $destination
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path $destination)) {
        throw "Tiled could not export $source"
    }
    Write-Output $destination
}
