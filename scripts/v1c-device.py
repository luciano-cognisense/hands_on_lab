#!/usr/bin/env python3
"""Explicit backup/recovery utility; no writes without an acknowledgement flag."""
import argparse,hashlib,json,subprocess,sys
from pathlib import Path
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('action',choices=['backup','restore','install-fresh','install-preserving'])
p.add_argument('--port',required=True)
p.add_argument('--file',type=Path,required=True)
p.add_argument('--acknowledge-full-flash-replacement',action='store_true')
a=p.parse_args()
cmd=[sys.executable,'-m','esptool','--chip','esp32s3','--port',a.port]
if a.action=='backup':
 if a.file.exists():p.error('Backup already exists; choose a new file')
 subprocess.run(cmd+['read_flash','0','0x1000000',str(a.file)],check=True)
 data=a.file.read_bytes()
 if len(data)!=0x1000000:raise ValueError('Incomplete backup')
 a.file.with_suffix(a.file.suffix+'.sha256').write_text(hashlib.sha256(data).hexdigest()+'\n')
else:
 if not a.acknowledge_full_flash_replacement:p.error('Write blocked: explicit acknowledgement required; existing saves/configuration will be replaced')
 data=a.file.read_bytes()
 if len(data)!=0x1000000:p.error('Expected full 16 MiB image')
 if a.action in ('restore','install-preserving'):
  expected=a.file.with_suffix(a.file.suffix+'.sha256').read_text().strip()
 else:
  m=json.loads((a.file.parent/'manifest.json').read_text());expected=m['sha256']
  subprocess.run([sys.executable,str(Path(__file__).with_name('check-v1c-image.py')),str(a.file.parent)],check=True)
 if hashlib.sha256(data).hexdigest()!=expected:p.error('Hash mismatch')
 subprocess.run(cmd+['write_flash','0',str(a.file)],check=True)
 subprocess.run(cmd+['verify_flash','0',str(a.file)],check=True)
