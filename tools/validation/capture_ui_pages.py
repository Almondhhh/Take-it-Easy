"""导出正式 UI 页面；结算页通过游戏控制器实际推进，不手填统计数据。"""
import os
from pathlib import Path
import subprocess
import time

ROOT=Path(__file__).resolve().parents[2]
EXE=Path(os.environ.get('RESTAURANT_EXE',ROOT/'build/vs2026-win32/bin/TimedRestaurantV29/Release/TakeItEasy.exe'))
OUT=ROOT/'docs/acceptance'
OUT.mkdir(parents=True,exist_ok=True)

for view,name in [('menu','ui_menu.png'),('select','ui_select.png'),
                  ('level1','ui_level1.png'),('level2','ui_level2.png'),
                  ('ui_refill','ui_refill.png'),
                  ('ui_loss','ui_loss.png'),('ui_win','ui_win.png')]:
    trace=EXE.parent/'smoke-trace.txt'
    trace.unlink(missing_ok=True)
    resultTrace=EXE.parent/'ui-result-trace.txt'
    resultTrace.unlink(missing_ok=True)
    process=subprocess.Popen([str(EXE)],cwd=EXE.parent,env=dict(os.environ,RESTAURANT_SMOKE_VIEW=view))
    try:
        for _ in range(120):
            time.sleep(.2)
            if not trace.exists():
                if process.poll() is not None:raise RuntimeError(f'{view}: exited before screenshot ({process.returncode})')
                continue
            lines=trace.read_text(encoding='utf-8',errors='replace').splitlines()
            if 'capture failed' in lines:raise RuntimeError(f'{view}: Cocos capture failed')
            if 'capture success' in lines and Path(lines[-1]).exists():
                if view=='ui_refill':
                    refill=(EXE.parent/'ui-refill-trace.txt').read_text(encoding='utf-8').strip()
                    assert 'active=2' in refill and 'score=' in refill,refill
                    print(refill,flush=True)
                if view in ('ui_loss','ui_win'):
                    result=resultTrace.read_text(encoding='utf-8').strip()
                    fields=dict(part.split('=') for part in result.split()[1:])
                    won=int(fields['score'])>=int(fields['target'])
                    assert won==(view=='ui_win'),result
                    print(result,flush=True)
                (OUT/name).write_bytes(Path(lines[-1]).read_bytes())
                print(name,flush=True)
                break
        else:raise TimeoutError(f'{view}: screenshot timeout')
    finally:
        if process.poll() is None:process.terminate()
        process.wait(timeout=5)
