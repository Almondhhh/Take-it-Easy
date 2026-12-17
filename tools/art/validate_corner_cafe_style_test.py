"""Validate the isolated art-study maps without touching gameplay data."""

from collections import deque
from pathlib import Path
import xml.etree.ElementTree as ET

from PIL import Image


ROOT = Path(__file__).resolve().parents[2]
EXPECTED = {101, 102, 103, 104, 201, 202, 203, 301, 401}
LAYERS = ["Ground", "FloorDetails", "Walls", "BackDecorations", "Furniture",
          "FunctionalStations", "Foreground", "Collision", "InteractionPoints",
          "PlayerSpawn", "DebugLabels"]


def props(obj):
    return {p.get("name"): p.get("value") for p in obj.findall("./properties/property")}


def check(path):
    root = ET.parse(path).getroot()
    assert root.get("orientation") == "orthogonal"
    assert (root.get("width"), root.get("height"), root.get("tilewidth"), root.get("tileheight")) == ("56", "36", "16", "16")
    assert [x.get("name") for x in root if x.tag in ("layer", "objectgroup")] == LAYERS
    for entry in root.findall("tileset"):
        tsx = (path.parent / entry.get("source")).resolve()
        assert tsx.is_file(), tsx
        tileset = ET.parse(tsx).getroot()
        if tileset.find("image") is not None:
            assert (tsx.parent / tileset.find("image").get("source")).is_file()
        for tile in tileset.findall("tile"):
            image = tile.find("image")
            if image is not None:
                assert (tsx.parent / image.get("source")).is_file()
    groups = {x.get("name"): x for x in root.findall("objectgroup")}
    stations = groups["FunctionalStations"].findall("object")
    station_ids = [int(props(x)["stationId"]) for x in stations]
    assert len(stations) == 9 and set(station_ids) == EXPECTED
    points = groups["InteractionPoints"].findall("object")
    assert {int(props(x)["stationId"]) for x in points} == EXPECTED
    point_ids = {x.get("id") for x in points}
    for station in stations:
        assert props(station)["interactionPointId"] in point_ids
        assert station.get("gid")
    assert groups["Collision"].get("visible") == "0"
    assert groups["DebugLabels"].get("visible") == "0"
    blocked = set()
    for shape in groups["Collision"].findall("object"):
        x, y = int(shape.get("x")) // 16, int(shape.get("y")) // 16
        w, h = int(shape.get("width")) // 16, int(shape.get("height")) // 16
        blocked.update((cx, cy) for cx in range(x, x + w) for cy in range(y, y + h))
    spawns = groups["PlayerSpawn"].findall("object")
    assert len(spawns) == 1
    start = (int(spawns[0].get("x")) // 16, int(spawns[0].get("y")) // 16)
    assert start not in blocked
    visited, queue = {start}, deque([start])
    while queue:
        x, y = queue.popleft()
        for cx, cy in ((x-1,y),(x+1,y),(x,y-1),(x,y+1)):
            if 0 <= cx < 56 and 0 <= cy < 36 and (cx, cy) not in blocked | visited:
                visited.add((cx, cy))
                queue.append((cx, cy))
    assert (13, 34) in visited, "entrance is unreachable"
    for point in points:
        cell = (int(point.get("x")) // 16, int(point.get("y")) // 16)
        assert cell in visited, f"station {props(point)['stationId']} is unreachable"
    print("PASS", path, "9 unique reachable stations, all images present, entrance open")


if __name__ == "__main__":
    check(ROOT / "resources/maps/style_test/restaurant_style_test.tmx")
    check(ROOT / "docs/art/style_test/restaurant_style_test.tmx")
    preview = Image.open(ROOT / "docs/art/style_test/restaurant_style_test_preview.png")
    assert preview.size == (896, 576), preview.size
    print("PASS preview", preview.size)
