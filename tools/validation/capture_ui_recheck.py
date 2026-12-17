"""从真实游戏窗口导出本轮修改的菜单、帮助、暂停与热菜画面。"""
import os
from pathlib import Path
import subprocess
import sys
import time

root = Path(__file__).resolve().parents[2]
exe = root / "build/vs2026-win32/bin/TimedRestaurantV29/Release/TakeItEasy.exe"
out = root / "docs/acceptance"
out.mkdir(parents=True, exist_ok=True)
views = sys.argv[1:] or ("menu", "tutorial", "help", "pause", "level1", "level2", "v23_dish_3")
for view in views:
    trace = exe.parent / "smoke-trace.txt"
    trace.unlink(missing_ok=True)
    process = subprocess.Popen([str(exe)], cwd=exe.parent,
                               env=dict(os.environ, RESTAURANT_SMOKE_VIEW=view))
    try:
        for _ in range(110):
            time.sleep(0.2)
            if not trace.exists():
                if process.poll() is not None:
                    raise RuntimeError(f"{view}: game exited ({process.returncode})")
                continue
            lines = trace.read_text(encoding="utf-8", errors="replace").splitlines()
            if "capture failed" in lines:
                raise RuntimeError(f"{view}: capture failed")
            if "capture success" in lines and Path(lines[-1]).exists():
                target = out / f"recheck_{view}.png"
                target.write_bytes(Path(lines[-1]).read_bytes())
                print(target, flush=True)
                break
            if process.poll() is not None:
                raise RuntimeError(f"{view}: game exited before capture ({process.returncode})")
        else:
            raise TimeoutError(f"{view}: capture timeout")
    finally:
        if process.poll() is None:
            process.terminate()
        process.wait(timeout=5)
