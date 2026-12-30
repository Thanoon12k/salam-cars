#!/bin/sh
# usage: near.sh game folder    puts the PS3 copies (assets/ps3: lighter near models, 1k textures) of the files that the game uses into its package folder
for f in assets/ps3/*.mdl assets/ps3/*.tex; do
  if grep -qx "$(basename "$f")" "ps3/$1_assets.txt"; then cp "$f" "$2/"; fi
done
