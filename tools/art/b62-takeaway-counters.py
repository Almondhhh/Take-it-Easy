from argparse import ArgumentParser
from pathlib import Path

from PIL import Image, ImageDraw


ROOT = Path(__file__).resolve().parents[2]
SELECTED = ROOT / "resources/assets/selected"
OUTLINE = "#37282d"
WOOD = "#b88655"
BAG = "#d39d58"
FOLD = "#a77547"
LABEL = "#f5efe3"
ARROW = "#687764"


def counter(name, clearing, motif, origin):
    image = Image.open(SELECTED / "style_test" / f"{name}.png").convert("RGBA")
    draw = ImageDraw.Draw(image)
    draw.rectangle(clearing[:4], fill=clearing[4])
    x, y = origin
    palette = {"#": OUTLINE, "b": BAG, "f": FOLD, "l": LABEL, "a": ARROW}
    for row, line in enumerate(motif):
        for column, pixel in enumerate(line):
            if pixel != ".":
                left, top = x + 2 * column, y + 2 * row
                draw.rectangle((left, top, left + 1, top + 1), fill=palette[pixel])
    return image


def draw_comparison(before, output, originals, updated):
    image = Image.new("RGB", (816, 374), "#f1e6d2")
    draw = ImageDraw.Draw(image)
    captions = ("Plating", "Dine-in pass", "Packing counter", "Takeaway pass")
    for row, row_images in enumerate((originals + before, originals + updated)):
        y = 36 + 182 * row
        draw.text((16, y - 23), ("BEFORE", "AFTER")[row], fill=OUTLINE)
        for column, tile in enumerate(row_images):
            x = 18 + 200 * column
            draw.rectangle((x, y, x + 178, y + 138), fill="#e3d3b7")
            sprite = tile.resize((96, 96), Image.Resampling.NEAREST)
            image.paste(sprite, (x + 41, y + 7), sprite)
            draw.text((x + 89, y + 117), captions[column], fill=OUTLINE, anchor="mm")
    image.save(output)


if __name__ == "__main__":
    parser = ArgumentParser()
    parser.add_argument("--comparison", nargs=2, type=Path, metavar=("OLD_DIRECTORY", "OUTPUT"))
    args = parser.parse_args()

    packing = counter("cutting_board", (12, 12, 35, 33, "#eed6a3"), (
        ".####.......",
        ".#ff#.......",
        "######......",
        "#bbbb#......",
        "#bllf#......",
        "#bbbf#..##",
        "######..#l",
        "........##",
    ), (16, 15))
    takeaway = counter("serving", (12, 14, 37, 30, "#e9c99a"), (
        ".####.......",
        ".#ff#....a..",
        "######...aa.",
        "#bbbb#aaaaaa",
        "#bllf#...aa.",
        "#bbbf#...a..",
        "######......",
    ), (14, 15))
    names = ("packaging_counter.png", "takeaway_counter.png")
    sprites = (packing, takeaway)
    for name, sprite in zip(names, sprites):
        sprite.save(SELECTED / "expansion" / name)
    if args.comparison:
        old, output = args.comparison
        originals = tuple(Image.open(SELECTED / "style_test" / f"{name}.png").convert("RGBA")
                          for name in ("plating", "serving"))
        before = tuple(Image.open(old / name).convert("RGBA") for name in names)
        draw_comparison(before, output, originals, sprites)
