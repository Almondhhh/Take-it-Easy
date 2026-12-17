"""原四种食材架也改为 Tiled 源内的同款台面与 Slopbot 食材图。"""
from pathlib import Path
import xml.etree.ElementTree as ET
ROOT=Path(__file__).resolve().parents[2]
tsx=ROOT/'resources/assets/selected/formal_maps/restaurant_formal_extra.tsx'
tree=ET.parse(tsx); sheet=tree.getroot(); present={int(t.get('id')) for t in sheet.findall('tile')}
for index,food in enumerate(('tomato','lettuce','mushroom','egg'),5):
    if index not in present:
        tile=ET.SubElement(sheet,'tile',id=str(index))
        ET.SubElement(tile,'image',width='64',height='64',source=f'../../slopbot-cooking/ingredients_4x/{food}.png')
sheet.set('tilecount','9'); ET.indent(tree); tree.write(tsx,encoding='utf-8',xml_declaration=True)
for path in (ROOT/'resources/maps').glob('level_*.tmx'):
    tree=ET.parse(path); root=tree.getroot(); art=next(g for g in root.findall('objectgroup') if g.get('name')=='StationArt')
    stations=next(g for g in root.findall('objectgroup') if g.get('name')=='FunctionalStations')
    positions={int(p.get('value')):(float(o.get('x')),float(o.get('y'))) for o in stations.findall('object')
               for p in o.findall('properties/property') if p.get('name')=='stationId'}
    next_id=int(root.get('nextobjectid'))
    for station_id in range(101,105):
        x,y=positions[station_id]
        visual=next(o for o in art.findall('object') if o.get('name')==f'Station {station_id} visual')
        visual.set('gid','304'); visual.set('x',str(round(x-6.4,2))); visual.set('y',str(round(y+60.8,2)))
        visual.set('width','76.8'); visual.set('height','57.6')
        name=f'Station {station_id} ingredient'
        if not any(o.get('name')==name for o in art.findall('object')):
            ET.SubElement(art,'object',id=str(next_id),name=name,gid=str(305+station_id-101),
                          x=str(round(x+17.6,2)),y=str(round(y+49.4,2)),width='28.8',height='28.8')
            next_id+=1
    root.set('nextobjectid',str(next_id)); ET.indent(tree); tree.write(path,encoding='utf-8',xml_declaration=True)
    print(path.name,'unified source shelves')
