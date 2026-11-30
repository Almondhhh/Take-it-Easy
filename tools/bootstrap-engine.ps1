[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'
$ProjectRoot = Split-Path -Parent $PSScriptRoot
$EngineRoot = Join-Path $ProjectRoot 'external\cocos2d-x'
$EngineExternal = Join-Path $EngineRoot 'external'
$VersionFile = Join-Path $EngineExternal 'version.json'

if (-not (Test-Path (Join-Path $EngineRoot 'cocos\CMakeLists.txt'))) {
    throw 'Cocos2d-x submodule is missing. Run: git submodule update --init'
}

$PatchFile = Join-Path $ProjectRoot 'patches\cocos2d-x-4.0-win64.patch'
& git -C $EngineRoot apply --check $PatchFile 2>$null
if ($LASTEXITCODE -eq 0) {
    & git -C $EngineRoot apply $PatchFile
    if ($LASTEXITCODE -ne 0) { throw 'Failed to apply the Windows x64 engine patch.' }
    Write-Host 'Applied the Cocos2d-x 4.0 Windows x64 compatibility patch.'
}

if (Test-Path $VersionFile) {
    Write-Host 'Cocos2d-x third-party dependencies are already installed.'
    exit 0
}

$CacheRoot = Join-Path $ProjectRoot '.cache\cocos-deps'
$Archive = Join-Path $CacheRoot 'metal-support-22.zip'
$ExtractRoot = Join-Path $CacheRoot 'expanded'
$DownloadUrl = 'https://github.com/cocos2d/cocos2d-x-3rd-party-libs-bin/archive/metal-support-22.zip'

New-Item -ItemType Directory -Force -Path $CacheRoot | Out-Null

if (-not (Test-Path $Archive)) {
    Write-Host 'Downloading official Cocos2d-x 4.0 third-party dependencies...'
    & curl.exe -L --fail --retry 3 --output $Archive $DownloadUrl
    if ($LASTEXITCODE -ne 0) {
        throw "Download failed with exit code $LASTEXITCODE"
    }
}

Remove-Item -LiteralPath $ExtractRoot -Recurse -Force -ErrorAction SilentlyContinue
Expand-Archive -LiteralPath $Archive -DestinationPath $ExtractRoot

$Source = Join-Path $ExtractRoot 'cocos2d-x-3rd-party-libs-bin-metal-support-22'
if (-not (Test-Path (Join-Path $Source 'version.json'))) {
    throw 'Downloaded archive does not contain the expected dependency tree.'
}

Copy-Item -Path (Join-Path $Source '*') -Destination $EngineExternal -Recurse -Force

$FbxSource = Join-Path $EngineExternal 'fbx-conv'
$FbxDestination = Join-Path $EngineRoot 'tools\fbx-conv'
if (Test-Path $FbxSource) {
    Move-Item -LiteralPath $FbxSource -Destination $FbxDestination -Force
}

Write-Host 'Cocos2d-x third-party dependencies installed successfully.'
