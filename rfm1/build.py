# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (C) 2026 Song Du
"""Build the LiuShang RemoteFM1 module and test it in FM1VST's interpreter."""
from hashlib import sha256
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
os.chdir(root)
out = Path('.build/rfm1')
out.mkdir(parents=True, exist_ok=True)
metadata = 'RemoteFM1Metadata.json'
zig = os.environ.get('ZIG', 'zig')
os.environ['ZIG_GLOBAL_CACHE_DIR'] = str(root / 'generator/cache')
device = Path('tools/device.py').read_text()
product = re.search(r"^build\.PRODUCT='(FM-1_6489[0-9]{3})'", device, re.M)[1]
number = int(product[-3:])
assert f"build.VERSION='Liushang LS{number:02d}'" in device


def run(*args):
    subprocess.run(args, check=True)


def output(*args):
    return subprocess.check_output(args, text=True).strip()


def checkout():
    entry = next(s for s in Path('rfm1/UPSTREAM.lock').read_text().splitlines() if s.startswith('FM1VST '))
    _, url, revision = entry.split()
    path = Path(os.environ.get('FM1VST', out / revision))
    if 'FM1VST' not in os.environ and not path.exists():
        with tempfile.TemporaryDirectory(dir=out) as tmp:
            run('git', 'init', '-q', tmp)
            run('git', '-C', tmp, 'fetch', '--depth=1', url, revision)
            run('git', '-C', tmp, 'checkout', '-q', '--detach', revision)
            Path(tmp).rename(path)
    if output('git', '-C', path, 'rev-parse', 'HEAD') != revision:
        sys.exit(f'Expected FM1VST at {revision} (rfm1/UPSTREAM.lock)')
    return path, revision


vst, glue_commit = checkout()
tools = vst / 'tools'
common = vst / 'core-glue/common'
runner = out / 'rfm1_run'
wasm = out / 'liushang.wasm'
desc = out / 'descriptor.json'
# RemoteFM1 compares the numeric part of the release tag to the manifest.
version = f'{number:02d}'
package = out / f'liushang-{version}.rfm1'

# Same wasm3 interpreter and sources as FM1VST's fm1_rfm1_finish.
w3 = vst / 'third_party/wasm3/source'
units = 'bind code compile core emit env exec function info module optimize parse'
run(os.environ.get('CC', 'cc'), '-std=gnu11', '-O3', '-w',
    '-fomit-frame-pointer', '-I', w3, '-I', vst / 'core-api', tools / 'rfm1_run/rfm1_run.c',
    *(w3 / f'm3_{u}.c' for u in units.split()), '-lm', '-o', runner)

run(sys.executable, tools / 'rfm1_labels.py', 'header', '--metadata', metadata,
    '--out', out / 'rfm1_meta_labels.h')
commit = output('git', 'rev-parse', 'HEAD') if Path('.git').exists() else 'source'
defines = {
    'FELUCCA_ID': product, 'FM1CORE_ID': 'liushang', 'FM1CORE_VERSION': version,
    'FM1CORE_COMMIT': commit[:40], 'FM1CORE_FAMILY': 'felucca_web',
    'FM1CORE_LICENSE': 'AGPL-3.0-only AND GPL-3.0-only AND MPL-2.0',
}
host = Path('upstream/src')
# Use the firmware's exact SysEx frame codec without the project editor.
editor = (host/'firmware/src/editor.c').read_text()
backup = (host/'firmware/src/editor_backup.c').read_text()
def fragment(s, start, end):
    pos = s.index(start)
    return s[pos:s.index(end,pos)]
(out/'collection_codec.h').write_text(
    editor[:editor.index('enum { ED_INFO')] +
    'static uint8_t ed_out[664];\nstatic uint32_t ed_n;\n' +
    fragment(editor,'static void ed_begin(', 'static void ed_v(') +
    fragment(editor,'static void ed_send(', 'static int32_t ed_rv(') +
    fragment(editor,'static uint32_t ed_unpack7(', 'static uint8_t ed_smp_buf') +
    fragment(backup,'static void ed_bk_u32(', 'static const uint8_t *ed_bk_object'))
includes = [vst / 'core-api', common, out, '.build', host, host / 'tests', host / 'build/gen',
            host / 'firmware', host / 'firmware/src', host / 'firmware/hal',
            host / 'firmware/bsp/chip', host / 'firmware/bsp/boards/fm1']
run(zig, 'cc', '-target', 'wasm32-wasi', '-mexec-model=reactor', '-O3', '-ffp-contract=off',
    '-std=gnu11', '-w', '-DFM1CORE_RFM1=1', '-DRFM1_META', '-DSIZHU_RELEASE', '-DFELUCCA_CPU2=0',
    *(f'-D{k}="{v}"' for k, v in defines.items()), *(f'-I{path}' for path in includes),
    '-Wl,-z,stack-size=1048576', '-Wl,--strip-all', '-Wl,--initial-memory=0x800000',
    '-Wl,--max-memory=0x800000', '-o', wasm, 'rfm1/core.c', common / 'rfm1_shim.c')
run(runner, '--describe', '--out', desc, wasm)

credits = out / 'credits.txt'
url = 'https://github.com/du-song/liushang'
if commit != 'source':
    url += '/tree/' + commit
credits.write_text(f'LiuShang by Song Du\n{url}\nRemoteFM1 adapter from FM1VST by Quixotic7\n'
                   f'https://github.com/Quixotic7/FM1VST/tree/{glue_commit}\n\n'
                   + (host / 'CREDITS.md').read_text())
licenses = ['AGPL-3.0-only (LiuShang)=LICENSE', f'GPL-3.0-only (Felucca and FM1VST)={host}/LICENSE',
            f'Felucca notices={host}/LICENSING.md', f'felucca-bsp notices={host}/firmware/bsp/NOTICE']
licenses.extend(f'{p.stem}={p}' for p in sorted((host / 'LICENSES').glob('*.txt')))
run(sys.executable, tools / 'rfm1_pack.py', '--wasm', wasm, '--describe', desc,
    '--out', package, '--author', 'Song Du', '--built-by', 'LiuShang, Zig ' + output(zig, 'version'),
    '--skin-metadata', metadata, '--credits-file', credits,
    *(arg for spec in licenses for arg in ('--license-file', spec)))
run(sys.executable, tools / 'rfm1_check.py', '--run', runner, package)
run(sys.executable, 'rfm1/test.py', runner, package, product)
package.with_suffix('.rfm1.sha256').write_text(f'{sha256(package.read_bytes()).hexdigest()}  {package.name}\n')
