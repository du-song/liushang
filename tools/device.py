# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (C) 2026 Song Du
"""Cross-compile the app. With --package, build the FM-1 loader with the BSP progress screen."""
from pathlib import Path
import argparse, os, re, shutil, sys

parser=argparse.ArgumentParser(description=__doc__)
target=parser.add_mutually_exclusive_group()
target.add_argument("--package", action="store_true")
target.add_argument("--smk37-elite", action="store_true")
args=parser.parse_args()

root=Path(__file__).resolve().parents[1]
if os.getenv("BOARD", "fm1") != "fm1" or os.getenv("MODEL"):
    parser.error("Use make smk37-elite for the Elite build. BOARD/MODEL are unsupported.")
stage=root/'.build'/('smk37-elite' if args.smk37_elite else 'fm1')
shutil.copytree(root/'upstream/src',stage,dirs_exist_ok=True)
src=stage/'firmware/src'
for f in (root/'firmware').glob('*.[ch]'):
    shutil.copy(f,src)
for f in (root/'.build').glob('*.h'):
    shutil.copy(f,stage/'build/gen')
def change(name,old,new):
    f=src/name
    s=f.read_text()
    if s.count(old)!=1:
        raise RuntimeError('Unexpected SiZhu source '+name+' at '+old)
    f.write_text(s.replace(old,new))
# Select the same bank as the simulator before the engine is compiled.
change('felucca.c','#include "engines.c"','#include "ls_voices.h"\n#include "engines.c"')
change('felucca.c','#include "fx.c"','static void ls_audio(uint32_t n);\n#include "fx.c"')
change('felucca.c','#include "main.c"','#include "board.c"\n#include "main.c"')
change('fx.c','    events_block(n);','    events_block(n);\n    ls_audio(n);')
change('main.c','    uint32_t ms;','')
# Keep the board's flash identification and OTA paths. Do not store panel
# edits, service the project editor or auto-save a Liushang performance.
change('main.c','        settings_save();','')
if not args.smk37_elite:
    change('main.c','        if (ed_service())                               /* OTA only for a held non-editor frame */\n            ota_service();',
           '        ls_usb_service();')
    change('main.c','            ed_service();                       /* editor replies without waiting for the next frame */',
           '            ls_usb_service();')
# The update progress dialog uses cv_px too. Redraw the painting if the user cancels.
change('main.c','            panic_req = (1u << NTRK) - 1u;',
       '            ls_updating = 1;\n            panic_req = (1u << NTRK) - 1u;')
change('main.c','                ota_session();                          /* returns only if nothing was committed */',
       '                ota_session();\n            ls_cached_scene = -1;\n            ls_updating = 0;')
change('main.c','    draw_splash(!boot_tone_wanted());','    lcd_fill(0,0,240,240,0);')
change('main.c','    audio_init();','    ls_boot();\n    audio_init();')
s=(src/'main.c').read_text()
# Keep the packaged loader's transport, flash map and update protocol.
# Add the display hooks from the same FM-1 BSP in the staged copy only.
change('ota_hw.c','static void ota_show(', 'static void ls_update_seal(void);\nstatic void ota_show(')
change('ota_hw.c', """    cv_begin(144, 72, T_BG);
    sz_draw_mark(sz_wordmark, sizeof sz_wordmark, 0, 0, 144, T_TEXT);
    cv_blit(48, 10);""", '    ls_update_seal();')
if not args.smk37_elite:
    loader='../loader/loader.c'
    change(loader,'#include "update_screen.c"', '#include "update_screen.h"')
    change(loader,'    sz_screen_init()', '    ls_loader_screen()')
    change(loader,'    sz_screen_poll(', '    ls_loader_poll(')
    change(loader,'    sz_screen_progress(done, total)', '    ls_loader_progress(done, total)')
    change(loader,'    sz_screen_progress(0, 1)', '    ls_loader_progress(0, 1)')
    change(loader,'    sz_screen_done()', '    ls_loader_done()')
# Retain the key scan, DAC, octave-pair recovery and original boot watchdog.
# The stock performance keyboard stays gated. LiuShang owns the panel.
change('main.c',s[s.index('    autosave_boot('):s.index('    scrn.idle =')],
       '    if (boot_tone_wanted() && !fm1_in.buttons && !fm1_in.notes && !usb.ota_req && !usb.uboot_req)\n'
       '        ls_open_pending = 1;\n')
s=(src/'main.c').read_text()
change('main.c',s[s.index('        boot_tone_tick();'):s.index('        felucca_dbg.stage = 9;')],
       '        ls_panel();\n        ls_frame();\n')
change('main.c','            ui_input();','            ls_panel();')
for flag in ['FLASH','OTA']:
    os.environ['FELUCCA_'+flag]='0' if args.smk37_elite else '1'
for flag in ['OTA_DRYRUN','OTA_RAMONLY','CDC','USB_HOST','USB_HOST_MSC','CPU2','SIZE']:
    os.environ['FELUCCA_'+flag]='0'
os.chdir(stage)
sys.path.insert(0,str(stage/'tools'))
import build
if args.smk37_elite:
    import smk37
    smk37.build_elite(build, "LiuShang")
    sys.exit(0)
build.CFLAGS.append('-DSIZHU_RELEASE')
build.PRODUCT='FM-1_6489010'   # LiuShang product 6489, build 010
build.VERSION='Liushang LS10'
img,syms,dis,rt=build.build_app()
errors,notes=build.check(img,syms,dis,rt)
errors.extend(build.mmio_check())
# fl_write cannot read a program source in flash while XIP is disabled.
tx=re.search(r"^([0-9a-f]+) .*\sls_tx$",syms,re.M)
if not tx or not 0x01c00000<=int(tx[1],16)<=0x01c80000-256:
    errors.append("LiuShang journal buffer is not in SRAM")
else:
    notes.append("LiuShang journal buffer in SRAM at "+tx[1])
print('\n'.join(notes+errors))
print('App',len(img),'bytes, spare',build.APP_SLOT-len(img))
if errors:
    raise SystemExit(1)
(root/'.build/liushang.bin').write_bytes(img)

if args.package:
    from package import assemble
    assemble(root,build,img)
