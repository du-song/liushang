# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (C) 2026 Song Du
# Rasterize only the LCD glyphs from Noto CJK SC. The 2-bit coverage is
# blended into RGB565 by the same code on the device and in the simulator.
from pathlib import Path
import re, sys
from PIL import Image, ImageFont, ImageDraw

names = Path('.build/ls_names.h').read_text()
guide = Path('firmware/elite_guide.h').read_text() if '--elite' in sys.argv else ''
src = Path('firmware/screen.c').read_text() + names + guide
chars = sorted(set(re.findall('[一-鿿]',src) + list('ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789/+-')))
titles = sorted(set(re.findall('[一-鿿]',src.split('ls_titles[]=',1)[1].split(';',1)[0])))
compact = sorted(set(''.join(re.findall('[一-鿿]', guide)) + ''.join(re.findall('"([一-鿿]{4,})"',names))))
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

    # Proportional Latin text needs a shared baseline (including descenders).
    # Store glyphs by column to avoid allocating a square for every letter.
    out.write('typedef struct { uint16_t offset; uint8_t width; } LS_Glyph;\n')
    atlas=[]
    for name, face, size, height, baseline, scale in [
            ('body','Sans',13,16,13,1), ('narrow','Sans',11,16,12,.91),
            ('title_font','Serif',17,24,18,1)]:
        font=ImageFont.truetype('Noto'+face+'CJK-Bold.ttc',size,index=2)
        metrics=[]
        for code in range(32,127):
            ch=chr(code)
            width=round(font.getlength(ch))
            canvas=Image.new('L',(width,height))
            ImageDraw.Draw(canvas).text((0,baseline),ch,255,font=font,anchor='ls')
            if scale!=1:
                width=round(width*scale)
                canvas=canvas.resize((width,height),Image.Resampling.LANCZOS)
            metrics.append('{%d,%d}'%(len(atlas),width))
            for x in range(width):
                for y in range(0,height,4):
                    atlas.append(sum(round(canvas.getpixel((x,y+j))/85)<<(2*j) for j in range(4)))
        out.write('static const LS_Glyph ls_'+name+'[]={'+','.join(metrics)+'};\n')
    assert len(atlas)<65536
    out.write('static const uint8_t ls_latin[]={\n')
    for i in range(0,len(atlas),48):
        out.write(','.join(map(str,atlas[i:i+48]))+',\n')
    out.write('};\n')
