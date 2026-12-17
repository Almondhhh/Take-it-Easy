"""从真实 Cocos 游戏窗口导出 V2.2 两关及加工过程的 GPU 帧。"""
import os
from pathlib import Path
import subprocess
import time

ROOT = Path(__file__).resolve().parents[2]
EXE = Path(os.environ.get("RESTAURANT_EXE", ROOT / "build/vs2026-win32/bin/TimedRestaurantV29/Release/TakeItEasy.exe"))
OUT = ROOT / "docs/acceptance"
OUT.mkdir(parents=True, exist_ok=True)
VIEWS = ("level1", "level2", "v23_shelves1", "v23_shelves2", "v23_dish_1", "v23_dish_2", "v23_dish_3",
         "v23_dish_4", "v23_dish_5", "v23_dish_6")

for view in VIEWS:
    trace = EXE.parent / "smoke-trace.txt"
    trace.unlink(missing_ok=True)
    env = dict(os.environ, RESTAURANT_SMOKE_VIEW=view)
    process = subprocess.Popen([str(EXE)], cwd=EXE.parent, env=env)
    try:
        for _ in range(100):
            time.sleep(.2)
            if not trace.exists():
                continue
            lines = trace.read_text(encoding="utf-8", errors="replace").splitlines()
            if "capture failed" in lines:
                raise RuntimeError(f"Cocos capture failed: {view}")
            if "capture success" in lines and lines:
                source = Path(lines[-1])
                if source.exists():
                    destination = OUT / (f"{view}.png" if view.startswith("v23_") else f"v23_{view}.png")
                    destination.write_bytes(source.read_bytes())
                    if view.startswith("v23_shelves"):
                        shelf_trace = EXE.parent / "v23-shelf-trace.txt"
                        (OUT / f"{view}.txt").write_text(shelf_trace.read_text(encoding="utf-8"),encoding="utf-8")
                    print(destination.name, flush=True)
                    break
        else:
            raise TimeoutError(f"No screenshot: {view}")
    finally:
        process.terminate()
        try:
            process.wait(timeout=5)
        except subprocess.TimeoutExpired:
            process.kill()
