# hrun.sh name ticks script
S=/tmp/claude-0/s/815335916042/scratchpad; cd /home/user/salam-cars; export DISPLAY=:78 LIBGL_ALWAYS_SOFTWARE=1
HILL_OPEN=1 timeout 80 build/hills --ticks $2 --height 720 --script "$3" --out $S/sv/$1 > $S/sv/$1.log 2>&1; f=$(printf '%s/sv/%s_%05d.ppm' $S $1 $2); convert $f $S/sv/$1.png; rm -f $f
