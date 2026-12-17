"""Build the isolated Corner Cafe orthogonal art study from Almond's ZIP."""

from io import BytesIO
from pathlib import Path
import hashlib
import xml.etree.ElementTree as ET
import zipfile

from PIL import Image, ImageDraw


ROOT = Path(__file__).resolve().parents[2]
ARCHIVE = Path("E:/CornerCafe.zip")
SOURCE = ROOT / "resources/assets/third_party/corner_cafe/source"
CUSTOM = ROOT / "resources/assets/selected/style_test"
MAP_DIR = ROOT / "resources/maps/style_test"
REVIEW = ROOT / "docs/art/style_test"
WIDTH, HEIGHT = 56, 36
INK = "#37282d"
WOOD = "#b88655"
LIGHT_WOOD = "#dfbd87"
CREAM = "#eee0bd"
SAGE = "#91a985"


def load(z, name):
    return Image.open(BytesIO(z.read("CornerCafe/" + name))).convert("RGBA")


def canvas(size):
    return Image.new("RGBA", size, (0, 0, 0, 0))


def soften_floor(source, shadow, light):
    """Keep the author's tile pattern while compressing its color contrast."""
    grey = source.convert("L")
    lo, hi = grey.getextrema()
    result = Image.new("RGBA", source.size)
    for y in range(source.height):
        for x in range(source.width):
            ratio = (grey.getpixel((x, y)) - lo) / max(1, hi - lo)
            rgb = tuple(round(a + ratio * (b - a)) for a, b in zip(shadow, light))
            result.putpixel((x, y), (*rgb, 255))
    return result


def quiet_wood_floor(source):
    """Use the source wood palette with two broad planks per tile."""
    palette = soften_floor(source, (111, 77, 56), (145, 107, 76))
    pixels = list(palette.getdata())
    base = tuple(round(sum(pixel[channel] for pixel in pixels) / len(pixels)) for channel in range(3))
    im = Image.new("RGBA", (16, 16), (*base, 255))
    d = ImageDraw.Draw(im)
    d.line((0, 0, 15, 0), fill=(111, 78, 58, 255))
    d.line((0, 8, 15, 8), fill=(111, 78, 58, 255))
    d.line((6, 1, 6, 7), fill=(117, 83, 61, 255))
    d.line((12, 9, 12, 15), fill=(117, 83, 61, 255))
    d.line((0, 2, 5, 2), fill=(140, 103, 75, 255))
    d.line((0, 10, 11, 10), fill=(140, 103, 75, 255))
    return im


def rect(draw, box, fill, outline=INK, width=1):
    draw.rectangle(box, fill=fill, outline=outline, width=width)


def base_station(kind):
    im = canvas((48, 48))
    d = ImageDraw.Draw(im)
    if kind == "ingredient":
        rect(d, (2, 3, 45, 44), "#775338", width=2)
        rect(d, (6, 7, 41, 40), LIGHT_WOOD)
        for y in (14, 27):
            d.line((7, y, 40, y), fill="#8a613d", width=2)
        for x in (10, 37):
            d.rectangle((x, 38, x + 2, 40), fill="#d8bb86")
    elif kind == "wood":
        rect(d, (2, 3, 45, 44), "#765039", width=2)
        rect(d, (6, 7, 41, 40), WOOD)
        d.line((9, 37, 38, 37), fill="#e8cf9a", width=2)
        for x in (11, 35):
            d.rectangle((x, 38, x + 3, 40), fill="#e3c490")
    elif kind == "metal":
        rect(d, (2, 3, 45, 44), "#526a6c", width=2)
        rect(d, (6, 7, 41, 40), "#a4b5ad")
        d.line((10, 38, 37, 38), fill="#d7d4bd", width=2)
    return im, d


