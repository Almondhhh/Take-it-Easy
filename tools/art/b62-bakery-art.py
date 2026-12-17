from argparse import ArgumentParser
from pathlib import Path

from PIL import Image, ImageDraw


ROOT = Path(__file__).resolve().parents[2]
ASSETS = ROOT / "resources/assets/selected"
EXPANSION = ASSETS / "expansion"
DARK = "#37282d"


def load(path):
    return Image.open(path).convert("RGBA")


def tomato(draw, x, y):
    draw.polygon([(x, y+1), (x+1, y), (x+4, y), (x+5, y+1),
                  (x+5, y+2), (x+4, y+3), (x+1, y+3), (x, y+2)], fill="#79372e")
    draw.rectangle((x+1, y+1, x+4, y+2), fill="#d25a37")
    draw.point([(x+1, y+1), (x+3, y+2)], fill="#f6ca79")
    draw.point((x+4, y+2), fill="#b6432c")


def toast():
    image = Image.new("RGBA", (16, 16))
    draw = ImageDraw.Draw(image)
    draw.polygon([(1, 4), (2, 2), (5, 1), (10, 1), (13, 2), (14, 4),
                  (13, 6), (13, 13), (12, 14), (3, 14), (2, 13), (2, 6)], fill=DARK)
    draw.polygon([(2, 4), (3, 3), (5, 2), (10, 2), (12, 3), (13, 4),
                  (12, 6), (12, 13), (3, 13), (3, 6)], fill="#bf7b3c")
    draw.polygon([(3, 4), (5, 3), (10, 3), (12, 4), (11, 6), (11, 11),
                  (4, 11), (4, 6)], fill="#f2d49a")
    draw.line((4, 12, 11, 12), fill="#e5a851")
    draw.polygon([(4, 5), (6, 4), (10, 4), (10, 5), (11, 5), (11, 8),
                  (10, 9), (10, 10), (8, 10), (7, 11), (6, 10), (4, 10)], fill="#ffc544")
    draw.line((5, 5, 9, 5), fill="#ffe174")
    for x, y in ((4, 5), (7, 8)):
        draw.polygon([(x+1, y), (x+3, y), (x+4, y+1), (x+4, y+2),
                      (x+3, y+3), (x+1, y+3), (x, y+2), (x, y+1)], fill="#943e32")
        draw.rectangle((x+1, y+1, x+3, y+2), fill="#df6940")
        draw.point([(x+1, y+1), (x+3, y+2)], fill="#ffdb88")
    image.resize((64, 64), Image.Resampling.NEAREST).save(EXPANSION / "tomato_toast.png")


def dishes():
    for name in ("baked_tomato", "tomato_plate"):
        image = Image.new("RGBA", (16, 16))
        draw = ImageDraw.Draw(image)
        if name == "tomato_plate":
            draw.ellipse((0, 1, 15, 14), fill=DARK)
            draw.ellipse((1, 2, 14, 13), fill="#d8c9af")
            draw.ellipse((2, 2, 13, 11), fill="#f5efe3")
            draw.ellipse((3, 3, 12, 11), fill="#e8ddc9")
            for x, y in ((3, 4), (8, 6), (4, 8)):
                tomato(draw, x, y)
        else:
            for x, y in ((2, 4), (8, 6), (4, 9)):
                tomato(draw, x, y)
        image.resize((64, 64), Image.Resampling.NEAREST).save(EXPANSION / f"{name}.png")


def oven(stove):
    image = stove.copy()
    draw = ImageDraw.Draw(image)
    metal = stove.getpixel((8, 8))
    draw.rectangle((9, 9, 38, 38), fill="#526467")
    draw.rectangle((9, 9, 38, 17), fill="#708287")
    for x in (14, 23):
        draw.rectangle((x, 11, x+4, 15), fill="#283239")
        draw.line((x+1, 11, x+2, 11), fill="#c4ccbd")
    draw.rectangle((33, 12, 35, 14), fill="#d7a762")
    draw.rectangle((11, 18, 36, 36), fill="#26343a")
    draw.rectangle((13, 23, 34, 34), fill="#3d494f")
    draw.rectangle((15, 20, 32, 22), fill="#c4ccbd")
    draw.line((16, 29, 31, 29), fill="#a27156", width=2)
    draw.line((16, 33, 31, 33), fill="#7e5c50")
    draw.line((10, 38, 37, 38), fill=metal)
    image.save(EXPANSION / "oven.png")


