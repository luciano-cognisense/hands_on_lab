#!/usr/bin/env python3
"""Verify image hash, partition entries, OTA app slots and segment bounds."""
import argparse,hashlib,json,struct
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('directory',type=Path);a=p.parse_args()
b=(a.directory/'v1c.bin').read_bytes();m=json.loads((a.directory/'manifest.json').read_text())
assert len(b)==0x1000000 and hashlib.sha256(b).hexdigest()==m['sha256']
parts={}
for off in range(0x8000,0x8c00,32):
 if b[off:off+2]!=b'\xaaP':break
 kind,sub,start,size=struct.unpack_from('<BBII',b,off+2)
 label=b[off+12:off+28].split(b'\0')[0].decode()
 assert label not in parts and start+size<=len(b)
 parts[label]=(kind,sub,start,size)
assert parts['laboratory']==(0,0x15,0x400000,0xb0000)
assert parts['vfs']==(1,0x81,0x4b0000,0xb50000)
for r in m['parts']:
 data=b[r['offset']:r['offset']+r['size']]
 assert hashlib.sha256(data).hexdigest()==r['sha256']
 if r['name'] in parts:
  kind,sub,start,size=parts[r['name']]
  assert r['offset']==start and r['size']<=size
  if kind==0: assert data[0]==0xe9, r['name']
assert b[0x9000:0xf000]==b'\xff'*0x6000
# Verify the actual ESP32-S3 button tables, including polarity and pull-ups.
pins = [4, 6, 7, 21, 14, 15, 16, 17, 18, 8]
keys = [3, 2, 0, 1, 8, 9, 4, 5, 11, 10]
for name in ('launcher', 'retro-core', 'snes9x', 'gwenesis', 'gbsp', 'laboratory'):
    _, _, start, size = parts[name]
    app = b[start:start+size]
    if name == 'laboratory':
        if struct.pack('<10i', *pins) not in app:
            raise ValueError('Unexpected laboratory button table')
        continue
    expected = {1 << key: pin for key, pin in zip(keys, pins)}
    first = app.find(struct.pack('<5i', 16, 16, 1, 0, 0))
    if first < 0 or set(struct.iter_unpack('<5i', app[first:first+200])) != {
            (key, pin, 1, 0, 0) for key, pin in expected.items()}:
        raise ValueError(f'{name}: unexpected V1B GPIO mapping')
print('V1C image structure and hashes: OK (not a hardware execution test)')