def station_ingredient(color, shape):
    im, d = base_station("ingredient")
    for x, y in ((15, 15), (32, 15), (15, 32), (32, 32)):
        if shape == "leaf":
            d.ellipse((x - 6, y - 5, x + 5, y + 5), fill=color, outline=INK)
            d.line((x - 2, y + 3, x + 2, y - 3), fill="#e0e9b8")
        elif shape == "mushroom":
            rect(d, (x - 2, y, x + 2, y + 5), "#e9d8b8")
            d.pieslice((x - 6, y - 6, x + 6, y + 3), 180, 360, fill=color, outline=INK)
        elif shape == "egg":
            d.ellipse((x - 4, y - 6, x + 4, y + 5), fill=color, outline=INK)
        else:
            d.ellipse((x - 5, y - 4, x + 5, y + 5), fill=color, outline=INK)
            d.polygon(((x - 3, y - 4), (x, y - 7), (x + 3, y - 4)), fill="#6e965e")
    return im


def station_special(kind):
    if kind == "cutting":
        im, d = base_station("wood")
        rect(d, (10, 10, 37, 34), "#eed6a3", width=2)
        d.line((13, 29, 33, 14), fill=INK, width=3)
        d.line((12, 30, 20, 24), fill="#eef1e4", width=2)
        for x in (27, 32):
            d.ellipse((x, 28, x + 3, 31), fill="#d97e68")
    elif kind == "stove":
        im, d = base_station("metal")
        rect(d, (7, 8, 40, 39), "#535966", width=2)
        for x in (16, 32):
            for y in (17, 32):
                d.ellipse((x - 6, y - 6, x + 5, y + 5), fill="#252e35", outline="#c9d2c4")
                d.ellipse((x - 2, y - 2, x + 2, y + 2), fill="#df9e5e")
    elif kind == "plating":
        im, d = base_station("wood")
        for x in (16, 33):
            d.ellipse((x - 10, 13, x + 8, 31), fill="#f5efe3", outline=INK, width=2)
            d.ellipse((x - 5, 18, x + 3, 26), outline="#bbc8b6")
    elif kind == "serving":
        im, d = base_station("wood")
        rect(d, (8, 11, 39, 34), "#e9c99a")
        d.ellipse((19, 14, 29, 25), fill="#eec56d", outline=INK)
        d.line((16, 27, 32, 27), fill="#806b4c", width=2)
        d.polygon(((20, 36), (28, 36), (24, 40)), fill="#e9c56c")
    else:
        im, d = base_station("metal")
        d.ellipse((8, 7, 40, 36), fill="#718c83", outline=INK, width=2)
        d.ellipse((14, 12, 34, 30), fill="#283f41", outline="#b5c6b3", width=2)
        rect(d, (7, 34, 40, 40), "#aabcb0")
    return im


