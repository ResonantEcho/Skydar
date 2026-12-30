"""Generate a 2-bit bitmap subset with Pillow, fonttools and brotli.
Usage: pack_font.py DMSans_700Bold.ttf Inter_700Bold.ttf jetbrains-mono-latin-400-normal.woff2"""
import sys
from PIL import ImageFont
from fontTools.ttLib import TTFont
from io import BytesIO

mono = TTFont(sys.argv[3])
mono.flavor = None
ttf = BytesIO()
mono.save(ttf)

print("// DM Sans Bold, Inter Bold and JetBrains Mono Regular. See ../*OFL.txt.")
print("#pragma once\n#include <stdint.h>\nnamespace panel_font {")
print("struct Glyph { uint16_t off; int8_t x,y,w,h,advance; };")
buf = []
for size in (16,17,18,21,24,40):
    if size in (17,21):
        font = ImageFont.truetype(BytesIO(ttf.getvalue()),size)
    else:
        font = ImageFont.truetype(sys.argv[1 if size==16 else 2], size)
    print(f"static constexpr Glyph g{size}[] = {{")
    for code in range(32,127):
        ch = chr(code)
        if size==40 and ch not in "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .%/-":
            ch = " "
        mask,(x,y) = font.getmask2(ch,mode="L",anchor="ls")
        y += round(size*0.86)
        w,h = mask.size
        print(f"{{{len(buf)},{x},{y},{w},{h},{round(font.getlength(ch))}}},")
        bits = [(p+42)//85 for p in mask] + [0]*3
        buf.extend(sum(bits[i+k] << (2*k) for k in range(4)) for i in range(0,w*h,4))
    print("};")
assert len(buf)<65536
print("static constexpr uint8_t bits[] = {")
for i in range(0,len(buf),32):
    print(",".join(map(str,buf[i:i+32]))+",")
print("};\n}")

