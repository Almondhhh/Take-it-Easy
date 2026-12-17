[CmdletBinding()]
param([string]$OutputDirectory = 'dist')

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$stamp = Get-Date -Format yyyyMMdd-HHmmssfff
$stage = Join-Path $root "build/full-project-stage-$stamp"
$dist = [IO.Path]::GetFullPath($OutputDirectory)
$zip = Join-Path $dist 'TakeItEasy_源码.zip'
if (Test-Path -LiteralPath $zip) { throw "Archive already exists: $zip" }
New-Item -ItemType Directory -Path $stage,$dist -Force | Out-Null

function Copy-Tree([string]$Path, [string[]]$Exclude = @()) {
    $source = Join-Path $root $Path
    $destination = Join-Path $stage $Path
    $options = @('/E','/NFL','/NDL','/NJH','/NJS','/NP','/R:1','/W:1','/XJ',
        '/XD','.git','.vs','__pycache__','node_modules','npm-cache') + $Exclude
    & robocopy $source $destination @options | Out-Null
    if ($LASTEXITCODE -ge 8) { throw "Could not stage $Path" }
}
foreach ($part in @('src','tests','tools','docs','resources/data')) {
    Copy-Tree $part @('/XF','.git','*.pyc','*.log')
}
Copy-Tree 'resources/assets' @('/XD','original','tilesets')
Copy-Tree 'resources/maps' @('/XD','backups','style_test')
# 引擎目录中的 .obj 也包括 Wavefront 模型，不能按扩展名移除。
Copy-Tree 'external/cocos2d-x' @('/XF','.git','*.pdb','*.ilk','CMakeCache.txt')
foreach ($file in @('CMakeLists.txt','CMakePresets.json','README.md','CONTRIBUTING.md',
                    '.editorconfig','.clang-format','.gitignore','.gitattributes','.gitmodules','resources/README.md')) {
    Copy-Item -LiteralPath (Join-Path $root $file) -Destination (Join-Path $stage $file)
}
foreach ($file in @('RELEASE_NOTES.md','TEAM_TEST_CHECKLIST.md')) {
    $source = Join-Path $dist $file
    if (Test-Path -LiteralPath $source) { Copy-Item -LiteralPath $source -Destination $stage }
}
& tar.exe -a -cf $zip -C $stage .
if ($LASTEXITCODE) { throw "Could not compress $zip" }
Write-Output "Full source package: $zip"
Write-Output "Buildable staging tree: $stage"
