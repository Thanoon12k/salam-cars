#!/bin/bash
# stats.sh : triangles per frame with the PS3's models and distances
S=/tmp/claude-0/s/815335916042/scratchpad
cd /home/user/salam-cars
export DISPLAY=:78 LIBGL_ALWAYS_SOFTWARE=1
F="$(sdl2-config --cflags --libs) -lGL -lm"
gcc -O2 -w -DGPU_STATS -o build/as/st_city city/*.c common/*.c platform/pc.c platform/gpu_gl.c $F &
gcc -O2 -w -DGPU_STATS -o build/as/st_hills hills/*.c common/*.c platform/pc.c platform/gpu_gl.c $F &
wait
timeout 80 build/as/st_city --ticks 700 --height 360 --script "10:Space;30:Space;60:S+45;60:A+30;140:E;200:W+480" --out $S/st/c > $S/st/c.txt 2>&1 &
timeout 80 build/as/st_city --ticks 500 --height 360 --script "10:Space;24:S;40:Space;70:W+60;70:Up+90" --out $S/st/d > $S/st/d.txt 2>&1 &
timeout 80 build/as/st_hills --ticks 520 --height 360 --script "10:Space;30:Space;50:Space;70:Space;110:Right+420" --out $S/st/h > $S/st/h.txt 2>&1 &
wait
for f in c d h; do echo "== $f"; tail -${1:-14} $S/st/$f.txt; done
