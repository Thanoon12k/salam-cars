#!/bin/bash
# psx_sync.sh : copy the live source into the self-playing test copy, add the self-player (keys from script.txt beside the program), build both, put them into the emulator
S=/tmp/claude-0/s/815335916042/scratchpad; C=/root/rpcs3home/.var/app/net.rpcs3.RPCS3/config/rpcs3/dev_hdd0/game; cd /home/user/salam-cars
cp city/* $S/psx/city/; cp hills/* $S/psx/hills/; cp common/*.[ch] $S/psx/common/; cp platform/* $S/psx/platform/; cp ps3/Makefile $S/psx/ps3/; cp ps3/shaders/* $S/psx/ps3/shaders/; cp assets/*.img $S/psx/assets/
cp $S/r3/09/w2/platform/ps3.c $S/psx/platform/ps3.c; cp $S/r3/09/w2/ps3/Makefile $S/psx/ps3/Makefile
python3 -I - <<'P'
p='/tmp/claude-0/s/815335916042/scratchpad/psx/platform/ps3.c'; s=open(p).read()
for a,b in (('static int at_; static const char *script = AUTOPLAY;','static int at_; static char script_[4000]; static const char *script = script_;'),('if (nev < 0) { const char *s = script; nev = 0;','if (nev < 0) { char fn[300]; FILE *f; const char *s; snprintf(fn, sizeof fn, "/dev_hdd0/game/%s/USRDIR/script.txt", game_id); if ((f = fopen(fn, "rb"))) { script_[fread(script_, 1, sizeof script_ - 1, f)] = 0; fclose(f); } s = script; nev = 0;')):
    assert s.count(a)==1; s=s.replace(a,b)
open(p,'w').write(s)
P
for g in "hills SLMHILL01" "city SLMCITY01"; do set -- $g; EMU=1 bash $S/psx.sh $S/psx $1 file 20 2>&1 | grep -E "rror|EBOOT"; cp $S/psx/build/ps3/$1_pkg/USRDIR/EBOOT.BIN $C/$2/USRDIR/; cp $S/psx/assets/*.img $C/$2/USRDIR/assets/ 2>/dev/null; done
