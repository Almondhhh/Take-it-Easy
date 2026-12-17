param([Parameter(Mandatory=$true)][string]$Executable, [string]$Evidence = "build/B91-native-ui")
$ErrorActionPreference = 'Stop'
Add-Type @"
using System;
using System.Runtime.InteropServices;
public static class EditorInput {
    [StructLayout(LayoutKind.Sequential)] public struct Point { public int X, Y; }
    [StructLayout(LayoutKind.Sequential)] public struct Rect { public int X1, Y1, X2, Y2; }
    [DllImport("user32")] public static extern bool ClientToScreen(IntPtr hwnd, ref Point point);
    [DllImport("user32")] public static extern bool GetClientRect(IntPtr hwnd, out Rect rect);
    [DllImport("user32")] public static extern bool SetForegroundWindow(IntPtr hwnd);
    [DllImport("user32")] public static extern bool SetCursorPos(int x, int y);
    [DllImport("user32")] public static extern uint MapVirtualKey(uint code, uint mapType);
    [DllImport("user32")] public static extern bool PostMessage(IntPtr hwnd, int msg, IntPtr wp, IntPtr lp);
}
"@
$root = (Resolve-Path .).Path
$dir = [IO.Path]::GetFullPath($Evidence + '-' + (Get-Date -Format 'HHmmss'))
New-Item -ItemType Directory $dir | Out-Null
$env:RESTAURANT_SMOKE_VIEW = 'editor_manual'
$env:RESTAURANT_SMOKE_WRITABLE = "$dir/"
$exe = (Resolve-Path -LiteralPath $Executable).Path
$app = Start-Process -FilePath $exe -WorkingDirectory $dir -PassThru
function Click([float]$x,[float]$y,[switch]$Right) {
    $app.Refresh()
    $hwnd = $app.MainWindowHandle
    if (!$hwnd) { throw 'No game window' }
    $client = [EditorInput+Rect]::new()
    $origin = [EditorInput+Point]::new()
    [EditorInput]::GetClientRect($hwnd,[ref]$client) | Out-Null
    [EditorInput]::ClientToScreen($hwnd,[ref]$origin) | Out-Null
    $scale = [Math]::Min($client.X2 / 1280, $client.Y2 / 720)
    $px = [int]($x * $scale + ($client.X2 - 1280*$scale)/2)
    $py = [int]((720-$y) * $scale + ($client.Y2 - 720*$scale)/2)
    [EditorInput]::SetForegroundWindow($hwnd) | Out-Null
    [EditorInput]::SetCursorPos($origin.X+$px,$origin.Y+$py) | Out-Null
    $point = [IntPtr]($px -bor ($py -shl 16))
    [EditorInput]::PostMessage($hwnd,0x200,[IntPtr]::Zero,$point) | Out-Null
    Start-Sleep -Milliseconds 100
    if ($Right) { $down=0x204; $up=0x205; $flag=2 } else { $down=0x201; $up=0x202; $flag=1 }
    [EditorInput]::PostMessage($hwnd,$down,[IntPtr]$flag,$point) | Out-Null
    Start-Sleep -Milliseconds 60
    [EditorInput]::PostMessage($hwnd,$up,[IntPtr]::Zero,$point) | Out-Null
    Start-Sleep -Milliseconds 250
}
try {
    for ($i=0; $i -lt 30; $i++) {
        $app.Refresh()
        if ($app.MainWindowHandle) { break }
        if ($app.HasExited) { throw 'Game exited at startup' }
        Start-Sleep -Milliseconds 250
    }
    Start-Sleep -Milliseconds 650
    Click 640 163
    Click 245 43
    Click 1223 290
    Click 1223 290
    Click 1121 249
    Click 1019 290
    Click 1223 290
    Click 1121 249
    Click 1150 497
    $window = $app.MainWindowHandle
    $scan = [EditorInput]::MapVirtualKey(8,0)
    $press = 1 -bor ($scan -shl 16)
    foreach ($n in 1..3) {
        [EditorInput]::PostMessage($window,0x100,[IntPtr]8,[IntPtr]$press) | Out-Null
        [EditorInput]::PostMessage($window,0x101,[IntPtr]8,[IntPtr]($press -bor -1073741824)) | Out-Null
        Start-Sleep -Milliseconds 80
    }
    [EditorInput]::PostMessage($window,0x102,[IntPtr]57,[IntPtr]1) | Out-Null
    [EditorInput]::PostMessage($window,0x102,[IntPtr]53,[IntPtr]1) | Out-Null
    Start-Sleep -Milliseconds 200
    Click 65 581
    Click 350 310
    Click 350 310 -Right
    Click 165 581
    Click 350 310
    Click 401 43
    $file = "$dir/custom-levels/kitchen-1.xml"
    if (!(Test-Path $file)) { throw 'Editor did not save via real button' }
    [xml]$map = Get-Content $file -Raw -Encoding UTF8
    if ($map.kitchen.musicId -ne 'coffee-jazz') { throw "Music ID mismatch: $($map.kitchen.musicId)" }
    if ($map.kitchen.duration -ne '95') { throw "Input edit did not persist: $($map.kitchen.duration)" }
    $cell = @($map.kitchen.object | Where-Object { $_.x -eq '3' -and $_.y -eq '6' })
    if ($cell.Count -ne 1 -or $cell[0].kind -ne 'wall') { throw "Edited object mismatch: $cell" }
    Click 702 43
    Click 754 319
    Click 552 43
    Click 754 319
    Click 1008 43
    Start-Sleep -Milliseconds 600
    Click 1225 685
    Click 640 388
    Start-Sleep -Milliseconds 500
    Click 1225 685
    Click 640 242
    Click 401 43
    Click 526 319
    $lines = Get-Content "$dir/smoke-trace.txt"
    if (@($lines | Where-Object { $_ -eq 'map loaded' }).Count -lt 2) { throw 'Custom play did not open after restore' }
    $tracks = @($lines | Where-Object { $_ -like 'BGM started*' } | ForEach-Object { Split-Path $_ -Leaf })
    $expected = @('kitchen.wav','kitchen_level3.wav','kitchen_level2.wav','kitchen_level3.wav',
        'kitchen.wav','kitchen_level3.wav','kitchen_level3.wav','kitchen.wav')
    if (($tracks -join ',') -ne ($expected -join ',')) { throw "Unexpected BGM sequence: $tracks" }
    'Native UI: preview switch/stop, saved music ID, edit time, place/erase, save, clear, reload, play, restart music, return, cancel overwrite PASS' |
        Tee-Object -FilePath "$dir/native-ui-result.txt"
} finally {
    $app.Refresh()
    if (!$app.HasExited) { $app.CloseMainWindow() | Out-Null }
}
