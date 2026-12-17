from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

root = Path(__file__).resolve().parents[2]
target = root / "resources/assets/selected/food_states"
target.mkdir(parents=True, exist_ok=True)
raw = root / "resources/assets/slopbot-cooking/ingredients_4x"

def tomato(draw):
    for x, y in [(3, 2), (2, 7), (7, 8)]:
        draw.polygon([(x,y+2),(x+2,y),(x+5,y),(x+7,y+2),(x+6,y+4),(x+1,y+4)],
                     fill="#ab332c", outline="#592f31")
        draw.line([(x+1,y+2),(x+3,y+1),(x+5,y+1),(x+6,y+2)], fill="#f7775d")
        draw.point([(x+2,y+2),(x+4,y+2),(x+5,y+3)], fill="#ffcf86")

def lettuce(draw):
    for x,y in [(3,2),(2,7),(7,8)]:
        draw.polygon([(x,y+2),(x+2,y),(x+5,y+1),(x+7,y),(x+6,y+4),(x+4,y+5),
                      (x+2,y+4),(x+1,y+5)], fill="#6eac49", outline="#355040")
        draw.line([(x+1,y+2),(x+3,y+2),(x+4,y+3),(x+6,y+1)], fill="#badb67")
        draw.point((x+3,y+3),fill="#e3e795")

def mushroom(draw):
    for x,y in [(2,2),(7,5),(3,9)]:
        draw.polygon([(x,y+3),(x+1,y+1),(x+3,y),(x+5,y+1),(x+6,y+3),(x+4,y+3),
                      (x+4,y+5),(x+2,y+5),(x+2,y+3)], fill="#dd9e69", outline="#573d36")
        draw.line([(x+1,y+2),(x+3,y+1),(x+5,y+2)],fill="#fae4b5")
        draw.point((x+3,y+3),fill="#f6d69d")

preview = Image.new("RGB",(520,470),"#f5e5cb")
canvas = ImageDraw.Draw(preview)
font = ImageFont.load_default(size=20)
canvas.text((165,22),"RAW",font=font,fill="#5a3d30")
canvas.text((321,22),"CHOPPED",font=font,fill="#5a3d30")
for row,(name, paint) in enumerate([("tomato",tomato),("lettuce",lettuce),("mushroom",mushroom)]):
    mother = Image.new("RGBA",(16,16))
    paint(ImageDraw.Draw(mother))
    item = mother.resize((64,64),Image.Resampling.NEAREST)
    item.save(target / f"chopped_{name}.png")
    original = Image.open(raw / f"{name}.png").convert("RGBA")
    y = 58 + row * 134
    canvas.text((16,y+39),name.title(),font=font,fill="#5a3d30")
    for x,icon in [(142,original),(320,item)]:
        canvas.rectangle((x-4,y,x+132,y+108),fill="#ead6b7")
        large = icon.resize((96,96),Image.Resampling.NEAREST)
        small = icon.resize((32,32),Image.Resampling.NEAREST)
        preview.paste(large,(x,y+5),large)
        preview.paste(small,(x+98,y+62),small)
preview.save(root / "docs/art/b21b-food-states-comparison.png")
