#include "gfx.h"
#include "font.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stdio.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
float g_s = 1, g_ox, g_oy;
static int cx0, cy0, cx1, cy1;
int g_btn_player;

uint32_t g_mix(uint32_t a, uint32_t b, float t) {
    int k = (int)(t * 256); if (k < 0) k = 0; if (k > 256) k = 256;
    uint32_t r = 0; int i;
    for (i = 0; i < 32; i += 8) { int x = (a >> i) & 255, y = (b >> i) & 255; r |= (uint32_t)(x + (((y - x) * k) >> 8)) << i; }
    return r;
}
/* the canvas is a premultiplied overlay above the 3D picture: every channel, alpha included, moves towards the opaque source */
static inline uint32_t blend(uint32_t d, uint32_t s, int a) {   /* a 0..256 */
    uint32_t rb = d & 0xFF00FF, ag = (d >> 8) & 0xFF00FF; s |= 0xFF000000u;
    rb += (((s & 0xFF00FF) - rb) * a) >> 8; ag += ((((s >> 8) & 0xFF00FF) - ag) * a) >> 8;
    return (rb & 0xFF00FF) | ((ag & 0xFF00FF) << 8);
}
static void span(uint32_t *p, int n, uint32_t c, int a) {
    c |= 0xFF000000u;
    if (a >= 255) { while (n >= 4) { p[0] = c; p[1] = c; p[2] = c; p[3] = c; p += 4; n -= 4; } while (n-- > 0) *p++ = c; }
    else if (a > 0) { while (n-- > 0) { *p = blend(*p, c, a); p++; } }
}
void g_begin(void) {
    float sx = fb_w / 1280.f, sy = fb_h / 720.f; g_s = sx < sy ? sx : sy;
    g_ox = (fb_w - 1280 * g_s) * .5f; g_oy = (fb_h - 720 * g_s) * .5f;
    cx0 = cy0 = 0; cx1 = fb_w; cy1 = fb_h;
}
void g_viewport(float x, float y, float w, float h) {
    cx0 = (int)(x * g_s + g_ox + .5f); cy0 = (int)(y * g_s + g_oy + .5f);
    cx1 = (int)((x + w) * g_s + g_ox + .5f); cy1 = (int)((y + h) * g_s + g_oy + .5f);
    if (cx0 < 0) cx0 = 0; if (cy0 < 0) cy0 = 0; if (cx1 > fb_w) cx1 = fb_w; if (cy1 > fb_h) cy1 = fb_h;
}
void g_viewport_px(int *x0, int *y0, int *x1, int *y1) { *x0 = cx0; *y0 = cy0; *x1 = cx1; *y1 = cy1; }

