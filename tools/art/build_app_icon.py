"""从项目 PNG 制作 Windows 多尺寸像素图标；保持最近邻缩放和透明背景。"""
from io import BytesIO
from pathlib import Path
import struct

from PIL import Image

root = Path(__file__).resolve().parents[2]
source = root / "resources/assets/ui/app_logo.png"
target = root / "src/platform/win32/app.ico"
original = Image.open(source).convert("RGBA")
side = max(original.size)
square = Image.new("RGBA", (side, side), (0, 0, 0, 0))
square.alpha_composite(original, ((side-original.width)//2, (side-original.height)//2))

sizes = (16, 24, 32, 48, 64, 128, 256)
payloads = []
for size in sizes:
    buffer = BytesIO()
    square.resize((size,size), Image.Resampling.NEAREST).save(buffer, format="PNG")
    payloads.append(buffer.getvalue())

header = struct.pack("<HHH",0,1,len(sizes))
offset = len(header) + len(sizes)*16
entries = bytearray()
for size, payload in zip(sizes,payloads):
    entries.extend(struct.pack("<BBBBHHII",size if size < 256 else 0,
                               size if size < 256 else 0,0,0,1,32,len(payload),offset))
    offset += len(payload)
target.write_bytes(header + entries + b"".join(payloads))
print(f"{target}: {sizes}")
