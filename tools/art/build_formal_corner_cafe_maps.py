"""Apply the frozen Corner Cafe look to both official maps, preserving logic."""

from pathlib import Path
import hashlib
import xml.etree.ElementTree as ET

from PIL import Image, ImageDraw


ROOT = Path(__file__).resolve().parents[2]
MAPS = ROOT / "resources/maps"
BACKUP = MAPS / "backups/pre_v03"
CUSTOM = ROOT / "resources/assets/selected/style_test"
EXTRA = ROOT / "resources/assets/selected/formal_maps"
EXPECTED_SHA = {
    "level_01_opening_day.tmx": "F26F7886E94B6031C26096D233B6DC6C223FDB8D2372696F19AC05F235E842D8",
    "level_02_lunch_rush.tmx": "F273584014D1EA80DDF321D5E13060F3C25E8CA9253DEAE14382E641CA72B4BC",
}
STATION_IMAGES = {
    101: "tomato_shelf", 102: "lettuce_shelf", 103: "mushroom_shelf", 104: "egg_shelf",
    201: "cutting_board", 202: "stove", 203: "plating", 301: "serving", 401: "trash",
}
W, H = 48, 32


def tileset_names():
    root = ET.parse(CUSTOM / "restaurant_style_test_custom.tsx").getroot()
    return {tile.find("./properties/property").get("value"): 97 + int(tile.get("id")) for tile in root.findall("tile")}