/* ---- scanline AA fill: 4 sub-scanlines, 1/256 horizontal coverage, even-odd ---- */
#define MAXV 720
#define SUB 4
typedef struct { int x, d; } Ev;
static float vx[MAXV + 1], vy[MAXV + 1];
static struct { int y0, y1; float x, dx, fy; } ed[MAXV];
static void fill(int n, uint32_t color, int grad, float gy0, uint32_t c0, float gy1, uint32_t c1) {
    int i, ne = 0, ymin = 1 << 30, ymax = -(1 << 30);
    for (i = 0; i < n; i++) {
        int j = i + 1 == n ? 0 : i + 1; float ax = vx[i], ay = vy[i] * SUB, bx = vx[j], by = vy[j] * SUB; int y0, y1;
        if (ay > by) { float t = ax; ax = bx; bx = t; t = ay; ay = by; by = t; }
        if (by <= cy0 * SUB || ay >= cy1 * SUB) continue;
        y0 = (int)ceilf(ay - .5f); y1 = (int)ceilf(by - .5f);
        if (y0 >= y1) continue;
        ed[ne].dx = (bx - ax) / (by - ay); ed[ne].fy = y0 + .5f - ay; ed[ne].x = ax + ed[ne].dx * ed[ne].fy; ed[ne].y0 = y0;
        if (y0 < cy0 * SUB) { ed[ne].x += ed[ne].dx * (cy0 * SUB - y0); y0 = cy0 * SUB; ed[ne].y0 = y0; }
        if (y1 > cy1 * SUB) y1 = cy1 * SUB;
        ed[ne].y1 = y1; if (y0 >= y1) continue;
        if (y0 < ymin) ymin = y0;
        if (y1 > ymax) ymax = y1;
        ne++;
    }
    if (!ne) return;
    for (int y = ymin / SUB; y <= (ymax - 1) / SUB; y++) {
        static Ev ev[1024]; int nev = 0, s;
        for (s = 0; s < SUB; s++) {
            int sy = y * SUB + s; float xs[128]; int nx = 0, k;
            for (i = 0; i < ne; i++) if (sy >= ed[i].y0 && sy < ed[i].y1 && nx < 128) {
                float x = ed[i].x; ed[i].x += ed[i].dx;
                for (k = nx++; k > 0 && xs[k - 1] > x; k--) xs[k] = xs[k - 1];
                xs[k] = x;
            }
            for (k = 0; k + 1 < nx && nev < 1000; k += 2) {
                float a = xs[k], b = xs[k + 1]; int fa, fb_, pa, pb;
                if (a < cx0) a = cx0; if (b > cx1) b = cx1; if (a >= b) continue;
                fa = (int)(a * 256); fb_ = (int)(b * 256); pa = fa >> 8; pb = fb_ >> 8; fa &= 255; fb_ &= 255;
                /* derivative of coverage */
                ev[nev].x = pa; ev[nev++].d = 256 - fa; ev[nev].x = pa + 1; ev[nev++].d = fa;
                ev[nev].x = pb; ev[nev++].d = -(256 - fb_); ev[nev].x = pb + 1; ev[nev++].d = -fb_;
            }
        }
        if (!nev) continue;
        for (i = 1; i < nev; i++) { Ev e = ev[i]; int k = i; while (k > 0 && ev[k - 1].x > e.x) { ev[k] = ev[k - 1]; k--; } ev[k] = e; }
        uint32_t c = color; int al;
        if (grad) { float t = (y + .5f - gy0) / (gy1 - gy0); c = g_mix(c0, c1, t < 0 ? 0 : t > 1 ? 1 : t); }
        al = (int)(c >> 24); al += al >> 7; c &= 0xFFFFFF;
        uint32_t *row = fb + y * fb_stride; int cov = 0;
        for (i = 0; i < nev;) {
            int x = ev[i].x, nxx, a;
            while (i < nev && ev[i].x == x) cov += ev[i++].d;
            if (i >= nev) break;
            nxx = ev[i].x; if (nxx > cx1) nxx = cx1;
            if (cov > 0 && nxx > x) { a = (cov * al) >> 10; span(row + x, nxx - x, c, a); }
        }
    }
}
static int xf(const float *xy, int n) {
    int i; if (n > MAXV) n = MAXV;
    for (i = 0; i < n; i++) { vx[i] = xy[i * 2] * g_s + g_ox; vy[i] = xy[i * 2 + 1] * g_s + g_oy; }
    return n;
}
void g_poly(const float *xy, int n, uint32_t c) { n = xf(xy, n); fill(n, c, 0, 0, 0, 0, 0); }
void g_poly_grad(const float *xy, int n, float y0, uint32_t c0, float y1, uint32_t c1) {
    n = xf(xy, n); fill(n, 0, 1, y0 * g_s + g_oy, c0, y1 * g_s + g_oy, c1);
}
void g_rect(float x, float y, float w, float h, uint32_t c) { float p[8] = {x, y, x + w, y, x + w, y + h, x, y + h}; g_poly(p, 4, c); }
void g_vgrad(float x, float y, float w, float h, uint32_t c0, uint32_t c1) { float p[8] = {x, y, x + w, y, x + w, y + h, x, y + h}; g_poly_grad(p, 4, y, c0, y + h, c1); }
void g_tri(float a, float b, float c, float d, float e, float f, uint32_t col) { float p[6] = {a, b, c, d, e, f}; g_poly(p, 3, col); }
void g_rrect(float x, float y, float w, float h, float r, uint32_t c) {
    float p[64]; int n = 0, k, i; if (r > w / 2) r = w / 2; if (r > h / 2) r = h / 2;
    static const float sx[4] = {1, 0, 0, 1}, sy[4] = {1, 1, 0, 0};
    for (k = 0; k < 4; k++) for (i = 0; i <= 6; i++) {
        float a = (float)M_PI / 2 * (k + i / 6.f), px = x + r + sx[k] * (w - 2 * r), py = y + r + sy[k] * (h - 2 * r);
        p[n++] = px + cosf(a) * r; p[n++] = py + sinf(a) * r;
    }
    g_poly(p, n / 2, c);
}
void g_ellipse(float x, float y, float rx, float ry, float rot, uint32_t c) {
    float m = (rx > ry ? rx : ry) * g_s; int n = m < 4 ? 10 : m < 14 ? 18 : m < 60 ? 32 : 56, i; float p[112], cr = cosf(rot), sr = sinf(rot);
    if (m < .3f) return;
    for (i = 0; i < n; i++) { float a = 2 * (float)M_PI * i / n, u = cosf(a) * rx, v = sinf(a) * ry; p[i * 2] = x + u * cr - v * sr; p[i * 2 + 1] = y + u * sr + v * cr; }
    g_poly(p, n, c);
}
void g_circle(float x, float y, float r, uint32_t c) { g_ellipse(x, y, r, r, 0, c); }
void g_arc(float x, float y, float r, float w, float a0, float a1, uint32_t c) {
    float p[260]; int n = 2 + (int)(fabsf(a1 - a0) * 9), i; if (n > 64) n = 64;
    for (i = 0; i < n; i++) {
        float a = a0 + (a1 - a0) * i / (n - 1), cs = cosf(a), sn = sinf(a); int j = 2 * n - 1 - i;
        p[i * 2] = x + cs * (r + w / 2); p[i * 2 + 1] = y + sn * (r + w / 2); p[j * 2] = x + cs * (r - w / 2); p[j * 2 + 1] = y + sn * (r - w / 2);
    }
    g_poly(p, 2 * n, c);
}
void g_ring(float x, float y, float r, float w, uint32_t c) { g_arc(x, y, r, w, 0, (float)M_PI, c); g_arc(x, y, r, w, (float)M_PI, 2 * (float)M_PI, c); }
void g_line(float x0, float y0, float x1, float y1, float w, uint32_t c) {
    float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy); if (l < 1e-4f) return;
    dx *= w * .5f / l; dy *= w * .5f / l;
    float p[8] = {x0 - dy, y0 + dx, x1 - dy, y1 + dx, x1 + dy, y1 - dx, x0 + dy, y0 - dx}; g_poly(p, 4, c);
}

