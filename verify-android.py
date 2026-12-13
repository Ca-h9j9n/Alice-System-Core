"""Confirm payload file offsets and ELF load alignment for direct Android loading."""
import re
import struct
import subprocess
import sys
from pathlib import Path

wrapper = Path(sys.argv[1])
payload_dir = wrapper.parent / 'payload'
data = wrapper.read_bytes()
symbols = subprocess.check_output(['readelf', '-Ws', str(wrapper)], text=True)

def loads(elf):
    assert elf[:6] == b'\x7fELF\x02\x01'
    assert struct.unpack_from('<H', elf, 18)[0] == 183  # EM_AARCH64
    table = struct.unpack_from('<Q', elf, 32)[0]
    entry_size, count = struct.unpack_from('<HH', elf, 54)
    for index in range(count):
        header = struct.unpack_from('<II6Q', elf, table + index * entry_size)
        if header[0] == 1:
            yield header

for count, engine in enumerate(('sy3', 's35', 'sy4'), 1):
    match = re.search(r'^\s*\d+:\s+([0-9a-f]+).*\s' + engine + r'_start$', symbols, re.M)
    address = int(match[1], 16)
    memory_segment = next(item for item in loads(data) if item[3] <= address < item[3]+item[5])
    offset = memory_segment[2] + address - memory_segment[3]
    expected = (payload_dir / engine).read_bytes()
    assert offset % 16384 == 0 and data[offset:offset+len(expected)] == expected
    assert all(item[7] >= 16384 for item in loads(expected))
    print(f'{engine}: aligned embedded AArch64 ELF at file offset 0x{offset:x}')
