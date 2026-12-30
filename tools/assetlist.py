"""Writes ps3/<game>_assets.txt: the asset files each game can load, found from the names in its source code."""
import re, os, glob, sys

root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
files = sorted(os.listdir(os.path.join(root, 'assets')))
for game in ('hills', 'city'):
    src = ''.join(open(f, encoding='utf-8').read() for f in glob.glob(os.path.join(root, game, '*.[ch]')) + [os.path.join(root, 'common/mtl.c'), os.path.join(root, 'common/r3d.c')])
    names = set(re.findall(r'"([A-Za-z0-9_%.]+)"', src))
    pats = [re.compile(re.sub(r'%[0-9.]*[ds]', '.+', re.escape(n).replace('\\%', '%')) + '$') for n in names if '%' in n and re.sub(r'%[0-9.]*[ds]', '', n).strip('_.')]
    out, left = [], []
    parts = set()
    for f in files:                       # materials named inside models and people
        if f.endswith(('.mdl', '.anm')) and os.path.splitext(f)[0] in names:
            b = open(os.path.join(root, 'assets', f), 'rb').read(4096)
            parts |= {x.decode() for x in re.findall(rb'face_[a-z0-9_]+', b)}
    for f in files:
        b, e = os.path.splitext(f)
        k = b[:-2] if b.endswith('_n') else b
        if b.endswith('_lo') and e == '.mdl': k = b[:-3]      # lighter copies go with their models
        ok = b in names or k in names or f in names or k in parts and k.startswith('face_') or b.startswith('sky_') and b[4:] in names
        ok = ok or any(p.match(b) and p.pattern not in ('.+_n$',) for p in pats if len(p.pattern) > 6)
        (out if ok else left).append(f)
    open(os.path.join(root, 'ps3', game + '_assets.txt'), 'w').write('\n'.join(out) + '\n')
    size = sum(os.path.getsize(os.path.join(root, 'assets', f)) for f in out)
    print(game, len(out), 'files', round(size / 1e6, 1), 'MB; left out:', ' '.join(left))
