# SPDX-License-Identifier: AGPL-3.0-only
"""Build an FM-1 development app. No update package, device access or flash writes."""
from pathlib import Path
import os, shutil, sys

root=Path(__file__).resolve().parents[1]
stage=root/'.build/fm1'
shutil.copytree(root/'upstream/src',stage,dirs_exist_ok=True)
src=stage/'firmware/src'
for f in (root/'firmware').glob('*.c'):
    shutil.copy(f,src)
for f in (root/'.build').glob('*.h'):
    shutil.copy(f,stage/'build/gen')
def change(name,old,new):
    f=src/name
    s=f.read_text()
    if s.count(old)!=1:
        raise RuntimeError('Unexpected SiZhu source '+name+' at '+old)
    f.write_text(s.replace(old,new))
change('felucca.c','#include "fx.c"','static void ls_audio(uint32_t n);\n#include "fx.c"')
change('felucca.c','#include "main.c"','#include "board.c"\n#include "main.c"')
change('fx.c','    events_block(n);','    events_block(n);\n    ls_audio(n);')
change('main.c','    uint32_t ms;','')
change('main.c','    draw_splash(!boot_tone_wanted());','    lcd_fill(0,0,240,240,0);')
change('main.c','    audio_init();','    ls_boot();\n    audio_init();')
s=(src/'main.c').read_text()
# Retain the key scan, DAC, octave-pair recovery and original boot watchdog.
# The stock performance keyboard stays gated. Liushang owns all 27 keys.
change('main.c',s[s.index('    autosave_boot('):s.index('    scrn.idle =')],'')
s=(src/'main.c').read_text()
change('main.c',s[s.index('        boot_tone_tick();'):s.index('        felucca_dbg.stage = 9;')],
       '        ls_panel();\n        ls_frame();\n')
change('main.c','            ui_input();','            ls_panel();')
for flag in ['FLASH','OTA','USB_HOST','USB_HOST_MSC','CPU2','SIZE']:
    os.environ['FELUCCA_'+flag]='0'
os.chdir(stage)
sys.path.insert(0,str(stage/'tools'))
import build
build.CFLAGS.append('-DSIZHU_RELEASE')
img,syms,dis,rt=build.build_app()
errors,notes=build.check(img,syms,dis,rt)
errors.extend(build.mmio_check())
print('\n'.join(notes+errors))
print('App',len(img),'bytes, spare',build.APP_SLOT-len(img))
if errors:
    raise SystemExit(1)
(root/'.build/liushang.bin').write_bytes(img)
