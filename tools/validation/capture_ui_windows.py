"""用真实 Win32 游戏窗口验收默认、调整大小和最大化。"""
import ctypes
import os
from pathlib import Path
import subprocess
import time

ROOT = Path(__file__).resolve().parents[2]
EXE = Path(os.environ.get('RESTAURANT_EXE', ROOT / 'build/vs2026-win32/bin/TimedRestaurantV29/Release/TakeItEasy.exe'))
OUT = ROOT / 'docs/acceptance'
OUT.mkdir(parents=True, exist_ok=True)
CAPTURE = Path(os.environ['LOCALAPPDATA']) / 'TakeItEasy'
user = ctypes.windll.user32
user.SetProcessDPIAware()

class Point(ctypes.Structure):
    _fields_ = [('x',ctypes.c_long),('y',ctypes.c_long)]
class Rect(ctypes.Structure):
    _fields_ = [('left',ctypes.c_long),('top',ctypes.c_long),('right',ctypes.c_long),('bottom',ctypes.c_long)]

def window():
    handle = user.FindWindowW(None,'轻松小厨 | Take it Easy')
    if not handle: raise RuntimeError('Game window did not appear')
    bounds, origin = Rect(), Point(0,0)
    user.GetClientRect(handle,ctypes.byref(bounds))
    user.ClientToScreen(handle,ctypes.byref(origin))
    return handle,origin.x,origin.y,bounds.right,bounds.bottom

def shot(name):
    _,x,y,w,h = window()
    before = {p:p.stat().st_mtime_ns for p in CAPTURE.glob('restaurant-shot-*.png')}
    key(0x7B)
    for _ in range(30):
        changed=[p for p in CAPTURE.glob('restaurant-shot-*.png') if p.stat().st_mtime_ns > before.get(p,0)]
        if changed:
            (OUT/name).write_bytes(max(changed,key=lambda p:p.stat().st_mtime_ns).read_bytes())
            break
        time.sleep(.1)
    else: raise TimeoutError('Cocos did not produce F12 screenshot')
    print(f'{name}: {w}x{h}',flush=True)

def move(x,y):
    handle,_,_,w,h=window()
    px,py=round(x*w/1280),round((720-y)*h/720)
    p=px | py<<16
    user.PostMessageW(handle,0x0200,0,p)
    time.sleep(.15)
    return handle,p

def click(x,y):
    handle,p=move(x,y)
    user.PostMessageW(handle,0x0201,1,p)
    user.PostMessageW(handle,0x0202,0,p)
    time.sleep(.45)

def key(vk):
    handle,*_=window()
    scan=user.MapVirtualKeyW(vk,0)
    p=1 | scan<<16
    user.PostMessageW(handle,0x0100,vk,p)
    time.sleep(.15)
    user.PostMessageW(handle,0x0101,vk,p | 1<<30 | 1<<31)
    time.sleep(.6)

process=subprocess.Popen([str(EXE)],cwd=EXE.parent)
try:
    for _ in range(100):
        if user.FindWindowW(None,'轻松小厨 | Take it Easy'):break
        if process.poll() is not None:raise RuntimeError('Game exited before window appeared')
        time.sleep(.2)
    else:raise TimeoutError('Game window did not appear in 20 seconds')
    time.sleep(.8)
    shot('ui_window_default.png')
    move(640,385)
    shot('ui_menu_hover.png')
    handle,p=move(640,385)
    user.PostMessageW(handle,0x0201,1,p)
    shot('ui_menu_pressed.png')
    user.PostMessageW(handle,0x0202,0,p)
    time.sleep(.4)
    shot('ui_select.png')
    click(330,353)
    shot('ui_game_default.png')
    key(0x44)  # D：检查新头像跟随真实玩家移动。
    shot('ui_game_after_move.png')
    click(1177,685)
    shot('ui_help.png')
    click(640,160)
    click(1225,685)
    shot('ui_pause.png')
    click(640,445)
    handle,*_=window()
    user.SetWindowPos(handle,None,90,75,1420,860,0x0004)
    time.sleep(.8);shot('ui_game_resized.png')
    user.ShowWindow(handle,3)
    time.sleep(.8);shot('ui_game_maximized.png')
finally:
    if process.poll() is None:process.terminate()
    process.wait(timeout=5)

# 独立入口在真实窗口中点击，验证教学可跳过。
for route in ('skip',):
    process=subprocess.Popen([str(EXE)],cwd=EXE.parent)
    try:
        for _ in range(100):
            if user.FindWindowW(None,'轻松小厨 | Take it Easy'):break
            if process.poll() is not None:raise RuntimeError('Game exited before tutorial navigation')
            time.sleep(.2)
        else:raise TimeoutError('Game window did not appear')
        time.sleep(.8)
        click(640,275)
        shot('ui_tutorial_entry.png')
        click(795,666)
        shot('ui_tutorial_skipped.png')
    finally:
        if process.poll() is None:process.terminate()
        process.wait(timeout=5)
