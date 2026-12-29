#include "hills.h"
/* ---- local-space drawing ---- */
static struct { float x, y, c, s, z, fx; } T;
static void set_t(float sx, float sy, float a, float z) { T.x = sx; T.y = sy; T.c = cosf(a); T.s = sinf(a); T.z = z; T.fx = 1; }
#define LX(px, py) (T.x + ((px) * T.c - (py) * T.s) * T.z)
#define LY(px, py) (T.y - ((px) * T.s + (py) * T.c) * T.z)
static void lp_(const float *v, int n, uint32_t c) { float o[80]; int i; for (i = 0; i < n; i++) { o[i * 2] = LX(v[i * 2], v[i * 2 + 1]); o[i * 2 + 1] = LY(v[i * 2], v[i * 2 + 1]); } g_poly(o, n, c); }
#define LP(col, ...) do { static const float q_[] = {__VA_ARGS__}; lp_(q_, sizeof q_ / 8, col); } while (0)
static void lc(float x, float y, float r, uint32_t c) { g_circle(LX(x, y), LY(x, y), r * T.z, c); }
static void ll(float x0, float y0, float x1, float y1, float w, uint32_t c) { g_line(LX(x0, y0), LY(x0, y0), LX(x1, y1), LY(x1, y1), w * T.z, c); }
static void lr(float x, float y, float w, float h, uint32_t c) { float v[8] = {x, y, x + w, y, x + w, y + h, x, y + h}; lp_(v, 4, c); }
#define SKIN RGB(222, 168, 122)
#define SKIN2 RGB(198, 142, 98)
#define DARK RGB(34, 32, 40)
static void lell(float x, float y, float rx, float ry, uint32_t c) { g_ellipse(LX(x, y), LY(x, y), rx * T.z, ry * T.z, -atan2f(T.s, T.c), c); }
/* the two heroes, in local units; origin at the head centre, head radius ~ .27 */
static void hero(int who, float x, float y, int mood, int body) {
    if (body) { uint32_t sh = who ? RGB(66, 98, 178) : RGB(46, 150, 92), sd = who ? RGB(48, 74, 144) : RGB(32, 118, 70); float v[] = {x - .26f, y - .72f, x + .24f, y - .72f, x + .25f, y - .36f, x + .1f, y - .22f, x - .12f, y - .22f, x - .27f, y - .38f}; lp_(v, 6, sh); { float u[] = {x - .27f, y - .38f, x - .26f, y - .72f, x - .12f, y - .72f, x - .14f, y - .3f}; lp_(u, 4, sd); }
        ll(x - .02f, y - .42f, x + .3f, y - .58f, .12f, sh); lc(x + .33f, y - .59f, .07f, SKIN); lr(x - .07f, y - .3f, .14f, .14f, SKIN2); }
    if (who == 0) {           /* Salam: curly hair, big moustache */
        lc(x - .06f, y + .04f, .28f, RGB(30, 24, 26)); lell(x + .02f, y - .02f, .235f, .25f, SKIN);
        lc(x - .16f, y + .19f, .13f, RGB(30, 24, 26)); lc(x - .02f, y + .235f, .13f, RGB(30, 24, 26)); lc(x + .12f, y + .2f, .105f, RGB(30, 24, 26)); lc(x - .23f, y + .06f, .11f, RGB(30, 24, 26));
        lell(x - .15f, y - .03f, .045f, .065f, SKIN2);
        lc(x + .13f, y + .03f, .06f, RGB(255, 255, 255)); lc(x + .155f, y + .03f, .033f, DARK); ll(x + .06f, y + .125f, x + .2f, y + .115f, .035f, RGB(30, 24, 26));
        lell(x + .245f, y - .045f, .06f, .05f, SKIN2);
        if (mood == 2) lell(x + .13f, y - .185f, .06f, .055f, RGB(96, 24, 28)); else { ll(x + .06f, y - .17f, x + .19f, y - (mood ? .15f : .17f), .03f, RGB(130, 50, 44)); }
        lell(x + .16f, y - .115f, .115f, .04f, RGB(30, 24, 26)); lc(x + .055f, y - .13f, .032f, RGB(30, 24, 26));
    } else {                  /* Ahmad: chequered shmagh, short beard, sunglasses */
        LP(0, 0, 0, 0, 0, 0, 0);
        { float v[] = {x - .24f, y + .1f, x - .06f, y - .1f, x - .1f, y - .36f, x - .3f, y - .5f, x - .42f, y - .3f, x - .32f, y - .02f}; lp_(v, 6, RGB(238, 236, 230)); }
        lell(x + .03f, y - .02f, .23f, .25f, SKIN);
        { float v[] = {x - .1f, y - .06f, x + .02f, y - .12f, x + .22f, y - .13f, x + .2f, y - .24f, x + .08f, y - .3f, x - .1f, y - .22f}; lp_(v, 6, RGB(44, 32, 28)); }
        if (mood == 2) lell(x + .15f, y - .17f, .055f, .05f, RGB(110, 28, 32)); else ll(x + .1f, y - .165f, x + .2f, y - .155f, .03f, RGB(206, 110, 96));
        lell(x + .255f, y - .05f, .055f, .045f, SKIN2);
        lell(x - .03f, y + .14f, .28f, .17f, RGB(246, 244, 238));
        { int i; for (i = 0; i < 5; i++) { ll(x - .27f + i * .115f, y + .16f, x - .2f + i * .1f, y + .28f - fabsf(i - 2.f) * .03f, .025f, RGB(196, 44, 50)); ll(x - .28f + i * .1f, y + .25f - fabsf(i - 2.f) * .035f, x - .2f + i * .1f, y + .1f, .02f, RGB(196, 44, 50)); } }
        ll(x - .29f, y + .115f, x + .245f, y + .105f, .06f, DARK); ll(x - .3f, y - .1f, x - .36f, y - .36f, .025f, RGB(196, 44, 50)); ll(x - .2f, y - .1f, x - .24f, y - .42f, .025f, RGB(196, 44, 50));
        lell(x + .16f, y + .025f, .075f, .055f, RGB(24, 26, 34)); ll(x - .1f, y + .04f, x + .23f, y + .045f, .025f, RGB(24, 26, 34)); lell(x + .18f, y + .04f, .02f, .014f, RGB(150, 170, 200));
    }
}
void draw_portrait(int who, float x, float y, float s, int mood) { set_t(x, y, 0, s); hero(who, 0, 0, mood, 1); }
static void wheel(float sx, float sy, float a, float r, float z, int style) {
    int i, n = style == 2 ? 6 : 5; uint32_t hub = style == 1 ? RGB(230, 190, 60) : style == 2 ? RGB(190, 60, 50) : RGB(206, 210, 218);
    set_t(sx, sy, a, z); lc(0, 0, r, RGB(30, 30, 36));
    if (style == 3) for (i = 0; i < 12; i++) { float b = i * PI / 6; ll(cosf(b) * r * .9f, sinf(b) * r * .9f, cosf(b) * r * 1.05f, sinf(b) * r * 1.05f, .09f, RGB(30, 30, 36)); }
    lc(0, 0, r * .92f, RGB(48, 48, 56)); lc(0, 0, r * .62f, hub); lc(0, 0, r * .5f, RGB(98, 102, 112));
    for (i = 0; i < n; i++) { float b = i * 2 * PI / n; ll(0, 0, cosf(b) * r * .54f, sinf(b) * r * .54f, r * .17f, hub); } lc(0, 0, r * .17f, RGB(60, 62, 70));
}
/* bodies are drawn in chassis-local metres */
static void body(int car, int who, float hx, float hy, int mood, float t) {
    const CarDef *d = &cars[car]; float X = d->headx + hx, Y = d->heady + hy;
    switch (car) {
    case 0: {
        uint32_t A = RGB(28, 176, 164), B = RGB(20, 138, 134), C = RGB(96, 214, 200);
        hero(who, X, Y, mood, 1);
        LP(B, -1.6f,-.3f, 1.62f,-.3f, 1.7f,-.12f, -1.72f,-.12f);
        LP(A, -1.74f,-.18f, 1.76f,-.18f, 1.8f,.06f, 1.66f,.22f, .95f,.3f, .55f,.72f, .2f,.78f, -.95f,.78f, -1.3f,.68f, -1.62f,.32f, -1.77f,.2f);
        LP(RGB(178,226,240), .82f,.32f, .48f,.66f, .1f,.68f, .1f,.32f); LP(RGB(150,206,226), -.02f,.32f, -.02f,.68f, -.88f,.68f, -.98f,.32f); LP(RGB(150,206,226), -1.08f,.34f, -.98f,.66f, -1.2f,.6f, -1.42f,.34f);
        LP(ALPHA(RGB(255,255,255),110), .6f,.34f, .32f,.67f, .2f,.67f, .46f,.34f);
        LP(C, -1.6f,.26f, 1.5f,.2f, 1.5f,.15f, -1.7f,.21f); ll(.04f, .3f, .04f, -.16f, .025f, B); ll(-1.0f, .3f, -1.0f, -.05f, .025f, B); lr(-.2f, .1f, .16f, .035f, B);
        LP(RGB(255,240,170), 1.72f,.14f, 1.56f,.2f, 1.52f,.08f, 1.78f,.04f); LP(RGB(226,60,50), -1.76f,.18f, -1.62f,.22f, -1.64f,.04f, -1.77f,.04f);
        LP(RGB(214,218,224), 1.6f,-.3f, 1.86f,-.26f, 1.84f,-.12f, 1.6f,-.12f); LP(RGB(214,218,224), -1.6f,-.3f, -1.84f,-.26f, -1.82f,-.12f, -1.6f,-.12f);
        lr(-.5f, .76f, .8f, .06f, B); break; }
    case 1: {
        uint32_t A = RGB(238, 126, 38), B = RGB(196, 92, 26), W = RGB(250, 246, 236);
        hero(who, X, Y, mood, 1);
        LP(B, -1.72f,-.3f, 1.74f,-.3f, 1.84f,-.1f, -1.84f,-.1f);
        LP(A, -1.86f,-.18f, 1.86f,-.18f, 1.9f,.16f, 1.72f,.28f, 1.0f,.34f, .52f,.78f, .2f,.84f, -1.5f,.84f, -1.8f,.4f, -1.9f,.2f);
        LP(W, -1.88f,.02f, 1.88f,.02f, 1.89f,.12f, -1.88f,.12f);
        LP(RGB(160,206,224), .86f,.36f, .46f,.73f, .12f,.75f, .12f,.36f); LP(RGB(136,188,210), .0f,.36f, .0f,.75f, -.74f,.75f, -.74f,.36f); LP(RGB(136,188,210), -.86f,.36f, -.86f,.75f, -1.44f,.75f, -1.64f,.38f);
        LP(ALPHA(RGB(255,255,255),100), .64f,.38f, .32f,.73f, .2f,.74f, .48f,.38f);
        ll(.06f, .34f, .06f, -.16f, .03f, B); ll(-.8f, .34f, -.8f, -.16f, .03f, B); lr(-.16f, .19f, .17f, .04f, B);
        lr(-1.4f, .84f, 1.0f, .05f, DARK); lr(-1.35f, .89f, .9f, .14f, RGB(150, 104, 60)); ll(-1.2f, .84f, -1.2f, 1.03f, .03f, DARK); ll(-.6f, .84f, -.6f, 1.03f, .03f, DARK);
        lc(1.72f, .2f, .09f, RGB(255, 244, 190)); lr(-1.9f, .14f, .1f, .16f, RGB(210, 40, 40)); lr(1.66f, -.3f, .3f, .13f, RGB(70, 72, 80)); lr(-1.96f, -.3f, .3f, .13f, RGB(70, 72, 80)); break; }
    case 2: {
        uint32_t A = RGB(250, 248, 242), B = RGB(212, 208, 200), R = RGB(206, 44, 44); int i; float st = sinf(t * 9) * .02f + hy * .3f;
        hero(who, X, Y, mood, 1);
        /* cargo: rice pot, grill, a paper lantern of bread */
        lell(-1.45f, .62f + st, .33f, .1f, RGB(150, 152, 160)); { float v[] = {-1.78f, .62f + st, -1.12f, .62f + st, -1.16f, .3f, -1.74f, .3f}; lp_(v, 4, RGB(176, 180, 188)); } lell(-1.45f, .68f + st, .3f, .13f, RGB(255, 236, 176)); for (i = 0; i < 5; i++) lc(-1.65f + i * .1f, .72f + st + (i & 1) * .04f, .03f, RGB(170, 90, 40));
        lr(-.95f, .36f, .55f, .3f, RGB(70, 66, 70)); lr(-.93f, .66f + st * .5f, .5f, .04f, RGB(230, 90, 30)); for (i = 0; i < 3; i++) ll(-.88f + i * .17f, .74f + st, -.8f + i * .17f, .74f + st, .07f, RGB(150, 74, 40));
        LP(B, -2.0f,-.28f, 1.96f,-.28f, 2.02f,-.1f, -2.05f,-.1f);
        LP(A, -2.06f,-.2f, 2.02f,-.2f, 2.05f,.16f, 1.9f,.32f, 1.2f,.4f, .86f,.86f, .7f,.92f, -.12f,.92f, -.2f,.4f, -2.06f,.4f);
        LP(R, -2.06f,.0f, 2.04f,.0f, 2.045f,.1f, -2.06f,.1f); lr(-2.1f, .36f, 1.92f, .07f, B);
        LP(RGB(168,212,228), 1.05f,.42f, .76f,.82f, .42f,.84f, .42f,.42f); LP(RGB(146,194,214), .32f,.42f, .32f,.84f, -.04f,.84f, -.08f,.42f);
        ll(.37f, .4f, .37f, -.18f, .025f, B); lr(.1f, .22f, .18f, .04f, B);
        { float px = LX(-1.12f, .22f), py = LY(-1.12f, .22f); if (T.z > 20 && fabsf(T.s) < .97f) { (void)px; (void)py; } lc(-1.1f, .2f, .15f, R); lell(-1.1f, .2f, .1f, .1f, RGB(255, 214, 90)); ll(-1.2f, .2f, -1.0f, .2f, .03f, RGB(150, 60, 30)); }
        LP(RGB(255,240,170), 2.02f,.2f, 1.84f,.29f, 1.82f,.14f, 2.05f,.12f); lr(-2.09f, .12f, .08f, .2f, RGB(220, 50, 44)); lr(1.84f, -.32f, .3f, .14f, RGB(80, 82, 90)); lr(-2.14f, -.32f, .3f, .14f, RGB(80, 82, 90)); break; }
    case 3: {
        uint32_t A = RGB(52, 104, 200), B = RGB(36, 74, 152); int i;
        /* load of watermelons */
        for (i = 0; i < 5; i++) { float wx = -1.45f + i * .26f, wy = .56f + (i & 1) * .1f + hy * .4f; lc(wx, wy, .17f, RGB(40, 122, 52)); ll(wx - .08f, wy + .12f, wx - .05f, wy - .12f, .03f, RGB(24, 84, 36)); ll(wx + .06f, wy + .13f, wx + .07f, wy - .12f, .03f, RGB(24, 84, 36)); }
        LP(A, -1.62f,-.12f, -.15f,-.12f, -.15f,.46f, -1.62f,.46f); for (i = 0; i < 6; i++) ll(-1.5f + i * .25f, -.08f, -1.5f + i * .25f, .42f, .04f, B); lr(-1.66f, .42f, 1.56f, .07f, B);
        hero(who, X, Y, mood, 1); ll(X - .1f, .22f, X + .42f, .1f, .17f, RGB(74, 70, 96)); lell(X - .08f, .24f, .28f, .09f, DARK);
        LP(A, .02f,-.2f, 1.0f,-.2f, 1.12f,.02f, .86f,.2f, .72f,.22f, .6f,-.02f, .02f,-.02f); ll(1.15f, -.36f, .86f, .58f, .07f, RGB(150, 154, 164)); ll(.86f, .58f, .62f, .64f, .05f, DARK); lc(.98f, .4f, .11f, RGB(255, 244, 190)); lc(.96f, .4f, .07f, RGB(255, 255, 235));
        LP(RGB(214,60,54), .82f,-.08f, 1.5f,-.02f, 1.34f,.12f, .96f,.12f); lr(-1.68f, -.06f, .07f, .14f, RGB(230, 60, 50)); ll(.9f, .56f, 1.0f, .8f, .02f, DARK); lc(1.0f, .82f, .06f, RGB(170, 190, 210)); break; }
    case 4: {
        uint32_t A = RGB(246, 200, 40), F = RGB(58, 60, 70);
        ll(-1.45f, -.2f, 1.5f, -.2f, .1f, F); hero(who, X, Y, mood, 1);
        LP(A, -1.5f,-.22f, .2f,-.22f, .1f,.1f, -.45f,.12f, -.6f,.34f, -1.45f,.3f); LP(A, .6f,-.22f, 1.55f,-.24f, 1.76f,-.04f, 1.6f,.12f, .72f,.36f, .55f,.1f); LP(RGB(214,160,20), .75f,.3f, 1.6f,.08f, 1.7f,.0f, .75f,.18f);
        ll(-.75f, .3f, -.6f, 1.22f, .08f, F); ll(-.6f, 1.22f, .25f, 1.24f, .08f, F); ll(.25f, 1.24f, .75f, .32f, .08f, F); ll(-.62f, 1.2f, -1.4f, .28f, .06f, F); lc(.2f, 1.36f, .09f, RGB(255, 246, 200)); lc(-.05f, 1.36f, .09f, RGB(255, 246, 200));
        lr(-1.5f, .28f, .6f, .2f, RGB(100, 104, 116)); ll(-1.4f, .5f, -1.62f, .66f, .07f, RGB(150, 154, 164)); lc(1.62f, .04f, .08f, RGB(255, 246, 200)); ll(-1.45f, .4f, -1.55f, 1.5f, .015f, F); { float w = sinf(t * 8) * .06f; float v[] = {-1.55f, 1.5f, -1.95f, 1.44f + w, -1.55f, 1.28f}; lp_(v, 3, RGB(220, 50, 50)); } break; }
    case 5: {
        uint32_t A = RGB(244, 240, 226), G = RGB(44, 130, 88), G2 = RGB(30, 98, 66); int i;
        LP(A, -2.42f,-.42f, 2.42f,-.42f, 2.46f,.2f, 2.3f,.6f, 2.12f,1.06f, 1.9f,1.14f, -2.2f,1.14f, -2.42f,1.0f);
        LP(RGB(70,84,100), 1.02f,.3f, 2.3f,.3f, 2.06f,.96f, 1.02f,.96f); hero(who, X, Y - .12f, mood, 0);
        LP(ALPHA(RGB(178,222,238),70), 1.02f,.3f, 2.3f,.3f, 2.06f,.96f, 1.02f,.96f);
        for (i = 0; i < 4; i++) { float wx = -2.24f + i * .8f; lr(wx, .34f, .68f, .6f, RGB(130, 180, 202)); lc(wx + .33f, .52f + sinf(t * 7 + i) * .015f + hy * .5f, .17f, i & 1 ? RGB(172, 122, 88) : SKIN); lell(wx + .31f, .64f + sinf(t * 7 + i) * .015f + hy * .5f, .18f, .1f, i == 1 ? RGB(240, 240, 236) : i == 2 ? RGB(60, 40, 90) : RGB(40, 32, 30)); lr(wx, .34f, .68f, .06f, A); }
        LP(G, -2.42f,-.1f, 2.44f,-.1f, 2.45f,.16f, -2.42f,.16f); LP(G2, -2.42f,-.42f, 2.42f,-.42f, 2.42f,-.3f, -2.42f,-.3f);
        lr(-1.7f, 1.14f, 2.0f, .06f, DARK); lr(-1.6f, 1.2f, .5f, .22f, RGB(180, 90, 60)); lr(-1.0f, 1.2f, .7f, .28f, RGB(90, 120, 170)); lr(-.2f, 1.2f, .4f, .16f, RGB(206, 170, 90));
        LP(RGB(255,240,170), 2.44f,-.06f, 2.26f,-.02f, 2.26f,.14f, 2.46f,.12f); lr(-2.44f, -.02f, .07f, .24f, RGB(220, 50, 44)); ll(1.0f, .98f, 1.0f, -.36f, .03f, G2); lr(2.26f, -.48f, .26f, .14f, RGB(70, 72, 80)); break; }
    }
}
static int wstyle(int car) { return car == 1 ? 1 : car == 2 ? 2 : car == 4 ? 3 : 0; }
void draw_car_preview(int car, int who, float x, float y, float z, float t) {
    const CarDef *d = &cars[car]; int i; float bob = sinf(t * 14) * .006f; g_ellipse(x, y + (d->r[0] - d->wy) * z * 1.0f, 2.1f * z, .13f * z, 0, ALPHA(RGB(0, 0, 0), 70));
    set_t(x, y - bob * z, 0, z); body(car, who, 0, bob * 2, 1, t); for (i = 0; i < 2; i++) wheel(x + d->wx[i] * z, y - d->wy * z, 0, d->r[i], z, wstyle(car));
}
#define SX(v, wx) ((v)->cx + ((wx) - (v)->x) * (v)->z)
#define SY(v, wy) ((v)->cy - ((wy) - (v)->y) * (v)->z)
void draw_car(const View *v, const Player *p, int ghost) {
    const CarDef *d = &cars[p->car]; int i, mood = p->dead ? 2 : p->airt > .4f ? 2 : 1; float z = v->z, x = SX(v, p->b.x), y = SY(v, p->b.y); (void)ghost;
    if (x < v->vx - 4 * z || x > v->vx + v->vw + 4 * z) return;
    if (p->invul > 0 && mode != MODE_SOLO && ((int)(p->invul * 12) & 1)) return;
    { float gx = p->b.x, gy = terrain(gx), h = p->b.y - gy; float s = 1 - h * .1f; if (s > .2f) g_ellipse(SX(v, gx), SY(v, gy) + 2, 1.9f * z * s, .16f * z * s, -atanf((terrain(gx + 1) - terrain(gx - 1)) / 2), ALPHA(RGB(0, 0, 0), 60)); }
    { int slot; for (slot = 0; slot < 2; slot++) { set_t(x, y, p->b.a, z); ll(d->wx[slot] * .92f, d->wy + .34f, d->wx[slot], d->wy + p->susp[slot], .09f, RGB(70, 72, 80)); } }
    set_t(x, y, p->b.a, z); body(p->car, p->who, p->headoff, p->headoy, mood, game_time);
    for (i = 0; i < 2; i++) wheel(SX(v, p->w[i].x), SY(v, p->w[i].y), p->w[i].a, d->r[i], z, wstyle(p->car));
}
/* ---- scenery ---- */
static float fn(float x, int seed) { int i = (int)floorf(x); float f = x - i, a = (hash2(i, seed) & 0xFFFF) / 65535.f, b = (hash2(i + 1, seed) & 0xFFFF) / 65535.f; f = f * f * (3 - 2 * f); return a + (b - a) * f; }
static void palm(float x, float y, float h, uint32_t tr, uint32_t lf, uint32_t lf2, int dates) {
    float tx = x + h * .07f, ty = y - h; int i; float v[8] = {x - h * .045f, y, x + h * .045f, y, tx + h * .025f, ty, tx - h * .025f, ty}; g_poly(v, 4, tr);
    for (i = 0; i < 9; i++) { float a = PI * (i / 8.f), dx = cosf(a), dy = sinf(a), L = h * .46f, mx = tx + dx * L * .55f, my = ty - dy * L * .5f - h * .05f, ex = tx + dx * L, ey = ty - dy * L * .42f + h * .13f * (1 - dy * .8f); float q[8] = {tx, ty - h * .015f, mx, my - h * .035f, ex, ey, mx, my + h * .045f}; g_poly(q, 4, i & 1 ? lf : lf2); }
    if (dates) { g_ellipse(tx - h * .06f, ty + h * .05f, h * .035f, h * .06f, 0, RGB(190, 110, 36)); g_ellipse(tx + h * .06f, ty + h * .05f, h * .035f, h * .06f, 0, RGB(170, 92, 30)); }
}
static void pine(float x, float y, float h, uint32_t c, uint32_t s) { int i; g_rect(x - h * .04f, y - h * .2f, h * .08f, h * .2f, RGB(92, 66, 50)); for (i = 0; i < 3; i++) { float w = h * (.3f - i * .07f), b = y - h * (.15f + i * .25f); g_tri(x - w, b, x + w, b, x, b - h * .38f, c); g_tri(x - w * .45f, b - h * .21f, x + w * .45f, b - h * .21f, x, b - h * .38f, s); } }
static void reed(float x, float y, float h, uint32_t c, float t) { int i; for (i = -2; i <= 2; i++) { float tx = x + i * h * .1f + sinf(t + x * .01f + i) * h * .04f, hh = h * (1 - abs(i) * .12f); g_line(x + i * h * .05f, y, tx, y - hh, h * .025f + .5f, c); g_ellipse(tx, y - hh, h * .028f, h * .1f, 0, RGB(178, 140, 92)); } }
static void house(float x, float y, float w, float h, uint32_t c, uint32_t dk) { g_rect(x, y - h, w, h + 8, c); g_rect(x - w * .03f, y - h - h * .07f, w * 1.06f, h * .09f, dk); g_rect(x + w * .14f, y - h * .7f, w * .2f, h * .3f, RGB(76, 92, 110)); g_rect(x + w * .62f, y - h * .58f, w * .22f, h * .58f + 8, RGB(120, 76, 46)); g_rrect(x + w * .66f, y - h * 1.3f, w * .22f, h * .24f, 3, RGB(196, 90, 60)); }
static void cloud(float x, float y, float s, uint32_t c) { g_ellipse(x, y, s, s * .32f, 0, c); g_ellipse(x - s * .35f, y - s * .16f, s * .42f, s * .32f, 0, c); g_ellipse(x + s * .2f, y - s * .24f, s * .5f, s * .4f, 0, c); }
static void ziggurat(float x, float y, float s, uint32_t c, uint32_t d) { int i; for (i = 0; i < 3; i++) { float w = s * (1 - i * .27f), b = y - i * s * .2f; float v[8] = {x - w, b, x + w, b, x + w * .9f, b - s * .2f, x - w * .9f, b - s * .2f}; g_poly(v, 4, i & 1 ? d : c); } { float v[8] = {x - s * .14f, y, x + s * .14f, y, x + s * .07f, y - s * .42f, x - s * .07f, y - s * .42f}; g_poly(v, 4, d); } }
static void mudhif(float x, float y, float s) { int i; float v[60]; int n = 0; for (i = 0; i <= 14; i++) { float a = PI * i / 14; v[n++] = x - cosf(a) * s; v[n++] = y - sinf(a) * s * .62f; } g_poly(v, n / 2, RGB(208, 172, 104)); for (i = 1; i < 7; i++) { float a = PI * i / 7; g_line(x - cosf(a) * s, y, x - cosf(a) * s, y - sinf(a) * s * .62f, s * .05f, RGB(168, 132, 74)); } g_ellipse(x, y - s * .02f, s * .2f, s * .4f, 0, RGB(84, 60, 40)); g_rect(x - s * .2f, y, s * .4f, s * .5f, RGB(208, 172, 104)); }
static void backdrop(const Stage *S, int st, float px, float x0, float y0, float w, float h, float t, float yo) {
    float hz = y0 + h * .66f + yo; int i; float v[200]; int n; float u = h / 720.f; if (u < .62f) u = .62f;
    g_vgrad(x0, y0, w, h * .8f + yo > 0 ? h * .8f + yo : 1, S->sky0, S->sky1); if (h * .8f + yo < h) g_rect(x0, y0 + h * .8f + yo - 1, w, h * .2f - yo + 2, S->sky1);
    if (st == 4) { for (i = 0; i < 46; i++) { uint32_t q = hash2(i, 500); float sx = x0 + (q & 1023) / 1023.f * w, sy = y0 + ((q >> 10) & 1023) / 1023.f * h * .5f; g_circle(sx, sy, .8f + ((q >> 20) & 3) * .4f, ALPHA(RGB(255, 255, 255), 120 + (int)(100 * fabsf(sinf(t + i))))); } g_circle(x0 + w * .78f, y0 + h * .2f, 46 * u, RGB(255, 244, 214)); g_circle(x0 + w * .78f + 18 * u, y0 + h * .2f - 10 * u, 40 * u, g_mix(S->sky0, S->sky1, .22f)); }
    else { float sx = x0 + w * .76f, sy = y0 + h * (st == 3 ? .46f : .2f); uint32_t c = st == 2 ? RGB(255, 252, 236) : RGB(255, 236, 160); g_circle(sx, sy, 78 * u, ALPHA(c, 50)); g_circle(sx, sy, 58 * u, ALPHA(c, 80)); g_circle(sx, sy, 40 * u, c); }
    if (st != 1) for (i = 0; i < 6; i++) { uint32_t q = hash2(i, 700); float per = w + 500, cx = fmodf((q & 1023) * 3.f - px * (4 + i) * .35f + t * (3 + i) + per * 100, per); cloud(x0 + cx - 250, y0 + h * (.1f + ((q >> 10) & 255) / 255.f * .28f), (60 + ((q >> 18) & 63)) * u, ALPHA(RGB(255, 255, 255), st == 4 ? 90 : 170)); }
    /* far ridge */
    n = 0; v[n++] = x0; v[n++] = y0 + h; for (i = 0; i <= 40; i++) { float sx = i / 40.f * w, wx = (sx + px * 5) / 1280, k = st == 2 ? fabsf(fn(wx * 5, 61) - .5f) * 2 * .8f + fn(wx * 17, 62) * .25f : st == 1 ? fn(wx * 3, 61) * .5f : fn(wx * 4, 61) * .8f; v[n++] = x0 + sx; v[n++] = hz - (30 + k * (st == 2 ? 250 : 130)) * u; } v[n++] = x0 + w; v[n++] = y0 + h; g_poly(v, n / 2, S->far0);
    if (st == 1) { float bx = fmodf(900 - px * 5 + 28000, 2800) - 500; ziggurat(x0 + bx, hz - 20 * u, 150 * u, RGB(196, 134, 90), RGB(178, 118, 78)); }
    n = 0; v[n++] = x0; v[n++] = y0 + h; for (i = 0; i <= 40; i++) { float sx = i / 40.f * w, wx = (sx + px * 12) / 1280; v[n++] = x0 + sx; v[n++] = hz + 26 * u - fn(wx * 5, 71) * 110 * u; } v[n++] = x0 + w; v[n++] = y0 + h; g_poly(v, n / 2, S->far1);
    /* mid layer features */
    { float par = 20, cell = 120 * u; int c0 = (int)floorf(px * par / cell) - 1, c1 = (int)((px * par + w) / cell) + 1; for (i = c0; i <= c1; i++) { uint32_t q = hash2(i, 800 + st); float sx = x0 + i * cell - px * par + (q & 63) * u, by = hz + 52 * u - fn((sx - x0 + px * par) / 1280 * 6, 81) * 70 * u, s = (.7f + ((q >> 6) & 63) / 100.f) * u; int k = (q >> 14) % 10;
        if (st == 0) { if (k < 7) palm(sx, by + 6, 92 * s, g_mix(S->mid, RGB(96, 72, 50), .5f), g_mix(S->mid, RGB(40, 110, 60), .4f), g_mix(S->mid, RGB(40, 110, 60), .65f), 0); else house(sx, by + 6, 70 * s, 42 * s, RGB(206, 190, 160), RGB(180, 160, 130)); }
        else if (st == 2) { if (k < 8) pine(sx, by + 8, 84 * s, g_mix(S->mid, RGB(50, 90, 90), .5f), RGB(226, 236, 244)); else house(sx, by + 8, 70 * s, 40 * s, RGB(170, 150, 136), RGB(240, 244, 250)); }
        else if (st == 3) { if (k < 2) mudhif(sx, by + 24, 60 * s); else reed(sx, by + 16, 80 * s, g_mix(S->mid, RGB(120, 130, 60), .5f), t); }
        else if (st == 1) { if (k < 2) palm(sx, by + 8, 80 * s, RGB(170, 120, 80), RGB(150, 140, 74), RGB(132, 124, 62), 0); else if (k == 3) { g_tri(sx - 46 * s, by + 14, sx + 46 * s, by + 14, sx, by - 38 * s, RGB(120, 66, 52)); g_tri(sx - 14 * s, by + 14, sx + 14 * s, by + 14, sx, by - 26 * s, RGB(64, 36, 34)); } }
        else cloud(sx, by, 80 * s, g_mix(S->mid, RGB(255, 255, 255), .3f)); } }
    n = 0; v[n++] = x0; v[n++] = y0 + h; for (i = 0; i <= 48; i++) { float sx = i / 48.f * w, wx = (sx + px * 20) / 1280; v[n++] = x0 + sx; v[n++] = hz + 56 * u - fn(wx * 6, 81) * 70 * u; } v[n++] = x0 + w; v[n++] = y0 + h; g_poly(v, n / 2, S->mid);
    if (st == 3) { float wy = hz + 78 * u; if (wy < y0 + h) { g_vgrad(x0, wy, w, y0 + h - wy, RGB(232, 150, 120), RGB(92, 104, 120)); for (i = 0; i < 9; i++) { uint32_t q = hash2(i, 910); float sx = fmodf((q & 2047) - px * 24 + 200000, w + 200) - 100; g_rect(x0 + sx, wy + 8 + ((q >> 11) & 31), 50 + (q >> 17 & 63), 2, ALPHA(RGB(255, 236, 200), 120)); } } }
}
static void decor(const View *v, int st, float t) {
    float hw = v->vw / v->z; int c0 = (int)floorf((v->cx - v->vx > 0 ? v->x - (v->cx - v->vx) / v->z : v->x) / 7) - 1, c1 = c0 + (int)(hw / 7) + 4, i;
    for (i = c0; i <= c1; i++) {
        uint32_t q = hash2(i, 1000 + st); float wx = i * 7 + (q & 255) / 60.f, sx = SX(v, wx), sy = SY(v, terrain(wx)) + 3, z = v->z, s = .8f + ((q >> 8) & 63) / 120.f; int k = (q >> 15) % 12; if (wx < -9) continue;
        switch (st) {
        case 0: if (k < 4) palm(sx, sy, 5.4f * s * z, RGB(134, 98, 64), RGB(62, 142, 54), RGB(44, 116, 46), 1); else if (k < 6) { int j; g_rect(sx - .1f * z, sy - 1.1f * z, .2f * z, 1.1f * z, RGB(110, 76, 48)); g_circle(sx, sy - 1.9f * s * z, 1.1f * s * z, RGB(52, 128, 54)); g_circle(sx - .3f * z, sy - 2.15f * s * z, .7f * s * z, RGB(74, 154, 66)); for (j = 0; j < 7; j++) { uint32_t r = hash2(j, i); g_circle(sx + ((r & 255) / 128.f - 1) * .8f * s * z, sy - 1.9f * s * z + (((r >> 8) & 255) / 128.f - 1) * .7f * s * z, .11f * z, RGB(250, 150, 34)); } } else if (k == 6) house(sx, sy, 4 * s * z, 2.4f * s * z, RGB(222, 200, 160), RGB(190, 164, 124)); else if (k < 10) { int j; for (j = -2; j < 3; j++) g_line(sx + j * .12f * z, sy, sx + j * .2f * z, sy - (.5f - abs(j) * .08f) * z, .06f * z, RGB(70, 146, 50)); if (k == 9) g_circle(sx, sy - .5f * z, .1f * z, RGB(240, 80, 90)); } break;
        case 1: if (k < 1) palm(sx, sy, 5 * s * z, RGB(150, 106, 66), RGB(120, 140, 60), RGB(98, 118, 48), 1); else if (k < 4) { g_ellipse(sx, sy, .9f * s * z, .5f * s * z, 0, RGB(182, 134, 92)); g_ellipse(sx + .2f * z, sy, .6f * s * z, .3f * s * z, 0, RGB(158, 112, 76)); } else if (k < 7) { int j; for (j = -2; j < 3; j++) g_line(sx, sy, sx + j * .22f * z, sy - (.55f - abs(j) * .08f) * z, .05f * z, RGB(150, 142, 76)); } else if (k == 7) { g_tri(sx - 2.2f * z, sy + 5, sx + 2.2f * z, sy + 5, sx, sy - 2.4f * z, RGB(88, 52, 46)); g_tri(sx - .6f * z, sy + 5, sx + .6f * z, sy + 5, sx, sy - 1.6f * z, RGB(46, 28, 30)); g_line(sx - 1.4f * z, sy - .6f * z, sx + 1.4f * z, sy - .6f * z, .12f * z, RGB(226, 190, 120)); } break;
        case 2: if (k < 6) pine(sx, sy, 5 * s * z, RGB(42, 96, 86), RGB(246, 250, 255)); else if (k < 8) { g_ellipse(sx, sy, .9f * s * z, .7f * s * z, 0, RGB(118, 118, 132)); g_ellipse(sx, sy - .35f * s * z, .7f * s * z, .3f * s * z, 0, RGB(246, 250, 255)); } else if (k == 8) { house(sx, sy, 3.8f * z, 2.2f * z, RGB(150, 116, 92), RGB(246, 250, 255)); } break;
        case 3: if (k < 6) reed(sx, sy, 2.6f * s * z, RGB(128, 140, 58), t * 1.5f); else if (k == 6) mudhif(sx, sy, 2.2f * z); else if (k == 7) { float yy = sy - 1.5f * z; g_ellipse(sx, yy, .5f * z, .2f * z, 0, RGB(250, 250, 250)); g_line(sx + .4f * z, yy, sx + .7f * z, yy - .5f * z, .07f * z, RGB(250, 250, 250)); g_circle(sx + .72f * z, yy - .52f * z, .1f * z, RGB(250, 250, 250)); g_line(sx + .75f * z, yy - .5f * z, sx + 1.05f * z, yy - .45f * z, .05f * z, RGB(240, 150, 50)); g_line(sx, yy, sx, sy, .04f * z, RGB(80, 60, 50)); } break;
        case 4: if (k < 5) cloud(sx, sy - .1f * z, 1.5f * s * z, RGB(255, 246, 255)); else if (k < 7) { int j; float a = t * .8f + i; float p2[20]; for (j = 0; j < 10; j++) { float r = (j & 1 ? .22f : .5f) * s * z; p2[j * 2] = sx + sinf(j * PI / 5 + a) * r; p2[j * 2 + 1] = sy - 3.2f * z - cosf(j * PI / 5 + a) * r; } g_poly(p2, 10, RGB(255, 226, 120)); } break;
        }
    }
}
static void ground(const View *v, int st) {
    const Stage *S = &stages[st]; static float x[180], y[180], q[740]; int n = 0, i, m; float left = v->x - (v->cx - v->vx) / v->z, right = left + v->vw / v->z, bot = v->vy + v->vh + 2, top = 1e9f; int i0 = (int)floorf(left / STEP) - 1, i1 = (int)ceilf(right / STEP) + 1, sk = (i1 - i0) / 170 + 1;
    for (i = i0; n < 178 && i <= i1 + sk; i += sk) { x[n] = SX(v, i * STEP); y[n] = SY(v, terrain(i * STEP)); if (y[n] < top) top = y[n]; n++; }
#define BAND(off, col) do { m = 0; for (i = 0; i < n; i++) { q[m++] = x[i]; q[m++] = y[i] + (off) * v->z; } q[m++] = x[n - 1]; q[m++] = bot + 4; q[m++] = x[0]; q[m++] = bot + 4; g_poly(q, m / 2, col); } while (0)
    BAND(0, S->soil0); BAND(1.7f, S->soil1); BAND(4.2f, S->soil2);
    /* buried pebbles */
    for (i = (int)floorf(left / 1.7f); i <= right / 1.7f; i++) { uint32_t h = hash2(i, 1300); float wx = i * 1.7f + (h & 63) / 60.f, d = 1.0f + ((h >> 6) & 255) / 255.f * 5; float py = SY(v, terrain(wx) - d); if (py < bot + 10) g_ellipse(SX(v, wx), py, (.09f + ((h >> 14) & 31) / 200.f) * v->z, (.07f + ((h >> 14) & 31) / 300.f) * v->z, 0, g_mix(S->soil0, d > 4.2f ? S->soil1 : S->soil2, .55f)); }
#define STRIP(o0, o1, col) do { m = 0; for (i = 0; i < n; i++) { q[m++] = x[i]; q[m++] = y[i] + (o0) * v->z; } for (i = n - 1; i >= 0; i--) { q[m++] = x[i]; q[m++] = y[i] + (o1) * v->z; } g_poly(q, m / 2, col); } while (0)
    STRIP(-.05f, .42f, S->top2); STRIP(-.05f, .22f, S->top);
    if (st == 0) for (i = (int)floorf(left / .8f); i <= right / .8f; i++) { uint32_t h = hash2(i, 1400); float wx = i * .8f + (h & 15) / 30.f, sx = SX(v, wx), sy = SY(v, terrain(wx)); g_tri(sx - .1f * v->z, sy + 2, sx + .1f * v->z, sy + 2, sx + ((h >> 5) & 7) * .02f * v->z, sy - (.1f + ((h >> 8) & 7) * .02f) * v->z, S->top); }
    if (st == 3) { int k; for (k = (int)floorf(left / 120); k <= (int)(right / 120); k++) if (k >= 0) { float a; for (a = 70; a < 96; a += .62f) { float wx = k * 120 + a, wx1 = wx + .5f; if (wx < left - 1 || wx > right) continue; { float ax = SX(v, wx), ay = SY(v, terrain(wx)), bx = SX(v, wx1), by = SY(v, terrain(wx1)), th = .2f * v->z; float p4[8] = {ax, ay - 1, bx, by - 1, bx, by + th, ax, ay + th}; g_poly(p4, 4, ((int)(a * 1.7f)) & 1 ? RGB(172, 124, 76) : RGB(154, 108, 64)); } } for (a = 70; a <= 96; a += 3.25f) { float wx = k * 120 + a; if (wx < left - 1 || wx > right + 1) continue; g_rect(SX(v, wx) - .08f * v->z, SY(v, terrain(wx)), .16f * v->z, 2.2f * v->z, RGB(120, 82, 50)); } } }
}
void draw_world(const View *v, int focus) {
    const Stage *S = &stages[stage]; int i, k; float left, right; float yo = (v->y - 2) * 3; if (yo > v->vh * .18f) yo = v->vh * .18f; if (yo < -v->vh * .2f) yo = -v->vh * .2f;
    g_viewport(v->vx, v->vy, v->vw, v->vh); backdrop(S, stage, v->x, v->vx, v->vy, v->vw, v->vh, game_time, yo); decor(v, stage, game_time);
    left = v->x - (v->cx - v->vx) / v->z; right = left + v->vw / v->z;
    /* distance posts, finish gate */
    for (k = (int)(left / 100); k <= (int)(right / 100); k++) if (k > 0) { float wx = k * 100, sx = SX(v, wx), sy = SY(v, terrain(wx)), z = v->z; g_rect(sx - .06f * z, sy - 1.9f * z, .12f * z, 2 * z, RGB(116, 84, 56)); g_rrect(sx - .95f * z, sy - 2.6f * z, 1.9f * z, .85f * z, .12f * z, RGB(34, 104, 66)); g_rrect(sx - .88f * z, sy - 2.53f * z, 1.76f * z, .71f * z, .1f * z, RGB(46, 134, 84)); g_textf(sx, sy - 2.18f * z, .5f * z, RGB(255, 255, 255), A_CENTER, "%d م", k * 100); }
    if (mode == MODE_RACE && race_len > left - 5 && race_len < right + 5) { float sx = SX(v, race_len), sy = SY(v, terrain(race_len)), z = v->z; int r, c; g_rect(sx - .1f * z, sy - 5 * z, .2f * z, 5 * z, RGB(230, 230, 230)); for (r = 0; r < 3; r++) for (c = 0; c < 7; c++) g_rect(sx + c * .4f * z, sy - (5 - r * .4f) * z + sinf(game_time * 5 + c * .7f) * .1f * z, .41f * z, .41f * z, (r + c) & 1 ? RGB(24, 24, 28) : RGB(250, 250, 250)); }
    for (i = 0; i < nitems; i++) {
        const Item *it = &items[i]; float sx, sy, z = v->z, bob; if (it->x < left - 2) continue; if (it->x > right + 2) break; if (it->taken & (1 << focus)) continue;
        bob = sinf(game_time * 3 + it->x) * .06f; sx = SX(v, it->x); sy = SY(v, it->y + bob);
        if (it->kind) { g_circle(sx, sy, .85f * z, ALPHA(RGB(255, 255, 255), 70)); set_t(sx, sy, -.1f, z); lell(0, -.02f, .44f, .5f, RGB(18, 74, 120)); lell(0, -.02f, .38f, .44f, RGB(44, 150, 214)); lr(-.4f, -.16f, .8f, .2f, RGB(250, 250, 246)); lr(-.16f, .4f, .32f, .16f, RGB(18, 74, 120)); lr(-.1f, .5f, .2f, .1f, RGB(255, 206, 60)); lell(0, -.1f, .08f, .08f, RGB(240, 130, 40)); LP(RGB(240,130,40), -.07f,-.07f, .07f,-.07f, 0,.06f); lell(-.2f, .16f, .06f, .12f, RGB(150, 214, 246)); }
        else { float w = fabsf(cosf(game_time * 2.4f + it->x * .4f)) * .75f + .25f; uint32_t c = it->val >= 250 ? RGB(150, 226, 255) : it->val >= 50 ? RGB(255, 206, 52) : it->val >= 25 ? RGB(226, 230, 238) : RGB(230, 152, 82), d = g_mix(c, RGB(60, 30, 10), .42f); g_ellipse(sx, sy, .4f * w * z, .4f * z, 0, d); g_ellipse(sx, sy, .33f * w * z, .33f * z, 0, c); if (w > .55f && z > 24) g_textf(sx, sy, .34f * z, d, A_CENTER, "%d", it->val); }
    }
    for (i = nplayers - 1; i >= 0; i--) if (i != focus) draw_car(v, &P[i], 1);
    draw_car(v, &P[focus], 0);
    for (i = 0; i < MAXP; i++) if (parts[i].life > 0) { const Part *p = &parts[i]; float t = p->t / p->life; g_circle(SX(v, p->x), SY(v, p->y), p->r * (p->kind ? 1 - t * .6f : 1 + t * 1.6f) * v->z, ALPHA(p->c, (int)((p->kind ? 230 : 130) * (1 - t)))); }
    ground(v, stage);
    for (k = 0; k < nplayers; k++) if (nplayers > 1) { const Player *p = &P[k]; float sx = SX(v, p->b.x), sy = SY(v, p->b.y + 2.1f); if (!p->dead) { uint32_t c = p->who ? RGB(255, 160, 70) : RGB(90, 230, 200); g_texto(sx, sy - 9, 17, c, RGB(20, 20, 30), A_CENTER, p->who ? "أحمد" : "سلام"); g_tri(sx - 6, sy + 2, sx + 6, sy + 2, sx, sy + 10, c); } }
}
void draw_stage_thumb(int st, float x, float y, float w, float h, float t) {
    int a, b, c, d, i; float v[120]; int n = 0; float s = h / 230; const Stage *S = &stages[st]; g_viewport_px(&a, &b, &c, &d); g_viewport(x, y, w, h);
    backdrop(S, st, 30 + t * .4f, x, y, w, h, t, 0);
    v[n++] = x; v[n++] = y + h + 2; for (i = 0; i <= 24; i++) { v[n++] = x + i / 24.f * w; v[n++] = y + h * .84f - sinf(i * .5f + st) * 13 * s - sinf(i * .23f) * 10 * s; } v[n++] = x + w; v[n++] = y + h + 2; g_poly(v, n / 2, S->top); for (i = 1; i < n / 2 - 1; i++) v[i * 2 + 1] += 12 * s; g_poly(v, n / 2, S->soil0);
    g_begin();
}
