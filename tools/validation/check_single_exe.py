"""从单文件交付版启动游戏、正常关窗，检查临时文件清理。"""
import ctypes
import os
from pathlib import Path
import subprocess
import tempfile
import time
import sys

ROOT = Path(__file__).resolve().parents[2]
EXE = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else ROOT / 'dist/TakeItEasy-20261212-win32-onefile.exe'
TEMP = Path(tempfile.gettempdir())
before = {entry.name for entry in TEMP.glob('TRS*.tmp')}
process = subprocess.Popen([str(EXE)], env=dict(os.environ))
window = 0
try:
    for _ in range(100):
        window = ctypes.windll.user32.FindWindowW(None, '轻松小厨（Take It Easy）')
        if window:
            break
        if process.poll() is not None:
            raise RuntimeError(f'Single EXE exited before opening game: {process.returncode}')
        time.sleep(.2)
    if not window:
        raise TimeoutError('Game window did not appear within 20 seconds')
    # 窗口句柄可能先于 Cocos 主事件循环出现；等首帧完成后再发送关闭消息。
    time.sleep(4.0)
    # 自解压启动器与游戏是两个进程；持续向当前游戏窗口发关闭消息，
    # 避免消息恰好落在窗口重建或初始化的瞬间而被忽略。
    for _ in range(20):
        current = ctypes.windll.user32.FindWindowW(None, '轻松小厨（Take It Easy）')
        if current:
            ctypes.windll.user32.PostMessageW(current, 0x0010, 0, 0)
        try:
            code = process.wait(timeout=1)
            break
        except subprocess.TimeoutExpired:
            continue
    else:
        raise TimeoutError('Single EXE did not exit after closing the game window')
    if code != 0:
        raise RuntimeError(f'Single EXE exit code {code}')
    after = {entry.name for entry in TEMP.glob('TRS*.tmp')}
    leftovers = after - before
    if leftovers:
        raise RuntimeError(f'Temporary files remain: {sorted(leftovers)}')
    print('Single EXE launched the game and cleaned temporary files')
finally:
    if process.poll() is None:
        process.terminate()
