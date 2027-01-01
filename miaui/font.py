# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (C) 2026 Song Du
"""Generate just the glyphs needed for the 160px control strip."""
from pathlib import Path
from PIL import Image, ImageFont, ImageDraw
import re

text = Path('miaui/panel.h').read_text() + Path('firmware/screen.c').read_text() + Path('.build/ls_names.h').read_text()
chars = sorted(set(re.findall('[一-鿿↑↓←→]', text) + list('ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+-/: ')))
font = ImageFont.truetype('NotoSansCJK-Bold.ttc', 20, index=2)
latin = ImageFont.truetype('NotoSansCJK-Bold.ttc', 17, index=2)
widths = [round(latin.getlength(c)) if c.isascii() else 22 for c in chars]
print('static const unsigned char widths[] = {', ','.join(map(str,widths)), '};')
print('static const unsigned short codes[] = {', ','.join(str(ord(c)) for c in chars), '};')
print('static const unsigned char glyphs[][24*24] = {')
for c,width in zip(chars,widths):
    face = latin if c.isascii() else font
    image = Image.new('L', (24,24))
    x,y,r,b = face.getbbox(c)
    ImageDraw.Draw(image).text(((width-r-x)//2, (24-b-y)//2), c, font=face, fill=255)
    print('{'+','.join(str(round(x/8)) for x in image.tobytes())+'},')
print('};')
