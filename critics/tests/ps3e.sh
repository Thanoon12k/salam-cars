#!/bin/bash
# test build for the emulator: own shader folder contents, always recompiled, release files are rebuilt by ps3b.sh afterwards
cd /home/user/salam-cars; touch ps3/shaders/build.sh platform/gpu_rsx.c; EMU=1 /tmp/claude-0/s/815335916042/scratchpad/ps3b.sh; touch ps3/shaders/build.sh platform/gpu_rsx.c
