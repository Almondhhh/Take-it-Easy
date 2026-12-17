"""验证 EXE 图标资源及窗口自身注册的小/大图标。"""
import ctypes
import os
from pathlib import Path
import subprocess

root = Path(__file__).resolve().parents[2]
exe = root / "build/vs2026-win32/bin/TimedRestaurantV29/Release/TakeItEasy.exe"
shell = ctypes.windll.shell32
shell.ExtractIconExW.restype = ctypes.c_uint
trace = exe.parent / "smoke-trace.txt"

embedded = shell.ExtractIconExW(str(exe), -1, None, None, 0)
assert embedded >= 1, "EXE 中未找到 Windows 图标资源"

trace.unlink(missing_ok=True)
process = subprocess.Popen([str(exe)], cwd=exe.parent,
                           env=dict(os.environ, RESTAURANT_SMOKE_VIEW="menu"))
assert process.wait(timeout=15) == 0, "游戏未正常退出"
lines = trace.read_text(encoding="utf-8", errors="replace").splitlines()
assert "window icons registered" in lines, "窗口未注册小/大图标"
assert "capture success" in lines, "菜单窗口未正常渲染"
print(f"EXE icon groups: {embedded}; window small/big icons: registered")
