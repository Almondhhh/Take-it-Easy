param([string]$Configuration = 'Debug')

$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$runDir = Join-Path $root "build\vs2026-win32\bin\TakeItEasy\$Configuration"
$exe = Join-Path $runDir 'TakeItEasy.exe'
$out = Join-Path $root 'docs\acceptance'
New-Item -ItemType Directory -Path $out -Force | Out-Null
$views = [ordered]@{
    menu = 'menu.png'
    select = 'level_select.png'
    level1 = 'level_01_game.png'
    level2 = 'level_02_game.png'
    hover = 'hover_name.png'
    interact = 'interaction_e.png'
    debug = 'f3_debug.png'
    pause = 'pause.png'
    ui_win = 'result.png'
}
foreach ($view in $views.Keys) {
    $env:RESTAURANT_SMOKE_VIEW = $view
    $tracePath = Join-Path $runDir 'smoke-trace.txt'
    Remove-Item -LiteralPath $tracePath -ErrorAction SilentlyContinue
    $process = Start-Process -FilePath $exe -WorkingDirectory $runDir -WindowStyle Hidden -PassThru
    try {
        $source = $null
        for ($attempt = 0; $attempt -lt 40; $attempt++) {
            Start-Sleep -Milliseconds 250
            if (-not (Test-Path -LiteralPath $tracePath)) { continue }
            $lines = Get-Content -LiteralPath $tracePath
            if ($lines -contains 'capture success') {
                $source = $lines[-1]
                if (Test-Path -LiteralPath $source) { break }
            }
            if ($lines -contains 'capture failed') { throw "Cocos capture failed: $view" }
        }
        if (-not $source -or -not (Test-Path -LiteralPath $source)) { throw "No screenshot produced: $view" }
        # Cocos 的 AppData 截图可能带 EFS 标记，逐字节写入项目可避免继承该标记。
        [System.IO.File]::WriteAllBytes((Join-Path $out $views[$view]), [System.IO.File]::ReadAllBytes($source))
        Write-Output "$view -> $($views[$view])"
    } finally {
        $process.Refresh()
        if (-not $process.HasExited) { Stop-Process -Id $process.Id -Force }
    }
}
Remove-Item Env:RESTAURANT_SMOKE_VIEW -ErrorAction SilentlyContinue
