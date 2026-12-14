#!/usr/bin/env python3
"""Read-only check of DM32 images against a single linked ELF and distribution."""
import hashlib
import pathlib
import re
import struct
import subprocess
import sys
import tarfile
import tempfile
import zlib


def require(condition, message):
    if not condition:
        raise SystemExit('INTEGRITY FAILURE: ' + message)


root = pathlib.Path(sys.argv[1]).resolve()
version = sys.argv[2]
require(re.fullmatch(r'[A-Za-z0-9.-]{1,15}', version) is not None,
        'Firmware version must fit the native 16-byte field including NUL')
elf = root / 'db50x.elf'
pg5 = root / 'db50x.pg5'
qspi = root / 'db50x_qspi.bin'
dist = root / f'db50x-v{version}.tgz'
for file in (elf, pg5, qspi, dist):
    require(file.is_file() and file.stat().st_size > 0, f'Missing/empty {file.name}')
with tempfile.TemporaryDirectory(prefix='os84-pair-') as temp:
    flash = pathlib.Path(temp) / 'flash.bin'
    raw_qspi = pathlib.Path(temp) / 'qspi.bin'
    subprocess.run(['arm-none-eabi-objcopy', '--remove-section', '.qspi', '-O', 'binary', str(elf), str(flash)], check=True)
    subprocess.run(['arm-none-eabi-objcopy', '--only-section', '.qspi', '-O', 'binary', str(elf), str(raw_qspi)], check=True)
    f = flash.read_bytes()
    q = raw_qspi.read_bytes()
p = pg5.read_bytes()
b = qspi.read_bytes()
require(len(f) >= 8, 'ELF flash image too short')
# tools/add_pgm_chsum inserts image length at byte 4 and appends SHA-1.
expected = f[:4] + struct.pack('<I', len(f)) + f[8:]
require(p == expected + hashlib.sha1(expected).digest(), 'PG5 payload or SHA-1 differs from linked ELF')
require(len(b) == len(q) + 4 and b[:-4] == q, 'QSPI data differs from linked ELF (excluding four-byte CRC correction)')
crc = zlib.crc32(b) & 0xffffffff
require(crc == 0x000cfed6, f'Unexpected QSPI CRC {crc:#010x}')
header = (root / 'src/dm32/qspi_crc.h').read_text()
for macro, expected_value in [('QSPI_DATA_SIZE', len(b)), ('QSPI_DATA_CRC', crc)]:
    match = re.search(r'^\s*#define\s+' + macro + r'\s+(0x[0-9a-fA-F]+|[0-9]+)\s*$', header, re.M)
    require(match is not None and int(match.group(1), 0) == expected_value, f'{macro} differs from actual QSPI')
# Native release linking strips the ELF symbol table. The actual Makefile
# emits a GNU linker map even for a stripped ELF. Require the final map
# and native qspi_check object; no magic offsets or bypass of ID checking.
mapdir = root / '.build/arm-none-eabi/dm32-fw/arm-none-eabi/release'
mapfile = mapdir / 'db50x.map'
id_object = mapdir / 'src/dmcp/qspi_check.c.o'
for file in (mapfile, id_object):
    require(file.is_file() and file.stat().st_size > 0, f'Missing native link evidence {file}')
linkmap = mapfile.read_text(errors='strict')
ids = {}
with tempfile.TemporaryDirectory(prefix='os84-ids-') as temp:
    for sym, section, data, origin in [('prog_build_id', '.flash', p[:-20], 0x080a0000),
                                        ('qspi_build_id', '.qspi', b[:-4], 0x90000000)]:
        matches = re.findall(r'^\s*(0x[0-9a-fA-F]+)[ \t]+' + re.escape(sym) + r'[ \t]*$', linkmap, re.M)
        require(len(matches) == 1, f'Cannot locate unique linker-map address for {sym}')
        address = int(matches[0], 16)
        offset = address - origin
        require(offset % 4 == 0 and 0 <= offset <= len(data) - 4, f'{sym} lies outside its aligned image')
        raw = pathlib.Path(temp) / (sym + '.bin')
        subprocess.run(['arm-none-eabi-objcopy', '--only-section', section,
                        '-O', 'binary', str(id_object), str(raw)], check=True)
        expected_id = raw.read_bytes()
        require(len(expected_id) == 4, f'Native build-ID object {section} is not four bytes')
        require(data[offset:offset+4] == expected_id,
                f'{sym} bytes at linker-map address differ from compiled build-ID object')
        ids[sym] = struct.unpack('<I', expected_id)[0]
        print(f'{sym}: address 0x{address:08x}, image offset 0x{offset:x}, value {ids[sym]}')
require(ids['prog_build_id'] == ids['qspi_build_id'], 'PG5 and QSPI build IDs do not match')
require(ids['prog_build_id'] > 0, 'Unexpected zero native build ID')
require(version.encode('ascii') + b'\0' in p[:-20], 'NUL-terminated native version not found in PG5')
# Check the exact images and key configuration/help files inside the native
# distribution; do not extract or install it.
with tarfile.open(dist, 'r:gz') as archive:
    for name in ['db50x.pg5', 'db50x_qspi.bin', 'keymap.bin', 'config/constants.csv', 'config/equations.csv', 'help/db50x.md', 'help/db50x.idx']:
        entries = [m for m in archive.getmembers() if pathlib.PurePosixPath(m.name).as_posix() == name]
        require(len(entries) == 1 and entries[0].isfile(), f'Missing or duplicate distribution member {name}')
        stream = archive.extractfile(entries[0])
        require(stream is not None and stream.read() == (root / name).read_bytes(), f'Distribution member differs: {name}')
print('PG5 payload and SHA-1: PASS (same ELF)')
print('QSPI payload and CRC: PASS (same ELF)')
print(f'QSPI CRC: 0x{crc:08x}; recorded size: {len(b):,} bytes')
print(f'Matching embedded build IDs: {ids["prog_build_id"]} / {ids["qspi_build_id"]}')
print('Build-ID map, object and both image bytes: PASS')
print(f'Native version: {version} (NUL-terminated string present in PG5)')
print('Distribution images, keymap, catalogs and help: PASS')
for file in (pg5, qspi, elf, dist):
    print(f'{file.stat().st_size:>10} bytes  {hashlib.sha256(file.read_bytes()).hexdigest()}  {file.name}')
# Historical comparison, NOT an isolated measurement of the latest patch.
for file, old in [(pg5, 853084), (qspi, 331500)]:
    change = file.stat().st_size - old
    print(f'{file.name}: {change:+,} bytes ({change / old:+.3%}) vs recorded 2026-12-03 CR-00008 hardware build')
print('Pair integrity PASS. Physical DM32 verification remains pending.')