def furniture(kind):
    if kind == "table":
        im = canvas((64, 48)); d = ImageDraw.Draw(im)
        rect(d, (2, 2, 61, 45), "#8a593d", width=2)
        rect(d, (6, 6, 57, 41), LIGHT_WOOD)
        rect(d, (22, 8, 41, 39), "#eee0bf", outline="#c49f71")
        for x in (14, 50):
            d.ellipse((x - 5, 17, x + 5, 28), fill="#f5f0df", outline=INK)
        d.ellipse((28, 20, 34, 26), fill="#c58068", outline=INK)
    elif kind == "chair":
        im = canvas((32, 32)); d = ImageDraw.Draw(im)
        rect(d, (3, 3, 28, 28), "#77533d", width=2)
        rect(d, (7, 7, 24, 24), "#a8b89b")
        d.line((5, 7, 26, 7), fill="#e2c391", width=3)
    elif kind == "plant":
        im = canvas((32, 32)); d = ImageDraw.Draw(im)
        rect(d, (8, 20, 23, 29), "#c08c64")
        for x, y, r in ((11, 12, 7), (21, 11, 7), (16, 19, 7)):
            d.ellipse((x-r, y-r, x+r, y+r), fill=SAGE, outline=INK)
        d.ellipse((13, 11, 19, 17), fill="#b9ca9b")
    elif kind == "counter":
        im = canvas((64, 32)); d = ImageDraw.Draw(im)
        rect(d, (1, 1, 62, 30), "#76513b", width=2)
        rect(d, (5, 5, 58, 26), LIGHT_WOOD)
        d.line((7, 21, 56, 21), fill="#ac7651", width=2)
    elif kind == "menu":
        im = canvas((32, 32)); d = ImageDraw.Draw(im)
        rect(d, (1, 1, 30, 30), "#6f523e", width=2)
        rect(d, (5, 5, 26, 26), "#3c5b54")
        for y in (10, 15, 20):
            d.line((9, y, 22, y), fill="#ead6a5", width=2)
    elif kind == "window":
        im = canvas((48, 16)); d = ImageDraw.Draw(im)
        rect(d, (1, 1, 46, 14), "#8f6847", width=2)
        rect(d, (5, 3, 42, 12), "#a7d1cf", outline="#e8e6cb")
        d.line((24, 3, 24, 12), fill="#8f6847", width=2)
    elif kind == "entrance":
        im = canvas((64, 32)); d = ImageDraw.Draw(im)
        rect(d, (1, 1, 62, 30), "#8f6847", width=2)
        rect(d, (5, 5, 58, 26), "#a7d1cf", outline="#e8e6cb")
        d.line((32, 4, 32, 27), fill=INK, width=2)
        d.ellipse((27, 15, 29, 17), fill="#dfbc79")
        d.ellipse((35, 15, 37, 17), fill="#dfbc79")
    elif kind == "cabinet_bridge":
        im = canvas((32, 48)); d = ImageDraw.Draw(im)
        rect(d, (0, 3, 31, 44), "#775338", width=2)
        rect(d, (2, 7, 29, 40), LIGHT_WOOD)
        d.line((4, 14, 27, 14), fill="#9d724d", width=2)
        d.line((4, 28, 27, 28), fill="#9d724d", width=2)
        d.rectangle((13, 37, 18, 39), fill="#8a613d")
    elif kind == "prep_counter":
        im = canvas((64, 48)); d = ImageDraw.Draw(im)
        rect(d, (0, 3, 63, 44), "#765039", width=2)
        rect(d, (3, 7, 60, 40), "#c79e70")
        for x in (13, 31, 49):
            d.rectangle((x, 34, x + 5, 37), fill="#e6c995")
        d.ellipse((43, 15, 54, 26), fill="#e9dec5", outline=INK)
    elif kind == "serving_run":
        im = canvas((96, 48)); d = ImageDraw.Draw(im)
        rect(d, (0, 3, 95, 44), "#765039", width=2)
        rect(d, (3, 7, 92, 40), LIGHT_WOOD)
        d.line((6, 35, 89, 35), fill="#a9714d", width=2)
        for x in (29, 59, 82):
            d.rectangle((x, 37, x + 5, 39), fill="#8a613d")
        d.ellipse((47, 14, 64, 30), fill="#f2ecde", outline=INK)
    elif kind == "pass_counter":
        im = canvas((32, 96)); d = ImageDraw.Draw(im)
        rect(d, (1, 1, 30, 94), "#765039", width=2)
        rect(d, (5, 5, 26, 90), "#dfbd87")
        for y in (18, 48, 78):
            d.line((6, y, 25, y), fill="#ad7c52", width=2)
        d.ellipse((8, 27, 23, 42), fill="#f3eddd", outline=INK)
        d.ellipse((8, 57, 23, 72), fill="#f3eddd", outline=INK)
    elif kind == "display_shelf":
        im = canvas((48, 16)); d = ImageDraw.Draw(im)
        rect(d, (0, 1, 47, 14), "#7b5840", width=2)
        rect(d, (3, 4, 44, 11), LIGHT_WOOD)
        for x, color in ((9, "#c27e68"), (23, "#a5b78f"), (37, "#eee5ca")):
            d.ellipse((x-4, 3, x+4, 11), fill=color, outline=INK)
    elif kind == "tableware":
        im = canvas((16, 16)); d = ImageDraw.Draw(im)
        d.ellipse((1, 1, 14, 14), fill="#f4ecda", outline=INK)
        d.ellipse((4, 4, 11, 11), outline="#b8b8a2")
    return im