/* ---------------- text ---------------- */
typedef struct { short g; short btn; float x, y; } PG;     /* positioned glyph; g<0 => button; y: down, in font pixels */
#define MAXG 512
static PG pg[MAXG]; static int npg;
static int glyph_find(int cp, int form) {
    int lo = 0, hi = font_n - 1;
    while (lo <= hi) { int m = (lo + hi) / 2, k = font_glyphs[m].cp - cp; if (!k) k = font_glyphs[m].form - form; if (!k) return m; if (k < 0) lo = m + 1; else hi = m - 1; }
    return -1;
}
static int joins(int cp) {       /* 0 none, 1 right-joining only, 2 dual */
    if (cp >= 0xE000 && cp <= 0xE003) return 1;
    if (glyph_find(cp, 2) >= 0) return 2;
    if (glyph_find(cp, 3) >= 0) return 1;
    return cp == 0x640 ? 2 : 0;
}
static const char *utf8(const char *s, int *cp) {
    const unsigned char *u = (const unsigned char *)s; int c = *u++;
    if (c >= 0xE0) { c = (c & 15) << 12 | (u[0] & 63) << 6 | (u[1] & 63); u += 2; } else if (c >= 0xC0) { c = (c & 31) << 6 | (u[0] & 63); u++; }
    *cp = c; return (const char *)u;
}
static int is_latin(int c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }
static int is_digit(int c) { return (c >= '0' && c <= '9') || (c >= 0x660 && c <= 0x669); }
/* logical utf-8 -> visually ordered glyph run, returns width at size 1 */
static float layout(const char *s) {
    static int cp[MAXG], fm[MAXG], vis[MAXG], mk[MAXG]; int n = 0, i, j, rtl = 0, latin = 0; float x = 0;
    while (*s && n < MAXG / 2) {
        int c; s = utf8(s, &c); if (c >= 0x64B && c <= 0x652) { if (n && c >= 0x651) mk[n - 1] = c; continue; }
        if (c == 0x644 && *s) {      /* lam-alef */
            int d, lig = 0; const char *t = utf8(s, &d);
            if (d == 0x627) lig = 0xE000; else if (d == 0x623) lig = 0xE001; else if (d == 0x625) lig = 0xE002; else if (d == 0x622) lig = 0xE003;
            if (lig) { c = lig; s = t; }
        }
        if (c >= 0x600) rtl = 1; if (is_latin(c)) latin = 1;
        mk[n] = 0; cp[n++] = c;
    }
    if (!latin) rtl = 1;
    for (i = 0; i < n; i++) if (is_digit(cp[i]) && cp[i] < 128 && !(i && is_latin(cp[i - 1])) && !latin) cp[i] += 0x660 - '0';
    for (i = 0; i < n; i++) {
        int J = joins(cp[i]), pr = i > 0 && joins(cp[i - 1]) == 2 && J, nx = i + 1 < n && J == 2 && joins(cp[i + 1]);
        fm[i] = pr ? (nx ? 2 : 3) : (nx ? 1 : 0); if (cp[i] == 0x640) fm[i] = 0;
    }
    if (!rtl) for (i = 0; i < n; i++) vis[i] = i;
    else for (i = n - 1, j = 0; i >= 0;) {           /* reverse, keeping LTR runs */
        if (is_latin(cp[i]) || is_digit(cp[i])) {
            int a = i;
            while (a > 0 && (is_latin(cp[a - 1]) || is_digit(cp[a - 1]) || (a > 1 && strchr(".,:/ -", cp[a - 1] < 128 ? cp[a - 1] : 1) && cp[a-1] && (is_digit(cp[a - 2]) || (is_latin(cp[a - 2]) && is_latin(cp[a]))) && !(cp[a-1]==' ' && is_digit(cp[a-2]))))) a--;
            for (int k = a; k <= i; k++) vis[j++] = k;
            i = a - 1;
        } else {
            if (rtl) { int c = cp[i]; cp[i] = c == '(' ? ')' : c == ')' ? '(' : c == 0xAB ? 0xBB : c == 0xBB ? 0xAB : c; }
            vis[j++] = i--;
        }
    }
    npg = 0;
    for (i = 0; i < n; i++) {
        int c = cp[vis[i]];
        if (c >= 1 && c <= B_COUNT) {
            const char *l = plat_button_label(g_btn_player, c - 1); float w = 1.15f;
            if (l && strlen(l) > 1) w = .55f + .42f * strlen(l);
            pg[npg].g = -1; pg[npg].btn = c - 1; pg[npg].y = 0; pg[npg++].x = x + w * .5f; x += w + .08f; continue;
        }
        int g = glyph_find(c, fm[vis[i]]); if (g < 0) g = glyph_find(c, 0); if (g < 0) g = glyph_find('?', 0);
        pg[npg].g = g; pg[npg].y = 0; pg[npg++].x = x;
        if (mk[vis[i]]) { int k = glyph_find(mk[vis[i]], 0); if (k >= 0) {      /* shadda or sukun: over the middle of its letter, clear of it */
            const FontGlyph *b = &font_glyphs[g], *q = &font_glyphs[k]; float top = b->oy + font_spread, low = -.42f * font_em; if (top > low) top = low;
            pg[npg].g = k; pg[npg].y = top - .05f * font_em - (q->oy + q->h - font_spread); pg[npg++].x = x + (b->ox + b->w * .5f - q->ox - q->w * .5f) / font_em; } }
        x += font_glyphs[g].adv / font_em;
    }
    return x;
}
static void draw_glyphs(uint8_t *mask, int mw, int mh, float px, float py, float sc, uint32_t c, float grow) {
    int i, X0 = mask ? 0 : cx0, Y0 = mask ? 0 : cy0, X1 = mask ? mw : cx1, Y1 = mask ? mh : cy1;
    float inv = 1 / sc, gain = sc * font_spread / 127.f * 256.f;     /* sdf units -> px coverage *256 */
    int al = (int)(c >> 24); al += al >> 7; c &= 0xFFFFFF; if (gain < 1.2f) gain = 1.2f;
    int ig = (int)(gain * 16), bias = (int)(grow * 256 + 128);
    for (i = 0; i < npg; i++) if (pg[i].g >= 0) {
        const FontGlyph *g = &font_glyphs[pg[i].g]; if (!g->w) continue;
        float gx = px + pg[i].x * font_em * sc + g->ox * sc, gy = py + (g->oy + pg[i].y) * sc;
        int x0 = (int)floorf(gx), y0 = (int)floorf(gy), x1 = (int)ceilf(gx + g->w * sc), y1 = (int)ceilf(gy + g->h * sc), x, y;
        if (x0 < X0) x0 = X0; if (y0 < Y0) y0 = Y0; if (x1 > X1) x1 = X1; if (y1 > Y1) y1 = Y1;
        if (x0 >= x1 || y0 >= y1) continue;
        int du = (int)(inv * 65536), u0 = (int)(((x0 + .5f - gx) * inv - .5f) * 65536), v = (int)(((y0 + .5f - gy) * inv - .5f) * 65536);
        for (y = y0; y < y1; y++, v += du) {
            int vi = v >> 16, vf = (v >> 8) & 255, u = u0; if (vi < 0) { vi = 0; vf = 0; } if (vi >= g->h - 1) { vi = g->h - 2; vf = 255; }
            const uint8_t *a = font_atlas + (g->y + vi) * font_aw + g->x, *b = a + font_aw; uint32_t *d = mask ? 0 : fb + y * fb_stride; uint8_t *m = mask ? mask + y * mw : 0;
            for (x = x0; x < x1; x++, u += du) {
                int ui = u >> 16, uf = (u >> 8) & 255; if (ui < 0) { ui = 0; uf = 0; } if (ui >= g->w - 1) { ui = g->w - 2; uf = 255; }
                int t = a[ui] * (256 - uf) + a[ui + 1] * uf, q = b[ui] * (256 - uf) + b[ui + 1] * uf, s = (t * (256 - vf) + q * vf) >> 12;   /* *16 */
                int cov = (((s - 2048) * ig) >> 8) + bias;
                if (cov <= 0) continue; if (cov > 256) cov = 256;
                if (mask) { int z = cov > 255 ? 255 : cov; if (z > m[x]) m[x] = z; } else { cov = (cov * al) >> 8; d[x] = blend(d[x], c, cov >= 255 ? 256 : cov); }
            }
        }
    }
}
void g_button(float x, float y, float size, int b) {
    const char *l = plat_button_label(g_btn_player, b); float r = size * .56f;
    if (l) {
        PG sv[MAXG]; int n = npg; memcpy(sv, pg, sizeof(PG) * n);
        float w = strlen(l) > 1 ? size * (.5f + .42f * strlen(l)) : size * 1.05f;
        g_rrect(x - w / 2, y - size * .52f, w, size * 1.08f, size * .2f, RGB(20, 24, 32)); g_rrect(x - w / 2 + size * .05f, y - size * .48f, w - size * .1f, size * .92f, size * .17f, RGB(240, 240, 235));
        if (*l < 3) { float q = size * .24f * (*l == 1 ? -1 : 1); g_tri(x, y + q, x + size * .26f, y - q * .8f, x - size * .26f, y - q * .8f, RGB(25, 30, 40)); } else
        g_text(x, y - size * .02f, size * .74f, RGB(25, 30, 40), A_CENTER, l);
        memcpy(pg, sv, sizeof(PG) * n); npg = n; return;
    }
    g_circle(x, y, r, RGB(20, 24, 32)); g_circle(x, y, r * .88f, RGB(52, 58, 72)); r *= .5f; float w = size * .1f;
    switch (b) {
    case B_X: g_line(x - r, y - r, x + r, y + r, w, RGB(150, 190, 255)); g_line(x - r, y + r, x + r, y - r, w, RGB(150, 190, 255)); break;
    case B_O: g_ring(x, y, r * 1.1f, w, RGB(255, 130, 120)); break;
    case B_SQ: g_line(x - r, y - r, x + r, y - r, w, RGB(255, 170, 220)); g_line(x - r, y + r, x + r, y + r, w, RGB(255, 170, 220)); g_line(x - r, y - r - w / 2, x - r, y + r + w / 2, w, RGB(255, 170, 220)); g_line(x + r, y - r - w / 2, x + r, y + r + w / 2, w, RGB(255, 170, 220)); break;
    case B_TR: g_line(x, y - r * 1.2f, x + r * 1.15f, y + r * .8f, w, RGB(120, 230, 180)); g_line(x, y - r * 1.2f, x - r * 1.15f, y + r * .8f, w, RGB(120, 230, 180)); g_line(x - r * 1.2f, y + r * .8f, x + r * 1.2f, y + r * .8f, w, RGB(120, 230, 180)); break;
    case B_UP: g_tri(x, y - r, x + r, y + r * .7f, x - r, y + r * .7f, RGB(240, 240, 240)); break;
    case B_DOWN: g_tri(x, y + r, x + r, y - r * .7f, x - r, y - r * .7f, RGB(240, 240, 240)); break;
    case B_LEFT: g_tri(x - r, y, x + r * .7f, y - r, x + r * .7f, y + r, RGB(240, 240, 240)); break;
    case B_RIGHT: g_tri(x + r, y, x - r * .7f, y - r, x - r * .7f, y + r, RGB(240, 240, 240)); break;
    }
}
float g_textw(const char *s, float size) { return layout(s) * size; }
static void text(float x, float y, float size, uint32_t c, uint32_t oc, int align, const char *s) {
    float w = layout(s) * size, sc = size * g_s / font_em; int i;
    if (align == A_CENTER) x -= w * .5f; else if (align == A_RIGHT) x -= w;
    float px = x * g_s + g_ox, py = (y + size * .24f) * g_s + g_oy;
    if (oc) { float gr = size * .075f * g_s; if (gr > font_spread * sc * .85f) gr = font_spread * sc * .85f; draw_glyphs(0, 0, 0, px, py, sc, oc, gr); draw_glyphs(0, 0, 0, px, py + size * .05f * g_s, sc, oc, gr); }
    int al = (int)(c >> 24), mw = (int)(w * g_s + 2 * size * g_s) + 4, mh = (int)(size * g_s * 2.2f) + 4; static uint8_t *soft; static int softn;
    if (al < 255 && !oc && mw * mh > softn) { uint8_t *q = realloc(soft, mw * mh); if (q) soft = q, softn = mw * mh; }
    if (al < 255 && !oc && mw * mh <= softn) {      /* see-through: the whole word first, then its colour, or the joints of the letters show twice */
        int ox = (int)floorf(px - size * g_s), oy = (int)floorf(py - size * g_s * 1.5f), X, Y; al += al >> 7; memset(soft, 0, mw * mh); draw_glyphs(soft, mw, mh, px - ox, py - oy, sc, 0xFFFFFFFF, 0);
        for (Y = 0; Y < mh; Y++) if (Y + oy >= cy0 && Y + oy < cy1) { uint32_t *d = fb + (Y + oy) * fb_stride; const uint8_t *m = soft + Y * mw; for (X = 0; X < mw; X++) if (m[X] && X + ox >= cx0 && X + ox < cx1) { int k = m[X] * al >> 8; d[X + ox] = blend(d[X + ox], c & 0xFFFFFF, k); } }
    } else draw_glyphs(0, 0, 0, px, py, sc, c, 0);
    for (i = 0; i < npg; i++) if (pg[i].g < 0) g_button(x + pg[i].x * size, y, size, pg[i].btn);
}
void g_text(float x, float y, float size, uint32_t c, int al, const char *s) { text(x, y, size, c, 0, al, s); }
void g_texto(float x, float y, float size, uint32_t c, uint32_t oc, int al, const char *s) { text(x, y, size, c, oc, al, s); }
void g_textf(float x, float y, float size, uint32_t c, int al, const char *fmt, ...) { char b[512]; va_list v; va_start(v, fmt); vsnprintf(b, sizeof b, fmt, v); va_end(v); text(x, y, size, c, 0, al, b); }
int g_text_wrap(float x, float y, float size, float maxw, uint32_t c, int al, const char *s) {
    char line[512] = "", t[512]; int lines = 0;
    while (*s) {
        const char *e = s; while (*e && *e != ' ' && *e != '\n') e++;
        snprintf(t, sizeof t, "%s%s%.*s", line, line[0] ? " " : "", (int)(e - s), s);
        if (line[0] && layout(t) * size > maxw) { if (c >> 24) g_text(x, y + lines * size * 1.25f, size, c, al, line); lines++; snprintf(line, sizeof line, "%.*s", (int)(e - s), s); }
        else memcpy(line, t, sizeof line);
        if (*e == '\n') { if (c >> 24) g_text(x, y + lines * size * 1.25f, size, c, al, line); lines++; line[0] = 0; }
        s = *e ? e + 1 : e;
    }
    if (line[0]) { if (c >> 24) g_text(x, y + lines * size * 1.25f, size, c, al, line); lines++; }
    return lines;
}
void g_text_mask(uint8_t *dst, int w, int h, const char *s) {
    float tw = layout(s) * font_em, sc = (float)h * .82f / font_em; if (tw * sc > w * .92f) sc = w * .92f / tw;
    memset(dst, 0, w * h); draw_glyphs(dst, w, h, (w - tw * sc) * .5f, h * .5f + font_em * sc * .24f, sc, 0xFFFFFFFF, 0);
}
/* ---- pictures ---- */
#include <stdio.h>
extern const char *plat_asset(const char *file);
void g_clear(float x, float y, float w, float h) { int a = (int)(x * g_s + g_ox + .5f), b = (int)(y * g_s + g_oy + .5f), c = (int)((x + w) * g_s + g_ox + .5f), d = (int)((y + h) * g_s + g_oy + .5f); if (a < cx0) a = cx0; if (b < cy0) b = cy0; if (c > cx1) c = cx1; if (d > cy1) d = cy1; for (; b < d; b++) if (c > a) memset(fb + b * fb_stride + a, 0, (c - a) * 4); }
Img *g_img(const char *name) {
    static struct { char n[24]; Img m; } t[24]; static int nt; int i, n; char f[48]; uint8_t h[12], *b; FILE *fp;
    for (i = 0; i < nt; i++) if (!strcmp(t[i].n, name)) return &t[i].m;
    if (nt >= 24) return &t[0].m; snprintf(t[nt].n, 24, "%s", name); snprintf(f, sizeof f, "%s.img", name); fp = fopen(plat_asset(f), "rb"); if (!fp) return &t[nt++].m;
    if (fread(h, 1, 12, fp) == 12 && !memcmp(h, "IMG1", 4)) { Img *m = &t[nt].m; m->w = h[4] | h[5] << 8; m->h = h[8] | h[9] << 8; n = m->w * m->h; b = malloc(n * 4); m->px = malloc(n * 4); if ((int)fread(b, 4, n, fp) == n) for (i = 0; i < n; i++) m->px[i] = b[i * 4] | b[i * 4 + 1] << 8 | b[i * 4 + 2] << 16 | (uint32_t)b[i * 4 + 3] << 24; free(b); }
    fclose(fp); return &t[nt++].m;
}
void g_image(const Img *m, float x, float y, float w, float h, float r, int al) {
    float px = x * g_s + g_ox, py = y * g_s + g_oy, pw = w * g_s, ph = h * g_s, R = r * g_s; int X, Y, x0 = (int)floorf(px), y0 = (int)floorf(py), x1 = (int)ceilf(px + pw), y1 = (int)ceilf(py + ph); if (!m || !m->px) return;
    if (x0 < cx0) x0 = cx0; if (y0 < cy0) y0 = cy0; if (x1 > cx1) x1 = cx1; if (y1 > cy1) y1 = cy1;
    for (Y = y0; Y < y1; Y++) {
        float v = (Y + .5f - py) / ph * m->h - .5f; int iv, fv; uint32_t *d = fb + Y * fb_stride; if (v < 0) v = 0; if (v > m->h - 1.001f) v = m->h - 1.001f; iv = (int)v; fv = (int)((v - iv) * 256);
        for (X = x0; X < x1; X++) {
            float u = (X + .5f - px) / pw * m->w - .5f, cov = 1; int iu, fu, k, a; const uint32_t *p; uint32_t c = 0; if (u < 0) u = 0; if (u > m->w - 1.001f) u = m->w - 1.001f; iu = (int)u; fu = (int)((u - iu) * 256); p = m->px + iv * m->w + iu;
            if (R > 0) { float qx = fabsf(X + .5f - px - pw / 2) - (pw / 2 - R), qy = fabsf(Y + .5f - py - ph / 2) - (ph / 2 - R); if (qx > 0 && qy > 0) cov = R - sqrtf(qx * qx + qy * qy) + .5f; else cov = R - (qx > qy ? qx : qy) + .5f; if (cov <= 0) continue; if (cov > 1) cov = 1; }
            for (k = 0; k < 32; k += 8) { int t = (p[0] >> k & 255) * (256 - fu) + (p[1] >> k & 255) * fu, b = (p[m->w] >> k & 255) * (256 - fu) + (p[m->w + 1] >> k & 255) * fu; c |= (uint32_t)((t * (256 - fv) + b * fv) >> 16) << k; }
            a = (int)((c >> 24) * al / 255 * cov * 257 / 256); if (a > 255) a = 256; d[X] = blend(d[X], c, a);
        }
    }
}
