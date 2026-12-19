"""桌面交互冒烟测试：真实窗口点击、按键与游戏自身 F12 截图。"""
import ctypes
import os
from pathlib import Path
import subprocess
import time
import sys
from PIL import ImageGrab

ROOT = Path(__file__).resolve().parents[2]
EXE = Path(os.environ.get("RESTAURANT_EXE", ROOT / "build/vs2026-win32/bin/TakeItEasy/Release/TakeItEasy.exe"))
OUT = ROOT / "docs/acceptance"
OUT.mkdir(parents=True, exist_ok=True)
SOURCE = Path(os.environ["LOCALAPPDATA"]) / "TakeItEasy"
user = ctypes.windll.user32

class Point(ctypes.Structure):
    _fields_ = [("x",ctypes.c_long),("y",ctypes.c_long)]
class Rect(ctypes.Structure):
    _fields_ = [("left",ctypes.c_long),("top",ctypes.c_long),("right",ctypes.c_long),("bottom",ctypes.c_long)]

def game_window():
    h = user.FindWindowW(None,"轻松小厨（Take It Easy）")
    if not h: raise RuntimeError("Window not found")
    rect, point = Rect(), Point(0,0)
    user.GetClientRect(h,ctypes.byref(rect))
    user.ClientToScreen(h,ctypes.byref(point))
    user.SetForegroundWindow(h)
    return h,point.x,point.y,rect.right,rect.bottom

def move_design(x,y):
    handle,left,top,w,h = game_window()
    px,py = int(x*w/1280),int((720-y)*h/720)
    user.SetCursorPos(left+px,top+py)
    time.sleep(.2)
    param = px | (py << 16)
    user.PostMessageW(handle,0x0200,0,param)
    return handle,param

def click_design(x,y):
    handle,param = move_design(x,y)
    user.PostMessageW(handle,0x0201,1,param)
    user.PostMessageW(handle,0x0202,0,param)
    time.sleep(.5)

def key(vk,hold=.12):
    handle,*_ = game_window()
    scan = user.MapVirtualKeyW(vk,0)
    # Windows 方向键是扩展键；消息缺少 bit 24 会被 GLFW 当成数字键盘键。
    down = 1 | (scan << 16) | ((1 << 24) if vk in (0x25,0x26,0x27,0x28) else 0)
    user.PostMessageW(handle,0x0100,vk,down)
    time.sleep(hold)
    user.PostMessageW(handle,0x0101,vk,down | (1 << 30) | (1 << 31))
    time.sleep(.25)

def shot(index,name):
    before = {p:p.stat().st_mtime_ns for p in SOURCE.glob("restaurant-shot-*.png")}
    key(0x7B)
    for _ in range(40):
        changed=[p for p in SOURCE.glob("restaurant-shot-*.png") if p.stat().st_mtime_ns > before.get(p,0)]
        if changed:
            source=max(changed,key=lambda p:p.stat().st_mtime_ns)
            break
        time.sleep(.15)
    else:
        raise RuntimeError("F12 screenshot not created")
    (OUT / name).write_bytes(source.read_bytes())
    print(name,flush=True)

process = subprocess.Popen([str(EXE)],cwd=EXE.parent)
try:
    # 单文件交付版首次运行需要在临时目录解压资源，等待真正的游戏窗口。
    for _ in range(100):
        if user.FindWindowW(None,"轻松小厨（Take It Easy）"):
            break
        if process.poll() is not None:
            raise RuntimeError("Game process exited before opening a window")
        time.sleep(.2)
    else:
        raise TimeoutError("Game window did not appear within 20 seconds")
    time.sleep(1.0)  # 等待 Cocos 完成菜单场景初始化。
    click_design(640,391)
    click_design(640,388)  # 选择单人模式后再进入关卡。
    if "--island" in sys.argv:
        click_design(640,468)
        shot(0,"island_before.png")
        key(0x57,2.0)  # 从出生点朝岛台持续前进
        shot(1,"island_after.png")
        key(0x72)
        shot(2,"island_collision_debug.png")
    elif "--v21-switch" in sys.argv:
        click_design(248,468)
        key(0x57,1.3)
        key(0x41,1.8)
        key(0x45)
        shot(0,"v21_input_before_switch.png")
        key(0x27)  # 右方向键：切到空格，角色应立刻空手。
        shot(1,"v21_input_after_switch.png")
        key(0x25)  # 左方向键：恢复番茄格。
        shot(2,"v21_input_switch_back.png")
    elif "--v22-digits" in sys.argv:
        click_design(248,468)
        key(0x57,1.3)
        key(0x41,1.8)
        key(0x45)
        shot(0,"v22_keyboard_slot1.png")
        for index in range(1,10):
            key(0x30 + index)
            shot(index,f"v22_keyboard_slot{index}.png")
        key(0x31)
        shot(10,"v22_keyboard_back_to_slot1.png")
    elif "--v22-order-hover" in sys.argv:
        click_design(248,468)
        move_design(968,395)
        shot(0,"v22_order_hover.png")
    elif "--hover-serving" in sys.argv:
        click_design(248,468)
        move_design(790,270)
        shot(0,"ui_serving_hover.png")
    elif "--hover" in sys.argv:
        click_design(248,468)
        move_design(143,551)  # 第一关番茄架对象矩形中央
        shot(0,"input_hover_on.png")
        move_design(640,400)
        shot(1,"input_hover_off.png")
    elif "--interact" in sys.argv:
        click_design(248,468)
        key(0x57,1.6)  # W
        key(0x41,2.2)  # A，沿架子前方走向番茄架
        shot(0,"input_interact_e.png")
        key(0x45)  # E
        shot(1,"input_interact_feedback.png")
    else:
        click_design(248,468)
        shot(0,"input_before_move.png")
        key(0x44,.6)  # D
        shot(1,"input_after_move.png")
        key(0x72)  # F3
        shot(2,"input_f3.png")
        key(0x1B)  # Escape
        shot(3,"input_pause.png")
        time.sleep(2.2)
        shot(4,"input_pause_wait.png")
        key(0x1B)
        time.sleep(1)
        shot(5,"input_resumed.png")
finally:
    process.terminate()
    try: process.wait(timeout=5)
    except subprocess.TimeoutExpired: process.kill()
