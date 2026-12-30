#!/bin/bash
# hst.sh OUT : a play picture in each of the five hill stages, side by side
S=/tmp/claude-0/s/815335916042/scratchpad; a=(); for i in 0 1 2 3 4; do m=""; for ((k=0;k<i;k++)); do m="$m$((44+k*8)):A;"; done; a+=("h st$i|300|10:Space;30:Space;${m}90:Space;120:Space;160:Right+130|hfull.sav"); done
bash $S/ui/p.sh "${a[@]}"; cd $S/ui; montage st0.png st1.png st2.png st3.png st4.png -tile 2x -geometry 960x540+3+3 PNG24:$1
