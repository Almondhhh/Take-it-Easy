"""检查交付目录中的正式 TMX、TSX 与图片路径。"""
from pathlib import Path
import sys
import xml.etree.ElementTree as ET

root = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else (
    Path(__file__).resolve().parents[2] / 'dist/TakeItEasy-20261212-win32'
)
resources = root / 'Resources'
for chef in ('bear_brown_head.png', 'bear_cream_head.png'):
    assert (resources / 'assets' / 'characters' / chef).is_file(), f'Missing chef avatar: {chef}'
missing = []
tilesets = 0
images = 0
maps = list((resources / 'maps').glob('level_*.tmx'))
for map_path in maps:
    for ref in ET.parse(map_path).getroot().findall('tileset'):
        tsx = (map_path.parent / ref.get('source')).resolve()
        tilesets += 1
        if not tsx.is_file():
            missing.append(tsx)
            continue
        for image in ET.parse(tsx).getroot().findall('.//image'):
            source = (tsx.parent / image.get('source')).resolve()
            images += 1
            if not source.is_file():
                missing.append(source)

expected = {'level_01_opening_day.tmx', 'level_02_lunch_rush.tmx', 'level_03_bakery.tmx', 'level_04_moving_kitchen.tmx', 'level_05_takeaway.tmx'}
assert {level.name for level in maps} == expected, f'Unexpected formal maps: {maps}'
assert not missing, f'Missing references: {missing}'
print(f'Portable assets OK: {len(maps)} maps, {tilesets} tilesets, {images} image references')
