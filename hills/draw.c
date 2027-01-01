/* The world of the hill game in 3D. The simulation is a side view (x, y); z is depth, towards the camera. */
#include "hills.h"
#include "../common/r3d.h"
typedef struct { const char *body, *wr, *wf; float mr, mf, zr, zf; const char *clip; float sx, sy, sz, sc; uint32_t paint; float lean; } Vis;   /* wheel model radii, half tracks (0: single wheel), seat */
static const Vis vis[NCARS] = {
    {"salam", "w_steel", "w_steel", .29f, .29f, .67f, .67f, "drive", -.2f, .41f, .37f, .9f, 0xFF10545C, .04f},
    {"ahmad", "w_alloy", "w_alloy", .33f, .33f, .72f, .72f, "drive", -.24f, .42f, .38f, .92f, 0xFF98501A, .04f},
    {"wanit", "w_steel", "w_steel", .29f, .29f, .74f, .74f, "drive", -.04f, .65f, .40f, .95f, 0xFFC9C5B6},
    {"stuta", "w_plain", "w_plain", .33f, .33f, .62f, 0, "ride", .185f, .86f, 0, .96f, 0xFF1E4468},
    {"buggy", "w_buggy", "w_buggy", .51f, .51f, .80f, .80f, "drive", -.24f, .50f, .28f, .95f, 0xFF5B5A34},
    {"minibus", "w_van", "w_van", .34f, .34f, .72f, .72f, "high", .83f, .79f, .42f, .95f, 0xFFC9C7BF},
    {"tractor", "w_tractor", "w_tracf", .72f, .40f, .70f, .62f, "high", -.62f, 1.02f, 0, .96f, 0xFF6E2A1C},
    {"dirt", "w_dirt", "w_dirt", .35f, .35f, 0, 0, "ride", -.19f, .86f, 0, .98f, 0xFF2C5A3C},
    {"coupe", "w_sport", "w_sport", .33f, .33f, .79f, .78f, "drive", -.4f, .39f, .38f, .92f, 0xFF1B3147, .04f},
    {"super", "w_sport", "w_sport", .33f, .33f, .82f, .78f, "drive", -.08f, .23f, .36f, .9f, 0xFF7E8285, .18f},
};
/* ---- look of each stage ---- */
typedef struct { const char *m; int per; float z0, z1, s0, s1, sink; } Prop;      /* average number per chunk in tenths, depth range, scale */
typedef struct { const char *sky; float az, fog, fogh, expo, sat, bloom, wind, back, front, dust; uint32_t fogc; v3 sun, gnd, dustc; const char *base, *road; float uvb, uvr; uint32_t cbase; const char *tuft; int ntuft; float water; Prop p[9]; } Look;
static const Look look[NSTAGES] = {
    {"clear", 2.15f, .0020f, 24, 1.02f, .95f, .06f, .9f, 3.0f, .5f, .30f, 0xCFE0EE, {2.55f, 2.30f, 1.90f}, {.10f, .13f, .05f}, {.30f, .21f, .13f}, "grass", "trail", .30f, .26f, 0xD8F6C4, "tuft", 900, 0, {{"palm1", 14, -7, -34, .85f, 1.1f, .1f}, {"palm2", 9, -5.5f, -22, .85f, 1.1f, .1f}, {"palm3", 12, -14, -60, .85f, 1.15f, .1f}, {"citrus", 22, -6.5f, -30, .85f, 1.15f, .05f}, {"tree", 8, -9, -46, .8f, 1.1f, .1f}, {"palm_lo", 60, -58, -150, .9f, 1.3f, .1f}, {"fence", 6, -4.6f, -4.8f, 1, 1, .05f}, {"crate", 3, -4.4f, -5.2f, 1, 1.1f, 0}, {"rock1", 5, -5.2f, -12, .25f, .5f, .22f}}},
    {"clear", 2.30f, .0022f, 35, .68f, 1.0f, .05f, .5f, 9.0f, 1.0f, .45f, 0xCFD6DE, {2.50f, 2.20f, 1.75f}, {.40f, .33f, .23f}, {.46f, .33f, .19f}, "dune", "dustroad", .16f, .30f, 0xFFDEF0, "drytuft", 90, 0, {{"tent", 2, -10, -26, 1, 1, 0}, {"rock1", 8, -5, -40, .4f, 1.4f, .15f}, {"rock2", 5, -9, -70, .6f, 2.4f, .2f}, {"palm2", 2, -12, -40, .9f, 1.1f, .1f}, {"rock1", 5, 5, 10, .2f, .45f, .1f}, {"pole", 3, -6.4f, -6.6f, 1, 1, 0}, {"palm_lo", 3, -70, -150, .9f, 1.2f, .1f}}},
    {"snow", 2.05f, .0030f, 45, .62f, .92f, .06f, .5f, 20.0f, .8f, .10f, 0xD2E1F2, {2.45f, 2.30f, 2.10f}, {.75f, .78f, .82f}, {.42f, .44f, .47f}, "snow", "gravel", .105f, .42f, 0xF6FAFF, "drytuft", 40, 0, {{"pine_snow", 60, -6, -60, .7f, 1.35f, .1f}, {"rock_snow", 9, -5, -40, .5f, 2.0f, .15f}, {"pine_snow", 60, -60, -150, .9f, 1.5f, .1f}, {"rock_snow", 4, 5, 10, .25f, .5f, .1f}, {"fence", 4, -4.6f, -4.8f, 1, 1, .1f}, {"pole", 3, -7, -7.2f, 1, 1, 0}}},
    {"golden", 2.62f, .0036f, 9, 1.15f, 1.0f, .10f, .7f, .7f, .3f, .35f, 0xE0BE9E, {2.42f, 1.50f, .78f}, {.12f, .10f, .08f}, {.24f, .18f, .12f}, "mud", "marshroad", .26f, .28f, 0xE4DEC4, "tuft", 330, .95f, {{"reeds", 120, -5.2f, -26, .8f, 1.25f, .1f}, {"reedhouse", 3, -13, -24, 1, 1.1f, .1f}, {"boat", 7, -8, -30, 1, 1, 0}, {"palm1", 4, -12, -50, .9f, 1.1f, .1f}, {"palm_lo", 22, -70, -150, .9f, 1.2f, .1f}, {"reeds", 60, -26, -70, 1, 1.5f, .1f}, {"reeds", 10, 5.5f, 10, .55f, .8f, .2f}}},
    {"pink", 2.45f, .0050f, 14, 1.42f, 1.0f, .12f, .4f, 0, 0, 0, 0xB2B8EE, {1.62f, 1.06f, .84f}, {.24f, .18f, .26f}, {.5f, .5f, .5f}, "white", "white", .10f, .24f, 0xF8DEE6, 0, 0, 0, {{"cloudlet", 34, -8, -40, 1.0f, 3.0f, 1.0f}, {"cloudlet", 26, -40, -150, 3, 8, 3}, {"lantern", 24, -4.4f, -9, .9f, 1.5f, -2.4f}, {"cloudlet", 10, 6, 12, .6f, 1.3f, .8f}, {"cloudlet", 90, -4.0f, -5.4f, .35f, .70f, -2.4f}, {"cloudlet", 80, 4.4f, 6.0f, .30f, .55f, -2.6f}}},
};
#define CL 32.f            /* chunk length */
#define CN 64              /* cells along a chunk (= STEP) */
#define RW 3.0f            /* half width of the flat road */
static const float zr[] = {30, 19, 12, 8.4f, 6.2f, 4.8f, 3.9f, 3.0f, 2.3f, 1.6f, 1.05f, .5f, 0, -.5f, -1.05f, -1.6f, -2.3f, -3.0f, -3.9f, -4.8f, -6.2f, -8.4f, -12, -17, -24, -34, -48, -68, -96, -135, -190};
#define NZ ((int)(sizeof zr / sizeof *zr))
typedef struct { int id, st, used; Mesh g, t, w; int has_t, has_w; } Chunk;
#define NCH 40
static Chunk chunks[NCH]; static int clock_; static Mtl *mg[NSTAGES], *mwater, *mpuff; static Mesh parts_mesh;
static float s01(float x) { return x <= 0 ? 0 : x >= 1 ? 1 : x * x * (3 - 2 * x); }
static float n2(float x, float z) { int i = (int)floorf(x), j = (int)floorf(z); float u = x - i, v = z - j, a, b; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v);
#define HV(a, b) ((hash2((a) * 7 + 3, (b) * 13 + 5) & 0xFFFF) / 32768.f - 1)
    a = HV(i, j) + (HV(i + 1, j) - HV(i, j)) * u; b = HV(i, j + 1) + (HV(i + 1, j + 1) - HV(i, j + 1)) * u; return a + (b - a) * v; }
