"""独立校验正式地图的资源引用、工位、碰撞和交互点可达性。"""
from collections import deque
from pathlib import Path
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
BASE = {101, 102, 103, 104, 201, 202, 203, 301, 401}

def props(obj):
    return {p.get("name"): p.get("value") for p in obj.findall("./properties/property")}

def validate(filename):
    path = ROOT / "resources/maps" / filename
    map_root = ET.parse(path).getroot()
    assert (map_root.get("width"), map_root.get("height"), map_root.get("tilewidth")) == ("48", "32", "16")
    gid_paths = {}
    for ref in map_root.findall("tileset"):
        tsx = (path.parent / ref.get("source")).resolve()
        assert tsx.is_file(), tsx
        tree = ET.parse(tsx).getroot()
        if tsx.name == 'restaurant_formal_extra.tsx':
            assert int(tree.get('tilecount')) == len(tree.findall('tile')), (tsx, 'tilecount mismatch')
        first = int(ref.get("firstgid"))
        for tile in tree.findall("tile"):
            image = tile.find("image")
            if image is not None:
                image_path = (tsx.parent / image.get("source")).resolve()
                assert image_path.is_file(), image_path
                gid_paths[first + int(tile.get("id"))] = image_path
    for layer in map_root.findall("layer"):
        gids = [int(x) for x in layer.find("data").text.split(",") if x.strip()]
        assert len(gids) == 48 * 32, (filename, layer.get("name"), len(gids))
        assert all(gid == 0 or gid in gid_paths for gid in gids), layer.get("name")
    for group in map_root.findall("objectgroup"):
        for obj in group.findall("object"):
            gid = int(obj.get("gid", "0"))
            assert gid == 0 or gid in gid_paths, (filename, group.get("name"), gid)
    groups = {g.get("name"): g for g in map_root.findall("objectgroup")}
    stations = {int(props(o)["stationId"]): o for o in groups["FunctionalStations"]}
    interactions = {int(props(o)["stationId"]): o for o in groups["InteractionPoints"]}
    expected = BASE | {105, 106}
    if "01" not in filename:
        expected.add(107)
    if filename.startswith(("level_03", "level_04", "level_05")):
        expected.add(204)
    if "05" in filename:
        expected.update((205, 302))
    assert set(stations) == set(interactions) == expected
    blocks = [(float(o.get("x")), float(o.get("y")), float(o.get("width")), float(o.get("height"))) for o in groups["Collision"]]
    radius = 8
    def clear(x, y):
        if x-radius < 0 or y-radius < 0 or x+radius > 768 or y+radius > 512: return False
        return not any(x+radius > bx and x-radius < bx+bw and y+radius > by and y-radius < by+bh for bx,by,bw,bh in blocks)
    spawn = groups["PlayerSpawn"].find("object")
    start = (round(float(spawn.get("x"))/8), round(float(spawn.get("y"))/8))
    assert clear(start[0]*8, start[1]*8), (filename, "spawn blocked")
    seen = {start}; queue = deque([start])
    while queue:
        x,y = queue.popleft()
        for next_pos in ((x+1,y),(x-1,y),(x,y+1),(x,y-1)):
            if next_pos not in seen and clear(next_pos[0]*8,next_pos[1]*8):
                seen.add(next_pos); queue.append(next_pos)
    for station_id, point in interactions.items():
        px,py = float(point.get("x")),float(point.get("y"))
        reachable = any((x*8-px)**2+(y*8-py)**2 <= 42**2 for x,y in seen)
        assert reachable, (filename, station_id, "unreachable")
    if "02" in filename:
        assert any(abs(x-236.8)<0.1 and abs(y-179.2)<0.1 and abs(w-230.4)<0.1 and abs(h-153.6)<0.1
                   for x,y,w,h in blocks)
        assert not clear(350,250), "central island passable"
    print(filename, "OK", len(stations), "stations,", len(seen), "reachable grid points,", len(gid_paths), "image tiles")

for filename in ("level_01_opening_day.tmx", "level_02_lunch_rush.tmx",
                 "level_03_bakery.tmx", "level_04_moving_kitchen.tmx", "level_05_takeaway.tmx"):
    validate(filename)
