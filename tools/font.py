"""Bake the Romanian and ASCII glyphs once. No font library runs on the C3."""
from PIL import ImageFont
from pathlib import Path
import sys
src=Path(sys.argv[1])
font=ImageFont.truetype(str(src/"DejaVuSans.ttf"),16)
print("// DejaVu Sans, 16 px. See LICENSE_DEJAVU. Regenerate with tools/font.py.")
print("static const struct { unsigned char advance, w, h; signed char x, y; unsigned char data[320]; } glyphs[] = {")
for c in ''.join(map(chr,range(32,127)))+'ăâîșțĂÂÎȘȚ×·«»':
    mask,(x,y)=font.getmask2(c,mode='L',anchor='ls')
    w,h=mask.size
    assert w*h<=320 and y>=-16 and y+h<=5
    print("{%d,%d,%d,%d,%d,{%s}},"%(round(font.getlength(c)),w,h,x,y,','.join(map(str,mask)) or "0"))
print("};")
