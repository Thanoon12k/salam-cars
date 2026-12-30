#!/bin/bash
# shots.sh "name wheels dist" ... : front and rear three-quarter views
S=/tmp/claude-0/s/815335916042/scratchpad; cd /home/user/salam-cars; export DISPLAY=:78 LIBGL_ALWAYS_SOFTWARE=1 SKY=day
one() { set -- $1; for v in f:-.62 r:2.45; do MODELS=$1 WH=$2 CAM=${v#*:},.20,$3,.72,3,.55 timeout 55 build/vw --ticks 1 --every 1 --height 400 --out $S/o/c_$1_${v%:*} >/dev/null 2>&1; convert $S/o/c_$1_${v%:*}_00001.ppm -gravity center -crop 620x400+0+0 +repage $S/o/c_$1_${v%:*}.png; done; }
export -f one; export S; printf '%s\n' "$@" | xargs -P4 -d '\n' -I{} bash -c 'one "{}"'