static float smooth_h(float x, float w) { float s = 0; int i; for (i = -4; i <= 4; i++) s += terrain(x + i * w * .25f); return s / 9; }
static float bridge_at(float x) { float m; if (stage != 3 || x < 20) return 0; m = fmodf(x, 120); return s01((m - 70) / 4) * s01((96 - m) / 4); }
static float wl_[NH]; static int wl_st = -1;
static float water_y(float x) {
    if (wl_st != stage) { static float lo[NH]; int i, j; float s = 0; wl_st = stage; for (i = 0; i < NH; i++) { float m = 1e9f; for (j = i - 60; j <= i + 60; j++) if (j >= 30 && j < NH && H[j] < m) m = H[j]; lo[i] = m < 1e8f ? m : H[30]; } for (i = 0; i < NH; i++) { s = 0; for (j = i - 60; j <= i + 60; j++) s += lo[j < 0 ? 0 : j >= NH ? NH - 1 : j]; wl_[i] = s / 121 - .35f; } }
    { float t = x / STEP + 40; int i; if (t < 0) t = 0; if (t > NH - 2) t = NH - 2; i = (int)t; return wl_[i] + (wl_[i + 1] - wl_[i]) * (t - i); }
}
/* ground height away from the road; t0, ts: road height and its average, br: under a bridge */
static float ground_y(float x, float z, float t0, float ts, float br) {
    const Look *L = &look[stage]; float a = fabsf(z), k, y;
    if (br > 0) t0 = t0 + (water_y(x) - .9f - t0) * br;
    if (a <= RW) return t0 - (br > 0 ? 0 : a * a * .006f);
    if (stage == 4) { k = (a - RW) / 5; return t0 - .054f - k * k * 2.2f; }
    if (z > 0) { k = s01((z - RW) / 8); y = t0 + (ts - .9f - L->front - t0) * k; return y + n2(x * .35f, z * .35f) * .22f * k; }
    k = s01((a - RW) / 9); y = t0 + (ts + .15f - t0) * k + n2(x * .3f, z * .3f) * .20f * k;
    { float d = a - RW, g = s01(d / 60), h = n2(x * .021f + 5, z * .024f) * .6f + n2(x * .055f, z * .05f + 9) * .28f + n2(x * .13f, z * .12f) * .10f; y += L->back * g * (h + .42f) * (stage == 2 ? 1 + d / 110 : 1); if (stage == 1) y += fabsf(n2(x * .03f + 40, z * .045f)) * 4.5f * g; }
    if (L->water > 0) { float w = water_y(x), sh = s01((a - 4.6f) / 4), q = n2(x * .06f + 3, z * .07f); y = y + ((w - .45f + q * .75f) - y) * sh; }
    return y;
}
static float gy(float x, float z) { return ground_y(x, z, terrain(x), smooth_h(x, 8), bridge_at(x)); }
static float my(float x, float z) {      /* height of the drawn triangles */
    int i = (int)floorf(x / STEP), j = 0; float x0 = i * STEP, u = x / STEP - i, v, a, b, c, d; while (j < NZ - 2 && z < zr[j + 1]) j++; v = (zr[j] - z) / (zr[j] - zr[j + 1]);
    a = gy(x0, zr[j]); c = gy(x0 + STEP, zr[j + 1]); if (v <= u) { b = gy(x0 + STEP, zr[j]); return a + (b - a) * u + (c - b) * v; } d = gy(x0, zr[j + 1]); return a + (d - a) * v + (c - d) * u; }
