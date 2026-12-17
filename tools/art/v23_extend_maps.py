"""在原 Tiled TMX/TSX 中加入新食材架；重复执行不会重复写入。"""
from pathlib import Path
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
TILES = ROOT / 'resources/assets/selected/formal_maps/restaurant_formal_extra.tsx'
tree = ET.parse(TILES)
sheet = tree.getroot()
tiles = {int(t.get('id')) for t in sheet.findall('tile')}
for index, source, size in [
    (1, '../../slopbot-cooking/ingredients_4x/milk.png', 64),
    (2, '../../slopbot-cooking/ingredients_4x/bread.png', 64),
    (3, '../../slopbot-cooking/ingredients_4x/cheese.png', 64),
    (4, '../style_test/prep_counter.png', 64),
]:
    if index not in tiles:
        tile = ET.SubElement(sheet, 'tile', id=str(index))
        ET.SubElement(tile, 'image', width=str(size), height='48' if index == 4 else str(size), source=source)
sheet.set('tilecount', str(max(int(tile.get('id')) for tile in sheet.findall('tile')) + 1))
ET.indent(tree)
tree.write(TILES, encoding='utf-8', xml_declaration=True)

layouts = {
    1: [(105, '牛奶架', 'MILK', 64, 320, 301), (106, '面包架', 'BREAD', 192, 320, 302)],
    2: [(105, '牛奶架', 'MILK', 320, 64, 301), (106, '面包架', 'BREAD', 448, 64, 302),
        (107, '奶酪架', 'CHEESE', 64, 192, 303)],
}
for level, additions in layouts.items():
    path = ROOT / f'resources/maps/level_0{level}_{"opening_day" if level == 1 else "lunch_rush"}.tmx'
    tree = ET.parse(path)
    root = tree.getroot()
    groups = {g.get('name'): g for g in root.findall('objectgroup')}
    next_id = max(int(o.get('id')) for g in root.findall('objectgroup') for o in g.findall('object')) + 1
    existing = {int(p.get('value')) for o in groups['FunctionalStations'].findall('object')
                for p in o.findall('properties/property') if p.get('name') == 'stationId'}
    for station_id, name, ingredient, x, y, icon_gid in additions:
        if station_id in existing:
            for collision in groups['Collision'].findall('object'):
                if collision.get('name') == f'{name} 碰撞':
                    collision.set('x', str(x-6))
                    collision.set('y', str(y+4))
                    collision.set('width', '76')
                    collision.set('height', '56')
            continue
        station = ET.SubElement(groups['FunctionalStations'], 'object', id=str(next_id), name=name,
                                type='IngredientShelf', x=str(x), y=str(y), width='64', height='64')
        next_id += 1
        props = ET.SubElement(station, 'properties')
        for key, value in [('stationId', station_id), ('stationType', 'IngredientShelf'),
                           ('objectType', 'IngredientShelf'), ('itemId', ingredient),
                           ('ingredientType', ingredient), ('displayName', name)]:
            ET.SubElement(props, 'property', name=key, type='int' if key == 'stationId' else 'string', value=str(value))
        ET.SubElement(groups['StationArt'], 'object', id=str(next_id), name=f'{name} 台面',
                      gid='304', x=str(x), y=str(y+56), width='64', height='48')
        next_id += 1
        ET.SubElement(groups['StationArt'], 'object', id=str(next_id), name=f'{name} 食材',
                      gid=str(icon_gid), x=str(x+20), y=str(y+47), width='24', height='24')
        next_id += 1
        # 台面随后按 1.2 倍等比放大；碰撞直接覆盖放大后的实际台面占地。
        ET.SubElement(groups['Collision'], 'object', id=str(next_id), name=f'{name} 碰撞',
                      x=str(x-6), y=str(y+4), width='76', height='56')
        next_id += 1
        point = ET.SubElement(groups['InteractionPoints'], 'object', id=str(next_id),
                              name=f'{name} 交互', type='InteractionPoint', x=str(x+32), y=str(y+72),
                              width='0', height='0')
        next_id += 1
        ET.SubElement(point, 'point')
        ET.SubElement(ET.SubElement(point, 'properties'), 'property', name='stationId', type='int', value=str(station_id))
    root.set('nextobjectid', str(next_id))
    ET.indent(tree)
    tree.write(path, encoding='utf-8', xml_declaration=True)
    print(path.name, 'stations', len(groups['FunctionalStations'].findall('object')))
