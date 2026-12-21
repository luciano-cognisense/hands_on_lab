#!/usr/bin/env python3
"""Prepare an offline full image retaining NVS and VFS from a verified dump."""
import argparse,hashlib,json,struct,subprocess,sys
from pathlib import Path
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--backup',type=Path,required=True)
p.add_argument('--candidate',type=Path,required=True)
p.add_argument('--output',type=Path,required=True)
a=p.parse_args()
if a.output.exists():p.error('Output exists; refusing overwrite')
old=a.backup.read_bytes()
if len(old)!=0x1000000 or hashlib.sha256(old).hexdigest()!=a.backup.with_suffix(a.backup.suffix+'.sha256').read_text().strip():p.error('Backup size/hash invalid')
parts={}
for off in range(0x8000,0x8c00,32):
 if old[off:off+2]!=b'\xaaP':break
 kind,sub,start,size=struct.unpack_from('<BBII',old,off+2)
 label=old[off+12:off+28].split(b'\0')[0].decode()
 parts[label]=(kind,sub,start,size)
for label,expected in {'nvs':(1,2,0x9000,0x4000),'otadata':(1,0,0xd000,0x2000),'vfs':(1,0x81,0x4b0000,0xb50000)}.items():
 if parts.get(label)!=expected:p.error(f'Unsupported old layout: {label}; no image written')
subprocess.run([sys.executable,str(Path(__file__).with_name('check-v1c-image.py')),str(a.candidate)],check=True)
new=(a.candidate/'v1c.bin').read_bytes();m=json.loads((a.candidate/'manifest.json').read_text())
result=bytearray(old)
for r in m['parts']:
 if r['name']=='vfs':continue
 start=r['offset'];end=start+r['size'];result[start:end]=new[start:end]
# Empty OTA selector boots ota_0, avoiding a stale last-running emulator slot.
result[0xd000:0xf000]=b'\xff'*0x2000
assert result[0x9000:0xd000]==old[0x9000:0xd000]
assert result[0x4b0000:]==old[0x4b0000:]
a.output.write_bytes(result)
a.output.with_suffix(a.output.suffix+'.sha256').write_text(hashlib.sha256(result).hexdigest()+'\n')
print('Prepared update; NVS and VFS byte-identical to backup. No device accessed.')
