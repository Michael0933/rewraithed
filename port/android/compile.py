#!/usr/bin/env python3
"""compile.py <clang> <options>: compiles one C file to WebAssembly.

port/macos/compile.sh for computers without a shell: the game defines variables in
headers, and WebAssembly has no common symbols, so they become weak ones.
"""
import os
import re
import subprocess
import sys

args = sys.argv[1:]
out = args[args.index('-o') + 1]
target = [a for a in args if a.startswith('--target=')]
common, weak = out + '.common.ll', out + '.ll'

# -S overrides CMake's -c
result = subprocess.run([*args, '-Wno-unused-command-line-argument', '-fcommon', '-S', '-emit-llvm', '-o', common])
if result.returncode:
    sys.exit(result.returncode)
with open(common, encoding='utf-8', newline='') as f:
    text = f.read()
with open(weak, 'w', encoding='utf-8', newline='') as f:
    f.write(re.sub(r'^(@[^ ]* = )common ', r'\1weak ', text, flags=re.M))
result = subprocess.run([args[0], *target, '-pthread', '-O2', '-Xclang', '-disable-llvm-passes',
    '-Wno-override-module', '-c', weak, '-o', out])
if result.returncode == 0:
    os.remove(common)
    os.remove(weak)
sys.exit(result.returncode)
