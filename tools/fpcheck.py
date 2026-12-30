"""Checks the compiled PS3 pixel programs: every register component must be written before it is read.
The shader tool mixes up half-precision registers when it splits a division, and this finds it. usage: fpcheck.py [folder]"""
import struct, glob, os, sys
SCALAR = {0x1A, 0x1B, 0x1C, 0x1D, 0x22, 0x23}      # RCP RSQ EX2 LG2 COS SIN read one component
bad = 0
for f in sorted(glob.glob((sys.argv[1] if len(sys.argv) > 1 else 'build/ps3/sh') + '/*.fpo')):
    b = open(f, 'rb').read(); L = struct.unpack('>6H4I', b[:28]); o = L[8]; i = 0; full = set(); half = set()
    while i < L[5]:
        w = [struct.unpack('>I', b[o + i * 16 + q * 4:o + i * 16 + q * 4 + 4])[0] for q in range(4)]; w = [(x >> 16 | x << 16) & 0xffffffff for x in w]
        op = w[0] >> 24 & 63; mask = w[0] >> 9 & 15; con = False
        n = {0: 0, 1: 1, 4: 3, 5: 2, 6: 2, 0x12: 0, 0x39: 1}.get(op, 1 if op in SCALAR or op in (0x10, 0x11, 0x17, 0x18, 0x13, 0x15, 0x16) else 3 if op in (0x1F, 0x2E) else 2)
        for q in range(3):
            s = w[1 + q]
            if s & 3 == 2: con = True
            if q >= n or s & 3: continue
            comps = [0] if op in SCALAR else [0, 1, 2] if op == 5 else [0, 1, 2, 3] if op == 6 else [0, 1] if op in (0x17, 0x38) else [0, 1, 2] if op == 0x39 else [c for c in range(4) if mask >> c & 1]
            for c in comps:
                k = s >> (9 + 2 * c) & 3; r = s >> 2 & 63; h = s >> 8 & 1
                if (r, k) not in (half if h else full): bad += 1; print('%s: instruction %d (op %02x) reads %s%d.%s before it is written' % (os.path.basename(f), i, op, 'h' if h else 'r', r, 'xyzw'[k]))
        if not w[0] >> 30 & 1:
            for c in range(4):
                if mask >> c & 1: (half if w[0] >> 7 & 1 else full).add((w[0] >> 1 & 63, c))
        i += 2 if con else 1
        if w[0] & 1: break
print('%d problems' % bad); sys.exit(1 if bad else 0)
