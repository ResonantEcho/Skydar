"""Generate a 2-bit bitmap subset from DM Sans Bold using Pillow."""
import sys
from PIL import ImageFont

print("// Derived from DM Sans Bold, SIL OFL 1.1, see ../OFL.txt")
print("#pragma once\n#include <stdint.h>\nnamespace panel_font {")
print("struct Glyph { uint16_t off; int8_t x,y,w,h,advance; };")
buf = []
for size in (16,24,40):
    font = ImageFont.truetype(sys.argv[1], size)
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
