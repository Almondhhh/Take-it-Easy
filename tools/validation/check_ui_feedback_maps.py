"""核对左侧柜台仅调整了 Tiled 美术对象，逻辑对象与碰撞保持原值。"""
from pathlib import Path
import xml.etree.ElementTree as ET

ROOT=Path(__file__).resolve().parents[2]
BACKUP=ROOT/'docs/art/map_backup_ui_feedback_20261212'
for name in ('level_01_opening_day.tmx','level_02_lunch_rush.tmx'):
    old=ET.parse(BACKUP/name).getroot()
    new=ET.parse(ROOT/'resources/maps'/name).getroot()
    assert old.attrib==new.attrib,name
    assert len(old)==len(new),name
    for layer,new_layer in zip(old,new):
        new_attrs=dict(new_layer.attrib)
        if layer.get('name')=='StationArt':
            assert new_attrs.pop('draworder',None)=='index',name
        assert layer.tag==new_layer.tag and layer.attrib==new_attrs,name
        if layer.get('name')!='StationArt':
            assert ET.tostring(layer)==ET.tostring(new_layer),f'{name}: changed {layer.get("name")}'
            continue
        before={item.get('id'):item for item in layer.findall('object')}
        after={item.get('id'):item for item in new_layer.findall('object')}
        assert before.keys()==after.keys(),name
        changed=[]
        for object_id,item in before.items():
            replacement=after[object_id]
            original_attrs=dict(item.attrib)
            current_attrs=dict(replacement.attrib)
            old_x=original_attrs.pop('x')
            new_x=current_attrs.pop('x')
            assert original_attrs==current_attrs and [ET.tostring(child) for child in item]==[
                ET.tostring(child) for child in replacement],object_id
            if old_x!=new_x:
                assert (old_x,new_x) in (('57.6','64'),('81.6','88')),object_id
                changed.append(object_id)
        assert len(changed)==(4 if name.startswith('level_01') else 6),(name,changed)
    print(name,'visual objects aligned:',','.join(changed),'logic/collision unchanged')