def comparison(output, tiles):
    image = Image.new("RGB", (200 * len(tiles), 148), "#eadbc1")
    draw = ImageDraw.Draw(image)
    for column, (file, caption) in enumerate(tiles):
        sprite = load(file).resize((96, 96), Image.Resampling.NEAREST)
        x = column * 200 + 100
        image.paste(sprite, (x - 48, 10), sprite)
        draw.text((x, 123), caption, fill=DARK, anchor="mm")
    image.save(output)


def omelette():
    image = Image.new("RGBA", (16, 16))
    draw = ImageDraw.Draw(image)
    draw.ellipse((0, 2, 15, 14), fill=DARK)
    draw.ellipse((1, 3, 14, 13), fill="#d4c4a9")
    draw.ellipse((1, 3, 14, 12), fill="#f5efe3")
    draw.ellipse((2, 3, 13, 12), fill="#9e6039")
    draw.ellipse((2, 2, 13, 10), fill="#ecae48")
    draw.ellipse((3, 3, 12, 9), fill="#f4c363")
    draw.polygon([(4, 4), (6, 4), (7, 5), (6, 6), (4, 6)], fill="#ffe29a")
    draw.polygon([(9, 8), (11, 7), (12, 8), (12, 9), (10, 10)], fill="#ffe29a")
    for x, y in ((3, 5), (8, 3), (7, 7)):
        draw.rectangle((x+1, y, x+2, y), fill="#694438")
        draw.line((x, y+1, x+3, y+1), fill="#9a6b52")
        draw.line((x, y+2, x+3, y+2), fill="#694438")
        draw.point((x+1, y+2), fill="#e8c8a5")
        draw.point((x+1, y+3), fill="#b88865")
    path = EXPANSION / "mushroom_omelette.png"
    image.resize((64, 64), Image.Resampling.NEAREST).save(path)
    return path


if __name__ == "__main__":
    parser = ArgumentParser()
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--old-oven", type=Path)
    mode.add_argument("--omelette-only", action="store_true")
    mode.add_argument("--toast-only", type=Path, metavar="OLD_PNG")
    parser.add_argument("--output", type=Path, default=ROOT / "docs/art")
    args = parser.parse_args()
    if args.toast_only:
        toast()
        comparison(args.output / "b63-toast-comparison.png", (
            (args.toast_only, "D08 before"), (EXPANSION / "tomato_toast.png", "D08 after"),
        ))
        raise SystemExit
    if args.omelette_only:
        old = ASSETS.parent / "slopbot-cooking/dishes_4x/pie.png"
        comparison(args.output / "b62-omelette-comparison.png", ((old, "D06 before"), (omelette(), "D06 after")))
        raise SystemExit
    style = ASSETS / "style_test"
    stove = style / "stove.png"
    oven(load(stove))
    dishes()
    toast()
    comparison(args.output / "b62-oven-comparison.png", (
        (stove, "Stove"), (args.old_oven, "Oven before"), (EXPANSION / "oven.png", "Oven after"),
    ))
    comparison(args.output / "b62-tomato-comparison.png", (
        (ASSETS / "food_states/chopped_tomato.png", "Chopped tomato"),
        (EXPANSION / "baked_tomato.png", "Baked tomato"),
        (EXPANSION / "tomato_plate.png", "D07 Tomato plate"),
        (EXPANSION / "tomato_toast.png", "D08 Cheese toast"),
    ))
    comparison(args.output / "b62-counter-lineup.png", (
        (style / "plating.png", "Plating"), (EXPANSION / "packaging_counter.png", "Packing"),
        (style / "serving.png", "Dine-in pass"), (EXPANSION / "takeaway_counter.png", "Takeaway pass"),
    ))