def make_custom(z):
    CUSTOM.mkdir(parents=True, exist_ok=True)
    images = {
        "wall": Image.new("RGBA", (16, 16), "#e5d5b5"),
        "divider": Image.new("RGBA", (16, 16), "#b99a70"),
        "tomato_shelf": station_ingredient("#d78372", "tomato"),
        "lettuce_shelf": station_ingredient("#a7c393", "leaf"),
        "mushroom_shelf": station_ingredient("#a97e67", "mushroom"),
        "egg_shelf": station_ingredient("#f2e6c0", "egg"),
        "cutting_board": station_special("cutting"),
        "stove": station_special("stove"),
        "plating": station_special("plating"),
        "serving": station_special("serving"),
        "trash": station_special("trash"),
    }
    images["floor_wood_quiet"] = quiet_wood_floor(load(z, "sprites/floor_wood_a.png"))
    images["floor_cream"] = soften_floor(load(z, "sprites/floor_checker.png"),
        (231, 219, 198), (241, 233, 216))
    for name in ("table", "chair", "plant", "counter", "menu", "window", "entrance",
                 "cabinet_bridge", "prep_counter", "serving_run", "pass_counter",
                 "display_shelf", "tableware"):
        images[name] = furniture(name)
    ImageDraw.Draw(images["wall"]).rectangle((0, 0, 15, 15), outline="#c2ae8e")
    ImageDraw.Draw(images["divider"]).rectangle((0, 0, 15, 15), outline="#8f704f")
    tsx = ET.Element("tileset", {"version": "1.10", "name": "restaurant_style_test_custom",
        "tilewidth": "64", "tileheight": "48", "tilecount": str(len(images)), "columns": "0"})
    ET.SubElement(tsx, "grid", {"orientation": "orthogonal", "width": "1", "height": "1"})
    for index, (name, im) in enumerate(images.items()):
        im.save(CUSTOM / (name + ".png"))
        tile = ET.SubElement(tsx, "tile", {"id": str(index)})
        props = ET.SubElement(tile, "properties")
        ET.SubElement(props, "property", {"name": "name", "value": name})
        ET.SubElement(tile, "image", {"width": str(im.width), "height": str(im.height), "source": name + ".png"})
    ET.indent(tsx, space="  ")
    ET.ElementTree(tsx).write(CUSTOM / "restaurant_style_test_custom.tsx", encoding="utf-8", xml_declaration=True)
    return {name: 97 + i for i, name in enumerate(images)}, images


def add_grid(root, name, cells, visible=True):
    layer = ET.SubElement(root, "layer", {"id": str(len(root) + 1), "name": name,
        "width": str(WIDTH), "height": str(HEIGHT), "visible": "1" if visible else "0"})
    ET.SubElement(layer, "data", {"encoding": "csv"}).text = "\n" + ",\n".join(",".join(map(str, row)) for row in cells) + "\n"


def group(root, name, visible=True):
    return ET.SubElement(root, "objectgroup", {"id": str(len(root) + 1), "name": name,
        "visible": "1" if visible else "0"})


def prop(obj, name, value, kind="string"):
    props = obj.find("properties")
    if props is None:
        props = ET.SubElement(obj, "properties")
    ET.SubElement(props, "property", {"name": name, "type": kind, "value": str(value)})


