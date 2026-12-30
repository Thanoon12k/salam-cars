# w.sh exe ticks script out
S=/tmp/claude-0/s/815335916042/scratchpad; cd $S/win
env -i HOME=$S/wineh PATH=/usr/bin:/bin WINEPREFIX=$S/wineh/p WINEDEBUG=-all DISPLAY=:78 LIBGL_ALWAYS_SOFTWARE=1 SDL_AUDIODRIVER=dummy WINEDLLOVERRIDES="mscoree=;mshtml=" timeout 90 /usr/lib/wine/wine64 $1 --ticks $2 --height 720 --script "$3" --out $4 > $4.log 2>&1; echo "$1 exit $?"; tail -3 $4.log; f=$(printf '%s_%05d.ppm' $4 $2); [ -f $f ] && convert $f $4.png