def make_island():
    """One 192x128 top-down island with a matching collision footprint."""
    EXTRA.mkdir(parents=True, exist_ok=True)
    im = Image.new("RGBA", (192, 128), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.rectangle((1, 1, 190, 126), fill="#6b4c38", outline="#37282d", width=2)
    d.rectangle((6, 6, 185, 121), fill="#d5ad78", outline="#9c704d", width=2)
    d.rectangle((12, 12, 179, 115), fill="#dfbd87", outline="#a67c55")
    # Fitted cabinet panels, sink, plate, and chopping board remain readable.
    for x in (16, 53, 90, 127, 164):
        d.rectangle((x, 104, x + 19, 109), fill="#9b6d49")
        d.rectangle((x + 6, 106, x + 13, 108), fill="#eee1ba")
    d.rectangle((20, 23, 67, 65), fill="#a4b6ad", outline="#445958", width=2)
    d.rectangle((25, 28, 62, 60), fill="#718e88", outline="#344e4c")
    d.ellipse((81, 22, 113, 54), fill="#f2ecdb", outline="#37282d", width=2)
    d.ellipse((89, 30, 105, 46), outline="#aab8a5")
    d.rectangle((132, 25, 174, 72), fill="#ebd3a1", outline="#8b6443", width=2)
    d.line((139, 64, 166, 34), fill="#37282d", width=3)
    d.line((136, 82, 175, 82), fill="#aa8057", width=2)
    im.save(EXTRA / "lunch_island.png")
    tsx = ET.Element("tileset", {"version": "1.10", "name": "restaurant_formal_extra",
        "tilewidth": "192", "tileheight": "128", "tilecount": "1", "columns": "0"})
    ET.SubElement(tsx, "grid", {"orientation": "orthogonal", "width": "1", "height": "1"})
    tile = ET.SubElement(tsx, "tile", {"id": "0"})
    ET.SubElement(tile, "image", {"width": "192", "height": "128", "source": "lunch_island.png"})
    ET.indent(tsx, space="  ")
    ET.ElementTree(tsx).write(EXTRA / "restaurant_formal_extra.tsx", encoding="utf-8", xml_declaration=True)


def property_of(obj, name):
    for prop in obj.findall("./properties/property"):
        if prop.get("name") == name:
            return prop
    raise KeyError(name)


def grid(layer):
    data = layer.find("data")
    assert data.get("encoding") == "csv"
    rows = [[int(v) for v in line.strip().rstrip(",").split(",")]
            for line in data.text.strip().splitlines()]
    assert len(rows) == H and all(len(row) == W for row in rows)
    return rows


def save_grid(layer, rows):
    layer.find("data").text = "\n" + ",\n".join(",".join(map(str, row)) for row in rows) + "\n"


def make_tile_object(parent, number, name, gid, x, y, width, height, station_id=None):
    obj = ET.SubElement(parent, "object", {"id": str(number), "name": name,
        "gid": str(gid), "x": str(x), "y": str(y + height),
        "width": str(width), "height": str(height)})
    if station_id is not None:
        props = ET.SubElement(obj, "properties")
        ET.SubElement(props, "property", {"name": "stationId", "type": "int", "value": str(station_id)})
    return obj


def build_one(name, gids):
    source = BACKUP / name
    assert source.is_file(), source
    sha = hashlib.sha256(source.read_bytes()).hexdigest().upper()
    assert sha == EXPECTED_SHA[name], f"backup changed: {source}"
    root = ET.parse(source).getroot()
    assert (root.get("width"), root.get("height"), root.get("tilewidth"), root.get("tileheight")) == ("48", "32", "16", "16")
    is_rush = name.startswith("level_02")

    # Replace only visual tilesets. The protected object groups are kept intact.
    first_layer = next(x for x in root if x.tag in ("layer", "objectgroup"))
    for old in root.findall("tileset"):
        root.remove(old)
    index = list(root).index(first_layer)
    for offset, (gid, path) in enumerate((
        (1, "../assets/third_party/corner_cafe/source/corner_cafe_tiles.tsx"),
        (97, "../assets/selected/style_test/restaurant_style_test_custom.tsx"),
        (300, "../assets/selected/formal_maps/restaurant_formal_extra.tsx"),
    )):
        root.insert(index + offset, ET.Element("tileset", {"firstgid": str(gid), "source": path}))
    children = {el.get("name"): el for el in root if el.tag in ("layer", "objectgroup")}
    ground = [[gids["floor_wood_quiet"] for _ in range(W)] for _ in range(H)]
    details = [[0] * W for _ in range(H)]
    walls = [[0] * W for _ in range(H)]
    for y in range(H):
        for x in range(W):
            if x < 4 or x >= 44 or y < 4 or y >= 28:
                walls[y][x] = gids["wall"]
    save_grid(children["Ground"], ground)
    save_grid(children["FloorDetails"], details)
    save_grid(children["Walls"], walls)
    save_grid(children["Furniture"], [[0] * W for _ in range(H)])
    save_grid(children["StationTiles"], [[0] * W for _ in range(H)])
    children["StationTiles"].set("visible", "0")
    children["PlayerSpawn"].set("visible", "0")
    if is_rush:
        collision = children["Collision"]
        old_island = [obj for obj in collision.findall("object") if obj.get("name") == "IslandCounter"]
        assert len(old_island) == 4
        for obj in old_island[1:]:
            collision.remove(obj)
        old_island[0].set("name", "CentralIsland")
        old_island[0].set("x", str(4 * 64))
        old_island[0].set("y", str(3 * 64))
        old_island[0].set("width", str(3 * 64))
        old_island[0].set("height", str(2 * 64))

    max_layer = max(int(x.get("id")) for x in root if x.tag in ("layer", "objectgroup"))
    station_art = ET.Element("objectgroup", {"id": str(max_layer + 2), "name": "StationArt"})
    furniture_art = ET.Element("objectgroup", {"id": str(max_layer + 1), "name": "FurnitureArt"})
    furniture_index = list(root).index(children["Furniture"])
    root.insert(furniture_index + 1, furniture_art)
    station_index = list(root).index(children["FunctionalStations"])
    root.insert(station_index, station_art)
    root.set("nextlayerid", str(max_layer + 3))
    foreground = children["Foreground"]
    root.remove(foreground)
    root.insert(list(root).index(children["Collision"]), foreground)

    next_id = int(root.get("nextobjectid"))

    def deco(group, label, tile, tx, ty):
        nonlocal next_id
        image = Image.open(CUSTOM / (tile + ".png"))
        make_tile_object(group, next_id, label, gids[tile], tx * 16, ty * 16, image.width, image.height)
        next_id += 1

    # Perimeter decorations sit inside already blocked wall cells.
    back = children["BackDecorations"]
    for x in ((7, 20, 35) if is_rush else (8, 22, 36)):
        deco(back, "Roof-plane window", "window", x, 1)
    deco(back, "Menu board", "menu", 40 if is_rush else 39, 1)
    deco(back, "Dish display", "display_shelf", 4, 2)
    deco(back, "Dish display", "display_shelf", 27, 2)
    for x in ((6, 40) if is_rush else (5, 40)):
        deco(back, "Wall-side plant", "plant", x, 28)
    deco(back, "Dining nook table", "table", 15 if is_rush else 14, 28)
    deco(back, "Dining nook chair", "chair", 12 if is_rush else 11, 28)
    deco(back, "Dining nook chair", "chair", 20 if is_rush else 19, 28)
    if is_rush:
        make_tile_object(furniture_art, next_id, "Extended central island", 300,
            4 * 64, 3 * 64, 192, 128)
        next_id += 1

    for station in children["FunctionalStations"].findall("object"):
        sid = int(property_of(station, "stationId").get("value"))
        assert sid in STATION_IMAGES
        art = STATION_IMAGES[sid]
        x, y = int(station.get("x")), int(station.get("y"))
        assert (int(station.get("width")), int(station.get("height"))) == (64, 64)
        make_tile_object(station_art, next_id, f"Station {sid} visual", gids[art],
            x + 8, y + 8, 48, 48, sid)
        next_id += 1
        properties = station.find("properties")
        ET.SubElement(properties, "property", {"name": "presentationSprite", "value":
            "../assets/selected/style_test/" + art + ".png"})
    root.set("nextobjectid", str(next_id))
    ET.indent(root, space="  ")
    ET.ElementTree(root).write(MAPS / name, encoding="utf-8", xml_declaration=True)
    print("Built", name, "from", sha)


def main():
    make_island()
    gids = tileset_names()
    for name in EXPECTED_SHA:
        build_one(name, gids)


if __name__ == "__main__":
    main()
