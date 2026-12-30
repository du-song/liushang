# SPDX-License-Identifier: AGPL-3.0-only
"""Create an FM-1 .fwsc, then check it with the upstream installer and build products."""
from hashlib import sha256
from struct import unpack_from


def require(ok, reason):
    if not ok:
        raise SystemExit('FM-1 package verification failed: '+reason)


def verify(path, build, app, loader):
    import fm1_install
    pkg = build.fm1pkg_make
    product, image = fm1_install.load_package(path, False)
    require(product == build.PRODUCT and product.encode()+b'\0' in app, 'product')
    require(app == (build.OUT/'felucca.bin').read_bytes(), 'linked application')
    require(loader == (build.LDR/'ota.bin').read_bytes(), 'linked loader')
    # The standard SiZhu package checks, with the Liushang product identifier.
    header = bytearray(image[:64])
    pkg.enc(header, 0, 64)
    hcrc, lcrc, total, count = unpack_from('<HHIH', header)
    require(total == len(image) and count == 2 and pkg.crc16(header[2:]) == hcrc, 'header')
    require(pkg.crc16(image[64:224]) == lcrc, 'directory')
    for i, (name, expected) in enumerate(((b'flash.bin', pkg.flash_image(app, pkg.KEY)),
                                           (b'ota.bin', loader))):
        entry = bytearray(image[64+i*80:144+i*80])
        pkg.enc(entry, 0, 80)
        crc, _, offset, size = unpack_from('<HHII', entry, 4)
        data = image[offset:offset+size]
        require(entry[64:].split(b'\0')[0] == name and len(data) == size and
                pkg.crc16(data) == crc and data == expected, name.decode())


def assemble(root, build, app):
    pkg = build.fm1pkg_make
    for name, digest in build.SDK_SHA256.items():
        require(sha256(pkg.sdk_file(name)).hexdigest() == digest, 'SDK '+name)
    loader = build.build_loader()
    flash = pkg.flash_image(app, pkg.KEY)
    (root/'.build/expected-test-image').write_bytes(flash)
    data = pkg.ufw(flash, loader, build.PRODUCT)
    path = root/'.build/liushang-ls03.fwsc'
    temp = path.with_suffix('.pending')
    temp.write_bytes(data)
    verify(temp, build, app, loader)
    temp.replace(path)
    digest = sha256(data).hexdigest()
    (path.parent/'SHA256SUMS').write_text(f'{digest}  {path.name}\n')
    print(path.name, len(data), 'bytes', build.PRODUCT, 'verified', digest)