def build_map(path, tsx_source, gids, images):
    root = ET.Element("map", {"version": "1.10", "tiledversion": "1.12.2", "orientation": "orthogonal",
        "renderorder": "right-down", "width": str(WIDTH), "height": str(HEIGHT), "tilewidth": "16",
        "tileheight": "16", "infinite": "0", "nextlayerid": "20", "nextobjectid": "200"})
    prop(root, "purpose", "art review only")
    prop(root, "worldScale", 4, "int")
    prop(root, "logicalCellPixels", 64, "int")
    ET.SubElement(root, "tileset", {"firstgid": "1", "source": tsx_source[0]})
    ET.SubElement(root, "tileset", {"firstgid": "97", "source": tsx_source[1]})
    ground = [[gids["floor_wood_quiet"] for _ in range(WIDTH)] for _ in range(HEIGHT)]
    details = [[0] * WIDTH for _ in range(HEIGHT)]
    walls = [[0] * WIDTH for _ in range(HEIGHT)]
    for y in range(4, 32):
        for x in range(35, 54):
            ground[y][x] = gids["floor_cream"]
    for y in range(HEIGHT):
        for x in range(WIDTH):
            if x < 2 or x >= 54 or y < 3 or y >= 33:
                walls[y][x] = gids["wall"]
            if x in (33, 34) and 3 <= y < 33 and not (18 <= y <= 23):
                walls[y][x] = gids["divider"]
    for y in range(33, 36):
        for x in range(12, 16):
            walls[y][x] = 0
            ground[y][x] = gids["floor_wood_quiet"]
    # A one-tile cream transition keeps the service doorway visually open.
    for y in range(18, 24):
        ground[y][34] = gids["floor_cream"]
    add_grid(root, "Ground", ground)
    add_grid(root, "FloorDetails", details)
    add_grid(root, "Walls", walls)
    back = group(root, "BackDecorations")
    furn = group(root, "Furniture")
    stations = group(root, "FunctionalStations")
    group(root, "Foreground")
    collisions = group(root, "Collision", False)
    points = group(root, "InteractionPoints", False)
    spawn = group(root, "PlayerSpawn", False)
    group(root, "DebugLabels", False)
    oid = 1

    def tile_obj(parent, name, tile, x, y, **metadata):
        nonlocal oid
        im = images[tile]
        obj = ET.SubElement(parent, "object", {"id": str(oid), "name": name,
            "gid": str(gids[tile]), "x": str(x * 16), "y": str(y * 16 + im.height),
            "width": str(im.width), "height": str(im.height)})
        oid += 1
        for key, value in metadata.items():
            prop(obj, key, value, "int" if key == "stationId" else "string")
        return obj

    def area(parent, name, x, y, w, h, point=False):
        nonlocal oid
        obj = ET.SubElement(parent, "object", {"id": str(oid), "name": name,
            "x": str(x * 16), "y": str(y * 16), "width": str(w * 16), "height": str(h * 16)})
        oid += 1
        if point:
            ET.SubElement(obj, "point")
        return obj

    for name, x, y, w, h in (
        ("Top wall", 0, 0, 56, 3), ("Left wall", 0, 3, 2, 30),
        ("Right wall", 54, 3, 2, 30), ("Bottom left wall", 0, 33, 12, 3),
        ("Bottom right wall", 16, 33, 40, 3),
        ("Divider upper", 33, 3, 2, 15), ("Divider lower", 33, 24, 2, 9),
    ):
        area(collisions, name, x, y, w, h)

    # Slim roof-plane windows and a floor-level entrance remain orthogonal.
    for x in (7, 17, 27, 41):
        tile_obj(back, "Top-down skylight", "window", x, 1)
    tile_obj(back, "Entrance", "entrance", 12, 32)
    tile_obj(back, "Menu", "menu", 25, 5)
    tile_obj(back, "Decorative shelf", "display_shelf", 4, 5)
    tile_obj(back, "Decorative shelf", "display_shelf", 20, 5)
    for x, y in ((4, 9), (29, 6), (4, 28), (29, 29), (36, 29)):
        tile_obj(furn, "Potted plant", "plant", x, y)
    for x, y in ((9, 8), (23, 8), (9, 20), (23, 20)):
        tile_obj(furn, "Dining table", "table", x, y)
        tile_obj(furn, "Chair", "chair", x + 1, y - 3)
        tile_obj(furn, "Chair", "chair", x + 1, y + 4)
        area(collisions, "Dining table", x, y, 4, 3)
        area(collisions, "Chair", x + 1, y - 3, 2, 2)
        area(collisions, "Chair", x + 1, y + 4, 2, 2)
    for x in (24, 28):
        tile_obj(furn, "Service counter", "counter", x, 15)
        area(collisions, "Service counter", x, 15, 4, 2)
    for x in (26, 30):
        tile_obj(furn, "Tableware", "tableware", x, 15)
    tile_obj(furn, "Serving pass counter", "pass_counter", 33, 12)
    area(collisions, "Serving pass counter", 33, 12, 2, 6)
    for x in (39, 44, 49):
        tile_obj(furn, "Ingredient cabinet link", "cabinet_bridge", x, 6)
        area(collisions, "Ingredient cabinet link", x, 6, 2, 3)
    tile_obj(furn, "Prep counter link", "prep_counter", 40, 15)
    area(collisions, "Prep counter link", 40, 15, 4, 3)
    tile_obj(furn, "Serving counter link", "serving_run", 42, 25)
    area(collisions, "Serving counter link", 42, 25, 6, 3)
    layouts = [
        (101, "番茄架", "tomato_shelf", 36, 6, "S"),
        (102, "生菜架", "lettuce_shelf", 41, 6, "S"),
        (103, "蘑菇架", "mushroom_shelf", 46, 6, "S"),
        (104, "鸡蛋架", "egg_shelf", 51, 6, "S"),
        (201, "切菜板", "cutting_board", 37, 15, "S"),
        (202, "炉灶", "stove", 44, 15, "S"),
        (401, "垃圾桶", "trash", 50, 15, "S"),
        (203, "装盘台", "plating", 39, 25, "N"),
        (301, "出餐口", "serving", 48, 25, "N"),
    ]
    kinds = {201: "CuttingBoard", 202: "CookingStove", 203: "PlatingCounter", 301: "ServingCounter", 401: "TrashBin"}
    ingredients = {101: "TOMATO", 102: "LETTUCE", 103: "MUSHROOM", 104: "EGG"}
    for sid, label, tile, x, y, side in layouts:
        obj = tile_obj(stations, label, tile, x, y, stationId=sid,
            objectType="IngredientShelf" if sid < 200 else kinds[sid],
            displayName=label, interactionSide=side, sourceSprite=tile + ".png")
        if sid in ingredients:
            prop(obj, "ingredientType", ingredients[sid])
        area(collisions, label, x, y, 3, 3)
        p = area(points, label + " interaction", x + 1, y + (3 if side == "S" else -1), 0, 0, True)
        prop(p, "stationId", sid, "int")
        prop(obj, "interactionPointId", p.get("id"), "int")
    area(spawn, "Sample spawn", 17, 17, 0, 0, True)
    root.set("nextobjectid", str(oid))
    ET.indent(root, space="  ")
    path.parent.mkdir(parents=True, exist_ok=True)
    ET.ElementTree(root).write(path, encoding="utf-8", xml_declaration=True)


