# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (C) 2026 Song Du
"""Run the USB collection handler with the board's actual codec and test flash."""
from pathlib import Path
import os, subprocess

src=Path('upstream/src/firmware/src')
editor=(src/'editor.c').read_text()
backup=(src/'editor_backup.c').read_text()
def part(s,start,end):
    a=s.index(start)
    return s[a:s.index(end,a)]
test=Path('.build/collection-test.c')
test.write_text(
    Path('tools/resume_test.c').read_text().split('static void record(')[0]+
    Path('tools/arrangement_test.c').read_text().split('static void begin(')[0]+
    """
#define ED_HDR0 125
#define ED_HDR1 70
#define ED_HDR2 76
static uint8_t ed_out[664];
static uint32_t ed_n;
static void ed_b(uint32_t v){assert(ed_n<664);ed_out[ed_n++]=v&127;}
""" +part(editor,'static uint32_t ed_unpack7(', 'static uint8_t ed_smp_buf')+
    part(backup,'static void ed_bk_u32(', 'static const uint8_t *ed_bk_object')+
    '#include "../tools/collection_test.c"\n')
subprocess.run([os.environ.get('CC','cc'),'-std=c11','-Wall','-Wextra','-Werror','-Wno-unused-function','-O2','-I.build','-Iupstream/src/firmware',test,'-o','.build/collection-test'],check=True)
subprocess.run(['.build/collection-test'],check=True)
