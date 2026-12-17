"""Compare V0.3 official maps with their exact pre-art backups."""

from collections import deque
from copy import deepcopy
from pathlib import Path
import xml.etree.ElementTree as ET

from PIL import Image


ROOT = Path(__file__).resolve().parents[2]
MAPS = ROOT / "resources/maps"
BACKUP = MAPS / "backups/pre_v03"
PREVIEWS = ROOT / "docs/art/previews"
NAMES = ("level_01_opening_day", "level_02_lunch_rush")
PROTECTED = ("FunctionalStations", "Collision", "InteractionPoints", "PlayerSpawn", "DebugLabels")
EXPECTED = {101, 102, 103, 104, 201, 202, 203, 301, 401}


def properties(obj):
    return {p.get("name"): p.get("value") for p in obj.findall("./properties/property")}


def normalize(group, allow_art_property=False):
    group = deepcopy(group)
    if group.get("name") == "PlayerSpawn":
        group.set("visible", "1")
    if allow_art_property:
        for obj in group.findall("object"):
            props = obj.find("properties")
            if props is not None:
                for prop in list(props):
                    if prop.get("name") == "presentationSprite":
                        props.remove(prop)
    return ET.canonicalize(ET.tostring(group, encoding="unicode"), strip_text=True)


def check_references(root, path):
    for item in root.findall("tileset"):
        tsx = (path.parent / item.get("source")).resolve()
        assert tsx.is_file(), tsx
        tile_root = ET.parse(tsx).getroot()
        image = tile_root.find("image")
        if image is not None:
            assert (tsx.parent / image.get("source")).is_file()
        for tile in tile_root.findall("tile"):
            image = tile.find("image")
            if image is not None:
                assert (tsx.parent / image.get("source")).is_file()


