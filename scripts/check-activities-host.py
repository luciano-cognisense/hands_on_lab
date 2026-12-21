#!/usr/bin/env python3
"""Compile and run all existing portable activity tests, without ESP hardware."""
from pathlib import Path
import os
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1] / 'firmware' / 'activities'
with tempfile.TemporaryDirectory(prefix='hol-host-') as tmp:
    for test in sorted((root / 'host').glob('test_*.c')):
        binary = Path(tmp) / test.stem
        subprocess.run([os.environ.get('CC', 'cc'), '-std=c11', '-O2', '-Wall',
                        '-Wextra', '-I', str(root / 'core'), str(test),
                        *map(str, sorted((root / 'core').glob('*.c'))),
                        '-lm', '-o', str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
