"""把 Tiled 对象式美术按中心等比放大 1.2；地板、墙和网格不变。"""
from pathlib import Path
import xml.etree.ElementTree as ET

ROOT=Path(__file__).resolve().parents[2]
for path in (ROOT/'resources/maps').glob('level_*.tmx'):
    tree=ET.parse(path); root=tree.getroot()
    for group in root.findall('objectgroup'):
        visual=group.get('name') in {'BackDecorations','StationArt','FurnitureArt'}
        for obj in group.findall('object'):
            if not (visual or (group.get('name')=='Collision' and obj.get('name')=='CentralIsland')):
                continue
            props=obj.find('properties')
            if props is not None and any(p.get('name')=='v23Scaled' for p in props.findall('property')): continue
            x=float(obj.get('x')); y=float(obj.get('y'))
            width=float(obj.get('width','0')); height=float(obj.get('height','0'))
            if not width or not height: continue
            new_w=round(width*1.2,2); new_h=round(height*1.2,2)
            obj.set('x',str(round(x-(new_w-width)/2,2)))
            # Tiled tile objects use bottom-left y; rectangle collision uses top-left y.
            delta=(new_h-height)/2
            obj.set('y',str(round(y+(delta if visual else -delta),2)))
            obj.set('width',str(new_w)); obj.set('height',str(new_h))
            if props is None: props=ET.SubElement(obj,'properties')
            ET.SubElement(props,'property',name='v23Scaled',type='bool',value='true')
    ET.indent(tree); tree.write(path,encoding='utf-8',xml_declaration=True)
    print(path.name,'scaled')
