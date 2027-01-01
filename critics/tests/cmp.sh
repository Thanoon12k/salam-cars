# cmp.sh : the same scenes with the program before and after, compared pixel by pixel
S=/tmp/claude-0/s/815335916042/scratchpad; export S DISPLAY=:78 LIBGL_ALWAYS_SOFTWARE=1; mkdir -p $S/cmp; cd /home/user/salam-cars
one() { IFS="|" read -r n at t sv s <<< "$1"; for v in old new; do b=build/city; [ $v = old ] && b=$S/t/city_old; o=$S/cmp/${n}_$v; cp $S/r3/07/$sv $o.save; CITY_AT=$at timeout 80 $b --ticks $t --height 360 --script "$s" --out $o > $o.log 2>&1; done
f=$(printf '%05d' $t); echo "$n $(compare -fuzz 5% -metric AE $S/cmp/${n}_old_$f.ppm $S/cmp/${n}_new_$f.ppm null: 2>&1) pixels differ; draw $(grep -h 'avg draw' $S/cmp/${n}_old.log | cut -d' ' -f3) -> $(grep -h 'avg draw' $S/cmp/${n}_new.log | cut -d' ' -f3) ms"; }
export -f one; printf '%s\n' "$@" | xargs -P3 -d '\n' -I{} bash -c 'one "{}"'
