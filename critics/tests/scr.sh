#!/bin/bash
# scr.sh : every screen of the hill game, four at a time
S=/tmp/claude-0/s/815335916042/scratchpad; cd /home/user/salam-cars; export DISPLAY=:78 LIBGL_ALWAYS_SOFTWARE=1 S
run() { IFS='|' read -r n t s <<<"$1"; timeout 58 build/hills --ticks $t --height 720 --script "$s" --out $S/h/scr/$n >/dev/null 2>&1; convert $S/h/scr/${n}_*$t.ppm $S/h/scr/$n.png; rm -f $S/h/scr/${n}_*.ppm; }
export -f run
cat <<'L' | xargs -P4 -d '\n' -I{} bash -c 'run "{}"'
title|40|
mode|60|20:Space
stage|90|10:Space;30:Space
garage|90|10:Space;20:S;26:S;32:S;40:Space
carsel2|110|10:Space;24:S;40:Space;60:Space
solo|520|10:Space;30:Space;50:Space;70:Space;110:Right+420
two|430|10:Space;24:S;40:Space;60:Space;80:Space;90:Return;120:D+400;130:Up+400
race|700|10:Space;20:S;26:S;40:Space;60:Space;80:Space;90:Return;150:D+600;150:Up+230
pause|330|10:Space;30:Space;50:Space;70:Space;110:Right+180;300:Escape
set|80|10:Space;20:S;26:S;32:S;38:S;50:Space
L
cd $S/h/scr; montage title.png mode.png stage.png garage.png carsel2.png solo.png two.png race.png pause.png set.png -tile 2x -geometry 960x540+3+3 PNG24:../scr.png
