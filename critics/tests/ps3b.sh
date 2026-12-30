#!/bin/bash
# build both PS3 programs and put them into the emulator
cd /home/user/salam-cars
docker run --rm -v "$PWD":/src -w /src hldtux/ps3dev-sdl2 env EMU=$EMU make -f ps3/Makefile -j4 ${1:-all} 2>&1 | grep -iE "error|warning"
C=/root/rpcs3home/.var/app/net.rpcs3.RPCS3/config/rpcs3/dev_hdd0/game
cp build/ps3/hills_pkg/USRDIR/EBOOT.BIN $C/SLMHILL01/USRDIR/; cp build/ps3/city_pkg/USRDIR/EBOOT.BIN $C/SLMCITY01/USRDIR/
