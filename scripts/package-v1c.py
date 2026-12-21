#!/usr/bin/env python3
"""Assemble a ROM-free 16 MiB image. Never accesses a serial device."""
import argparse, hashlib, json, os, sys, tempfile
from pathlib import Path
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--retrogo',type=Path,required=True)
p.add_argument('--output',type=Path,required=True)
a=p.parse_args()
root=Path(__file__).resolve().parents[1]
lab=root/'firmware/activities/build'
image=bytearray(b'\xff' * 0x1000000)
parts=[]
def add(name,path,offset,limit):
 data=path.read_bytes()
 if not data or len(data)>limit:raise ValueError(f'{name}: invalid size {len(data)} > {limit}')
 if any(offset<r['offset']+r['size'] and r['offset']<offset+len(data) for r in parts):raise ValueError('overlap')
 image[offset:offset+len(data)]=data
 parts.append(dict(name=name,offset=offset,size=len(data),sha256=hashlib.sha256(data).hexdigest()))
add('bootloader',lab/'bootloader/bootloader.bin',0,0x8000)
add('partition-table',lab/'partition_table/partition-table.bin',0x8000,0x1000)
for name,offset,size in [('launcher',0x10000,0x130000),('retro-core',0x140000,0xe0000),('snes9x',0x220000,0xb0000),('gwenesis',0x2d0000,0x110000),('gbsp',0x3e0000,0xd0000)]:
 add(name,a.retrogo/name/'build'/f'{name}.bin',offset,size)
add('laboratory',lab/'hol_activities.bin',0xf00000,0x100000)
a.output.mkdir(parents=True,exist_ok=True)
sys.path.insert(0,str(Path(os.environ['IDF_PATH'])/'components/fatfs'))
from wl_fatfsgen import WLFATFS
fs=WLFATFS(size=0xa50000,sector_size=4096,long_names_enabled=True,device_id=0x484f4c31)
fs.init_wl()
fs.wl_write_filesystem(str(a.output/'vfs-empty.bin'))
add('vfs',a.output/'vfs-empty.bin',0x4b0000,0xa50000)
(a.output/'v1c.bin').write_bytes(image)
(a.output/'manifest.json').write_text(json.dumps(dict(schema=1,flash_size=len(image),sha256=hashlib.sha256(image).hexdigest(),parts=parts,physical_validation=False,installation_enabled=False,warning='Full image erases NVS and VFS. Existing consoles require backup and migration. VFS is freshly formatted and contains no ROMs.'),indent=2)+'\n')
print(a.output/'v1c.bin')
