/* Corrects compiled PS3 shaders in place. The shader tool (cgcomp) gets four things wrong:
   1. |a.y| becomes |a.yxxx|, so anything but the first component of the result uses a.x;
   2. some pixel inputs are divided by the distance (top bit of the last word);
   3. the side of the face is read from a spare texture coordinate instead of input 14;
   4. half-precision divisions read the wrong register: avoided by using full precision everywhere (tools/fpcheck.py checks it).
   usage: fix file... */
#include <stdio.h>
#include <stdint.h>
static uint32_t rd(const uint8_t *p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static void wr(uint8_t *p, uint32_t v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
static uint32_t sw(uint32_t v) { return v >> 16 | v << 16; }
int main(int c, char **v) {
    static uint8_t b[1 << 16]; int a;
    for (a = 1; a < c; a++) {
        FILE *f = fopen(v[a], "r+b"); int n, i, k, m, ni, abs_ = 0, pc = 0, face = 0; uint8_t *u; if (!f) return 1;
        n = fread(b, 1, sizeof b, f); m = b[0] << 8 | b[1]; ni = b[10] << 8 | b[11]; u = b + rd(b + 20); if (n < 40 || u + ni * 16 > b + n) return 2;
        if (m == 0x4650) for (i = 0; i < ni; i++) {       /* pixel program: half words swapped, constants stand after their instruction */
            uint32_t w[4]; int con = 0, in = 0; for (k = 0; k < 4; k++) w[k] = sw(rd(u + i * 16 + k * 4));
            for (k = 1; k < 4; k++) { uint32_t s = w[k], ab = k == 1 ? s >> 29 & 1 : s >> 18 & 1, z = s >> 9 & 255; if ((s & 3) == 2) con = 1; if ((s & 3) == 1) in = 1; if (ab && z && z < 4) { w[k] = (s & ~(255u << 9)) | z * 0x55u << 9; abs_++; } }
            if (w[3] >> 31) { w[3] &= 0x7FFFFFFF; pc++; } if (in && (w[0] >> 13 & 15) > 11) { w[0] = (w[0] & ~(15u << 13)) | 14u << 13; face++; }
            for (k = 0; k < 4; k++) wr(u + i * 16 + k * 4, sw(w[k])); if (w[0] & 1) break; if (con) i++;
        } else for (i = 0; i < ni; i++) {       /* vertex program */
            uint32_t w[4], s[3]; for (k = 0; k < 4; k++) w[k] = rd(u + i * 16 + k * 4); s[0] = (w[1] & 255) << 9 | w[2] >> 23; s[1] = w[2] >> 6 & 0x1FFFF; s[2] = (w[2] & 63) << 11 | w[3] >> 21;
            for (k = 0; k < 3; k++) if (w[0] >> (21 + k) & 1) { uint32_t z = s[k] >> 8 & 255; if (z && !(z & 63)) { s[k] = (s[k] & ~(255u << 8)) | (z >> 6) * 0x55u << 8; abs_++; } }
            w[1] = (w[1] & ~255u) | s[0] >> 9; w[2] = (s[0] & 511) << 23 | s[1] << 6 | s[2] >> 11; w[3] = (w[3] & 0x1FFFFF) | (s[2] & 2047) << 21; for (k = 0; k < 4; k++) wr(u + i * 16 + k * 4, w[k]);
        }
        rewind(f); fwrite(b, 1, n, f); fclose(f); printf("%s: %d absolute values, %d perspective flags, %d face inputs corrected\n", v[a], abs_, pc, face);
    }
    return 0;
}