static uint32_t cmul(uint32_t c, float k) { int r = (int)((c >> 16 & 255) * k), g = (int)((c >> 8 & 255) * k), b = (int)((c & 255) * k); if (r > 255) r = 255; if (g > 255) g = 255; if (b > 255) b = 255; return 0xFF000000u | r << 16 | g << 8 | b; }
static void build_chunk(Chunk *c) {
    static float h[CN + 3][NZ], t0[CN + 3], ts[CN + 3], br[CN + 3]; const Look *L = &look[stage]; MB b; int i, j; float x0 = c->id * CL;
    for (i = 0; i < CN + 3; i++) { float x = x0 + (i - 1) * STEP; t0[i] = terrain(x); ts[i] = smooth_h(x, 8); br[i] = bridge_at(x); for (j = 0; j < NZ; j++) h[i][j] = ground_y(x, zr[j], t0[i], ts[i], br[i]); }
    mb_init(&b, (CN + 1) * NZ, CN * (NZ - 1) * 6);
    for (i = 0; i <= CN; i++) for (j = 0; j < NZ; j++) {
        float x = x0 + i * STEP, z = zr[j], a = fabsf(z), dx = (h[i + 2][j] - h[i][j]) / (2 * STEP), dz = j == 0 ? (h[i + 1][1] - h[i + 1][0]) / (zr[1] - zr[0]) : j == NZ - 1 ? (h[i + 1][j] - h[i + 1][j - 1]) / (zr[j] - zr[j - 1]) : (h[i + 1][j + 1] - h[i + 1][j - 1]) / (zr[j + 1] - zr[j - 1]);
        float road = 1 - s01((a - 2.1f - n2(x * .7f, z > 0 ? 3 : 8) * .55f) / 1.5f), v = .90f + n2(x * .11f, z * .11f) * .09f + n2(x * .8f, z * .8f) * .04f, ao = 1; uint32_t col = L->cbase; int k;
        if (a > .75f && a < 1.2f && stage != 4) v *= .86f;                                   /* tyre tracks */
        if (L->water > 0) { float d = h[i + 1][j] - water_y(x); if (d < .35f) { float q = s01((.35f - d) / .5f); v *= 1 - .42f * q; road *= 1 - q; } }
        if (br[i + 1] > .3f) road = 0;
        if (stage == 2) { float s = sqrtf(dx * dx + dz * dz); if (s > .75f && a > 6) road = s01((s - .75f) / .9f) * .35f; }
        { int s; uint32_t o = 0; for (s = 0; s < 24; s += 8) { int q = (int)(col >> s & 255), w = stage == 0 ? 0xDC : 0xF4; o |= (uint32_t)(q + (w - q) * road) << s; } col = o; }       /* the tint of the grass stops at the road */
        k = mb_v(&b, V(x, h[i + 1][j], z), vnorm(V(-dx, 1, -dz)), x, z, cmul(col, v > 1 ? 1 : v), road); b.v[k].c[3] = (uint8_t)(ao * 255);
    }
    for (i = 0; i < CN; i++) for (j = 0; j < NZ - 1; j++) { int p = i * NZ + j, q = p + NZ; mb_tri(&b, p, q, q + 1); mb_tri(&b, p, q + 1, p + 1); }
    c->g = mb_mesh(&b); mb_free(&b); c->has_t = c->has_w = 0;
    if (L->tuft) {
        int n = L->ntuft, dry = !strcmp(L->tuft, "drytuft"); mb_init(&b, n * 8, n * 12);
        for (i = 0; i < n; i++) {
            uint32_t r = hash2(c->id * 911 + i, 77 + stage), r2 = hash2(i, c->id * 31 + stage); float x = x0 + (r & 0xFFF) / 4096.f * CL, q = (r >> 12 & 0xFFF) / 4096.f, z = r >> 24 & 1 ? 3.3f + q * q * 10 : -3.2f - q * q * 22, y, H, W, a = (r2 & 255) / 255.f * PI, g = .82f + (r2 >> 8 & 63) / 63.f * .2f; int k;
            float cl = n2(x * .34f + 7, z * .42f) * .65f + n2(x * 1.1f, z * 1.3f + 4) * .35f, grow; if (cl < -.06f + ((r2 >> 20 & 63) / 63.f - .5f) * .35f) continue; grow = s01((cl + .1f) / .7f);      /* plants stand in patches */
            if (bridge_at(x) > .2f) continue; y = my(x, z); if (L->water > 0 && y < water_y(x) - .05f) continue;
            H = (dry ? .30f : .26f) + (r2 >> 14 & 63) / 63.f * .30f; H *= .55f + .75f * grow; if (stage == 3) H *= 1.4f; if (z > 0 && z < 5) H *= .7f; W = H * .75f;
            for (k = 0; k < 2; k++) { float cx = cosf(a + k * 1.57f) * W, cz = sinf(a + k * 1.57f) * W; int p = mb_v(&b, V(x - cx, y - .04f, z - cz), V(0, 1, 0), 0, 1, cmul(0xFFFFFF, g * .72f), 0); mb_v(&b, V(x + cx, y - .04f, z + cz), V(0, 1, 0), 1, 1, cmul(0xFFFFFF, g * .72f), 0); mb_v(&b, V(x + cx, y + H, z + cz), V(0, 1, 0), 1, .06f, cmul(0xFFFFFF, g), .16f); mb_v(&b, V(x - cx, y + H, z - cz), V(0, 1, 0), 0, .06f, cmul(0xFFFFFF, g), .16f); mb_tri(&b, p, p + 1, p + 2); mb_tri(&b, p, p + 2, p + 3); }
        }
        if (b.ni) { c->t = mb_mesh(&b); c->has_t = 1; } mb_free(&b);
    }
    if (L->water > 0) { mb_init(&b, 2 * 9, 48); for (i = 0; i <= 8; i++) { float x = x0 + i * CL / 8, y = water_y(x); mb_v(&b, V(x, y, 34), V(0, 1, 0), 0, 0, 0xFF4A5A48, 0); mb_v(&b, V(x, y, -190), V(0, 1, 0), 0, 0, 0xFF4A5A48, 0); } for (i = 0; i < 8; i++) { int p = i * 2; mb_tri(&b, p, p + 2, p + 3); mb_tri(&b, p, p + 3, p + 1); } c->w = mb_mesh(&b); mb_free(&b); c->has_w = 1; }
}
static Chunk *chunk(int id) {
    int i, o = 0; for (i = 0; i < NCH; i++) if (chunks[i].used && chunks[i].id == id && chunks[i].st == stage) { chunks[i].used = clock_; return &chunks[i]; }
    for (i = 1; i < NCH; i++) if (chunks[i].used < chunks[o].used) o = i;
    if (chunks[o].used) { r_mesh_free(&chunks[o].g); if (chunks[o].has_t) r_mesh_free(&chunks[o].t); if (chunks[o].has_w) r_mesh_free(&chunks[o].w); }
    chunks[o].id = id; chunks[o].st = stage; chunks[o].used = clock_; build_chunk(&chunks[o]); return &chunks[o];
}
static void put(const char *m, float x, float y, float z, float ry, float s, uint32_t tint) { M4 a = m_mul(m_trans(x, y, z), m_mul(m_roty(ry), m_scale(s, s, s))); r_draw_model(r_model(m), &a, tint); }
static void props(int id, float cx) {
    const Look *L = &look[stage]; int k, i, nt = 0; float x0 = id * CL, tx[4], tz[4];
    for (k = 0; k < 9 && L->p[k].m; k++) {
        const Prop *p = &L->p[k]; int n = p->per / 10 + ((int)(hash2(id * 17 + k, 5) % 10) < p->per % 10); if (p->z1 > -50 && p->z0 > -45 && fabsf(x0 + CL / 2 - cx) > 95) continue;
        for (i = 0; i < n; i++) {
            uint32_t r = hash2(id * 131 + i * 7 + k * 1009, 40 + stage), r2 = hash2(i + k * 57, id * 3 + 11); float q = (r >> 12 & 0xFFF) / 4096.f, x = x0 + (r & 0xFFF) / 4096.f * CL, z = p->z0 + (p->z1 - p->z0) * q, s = p->s0 + (p->s1 - p->s0) * (r2 & 255) / 255.f, y, ry = (r2 >> 8 & 1023) / 1023.f * 6.283f;
            if (!strcmp(p->m, "fence") || !strcmp(p->m, "pole")) { ry = 0; x = x0 + (i + .5f) * CL / n; z = p->z0; } if (!strcmp(p->m, "tent")) ry = -.2f + q * .5f; if (!strcmp(p->m, "reedhouse") || !strcmp(p->m, "boat")) ry = (q - .5f) * 1.4f;
            if (x < -14 && z > -8) continue; if (bridge_at(x) > 0 && z > -8 && z < 8) continue;
            if (!strcmp(p->m, "tent") || !strcmp(p->m, "rock2") || !strcmp(p->m, "reedhouse")) { float hx = p->m[0] == 'r' && p->m[1] == 'o' ? s : 3.4f, hz = hx < 3 ? s : 2.1f, best = 1e9f, bx = x, c = cosf(ry), n_ = sinf(ry); int t, e; for (t = 0; t < 8; t++) { float X = x0 + fmodf(x - x0 + t * 4, CL), l = 1e9f, h = -1e9f; for (e = 0; e < 4; e++) { float ox = e & 1 ? hx : -hx, oz = e & 2 ? hz : -hz, q_ = my(X + ox * c + oz * n_, z - ox * n_ + oz * c); if (q_ < l) l = q_; if (q_ > h) h = q_; } if (h - l < best) best = h - l, bx = X; } if (best > 1.1f && hx > 3) continue; x = bx; y = my(x, z); if (hx < 3) y -= best * .5f; else if (p->m[0] == 't' && nt < 4) { tx[nt] = x; tz[nt++] = z; } } else
            y = my(x, z);
            if (!strcmp(p->m, "fence")) { M4 m = m_mul(m_trans(x, y, z), m_rotz(atanf((terrain(x + 1.5f) - terrain(x - 1.5f)) / 3))); r_draw_model(r_model(p->m), &m, ~0u); continue; }
            if (L->water > 0) { float w = water_y(x); if (!strcmp(p->m, "boat")) { if (y > w - .15f) continue; y = w - .12f; } else if (strcmp(p->m, "reeds") && y < w + .02f) continue; else if (!strcmp(p->m, "reeds") && y < w - 1.1f) continue; }
            if (p->m[0] != 't') { int t, hit = 0; for (t = 0; t < nt; t++) if (fabsf(x - tx[t]) < 5.5f && fabsf(z - tz[t]) < 4.5f) hit = 1; if (hit) continue; }      /* nothing grows through a tent */
            if (stage == 4) { y = strcmp(p->m, "lantern") ? terrain(x) - 1.0f - (z < 0 ? -z : z) * .16f : terrain(x) + .3f + sinf(r_env.time * .8f + x) * .18f; }
            put(p->m, x, y - p->sink * s, z, ry, s, ~0u);
        }
    }
    if (stage == 3) { float x; for (x = ceilf(x0 / 4) * 4; x < x0 + CL; x += 4) if (x > 20 && fmodf(x + 2, 120) >= 70 && fmodf(x + 2, 120) < 98) { float a = terrain(x), b = terrain(x + 4), sl = atan2f(b - a, 4), sc = sqrtf(16 + (b - a) * (b - a)) / 4; M4 k = m_scale(1, 1, 1.75f), m; (void)sl; (void)sc; k.m[1] = (b - a) / 4; m = m_mul(m_trans(x + 2, (a + b) * .5f, 0), k); r_draw_model(r_model("bridge"), &m, ~0u); } }
}
/* flocks beside the road and birds overhead; meshes from animaJS (MIT), see CREDITS.md */
typedef struct { const char *a, *b, *c; int n, chance; float z, spread, s; } Herd;
static const Herd herds[NSTAGES][3] = {
    {{"an_sheep", "an_sheep", "an_lamb", 8, 26, -9, 3.4f, 1}, {"an_hen", "an_rooster", "an_hen", 5, 22, -5.2f, 1.3f, 1}, {"an_donkey", "an_donkey", "an_goat", 2, 18, -6.6f, 1.6f, 1}},
    {{"an_goat", "an_billy", "an_goat", 6, 24, -9, 3.6f, 1}, {"an_sheep", "an_ram", "an_lamb", 9, 14, -16, 5, 1}, {"an_dog", "an_dog", "an_dog", 1, 10, -5.6f, 1, 1}},
    {{"an_billy", "an_goat", "an_goat", 4, 20, -8, 3, 1}, {0}, {0}},
    {{"an_buffalo", "an_buffalo", "an_buffalo", 4, 34, -8.5f, 3.2f, 1}, {"an_stork", "an_heron", "an_heron", 2, 40, -6.4f, 1.8f, 1}, {"an_heron", "an_stork", "an_heron", 1, 20, 6.0f, .8f, 1}},
    {{0}, {0}, {0}},
};
static void animals(int id, float cx) {
    int k, i; float x0 = id * CL; if (fabsf(x0 + CL / 2 - cx) > 80) return;
    for (k = 0; k < 3; k++) {
        const Herd *h = &herds[stage][k]; uint32_t r = hash2(id * 71 + k * 13, 900 + stage); float hx, face; if (!h->a || (int)(r % 100) >= h->chance || id < 0) continue; hx = x0 + 6 + (r >> 8 & 255) / 255.f * (CL - 12); face = (r >> 16 & 1) ? 0 : PI;
        for (i = 0; i < h->n; i++) {
            uint32_t q = hash2(id * 19 + i, k * 7 + 3); float a = i * 2.4f, d = h->spread * sqrtf((i + .4f) / h->n), x = hx + cosf(a) * d * 1.3f, z = h->z + sinf(a) * d * .8f, y, t = r_env.time * .4f + i * 1.7f; if (bridge_at(x) > 0) continue; if (h->z < 0 && z > -4.6f) z = -4.6f; if (h->z > 0 && z < 5.2f) z = 5.2f; y = my(x, z);
            if (look[stage].water > 0) { float w = water_y(x); if (y < w - .55f) y = w - .55f; if (h->a[3] != 'b' && y < w - .25f) y = w - .25f; }
            put(i % 5 == 4 ? h->c : i % 4 == 3 ? h->b : h->a, x, y - .01f, z, face + ((q & 255) / 255.f - .5f) * 2.2f + sinf(t) * .05f, h->s * (.92f + (q >> 8 & 63) / 400.f), ~0u);
        }
    }
    if (stage != 4 && id % 3 == 0) {       /* a wheeling flock */
        const char *b = stage == 3 ? "an_stork_fly" : "an_pigeon_fly"; int n = stage == 3 ? 5 : 11; float R = stage == 3 ? 9 : 6, hy = smooth_h(x0, 60) + (stage == 3 ? 13 : 9), w = stage == 3 ? .22f : .55f;
        for (i = 0; i < n; i++) { float a = -r_env.time * w + i * (stage == 3 ? 1.1f : .23f), rr = R * (1 + .22f * sinf(i * 2.1f)), x = x0 + 16 + cosf(a) * rr * 1.5f, z = -24 + sinf(a) * rr; M4 m = m_mul(m_trans(x, hy + sinf(i * 1.3f + a * 2) * .9f, z), m_mul(m_roty(-a + PI / 2 + PI), m_mul(m_rotx(.35f + sinf(r_env.time * (stage == 3 ? 2 : 9) + i) * (stage == 3 ? .05f : .25f)), m_scale(stage == 3 ? 1.1f : 1.25f, stage == 3 ? 1.1f : 1.25f, stage == 3 ? 1.1f : 1.25f)))); r_draw_model(r_model(b), &m, ~0u); }
    }
}
static float lane(int i) { return nplayers > 1 ? (i ? -1.35f : 1.35f) : 0; }
static void hero(int who, const char *clip, float t, int loop, const M4 *m, int hi) { r_draw_anim(r_anim(who ? (hi ? "ahmad" : "ahmad_lo") : (hi ? "salam" : "salam_lo")), clip, t, loop, m, ~0u); }
/* one car: body matrix, wheel centres in body space and wheel angles */
static void car3(int c, int who, const M4 *body, const float wx[2], const float wy[2], const float wa[2], float steer, int driver, int pass, int hi, float bobx, float boby) {
    const Vis *V_ = &vis[c]; int i, s; uint32_t pc = V_->paint; const CarDef *d = &cars[c]; r_draw_model(r_model(V_->body), body, pc);
    Occ3 *o = r_occ_add(0); if (o) { float x0 = 9, x1 = -9; for (i = 0; i < d->nh; i++) { float x = d->hull[i * 2] + d->cx; if (x < x0) x0 = x; if (x > x1) x1 = x; } o->inv = m_inv_rigid(m_mul(*body, m_trans((x0 + x1) / 2, 0, 0))); o->hl = (x1 - x0) / 2 * .97f; o->hw = V_->zr > .3f ? V_->zr + .06f : .16f; o->clear = .22f; o->top = d->heady + d->cy - .14f; }
    for (i = 0; i < 2; i++) for (s = -1; s <= 1; s += 2) { float z = i ? V_->zf : V_->zr, k = d->r[i] / (i ? V_->mf : V_->mr); M4 w; if (z == 0 && s < 0) continue; w = m_mul(*body, m_mul(m_trans(wx[i], wy[i], s * z), m_mul(m_rotz(wa[i]), m_mul(m_roty(s > 0 ? 0 : PI), m_scale(k, k, k))))); r_draw_model(r_model(i ? V_->wf : V_->wr), &w, ~0u); }
    for (i = 0; i < 2; i++) if (i ? pass : driver) { float z = V_->sz * (i ? 1 : -1); M4 m; if (i && V_->sz == 0) continue; m = m_mul(*body, m_mul(m_trans(V_->sx + bobx * .25f, V_->sy + boby * .2f, z), m_mul(m_rotz(V_->lean - bobx * .5f), m_scale(V_->sc, V_->sc, V_->sc)))); hero(i ? !who : who, i ? "sit" : V_->clip, steer, 0, &m, hi); }
}
static void draw_player(int i, int hi) {
    const Player *p = &P[i]; const CarDef *d = &cars[p->car]; float c = cosf(p->b.a), s = sinf(p->b.a), wx[2], wy[2], wa[2]; int k; M4 m = m_mul(m_trans(p->b.x, p->b.y, lane(i)), m_mul(m_rotz(p->b.a), m_trans(-d->cx, -d->cy, 0)));
    for (k = 0; k < 2; k++) { float dx = p->w[k].x - p->b.x, dy = p->w[k].y - p->b.y; wx[k] = dx * c + dy * s + d->cx; wy[k] = -dx * s + dy * c + d->cy; wa[k] = p->w[k].a; }
    car3(p->car, p->who, &m, wx, wy, wa, .5f + sinf(p->b.x * .13f) * .04f, 1, nplayers == 1, hi, p->headoff, p->headoy);
}
static void rest_pose(int c, float wx[2], float wy[2]) { const CarDef *d = &cars[c]; int k; for (k = 0; k < 2; k++) { wx[k] = d->wx[k] + d->cx; wy[k] = WY(d, k) + d->cy; } }
static uint32_t coin_col(int v) { return v >= 250 ? 0xFF8FE0FF : v >= 100 ? 0xFFFFB81E : v >= 50 ? 0xFFFFC62E : v >= 25 ? 0xFFF1F4F8 : 0xFFFFA93C; }
static void coin(float x, float y, float z, uint32_t col) { Model *q = r_model("coin"); int i; M4 m = m_mul(m_trans(x, y, z), m_mul(m_roty(r_env.time * 2.6f + x * .3f), m_scale(1.15f, 1.15f, 1.15f))); if (q) for (i = 0; i < q->nparts; i++) r_draw(&q->mesh, q->part[i].mtl, q->part[i].first, q->part[i].count, &m, col); }
static void draw_parts(v3 eye, v3 at) {
    static MB b; int i, n = 0; v3 f = vnorm(vsub(at, eye)), r = vnorm(vcross(f, V(0, 1, 0))), u = vcross(r, f); M4 id = m_ident(); if (!b.v) mb_init(&b, MAXP * 4, MAXP * 6); mb_reset(&b);
    for (i = 0; i < MAXP; i++) { const Part *q = &parts[i]; float k, s; v3 c; uint32_t col; int p; if (q->life <= 0) continue; k = q->t / q->life; s = q->kind ? q->r * .55f * (1 - k * .5f) : q->r * (1.2f + k * 3.8f); c = V(q->x, q->y + (q->kind ? 0 : k * .35f), (float)((i * 37 & 15) - 8) * .12f); col = (q->c & 0xFFFFFF) | (uint32_t)((q->kind ? 235 : 92) * (1 - k)) << 24;
        p = mb_v(&b, vadd(c, vadd(vmul(r, -s), vmul(u, -s))), V(0, 1, 0), 0, 1, col, 0); mb_v(&b, vadd(c, vadd(vmul(r, s), vmul(u, -s))), V(0, 1, 0), 1, 1, col, 0); mb_v(&b, vadd(c, vadd(vmul(r, s), vmul(u, s))), V(0, 1, 0), 1, 0, col, 0); mb_v(&b, vadd(c, vadd(vmul(r, -s), vmul(u, s))), V(0, 1, 0), 0, 0, col, 0); { int e; for (e = 0; e < 4; e++) b.v[p + e].c[3] = col >> 24; } mb_tri(&b, p, p + 1, p + 2); mb_tri(&b, p, p + 2, p + 3); n++; }
    if (!n) return; r_mesh_update(&parts_mesh, b.v, b.nv, b.i, b.ni); parts_mesh.cx = at.x; parts_mesh.cy = at.y; parts_mesh.cz = 0; parts_mesh.rad = 80; r_draw(&parts_mesh, mpuff, 0, b.ni, &id, ~0u);
}
static int cur_sky = -1;
static v3 lin(uint32_t c) { return V(powf((c >> 16 & 255) / 255.f, 2.2f), powf((c >> 8 & 255) / 255.f, 2.2f), powf((c & 255) / 255.f, 2.2f)); }
static void set_sky(int st) {
    const Look *L = &look[st]; if (cur_sky != st) { int k; cur_sky = st; for (k = 0; k < 9 && L->p[k].m; k++) r_model(L->p[k].m); for (k = 0; k < 3; k++) if (herds[st][k].a) { r_model(herds[st][k].a); r_model(herds[st][k].b); r_model(herds[st][k].c); }      /* at the start of a stage, not in the middle of a drive */
        r_sky_load(L->sky); r_sky_aim(L->az); r_sky_light(1, L->sun, L->gnd); r_env.fogcol = lin(L->fogc); }
    r_env.fog_density = L->fog; r_env.fog_height = L->fogh; r_env.exposure = L->expo; r_env.sat = L->sat; r_env.bloom = L->bloom; r_env.wind = L->wind; r_env.dust[0] = L->dustc.x; r_env.dust[1] = L->dustc.y; r_env.dust[2] = L->dustc.z; r_env.dust[3] = L->dust; r_env.shafts = .6f; r_env.clouds = st == 4 ? 0 : st == 3 ? .30f : .55f; r_env.soft = st == 4 ? 4 : 1; r_nlights = 0;
}
void draw_init(void) {
    static const char *warm[] = {"palm1", "citrus", "coin", "jerry", "arch"}; int i; char n[8]; r_shared_mtls();
    for (i = 0; i < NSTAGES; i++) { snprintf(n, sizeof n, "gr%d", i); mg[i] = r_mtl_ground(n, look[i].base, look[i].uvb, look[i].road, look[i].uvr); } mwater = r_mtl("water"); mpuff = r_mtl("puff");
    for (i = 0; i < 5; i++) r_model(warm[i]); for (i = 0; i < 2; i++) r_model(vis[i].body); r_anim("salam_lo"); r_anim("ahmad_lo"); set_sky(0);
}
static void rect_px(View3 *q, float x, float y, float w, float h) { q->x = (int)(x * r_w / 1280 + .5f); q->y = (int)(y * r_h / 720 + .5f); q->w = (int)((x + w) * r_w / 1280 + .5f) - q->x; q->h = (int)((y + h) * r_h / 720 + .5f) - q->y; }
static View3 lastv;
int draw_project(float x, float y, float z, float *ux, float *uy) { M4 w = m_look(lastv.eye, lastv.at, lastv.up); v3 p = m_point(&w, V(x, y, z)); float f = 1 / tanf(lastv.fovy / 2); if (p.z > -.1f) return 0; *ux = (lastv.x + lastv.w * (.5f + .5f * p.x * f * lastv.h / lastv.w / -p.z)) * 1280 / r_w; *uy = (lastv.y + lastv.h * (.5f - .5f * p.y * f / -p.z)) * 720 / r_h; return 1; }
static void scenery(float cx, float r0, float r1) {
    int c, c0 = (int)floorf((cx - r0) / CL), c1 = (int)floorf((cx + r1) / CL); M4 id = m_ident(); clock_++;
    for (c = c0; c <= c1; c++) { Chunk *k = chunk(c); r_draw(&k->g, mg[stage], 0, k->g.nidx, &id, ~0u); if (k->has_w) r_draw(&k->w, mwater, 0, k->w.nidx, &id, ~0u); if (k->has_t && fabsf((c + .5f) * CL - cx) < 70) r_draw(&k->t, r_mtl(look[stage].tuft), 0, k->t.nidx, &id, ~0u); props(c, cx); animals(c, cx); }
    if (stage == 1 || stage == 2) { int i0 = (int)floorf(cx / 400) - 2, i; for (i = i0; i < i0 + 5; i++) { M4 m = m_mul(m_trans(i * 400.f, smooth_h(cx, 60) - 14, -330), m_scale(1, stage == 2 ? 1.5f : .30f, 1)); r_draw_model(r_model(stage == 2 ? "mount_snow" : "mount1"), &m, stage == 1 ? 0xFFE8C9A0 : ~0u); } }
}
void draw_world(const View *v, int focus) {
    View3 q; float D, yaw = .30f, pit = .135f, tx, ty, fov = .56f; int i; v3 off; set_sky(stage); r_env.time = game_time; memset(&q, 0, sizeof q); rect_px(&q, v->vx, v->vy, v->vw, v->vh);
    D = v->vh / v->z / (2 * tanf(fov / 2)); tx = v->x + (v->vx + v->vw * .5f - v->cx) / v->z; ty = v->y + (v->cy - v->vy - v->vh * .5f) / v->z; if (v->vh < 400) { yaw = .24f; pit = .12f; }
    { float e_ = expf(smooth_h(tx, 60) / r_env.fog_height); if (e_ < 1) r_env.fog_density *= e_; } off = V(-sinf(yaw) * cosf(pit), sinf(pit), cosf(yaw) * cosf(pit)); q.at = V(tx, ty, 0); q.eye = vadd(q.at, vmul(off, D)); { float g = gy(q.eye.x, q.eye.z) + 1.6f; if (q.eye.y < g) q.eye.y = g; } q.up = V(0, 1, 0); q.fovy = fov; q.znear = .5f; q.zfar = 900; q.focus = V(tx, ty, -1); q.shadow_r = 9 + D * .22f;
    r_begin(); scenery(tx, 125, 165);
    for (i = 0; i < nplayers; i++) if (fabsf(P[i].b.x - tx) < 40) draw_player(i, 0);
    for (i = 0; i < nitems; i++) { const Item *t = &items[i]; float z; int mask = nplayers > 1 ? 1 << focus : 1; if (t->x < tx - 30) continue; if (t->x > tx + 45) break; if (nplayers > 1 && v->vh > 400) { if ((t->taken & 3) == 3) continue; z = t->taken & 1 ? lane(1) : t->taken & 2 ? lane(0) : 0; } else { if (t->taken & mask) continue; z = lane(nplayers > 1 ? focus : 0); }
        if (t->kind) { M4 m = m_mul(m_trans(t->x, t->y - .35f + sinf(game_time * 3 + t->x) * .06f, z), m_mul(m_roty(sinf(game_time * 1.4f) * .6f), m_scale(1.35f, 1.35f, 1.35f))); r_draw_model(r_model("jerry"), &m, ~0u); } else coin(t->x, t->y + .1f, z, coin_col(t->val)); }
    if (mode == MODE_RACE) for (i = 0; i < 2; i++) { float x = i ? race_len : -.5f; if (fabsf(x - tx) < 70) { M4 m = m_trans(x + (i ? 0 : 3), terrain(x) - .1f, 0); r_draw_model(r_model("arch"), &m, ~0u); } }
    draw_parts(q.eye, q.at); lastv = q; r_view(&q);
}
/* parked car with its owner next to it, on the road of the first stage */
static void stand(int c, int who, float x, float z, float ry, float t, const char *clip, float ox, float oz, float face) {
    float wx[2], wy[2], wa[2] = {.4f, 1.1f}; M4 m = m_mul(m_trans(x, terrain(x) + (vis[c].zr == 0 ? 0 : 0), z), m_roty(ry)), h; rest_pose(c, wx, wy); if (vis[c].zr == 0) m = m_mul(m, m_rotx(-.16f)); car3(c, who, &m, wx, wy, wa, .5f, 0, 0, 1, 0, 0);
    h = m_mul(m_trans(x + ox, my(x + ox, z + oz), z + oz), m_roty(face));      /* on the drawn ground: beside the ruts it lies lower */ hero(who, clip, t, 1, &h, 1);
}
void draw_garage(int c, int who, float x, float y, float w, float h, float t) {
    View3 q; int st = stage; static float turn; float a = -.75f + sinf(t * .35f) * .35f, D = c == 5 || c == 2 ? 8.2f : 7.4f; (void)turn; if (st != 0) sim_start(0, MODE_SOLO, 1);
    set_sky(0); r_env.time = t; r_env.dust[3] = .06f; memset(&q, 0, sizeof q); rect_px(&q, x, y, w, h); r_begin(); scenery(3, 90, 90); stand(c, who, 3, 0, 0, t * .28f, "idle", 1.0f, 1.75f, -1.15f);
    q.at = V(3.1f, terrain(3) + .82f, 0); q.eye = vadd(q.at, V(sinf(-a) * D * .96f, 1.25f, cosf(a) * D * .96f)); q.up = V(0, 1, 0); q.fovy = w / h > 2.2f ? .52f : .62f; q.znear = .3f; q.zfar = 700; q.focus = V(3, terrain(3) + .5f, 0); q.shadow_r = 5; r_view(&q);
}
void draw_lineup(float t) {
    View3 q; if (stage != 0) sim_start(0, MODE_SOLO, 1); set_sky(0); r_env.time = t; r_env.dust[3] = .10f; memset(&q, 0, sizeof q); rect_px(&q, 0, 0, 1280, 720); r_begin(); scenery(4, 110, 130);
    stand(0, 0, 7.4f, .4f, -.62f, t * .28f, fmodf(t, 9) > 6.5f ? "cheer" : "idle", -1.15f, 2.1f, -1.72f); stand(1, 1, .4f, .4f, PI + .62f, t * .28f + .4f, "idle", 1.0f, 2.2f, -1.32f);
    q.at = V(3.9f, terrain(4) + 1.05f, 0); q.eye = V(3.9f + sinf(t * .16f) * .7f, terrain(4) + 1.9f, 10.4f); q.up = V(0, 1, 0); q.fovy = .52f; q.znear = .3f; q.zfar = 800; q.focus = V(3.9f, terrain(4) + .5f, .5f); q.shadow_r = 7; r_view(&q);
}
void draw_portrait(int who, float x, float y, float r, int mood) { float j = mood == 2 ? sinf(game_time * 24) * 1.5f : 0; g_image(g_img(who ? "pic_ahmad" : "pic_salam"), x - r + j, y - r, r * 2, r * 2, r, 255); }
void draw_stage_thumb(int st, float x, float y, float w, float h, int on) { char n[12]; snprintf(n, sizeof n, "thumb%d", st); g_rrect(x, y, w, h, 12, RGB(50, 56, 72)); g_image(g_img(n), x, y, w, h, 12, on ? 255 : 170); }
