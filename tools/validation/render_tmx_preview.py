"""按 TMX 可见图层顺序合成无网格完整地图预览；不修改地图源文件。"""
from pathlib import Path
import xml.etree.ElementTree as ET
from PIL import Image

ROOT=Path(__file__).resolve().parents[2]
OUT=ROOT/'docs/acceptance'; OUT.mkdir(exist_ok=True)
for number,name in ((1,'opening_day'),(2,'lunch_rush')):
    path=ROOT/f'resources/maps/level_0{number}_{name}.tmx'
    root=ET.parse(path).getroot()
    width=int(root.get('width')); height=int(root.get('height'))
    tile_w=int(root.get('tilewidth')); tile_h=int(root.get('tileheight'))
    tiles={}
    for ref in root.findall('tileset'):
        base=int(ref.get('firstgid'))
        tsx=(path.parent/ref.get('source')).resolve()
        for tile in ET.parse(tsx).getroot().findall('tile'):
            image=tile.find('image')
            if image is not None:
                tiles[base+int(tile.get('id'))]=Image.open((tsx.parent/image.get('source')).resolve()).convert('RGBA')
    canvas=Image.new('RGBA',(width*tile_w,height*tile_h))
    for layer in root:
        if layer.get('visible')=='0': continue
        if layer.tag=='layer':
            values=[int(v) for v in layer.find('data').text.split(',') if v.strip()]
            for i,gid in enumerate(values):
                if gid: canvas.alpha_composite(tiles[gid],((i%width)*tile_w,(i//width)*tile_h))
        if layer.tag=='objectgroup' and layer.get('name') not in {'Collision','FunctionalStations','InteractionPoints','PlayerSpawn','DebugLabels'}:
            for obj in layer.findall('object'):
                gid=int(obj.get('gid','0'))
                if not gid: continue
                im=tiles[gid]
                w=round(float(obj.get('width',im.width))); h=round(float(obj.get('height',im.height)))
                im=im.resize((w,h),Image.Resampling.NEAREST)
                canvas.alpha_composite(im,(round(float(obj.get('x'))),round(float(obj.get('y')))-h))
    dest=OUT/f'v23_level{number}_map_preview.png'
    canvas.save(dest)
    print(dest)
