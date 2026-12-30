#!/bin/bash
# usage: ps3h.sh GAMEID outprefix total_seconds "sec:key sec:key ..." "sec sec ..."   keys and screenshots at seconds after the start
S=/tmp/claude-0/s/815335916042/scratchpad; cd $S; export DISPLAY=:77
C=/root/rpcs3home/.var/app/net.rpcs3.RPCS3/config/rpcs3; G=$1; O=$2; T=$3; K=" $4 "; P=" $5 "
(timeout $T ./rp.sh --no-gui $C/dev_hdd0/game/$G/USRDIR/EBOOT.BIN > run.log 2>&1 &)
for ((s = 1; s < T - 1; s++)); do
  sleep 1
  if ((s < 16)); then xdotool mousemove 742 422 click 1; fi
  for k in $K; do IFS=: read -r t y h <<< "$k"; if [ "$t" = "$s" ]; then (xdotool keydown $y; sleep ${h:-.2}; xdotool keyup $y) & fi; done
  case "$P" in *" $s "*) import -window root $O$s.png;; esac
done
