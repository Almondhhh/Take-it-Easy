from argparse import ArgumentParser
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[2]
ASSETS = ROOT / "resources/assets"
ORIGINAL = ASSETS / "slopbot-cooking/dishes_4x"
OUT = ASSETS / "selected/expansion"
DOCS = ROOT / "docs/art"
FONT = ASSETS / "ui/fusion-pixel-12px-proportional-zh_hans.ttf"


def open_image(path):
    return Image.open(path).convert("RGBA")


def master(path):
    return open_image(path).resize((16, 16), Image.Resampling.NEAREST)


def save(image, name):
    image.resize((64, 64), Image.Resampling.NEAREST).save(OUT / name)


def mushroom(draw, x, y, wide=True):
    right = x + (3 if wide else 2)
    draw.line((x+1, y, right-1, y), fill="#875245")
    draw.line((x, y+1, right, y+1), fill="#875245")
    draw.line((x, y+2, right, y+2), fill="#f4e2ba")
    draw.point((x+1, y+3), fill="#b5876c")


def redraw():
    burger = master(ORIGINAL / "burger.png")
    draw = ImageDraw.Draw(burger)
    draw.rectangle((2, 9, 13, 9), fill="#da5043")
    draw.rectangle((2, 10, 13, 10), fill="#a73a35")
    draw.point([(4, 9), (8, 9), (12, 9)], fill="#f78861")
    draw.point([(3, 9), (7, 9), (11, 9)], fill="#398650")
    save(burger, "vegetable_burger.png")

    pizza = master(ORIGINAL / "pizza.png")
    soup = master(ORIGINAL / "soup.png")
    for y in range(16):
        for x in range(16):
            if pizza.getpixel((x, y)) == (232, 56, 74, 255):
                pizza.putpixel((x, y), (255, 201, 51, 255))
            if soup.getpixel((x, y)) in ((232, 122, 48, 255), (126, 224, 122, 255), (255, 255, 255, 255)):
                soup.putpixel((x, y), (220, 181, 126, 255))
    draw = ImageDraw.Draw(pizza)
    for x, y in ((4, 5), (9, 5), (6, 9)):
        mushroom(draw, x, y)
    save(pizza, "mushroom_pizza.png")
    draw = ImageDraw.Draw(soup)
    mushroom(draw, 4, 7, False)
    mushroom(draw, 8, 6, False)
    save(soup, "mushroom_soup.png")

    burnt = master(OUT / "baked_tomato.png")
    colors = {
        (121, 55, 46): (47, 33, 35), (210, 90, 55): (79, 46, 44),
        (246, 202, 121): (162, 112, 75), (182, 67, 44): (57, 37, 36),
    }
    for y in range(16):
        for x in range(16):
            rgb = burnt.getpixel((x, y))[:3]
            if rgb in colors:
                burnt.putpixel((x, y), (*colors[rgb], 255))
    save(burnt, "burnt_tomato.png")


def sheet(name, rows):
    image = Image.new("RGB", (210 * len(rows[0]), 152 * len(rows)), "#f0e0c7")
    draw = ImageDraw.Draw(image)
    font = ImageFont.truetype(str(FONT), 16)
    for row, entries in enumerate(rows):
        for col, (file, caption) in enumerate(entries):
            x, y = col * 210 + 105, row * 152
            icon = open_image(file).resize((96, 96), Image.Resampling.NEAREST)
            image.paste(icon, (x-48, y+8), icon)
            draw.text((x, y+124), caption, font=font, fill="#493426", anchor="mm")
    image.save(DOCS / name)


if __name__ == "__main__":
    parser = ArgumentParser()
    parser.add_argument("--gallery-only", action="store_true")
    args = parser.parse_args()
    if not args.gallery_only:
        redraw()
    sheet("b63-dishes.png", (
        ((ORIGINAL/"salad.png","番茄生菜沙拉"), (OUT/"mushroom_soup.png","蘑菇汤"),
         (ORIGINAL/"fried_egg.png","煎蛋"), (OUT/"vegetable_burger.png","蔬菜汉堡")),
        ((OUT/"mushroom_pizza.png","平底锅蘑菇披萨"), (OUT/"mushroom_omelette.png","蘑菇芝士烘蛋"),
         (OUT/"tomato_plate.png","烤番茄小碟"), (OUT/"tomato_toast.png","烤番茄芝士吐司")),
    ))
    if args.gallery_only:
        raise SystemExit
    sheet("b63-redraw.png", (
        ((ORIGINAL/"burger.png","蔬菜汉堡 · 旧"), (ORIGINAL/"pizza.png","蘑菇披萨 · 旧"), (ORIGINAL/"soup.png","蘑菇汤 · 旧")),
        ((OUT/"vegetable_burger.png","蔬菜汉堡 · 新"), (OUT/"mushroom_pizza.png","蘑菇披萨 · 新"), (OUT/"mushroom_soup.png","蘑菇汤 · 新")),
    ))
    sheet("b63-tomato-states.png", (
        ((ASSETS/"selected/food_states/chopped_tomato.png","切片番茄"), (OUT/"baked_tomato.png","烤番茄"),
         (OUT/"burnt_tomato.png","烧焦番茄"), (OUT/"tomato_plate.png","已装盘烤番茄")),
    ))
