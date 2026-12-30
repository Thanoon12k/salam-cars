#!/bin/bash
# em.sh GAMEID outprefix seconds "sec sec ..." : run a program in the emulator, pictures at seconds of real time after the start; log and text beside them
S=/tmp/claude-0/s/815335916042/scratchpad; cd $S; export DISPLAY=:77; B=/root/rpcs3home/.var/app/net.rpcs3.RPCS3; G=$1; O=$2; T=$3; rm -f $O[0-9]*.png
(timeout $T ./rp.sh --no-gui $B/config/rpcs3/dev_hdd0/game/$G/USRDIR/EBOOT.BIN > $O.run.log 2>&1 &) ; t0=$(date +%s); P="$4"
while :; do n=$(( $(date +%s) - t0 )); [ $n -ge $((T - 2)) ] && break; [ $n -lt 16 ] && { sleep .5; xdotool mousemove 742 422 click 1; }
  set -- $P; if [ -n "$1" ] && [ $n -ge $1 ]; then import -window root $O$1.png; shift; P="$*"; else sleep .7; fi; done; sleep 3; cp $B/cache/rpcs3/TTY.log $O.tty.txt; cp $B/cache/rpcs3/RPCS3.log $O.rpcs3.txt; grep -cE "^·F" $O.rpcs3.txt; tail -2 $O.tty.txt
