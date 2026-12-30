#!/bin/sh
# Compiles the PS3 shaders into one C-friendly folder. usage: build.sh OUTDIR
set -e
D=$(dirname "$0"); O=$1; mkdir -p "$O"
gcc -shared -fPIC -o "$O/pad.so" "$D/pad.c"; P=$(cd "$O" && pwd)/pad.so
v() { n=$1; f=$2; shift 2; LD_PRELOAD=$P cgcomp -v -Wcg,-I"$D" -Wcg,-unroll -Wcg,all $(for a in "$@"; do printf " -Wcg,%s" "$a"; done) "$D/$f" "$O/$n.vpo" >/dev/null; }
f() { n=$1; f=$2; shift 2; LD_PRELOAD=$P cgcomp -f -Wcg,-I"$D" ${EMU:+-Wcg,-DEMU=1} $(for a in "$@"; do printf " -Wcg,%s" "$a"; done) "$D/$f" "$O/$n.fpo" >/dev/null; }
v lit lit.vcg -DDAY=1; v litn lit.vcg -DLIGHTS=1; v litg lit.vcg -DOCC=1; v litgn lit.vcg -DOCC=1 -DLIGHTS=1; v shadow shadow.vcg; v quad quad.vcg
f flat lit.fcg -DFLAT=1; f bump lit.fcg -DBUMP=1; f bump2 lit.fcg -DBUMP=1 -DTWOSIDE=1; f splat lit.fcg -DBUMP=1 -DSPLAT=1; f cut lit.fcg -DCUTOUT=1 -DTWOSIDE=1; f paint lit.fcg -DPAINT=1; f glass lit.fcg -DGLASS=1; f skin lit.fcg -DBUMP=1 -DSKIN=1
f blend blend.fcg; f water water.fcg; f sky sky.fcg; f depth depth.fcg; f depthcut depthcut.fcg; f final final.fcg
gcc -O1 -o "$O/fix" "$D/fix.c"; "$O/fix" "$O"/*.vpo "$O"/*.fpo
