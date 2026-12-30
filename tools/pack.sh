#!/bin/sh
# pack.sh : one zip with both Windows games and the files they need -> build/SalamAhmad-Windows.zip
# Run "make windows" first.
set -e
cd "$(dirname "$0")/.."
out=build/SalamAhmad-Windows.zip
python3 -I - "$out" <<'PY'
import sys, zipfile, os
names = sorted(set(open('ps3/hills_assets.txt').read().split() + open('ps3/city_assets.txt').read().split()))
with zipfile.ZipFile(sys.argv[1], 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for g in ('hills', 'city'): z.write(f'build/win/{g}.exe', f'SalamAhmad/{g}.exe')
    for n in names: z.write(f'assets/{n}', f'SalamAhmad/assets/{n}')
    z.write('README.md', 'SalamAhmad/README.md'); z.write('CREDITS.md', 'SalamAhmad/CREDITS.md'); z.write('common/font/OFL.txt', 'SalamAhmad/OFL.txt')
    for i in ('hills.jpg', 'city.jpg'): z.write(f'docs/img/{i}', f'SalamAhmad/docs/img/{i}')
print(sys.argv[1], round(os.path.getsize(sys.argv[1]) / 1e6, 1), 'MB,', len(names), 'asset files')
PY
