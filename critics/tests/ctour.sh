#!/bin/bash
# ctour.sh : the test driver takes a car through the city; pictures of each quarter -> c/tour.png
S=/tmp/claude-0/s/815335916042/scratchpad; cd /home/user/salam-cars; export DISPLAY=:78 LIBGL_ALWAYS_SOFTWARE=1 S
run() { IFS='|' read -r n hr t s <<<"$1"; CITY_HOUR=$hr timeout 100 build/city --ticks $t --height 720 --script "$s" --out $S/c/$n > $S/c/$n.log 2>&1; convert $S/c/${n}_*$t.ppm $S/c/$n.png; rm -f $S/c/${n}_*.ppm $S/c/$n.save; }
export -f run
H="10:Space;30:Space;70:E;100:S+50;175:W+900;176:A+22;205:D+24"
cat <<L | xargs -P4 -d '\n' -I{} bash -c 'run "{}"'
t1|10|300|$H
t2|10|470|$H
t3|15|640|$H
t4|17.5|560|$H
t5|21|470|$H
t6|21|640|$H
L
cd $S/c; montage t1.png t2.png t3.png t4.png t5.png t6.png -tile 2x -geometry 960x540+3+3 PNG24:tour.png
