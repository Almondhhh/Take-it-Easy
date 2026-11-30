[CmdletBinding()]
param(
    [ValidateSet('vs2026', 'vs2022')]
    [string]$Toolchain = 'vs2026'
)

$ErrorActionPreference = 'Stop'
$ProjectRoot = Split-Path -Parent $PSScriptRoot
$Source = Join-Path $ProjectRoot "build\$Toolchain-win32\bin\TimedRestaurant\Release"
$Destination = Join-Path $ProjectRoot 'dist\windows-x86'

if (-not (Test-Path (Join-Path $Source 'TimedRestaurant.exe'))) {
    throw 'Release executable not found. Build Release before packaging.'
}

Remove-Item -LiteralPath $Destination -Recurse -Force -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force -Path $Destination | Out-Null
Copy-Item -Path (Join-Path $Source '*') -Destination $Destination -Recurse -Force

Write-Host "Windows package created at: $Destination"
