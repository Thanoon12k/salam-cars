#!/bin/bash
# cscr.sh : every screen of the city game, four at a time -> c/scr.png
S=/tmp/claude-0/s/815335916042/scratchpad; cd /home/user/salam-cars; export DISPLAY=:78 LIBGL_ALWAYS_SOFTWARE=1 S
run() { IFS='|' read -r n t s <<<"$1"; timeout 100 build/city --ticks $t --height 720 --script "$s" --out $S/c/$n > $S/c/$n.log 2>&1; convert $S/c/${n}_*$t.ppm $S/c/$n.png; rm -f $S/c/${n}_*.ppm $S/c/$n.save; }
export -f run
cat <<'L' | xargs -P4 -d '\n' -I{} bash -c 'run "{}"'
title|50|
menu|60|20:Space
foot|150|10:Space;30:Space
walk|420|10:Space;30:Space;90:W+300
drive|700|10:Space;30:Space;60:S+45;60:A+30;140:E;200:W+480
two|500|10:Space;24:S;40:Space;70:W+60;70:Up+90
map|140|10:Space;30:Space;100:Tab
pause|140|10:Space;30:Space;100:Escape
jobs|180|10:Space;30:Space;100:Escape;120:S;130:S;150:Space
help|90|10:Space;24:S;30:S;50:Space
L
cd $S/c; montage title.png menu.png foot.png walk.png drive.png two.png map.png pause.png jobs.png help.png -tile 2x -geometry 960x540+3+3 PNG24:scr.png; grep -hE "missing|too large" *.log | sort | uniq -c
