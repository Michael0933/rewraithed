#!/usr/bin/env python3
"""Reads w2c2's C of one program and writes in the same folder:

  wrappers.inc  one function for each import, which calls the host's function
                through call() in src/host.cpp
  main.cpp      includes host.cpp
  part<n>.c     the sources in a fixed number of files, because CMake needs their names

  convert.py <folder> <parts>
"""
import re
import sys
from pathlib import Path

folder, parts = Path(sys.argv[1]), int(sys.argv[2])
header = (folder / 'game.h').read_text()

prefix = re.search(r'typedef struct (\w+)Instance', header)[1]
out = [f'#define GAME(name) {prefix}##name']
for result, symbol, types in re.findall(r'^(\w+) (i3_env\w+)\(wasmModuleInstance\*,?([^)]*)\);', header, re.M):
    name = re.sub('X([0-9A-F]{2})', lambda m: chr(int(m[1], 16)), re.sub(r'^i3_env\d+_', '', symbol))
    name = name.removeprefix('outside_')
    types = [t for t in types.split(',') if t]
    declared = ''.join(f', {t} a{i}' for i, t in enumerate(types))
    given = ''.join(f', a{i}' for i in range(len(types)))
    out.append(f'extern "C" {result} {symbol}(wasmModuleInstance *instance{declared}) '
        f'{{ return call(instance, {name}{given}); }}')
(folder / 'wrappers.inc').write_text('\n'.join(out) + '\n')

host = Path(__file__).resolve().parent / 'src/host.cpp'
(folder / 'main.cpp').write_text(f'#include "{host}"\n')

sources = sorted(p.name for p in folder.glob('*.c'))
for part in range(parts):
    text = ''.join(f'#include "{name}"\n' for name in sources[part::parts])
    (folder / f'part{part}.c').write_text(text)
