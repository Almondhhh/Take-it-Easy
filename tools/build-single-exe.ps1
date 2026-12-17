[CmdletBinding()]
param(
    [ValidateSet('vs2026', 'vs2022')]
    [string]$Toolchain = 'vs2026',
    [string]$PackageName = "TakeItEasy-$(Get-Date -Format yyyyMMdd)-win32",
    [string]$BuildDirectory = '',
    [string]$OutputDirectory = '',
    [string]$OutputName = ''
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$build = if ($BuildDirectory) { (Resolve-Path -LiteralPath $BuildDirectory).Path } else { Join-Path $root "build/$Toolchain-win32" }
$dist = if ($OutputDirectory) { [IO.Path]::GetFullPath($OutputDirectory) } else { Join-Path $root 'dist' }
$stub = Join-Path $build "Release/restaurant_self_extractor.exe"
$zip = Join-Path $dist "$PackageName.zip"
if (!$OutputName) { $OutputName = "$PackageName-onefile.exe" }
$output = Join-Path $dist $OutputName
if (-not (Test-Path $stub)) { throw "Build restaurant_self_extractor in Release first: $stub" }
if (-not (Test-Path $zip)) { throw "Portable ZIP missing: $zip" }
if (Test-Path $output) { throw "Output already exists: $output" }

# File format: launcher, ZIP, eight-byte marker, eight-byte ZIP length.
$temp = "$output.$([Guid]::NewGuid().ToString('N')).tmp"
$writer = [IO.FileStream]::new($temp, [IO.FileMode]::CreateNew, [IO.FileAccess]::Write)
try {
    $stubStream = [System.IO.File]::OpenRead($stub)
    try { $stubStream.CopyTo($writer) } finally { $stubStream.Dispose() }
    $zipStream = [System.IO.File]::OpenRead($zip)
    try {
        $zipLength = [uint64]$zipStream.Length
        $zipStream.CopyTo($writer)
    } finally { $zipStream.Dispose() }
    $magic = [System.Text.Encoding]::ASCII.GetBytes('TRSFX001')
    $writer.Write($magic, 0, $magic.Length)
    $length = [System.BitConverter]::GetBytes($zipLength)
    $writer.Write($length, 0, $length.Length)
} finally {
    if ($null -ne $writer) { $writer.Dispose() }
}
[IO.File]::Move($temp, $output)
Write-Output "Single EXE: $output"