def contact_sheet(z, images):
    source_names = ["floor_wood_a", "floor_checker"]
    sheet = Image.new("RGB", (1040, 800), "#f5eddf")
    d = ImageDraw.Draw(sheet)
    d.text((18, 10), "CORNER CAFE / FLOOR SOURCES", fill=INK)
    for i, name in enumerate(source_names):
        im = load(z, "sprites/" + name + ".png").resize((64, 64), Image.Resampling.NEAREST)
        x, y = 20 + (i % 8) * 127, 35 + (i // 8) * 105
        sheet.paste(im, (x, y), im)
        d.text((x, y + 68), name[:18], fill=INK)
    d.text((18, 250), "ADAPTED FLOORS + CUSTOM / STRICT TOP-DOWN / USED", fill=INK)
    for i, (name, image) in enumerate(images.items()):
        factor = max(1, min(3, 64 // max(image.size)))
        im = image.resize((image.width * factor, image.height * factor), Image.Resampling.NEAREST)
        x, y = 20 + (i % 8) * 127, 280 + (i // 8) * 110
        sheet.paste(im, (x, y), im)
        d.text((x, y + 70), name[:18], fill=INK)
    sheet.save(REVIEW / "asset_contact_sheet.png")


def main():
    if not ARCHIVE.is_file():
        raise FileNotFoundError(ARCHIVE)
    REVIEW.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(ARCHIVE) as z:
        for filename in ("LICENSE.txt", "README.md", "corner_cafe_tiles.tsx", "tileset_1x1.png"):
            SOURCE.mkdir(parents=True, exist_ok=True)
            (SOURCE / filename).write_bytes(z.read("CornerCafe/" + filename))
        gids, images = make_custom(z)
        contact_sheet(z, images)
    build_map(MAP_DIR / "restaurant_style_test.tmx",
        ("../../assets/third_party/corner_cafe/source/corner_cafe_tiles.tsx",
         "../../assets/selected/style_test/restaurant_style_test_custom.tsx"), gids, images)
    build_map(REVIEW / "restaurant_style_test.tmx",
        ("../../../resources/assets/third_party/corner_cafe/source/corner_cafe_tiles.tsx",
         "../../../resources/assets/selected/style_test/restaurant_style_test_custom.tsx"), gids, images)
    print("CornerCafe.zip SHA-256:", hashlib.sha256(ARCHIVE.read_bytes()).hexdigest())
    print("Created independent art-study maps and selected contact sheet")


if __name__ == "__main__":
    main()
