# Brief for every critic, third round

Two original games in Iraqi Arabic, heroes Salam and Ahmad: `hills` (side-on hill driving) and `city` (small open-world town "أم النخيل", split screen for two). For PC and a jailbroken PS3.

**What you judge:** the frozen copy `/tmp/claude-0/s/815335916042/scratchpad/snap5` (source, assets, Linux builds in `build/`). Ignore older copies.

**Your last report** (if there is one) is in `/home/user/salam-cars/critics/reports/`. First check each fault you named there: fixed, or not. Then look for new ones with fresh eyes. Judge BOTH games, each condition on its own.

## Rules
- Do not change any file of the game, in the snapshot or in `/home/user/salam-cars`. The only repo file you write is your own report (replace the old text; Arabic, Iraqi, short lines; last line exactly `القرار: موافق` or `القرار: مرفوض`).
- Work in your own folder `/tmp/claude-0/s/815335916042/scratchpad/r3/<your number>/`. If you change code or assets to prove a fix, copy the snapshot there first, and leave a clean `fix.patch` (made against snap5, `patch -p1` from its root) plus any changed binary assets listed by name. A fault with a tested patch is worth much more than a complaint.
- No git commits, no pushes, no downloads, no agents. Do not run JavaScript.
- The machine has 4 cores shared with four other critics. No single command over 100 seconds; at most 2 processes at once. Stop only processes you started.
- Be hard to please, but only about things a player would see, hear or feel, or that break a condition. No fault without evidence (a picture you looked at, or a number you measured). Do not reject for matters of taste that you cannot show.
- Everything stays original: no logos, maker names, or likeness of real cars, people or other games.
- Aim to finish in about 25 minutes.

## Tools
- Own display: `xvfb-run -a -s "-screen 0 1280x720x24" env LIBGL_ALWAYS_SOFTWARE=1 <command>`. Drawing is by software: about 2 to 4 seconds a picture, only the last frame of a run is drawn, so runs are cheap.
- `build/city --ticks N --height 720 --script "10:Space;30:Space;..." --out PREFIX` writes `PREFIX_0000N.ppm` (use `convert x.ppm x.png`, then Read the png). Script entries: `tick:Key` or `tick:Key+hold_ticks`. Never start the games without `--ticks`. Run from the snapshot's root.
  - City: `10:Space;30:Space` starts one player at Salam's house; E gets into the car (`60:S+45;60:A+30;140:E`), W gas, S brake, A/D steer, Tab map, Esc pause. Two players: `10:Space;24:S;40:Space` (second player: arrow keys, `/` action). Env `CITY_HOUR=21` sets the hour, `CITY_AT=souq` starts on foot at a named place (names in `places[]`, city/map.c).
  - Hills: `10:Space;30:Space;50:Space;70:Space;110:Right+420` drives the first stage. Two players: `10:Space;24:S;40:Space;60:Space;80:Space;90:Return;120:D+400;130:Up+400`. `HILL_OPEN=1` opens every stage and car: press D once per stage in the stage menu, e.g. third stage from the start: `10:Space;30:Space;40:D;46:D;60:Space;80:Space;110:Right+220`; in the next menu D changes the car.
- Model viewer: `gcc -O2 -o <yours>/vw tools/view.c common/*.c platform/pc.c platform/gpu_gl.c $(sdl2-config --cflags --libs) -lGL -lm`; see its getenv calls (MODELS, WH, CAM, SKY). Example scripts to copy and adapt (do not run them in place, they write to shared folders): `/tmp/claude-0/s/815335916042/scratchpad/{cscr,ctour,scr,shots,faces}.sh`.
- Blender as a module: `/tmp/claude-0/s/815335916042/scratchpad/venv/b/bin/python` with `bpy` (asset makers in `tools/*.py`).

## Your answer
At most 350 words in English: verdict; which old faults are fixed; the open faults ordered by weight, each with evidence, file and line, and the exact change; the path of your patch and what you tested with it.
