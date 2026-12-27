#!/usr/bin/env python3
"""Pad a linked GBA image to a cartridge size and seal its header complement checksum."""
import sys
src,dst=sys.argv[1:3]
d=bytearray(open(src,'rb').read())
if len(d)<0xc0: raise SystemExit('linked image is too small')
assert d[0xb2]==0x96 and d[0xac:0xae]==b'F2', 'cartridge header is misaligned'
chk=0
for b in d[0xa0:0xbd]: chk+=b
chk=(-(0x19+chk))&0xff
d[0xbd]=chk^0xff; d[0xbe]=chk
# pad to next power-of-two cartridge capacity, minimum 1 MiB
cap=1<<20
while len(d)>cap: cap*=2
d.extend(b'\xff'*(cap-len(d)))
open(dst,'wb').write(d)
print(f'ROM {len(d)} bytes ({len(d)//1024} KiB), header checksum {chk:02X}, title {d[0xa0:0xac].decode("ascii")}')
