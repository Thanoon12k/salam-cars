"""Lists the compiled PS3 shaders: registers, constants, instructions."""
import struct, glob, os, sys
for f in sorted(glob.glob((sys.argv[1] if len(sys.argv) > 1 else 'build/ps3/sh') + '/*.?po')):
    b = open(f, 'rb').read(); h = struct.unpack('>6H', b[:12]); print('%-14s registers %2d constants %2d instructions %3d' % (os.path.basename(f), h[2], h[4], h[5]))
