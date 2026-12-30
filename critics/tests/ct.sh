#!/bin/bash
S=/tmp/claude-0/s/815335916042/scratchpad; cd /home/user/salam-cars; gcc -O2 -w -DCITY_TEST -Icommon -Icity -o $S/t/citytest $S/t/citytest.c city/map.c city/cars.c city/people.c city/jobs.c common/*.c -lm 2>&1 | grep -E "error|undefined" | head
