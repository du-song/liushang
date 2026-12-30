# SPDX-License-Identifier: AGPL-3.0-only
# Rasterize only the LCD glyphs from Noto CJK SC. The 2-bit coverage is
# blended into RGB565 by the same code on the device and in the simulator.
from pathlib import Path
import re
from PIL import Image, ImageFont, ImageDraw

src = Path('firmware/screen.c').read_text()
chars = sorted(set(re.findall('[一-鿿]',src) + list('ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789/+-')))
with Path('.build/font.h').open('w') as out:
    out.write('static const uint16_t ls_chars[]={'+','.join(str(ord(c)) for c in chars)+'};\n')
    for name, face, size, stride in [('small','Sans',14,16),('large','Serif',23,24)]:
        font=ImageFont.truetype('Noto'+face+'CJK-Bold.ttc',size,index=2)
        out.write('static const uint8_t ls_'+name+'[]['+str(stride*stride//4)+']={\n')
        for ch in chars:
            canvas=Image.new('L',(stride,stride))
            x,y,x2,y2=font.getbbox(ch)
            w=9 if ord(ch)<128 else stride
            ImageDraw.Draw(canvas).text(((w-x2-x)//2,(stride-y2-y)//2),ch,255,font=font)
            levels=[round(v/85) for v in canvas.tobytes()]
            data=[sum(levels[i+j]<<(2*j) for j in range(4)) for i in range(0,len(levels),4)]
            out.write('{'+','.join(map(str,data))+'},\n')
        out.write('};\n')
