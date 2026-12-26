#!/bin/sh
# compile.sh <clang> <options>: compiles one C file (cmake/MacOS-game.cmake). The game defines
# variables in headers, so many files define the same one. Other linkers merge these common
# symbols, but WebAssembly has none. Weak symbols merge too, and a definition with a value wins.
out=
last=
target=
for argument in "$@"; do
    [ "$last" = -o ] && out=$argument
    case $argument in --target=*) target=$argument ;; esac
    last=$argument
done
# -S overrides CMake's -c
"$@" -Wno-unused-command-line-argument -fcommon -S -emit-llvm -o "$out.common.ll" || exit
sed 's/^\(@[^ ]* = \)common /\1weak /' "$out.common.ll" > "$out.ll" || exit
"$1" "$target" -pthread -O2 -Xclang -disable-llvm-passes -Wno-override-module -c "$out.ll" -o "$out" || exit
rm "$out.common.ll" "$out.ll"
