# SPDX-License-Identifier: AGPL-3.0-only
# Rasterize only the LCD glyphs from Noto CJK SC. The 2-bit coverage is
# blended into RGB565 by the same code on the device and in the simulator.
from pathlib import Path
import re
from PIL import Image, ImageFont, ImageDraw

src = Path('firmware/screen.c').read_text()
chars = sorted(set(re.findall('[一-鿿]',src) + list('ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789/+-')))
titles = sorted(set(re.findall('[一-鿿]',src.split('ls_titles[]=',1)[1].split(';',1)[0])))
names = src.split('ls_instruments[54]=',1)[1].split(';',1)[0]
compact = sorted(set(''.join(re.findall('"([一-鿿]{4,})"',names))))
with Path('.build/font.h').open('w') as out:
    # Only titles use the large face. The longest part names get a narrow face.
    for name, face, size, stride, subset in [('small','Sans',14,16,chars),
                                            ('large','Serif',23,24,titles),
                                            ('compact','Sans',11,12,compact)]:
        out.write('static const uint16_t ls_'+name+'_chars[]={'+','.join(str(ord(c)) for c in subset)+'};\n')
        font=ImageFont.truetype('Noto'+face+'CJK-Bold.ttc',size,index=2)
        out.write('static const uint8_t ls_'+name+'[]['+str(stride*stride//4)+']={\n')
        for ch in subset:
            canvas=Image.new('L',(stride,stride))
            x,y,x2,y2=font.getbbox(ch)
            w=9 if ord(ch)<128 else 11 if name=='compact' else stride
            ImageDraw.Draw(canvas).text(((w-x2-x)//2,(stride-y2-y)//2),ch,255,font=font)
            levels=[round(v/85) for v in canvas.tobytes()]
            data=[sum(levels[i+j]<<(2*j) for j in range(4)) for i in range(0,len(levels),4)]
            out.write('{'+','.join(map(str,data))+'},\n')
        out.write('};\n')
