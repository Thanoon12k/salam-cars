#!/bin/sh
# Turns the compiled shaders into one assembly file. usage: pack.sh SHADERDIR OUT.s
set -e
T=$(pwd)/$2
cd "$1"
: > "$T"
for f in *.vpo *.fpo; do bin2s -a 64 "$f" >> "$T"; done