def reachable_points(groups, is_rush):
    blocked = set()
    for obj in groups["Collision"].findall("object"):
        x, y = int(obj.get("x")) // 64, int(obj.get("y")) // 64
        w, h = int(obj.get("width")) // 64, int(obj.get("height")) // 64
        blocked.update((cx, cy) for cx in range(x, x + w) for cy in range(y, y + h))
    spawn = groups["PlayerSpawn"].find("object")
    start = (int(spawn.get("x")) // 64, int(spawn.get("y")) // 64)
    assert start not in blocked
    visited, queue = {start}, deque([start])
    while queue:
        x, y = queue.popleft()
        for p in ((x-1,y),(x+1,y),(x,y-1),(x,y+1)):
            if 0 <= p[0] < 12 and 0 <= p[1] < 8 and p not in blocked | visited:
                visited.add(p)
                queue.append(p)
    open_cells = {(x, y) for x in range(12) for y in range(8)} - blocked
    assert visited == open_cells, f"disconnected walkable cells: {open_cells - visited}"
    if is_rush:
        one_exit = {p for p in open_cells if sum(q in open_cells for q in
            ((p[0]-1,p[1]),(p[0]+1,p[1]),(p[0],p[1]-1),(p[0],p[1]+1))) <= 1}
        assert one_exit == {(1, 6), (2, 1), (8, 6)}, f"new dead-end cell: {one_exit}"
    points = groups["InteractionPoints"].findall("object")
    assert len(points) == 9
    for point in points:
        cell = (int(point.get("x")) // 64, int(point.get("y")) // 64)
        assert cell in visited, f"unreachable station {properties(point)['stationId']}"
    if is_rush:
        island = {(x, y) for x in range(4, 7) for y in range(3, 5)}
        assert island <= blocked, "island can be crossed"
        assert all((x, y) not in blocked for x, y in ((3, 3), (3, 4), (7, 3), (7, 4), (5, 2), (5, 5)))

        def route(via_top):
            start, finish = (3, 4), (7, 4)
            seen, todo = {start}, deque([start])
            while todo:
                x, y = todo.popleft()
                if (x, y) == finish:
                    return True
                for nx, ny in ((x-1,y),(x+1,y),(x,y-1),(x,y+1)):
                    if not (0 <= nx < 12 and 0 <= ny < 8) or (nx, ny) in blocked | seen:
                        continue
                    if 4 <= nx <= 6 and not (ny <= 2 if via_top else ny >= 5):
                        continue
                    seen.add((nx, ny))
                    todo.append((nx, ny))
            return False

        assert route(True) and route(False), "both island bypass routes must exist"
    return len(visited)


def check(name):
    filename = name + ".tmx"
    path = MAPS / filename
    old = ET.parse(BACKUP / filename).getroot()
    new = ET.parse(path).getroot()
    for key in ("orientation", "width", "height", "tilewidth", "tileheight"):
        assert old.get(key) == new.get(key), (filename, key)
    old_map_props = {p.get("name"): p.get("value") for p in old.findall("./properties/property")}
    new_map_props = {p.get("name"): p.get("value") for p in new.findall("./properties/property")}
    assert old_map_props.items() <= new_map_props.items()
    old_groups = {g.get("name"): g for g in old.findall("objectgroup")}
    new_groups = {g.get("name"): g for g in new.findall("objectgroup")}
    for group_name in PROTECTED:
        if group_name == "Collision" and name == "level_02_lunch_rush":
            old_collision, new_collision = deepcopy(old_groups[group_name]), deepcopy(new_groups[group_name])
            old_island = [obj for obj in old_collision.findall("object") if obj.get("name") == "IslandCounter"]
            new_island = [obj for obj in new_collision.findall("object") if obj.get("name") == "CentralIsland"]
            assert len(old_island) == 4 and len(new_island) == 1
            assert {key: new_island[0].get(key) for key in ("x", "y", "width", "height")} == {
                "x": "256", "y": "192", "width": "192", "height": "128"}
            for obj in old_island:
                old_collision.remove(obj)
            new_collision.remove(new_island[0])
            assert normalize(old_collision) == normalize(new_collision), (filename, "other collisions")
        else:
            assert normalize(old_groups[group_name]) == normalize(new_groups[group_name], True), (filename, group_name)
    stations = new_groups["FunctionalStations"].findall("object")
    ids = [int(properties(s)["stationId"]) for s in stations]
    assert len(ids) == 9 and set(ids) == EXPECTED
    for station in stations:
        art_path = properties(station).get("presentationSprite", "")
        assert art_path.endswith(".png") and (path.parent / art_path).is_file(), art_path
    art_objects = new_groups["StationArt"].findall("object")
    art_ids = [int(properties(x)["stationId"]) for x in art_objects]
    assert set(art_ids) == EXPECTED and len(art_ids) == 9
    station_by_id = {int(properties(s)["stationId"]): s for s in stations}
    for art in art_objects:
        station = station_by_id[int(properties(art)["stationId"])]
        assert int(art.get("x")) == int(station.get("x")) + 8
        assert int(art.get("y")) == int(station.get("y")) + 56
    assert new_groups["PlayerSpawn"].get("visible") == "0"
    assert new_groups["DebugLabels"].get("visible") == "0"
    check_references(new, path)
    reachable = reachable_points(new_groups, name == "level_02_lunch_rush")
    if name == "level_02_lunch_rush":
        furniture = new_groups["FurnitureArt"].findall("object")
        assert len(furniture) == 1
        visual = furniture[0]
        assert {key: visual.get(key) for key in ("x", "y", "width", "height")} == {
            "x": "256", "y": "320", "width": "192", "height": "128"}
        ground = next(layer for layer in new.findall("layer") if layer.get("name") == "Ground")
        rows = [[int(v) for v in line.strip().rstrip(",").split(",")]
                for line in ground.find("data").text.strip().splitlines()]
        assert len({rows[y][x] for y in range(12, 28) for x in range(4, 28)}) == 1, "central wood floor must be uniform"
        assert (5, 5) not in {(x, y) for x in range(4, 7) for y in range(3, 5)}
    image = Image.open(PREVIEWS / (name.split("_")[0] + "_" + name.split("_")[1] + "_final_preview.png"))
    assert image.size == (768, 512), image.size
    print(f"PASS {filename}: protected logic checked, 9 art matches, 9 reachable points, {reachable} reachable cells")


if __name__ == "__main__":
    for name in NAMES:
        check(name)
