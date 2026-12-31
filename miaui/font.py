# SPDX-License-Identifier: AGPL-3.0-only
"""Generate just the glyphs needed for the 160px control strip."""
from pathlib import Path
from PIL import Image, ImageFont, ImageDraw
import re

text = Path('miaui/panel.h').read_text() + Path('firmware/screen.c').read_text()
chars = sorted(set(re.findall('[一-鿿↑↓←→]', text) + list('ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789+-/ ')))
font = ImageFont.truetype('NotoSansCJK-Bold.ttc', 20, index=2)
print('static const unsigned short codes[] = {', ','.join(str(ord(c)) for c in chars), '};')
print('static const unsigned char glyphs[][24*24] = {')
for c in chars:
    image = Image.new('L', (24,24))
    x,y,r,b = font.getbbox(c)
    width = 14 if ord(c)<128 else 22
    ImageDraw.Draw(image).text(((width-r-x)//2, (24-b-y)//2), c, font=font, fill=255)
    print('{'+','.join(str(round(x/8)) for x in image.tobytes())+'},')
print('};')
