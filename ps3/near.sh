#!/bin/sh
# usage: near.sh game folder    puts the lighter near copies (assets/ps3) of the models that the game uses into its package folder
for f in assets/ps3/*.mdl; do
  if grep -qx "$(basename "$f")" "ps3/$1_assets.txt"; then cp "$f" "$2/"; fi
done
