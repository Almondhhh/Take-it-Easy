param([string]$Resources = 'resources')
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path -LiteralPath $Resources).Path
foreach($name in @('level_01_opening_day','level_02_lunch_rush','level_03_bakery','level_04_moving_kitchen','level_05_takeaway')) {
    $path = Join-Path $root "maps/$name.tmx"
    [xml]$map = Get-Content -LiteralPath $path -Raw -Encoding UTF8
    $gids = [Collections.Generic.HashSet[int]]::new()
    foreach($ref in $map.map.tileset) {
        $tsx = [IO.Path]::GetFullPath((Join-Path (Split-Path $path -Parent) $ref.source))
        if (!$tsx.StartsWith($root+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)) { throw "External tileset: $tsx" }
        [xml]$sheet = Get-Content -LiteralPath $tsx -Raw -Encoding UTF8
        foreach($tile in $sheet.SelectNodes('/tileset/tile[image]')) {
            $image = [IO.Path]::GetFullPath((Join-Path (Split-Path $tsx -Parent) $tile.image.source))
            if (!$image.StartsWith($root+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase) -or !(Test-Path -LiteralPath $image -PathType Leaf)) {
                throw "Missing or external tileset texture: $image"
            }
            [void]$gids.Add(([int]$ref.firstgid)+([int]$tile.id))
        }
    }
    $objects = @($map.SelectNodes('//object'))
    $duplicate = $objects | Group-Object id | Where-Object Count -gt 1
    if ($duplicate) { throw "$name has duplicate object ids" }
    foreach ($id in $map.SelectNodes('//*[@gid]')) { if (!$gids.Contains([int]$id.gid)) { throw "$name missing object tile $($id.gid)" } }
    foreach ($layer in $map.SelectNodes('/map/layer/data')) {
        $tiles = @($layer.InnerText.Split(',') | Where-Object { $_.Trim() })
        if ($tiles.Count -ne 1536) { throw "$name layer must have 1536 tiles" }
        foreach ($tile in $tiles) { if ([int]$tile -and !$gids.Contains([int]$tile)) { throw "$name missing tile $tile" } }
    }
    "$name : TMX/TSX/GID/image OK"
}

[xml]$fifth = Get-Content -LiteralPath "$root/maps/level_05_takeaway.tmx" -Raw -Encoding UTF8
$collision = $fifth.SelectNodes("//objectgroup[@name='Collision']/object")
$oven = $fifth.SelectSingleNode("//objectgroup[@name='FunctionalStations']/object[@type='Oven']")
$ovenBlock = $fifth.SelectSingleNode("//objectgroup[@name='Collision']/object[@name='Station 204']")
if (!$oven -or !$ovenBlock -or $fifth.SelectSingleNode("//objectgroup[@name='MovingStove']")) { throw 'Level 05 needs a fixed oven' }
function Bounds($node) { @([double]$node.x,[double]$node.y,[double]$node.width,[double]$node.height) }
$x,$y,$w,$h = Bounds $oven
if ($x -lt 0 -or $y -lt 0 -or $x+$w -gt 768 -or $y+$h -gt 512 -or $w -ne 64 -or $h -ne 64) { throw 'Oven footprint outside map' }
if (((Bounds $ovenBlock) -join ',') -ne ((Bounds $oven) -join ',')) { throw 'Oven collision does not match footprint' }
$blocks = @(foreach($block in $collision) {
    $bx,$by,$bw,$bh = Bounds $block
    if ($block.id -ne $ovenBlock.id -and $x -lt $bx+$bw -and $x+$w -gt $bx -and $y -lt $by+$bh -and $y+$h -gt $by) { throw 'Oven overlap' }
    ,@($bx,$by,$bw,$bh)
})
function Clear-Point([int]$px,[int]$py) {
    if ($px -lt 9 -or $px -gt 759 -or $py -lt 9 -or $py -gt 503) { return $false }
    foreach ($block in $blocks) {
        $left,$top,$width,$height = $block
        if ($px+9 -ge $left -and $px-9 -le $left+$width -and $py+9 -ge $top -and $py-9 -le $top+$height) { return $false }
    }
    return $true
}
$spawn = $fifth.SelectSingleNode("//objectgroup[@name='PlayerSpawn']/object")
$firstX,$firstY = [int]$spawn.x,[int]$spawn.y
$second = $null
foreach ($d in @(@(1,0),@(-1,0),@(0,-1),@(0,1))) {
    $ok = $true
    foreach ($s in 1..48) { if (!(Clear-Point ($firstX+$d[0]*$s) ($firstY+$d[1]*$s))) { $ok=$false; break } }
    if ($ok) { $second=@(($firstX+$d[0]*48),($firstY+$d[1]*48)); break }
}
if (!$second) { throw 'Invalid P2 spawn' }
$points = $fifth.SelectNodes("//objectgroup[@name='InteractionPoints']/object")
# 垃圾桶与烘烤台相邻，检查完整的玩家碰撞体能否到达预设交互点。
$trash = $fifth.SelectSingleNode("//objectgroup[@name='InteractionPoints']/object[properties/property[@name='stationId' and @value='401']]")
if (!$trash -or !(Clear-Point $trash.x $trash.y)) { throw 'Trash interaction point obstructed' }
$trashKey = [int]$trash.y * 1000 + [int]$trash.x
foreach ($origin in @(@($firstX,$firstY),$second)) {
    $queue=[Collections.Generic.Queue[int]]::new()
    $reached=[Collections.Generic.HashSet[int]]::new()
    $start=$origin[1]*1000+$origin[0]
    $queue.Enqueue($start); [void]$reached.Add($start)
    while($queue.Count) {
        $p=$queue.Dequeue()
        $py=[int][Math]::Floor($p/1000); $px=$p%1000
        foreach($step in @(@(4,0),@(-4,0),@(0,4),@(0,-4))) {
            $nx=$px+$step[0]; $ny=$py+$step[1]; $next=$ny*1000+$nx
            if (!$reached.Contains($next) -and (Clear-Point $nx $ny) -and (Clear-Point ($px+$step[0]/2) ($py+$step[1]/2))) {
                [void]$reached.Add($next); $queue.Enqueue($next)
            }
        }
    }
    if (!$reached.Contains([int](608+192*1000))) { throw "Level 05 oven unreachable from $origin" }
    if (!$reached.Contains($trashKey)) { throw "Level 05 trash unreachable from $origin" }
    "level_05 : trash ($($trash.x),$($trash.y)) reachable from ($($origin -join ','))"
    "level_05 : radius-9 BFS from ($($origin -join ',')) reaches oven at (608,192); visited $($reached.Count) positions"
}
