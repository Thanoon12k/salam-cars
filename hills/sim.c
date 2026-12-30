#include "hills.h"
const char *upg_name[NUPG] = {"المكينة", "الدبلات", "التايرات", "تانكي البانزين"};
/* hull points: local metres, y up, origin at the chassis centre of mass */
const CarDef cars[NCARS] = {
 {"سيارة سلام", "صغيرة وخفيفة وما تعصى عليها طلعة", 0, 1.0f, 0.11f, {-1.12f, 1.14f}, -0.35f, {0.29f, 0.29f}, {0.6f, 0.4f}, 4.1f, 50.0f, 71.0f, 5.3f, 1.0f, 30.0f, -0.12f, 0.94f, ENG_CAR, 8, {-1.78f,-0.36f, 1.8f,-0.36f, 1.88f,-0.02f, 0.95f,0.28f, 0.35f,0.78f, -0.85f,0.8f, -1.75f,0.31f, -1.86f,-0.04f}, 0.26f, 0.0f, 0.64f},
 {"سيارة أحمد", "ثگيلة وثابتة، عزمها من جوه", 0, 1.2f, 0.13f, {-1.38f, 1.36f}, -0.345f, {0.315f, 0.315f}, {0.55f, 0.45f}, 5.7f, 45.5f, 57.0f, 4.9f, 1.06f, 32.0f, -0.2f, 0.93f, ENG_SALOON, 8, {-2.15f,-0.36f, 2.15f,-0.36f, 2.26f,-0.01f, 1.1f,0.29f, 0.45f,0.76f, -1.0f,0.78f, -1.9f,0.34f, -2.26f,-0.01f}, 0.3f, 0.0f, 0.66f},
 {"ونيت المطعم", "يوصل التمن حار حتى لو طار بالهوا", 15000, 1.35f, 0.14f, {-1.55f, 1.47f}, -0.42f, {0.36f, 0.36f}, {0.65f, 0.35f}, 6.3f, 46.0f, 123.0f, 7.3f, 1.05f, 36.0f, 0.3f, 1.12f, ENG_PICKUP, 8, {-2.5f,-0.33f, 2.3f,-0.36f, 2.37f,0.07f, 1.35f,0.32f, 0.75f,0.94f, -0.45f,0.98f, -2.45f,0.72f, -2.6f,0.12f}, 0.2f, 0.05f, 0.78f},
 {"الستوتة", "ثلاث تايرات وقلب شجاع", 35000, 0.8f, 0.09f, {-0.9f, 1.2f}, -0.37f, {0.33f, 0.33f}, {0.9f, 0.1f}, 4.75f, 48.5f, 84.0f, 5.4f, 1.08f, 34.0f, 0.25f, 0.96f, ENG_TRIKE, 7, {-1.6f,-0.3f, 1.3f,-0.25f, 1.4f,0.25f, 0.67f,0.35f, 0.15f,0.3f, -1.55f,0.3f, -1.63f,0.0f}, 0.17f, -0.05f, 0.7f},
 {"بگي البادية", "دبلاته تاكل تلول الرمل أكل", 130000, 0.95f, 0.14f, {-1.15f, 1.27f}, -0.32f, {0.42f, 0.42f}, {0.6f, 0.4f}, 7.2f, 49.0f, 34.0f, 4.2f, 1.2f, 38.0f, -0.1f, 1.0f, ENG_BUGGY, 7, {-1.3f,-0.36f, 1.4f,-0.36f, 1.53f,-0.04f, 0.7f,0.26f, 0.1f,0.84f, -0.55f,0.86f, -1.4f,0.21f}, 0.38f, -0.05f, 0.74f},
 {"باص الخط", "كل الركاب يصيحون: نازل هنا!", 150000, 1.9f, 0.2f, {-1.42f, 1.5f}, -0.54f, {0.32f, 0.32f}, {0.55f, 0.45f}, 7.5f, 57.0f, 79.0f, 10.4f, 1.0f, 46.0f, 1.0f, 1.28f, ENG_BUS, 7, {-2.35f,-0.56f, 2.28f,-0.56f, 2.36f,-0.06f, 1.6f,0.74f, 1.1f,1.14f, -2.2f,1.16f, -2.42f,0.14f}, 0.24f, 0.0f, 0.86f},
 {"تركتر الفلاح", "بطيء بس يطلع الجبل", 60000, 1.7f, 0.3f, {-0.65f, 1.23f}, -0.26f, {0.72f, 0.4f}, {0.8f, 0.2f}, 20.4f, 16.5f, 96.0f, 13.0f, 1.15f, 40.0f, -0.45f, 1.44f, ENG_TRACTOR, 7, {-1.15f,-0.36f, 1.5f,-0.36f, 1.6f,0.02f, 1.35f,0.34f, 0.2f,1.28f, -1.25f,1.3f, -1.35f,0.02f}, 0.16f, -0.15f, 0.98f},
 {"الماطور الجبلي", "خفيف وواگف على تاير واحد", 20000, 0.45f, 0.06f, {-0.62f, 0.74f}, -0.46f, {0.34f, 0.34f}, {1.0f, 0.0f}, 2.75f, 56.0f, 21.0f, 2.7f, 1.2f, 26.0f, -0.08f, 1.0f, ENG_BIKE, 6, {-0.38f,-0.4f, 0.37f,-0.4f, 0.72f,0.3f, 0.37f,0.42f, -0.83f,0.18f, -0.53f,-0.2f}, 0.34f, -0.02f, 0.8f},
 {"كوبيه الليل", "عريضة ودفعها ورة، تحب التبليط", 80000, 1.15f, 0.13f, {-1.42f, 1.5f}, -0.24f, {0.36f, 0.36f}, {1.0f, 0.0f}, 6.7f, 62.0f, 105.0f, 6.6f, 1.16f, 32.0f, -0.25f, 0.91f, ENG_V8, 8, {-2.2f,-0.36f, 2.25f,-0.36f, 2.38f,0.02f, 1.1f,0.3f, 0.35f,0.7f, -0.95f,0.74f, -2.1f,0.38f, -2.34f,0.0f}, 0.2f, 0.0f, 0.6f},
 {"برق الصحرا", "واطية وسريعة وما تنتظر أحد", 220000, 1.05f, 0.12f, {-1.24f, 1.4f}, -0.175f, {0.345f, 0.345f}, {0.7f, 0.3f}, 7.0f, 72.0f, 122.0f, 7.4f, 1.22f, 30.0f, -0.05f, 0.8f, ENG_SPORT, 8, {-2.05f,-0.32f, 2.05f,-0.32f, 2.24f,-0.07f, 1.2f,0.28f, 0.45f,0.56f, -0.5f,0.63f, -1.9f,0.36f, -2.16f,0.03f}, 0.16f, 0.0f, 0.52f},
};
const Stage stages[NSTAGES] = {
 {"بساتين ديالى", "نخل وبرتقال وطلعات خفيفة", 0, 13, 1.0f, 0, RGB(92,178,232), RGB(214,240,238), RGB(150,196,196), RGB(120,176,150), RGB(94,156,92), RGB(116,190,66), RGB(80,150,48), RGB(150,104,62), RGB(124,82,48), RGB(98,64,38), .015f, .000f, .85f},
 {"بادية السماوة", "تلول رمل عالية وناعمة", 10000, 13, .84f, 4, RGB(236,148,86), RGB(255,226,168), RGB(224,162,112), RGB(214,150,92), RGB(206,142,78), RGB(244,204,122), RGB(226,178,96), RGB(214,162,88), RGB(190,136,70), RGB(162,110,56), .06f, .010f, .90f},
 {"جبال كردستان", "ثلج وطلعات تگطع النفس", 40000, 13, .66f, 3, RGB(110,146,196), RGB(226,236,246), RGB(168,188,214), RGB(142,164,194), RGB(104,132,140), RGB(248,252,255), RGB(206,224,240), RGB(116,112,124), RGB(94,90,104), RGB(72,70,84), .02f, .002f, .80f},
 {"الأهوار", "جسور خشب ومشاحيف وگصب", 75000, 13, .92f, 2, RGB(244,132,104), RGB(255,214,150), RGB(196,140,140), RGB(150,122,130), RGB(110,120,96), RGB(150,160,78), RGB(112,126,58), RGB(112,84,60), RGB(88,64,46), RGB(66,48,36), .04f, .006f, .85f},
 {"فوگ الغيم", "حلم سلام وأحمد: كلشي خفيف", 130000, 5.2f, .95f, 1, RGB(48,38,104), RGB(236,140,186), RGB(116,84,160), RGB(150,104,178), RGB(188,136,200), RGB(255,250,255), RGB(226,206,240), RGB(198,170,222), RGB(170,140,206), RGB(142,112,186), .02f, .000f, .85f},
};
float H[NH]; Item items[MAXI]; int nitems; Part parts[MAXP]; Player P[2]; int nplayers, mode, stage; float race_len = 900, game_time, countdown; int upg[NCARS][NUPG];
static uint32_t rs = 77; static int partn;
float rnd(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return (rs & 0xFFFFFF) / 16777216.f; }
uint32_t hash2(int a, int b) { uint32_t h = (uint32_t)a * 374761393u + (uint32_t)b * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
static float n1(float x, int seed) { int i = (int)floorf(x); float f = x - i, a = (hash2(i, seed) & 0xFFFF) / 32768.f - 1, b = (hash2(i + 1, seed) & 0xFFFF) / 32768.f - 1; f = f * f * f * (f * (f * 6 - 15) + 10); return a + (b - a) * f; }
float terrain(float x) { float t = x / STEP + 40; int i; if (t < 0) t = 0; if (t > NH - 2) t = NH - 2; i = (int)t; return H[i] + (H[i + 1] - H[i]) * (t - i); }
static void gen(int st) {
    int i; float base = 0, last;
    for (i = 0; i < NH; i++) {
        float x = (i - 40) * STEP, d = x < 0 ? 0 : x, q = d / 1000, ramp = d < 12 ? 0 : d < 60 ? (d - 12) / 48 : 1, h = 0, hard = 1 + q * .55f; if (hard > 2.3f) hard = 2.3f;
        switch (st) {
        case 0: h = n1(x / 34, 1) * 4.2f * hard + n1(x / 13, 2) * 1.7f * hard + n1(x / 5.2f, 3) * .32f * hard; { float m = fmodf(d, 240); if (d > 60 && m > 150 && m < 174) h += (m - 150) * .36f; else if (d > 60 && m >= 174 && m < 178) h += 8.64f * (1 - (m - 174) / 4); } break;
        case 1: h = n1(x / 52, 11) * 9.f * hard + fabsf(n1(x / 22, 12)) * 4.6f * hard + n1(x / 6, 13) * .16f; break;
        case 2: h = n1(x / 60, 21) * 12.f * hard + n1(x / 19, 22) * 3.7f * hard + n1(x / 7, 23) * .55f * hard; break;
        case 3: h = n1(x / 40, 31) * 2.2f * hard + n1(x / 11, 32) * 1.2f * hard + n1(x / 3.6f, 33) * .3f * hard; { float m = fmodf(d, 120); if (m > 70 && m < 96) { float u = (m - 70) / 26 * PI; h = h * (1 - sinf(u)) + sinf(u) * (3.2f + hard); } } break;
        case 4: h = n1(x / 46, 41) * 9.f * hard + n1(x / 17, 42) * 4.f * hard; { float m = fmodf(d, 190); if (m > 120 && m < 150) h += (m - 120) * .22f; else if (m >= 150 && m < 156) h += 6.6f * (1 - (m - 150) / 6); } break;
        }
        H[i] = h * ramp + base;
    }
    /* clamp slope so that every stretch is climbable with upgrades */
    { float mx = st == 2 ? .62f : st == 1 ? .56f : st == 4 ? .66f : .58f; for (last = H[0], i = 1; i < NH; i++) { float d = H[i] - last, far = (i - 40) * STEP / (st == 1 ? 1000.f : 600.f), m = mx * STEP * (mode == MODE_RACE ? .80f : 1 + (i * STEP) / 5000) * (far < 1 ? (st == 1 ? .58f : .74f) + (st == 1 ? .42f : .26f) * (far < 0 ? 0 : far) : 1), dn = m * 1.5f;      /* climbs grow with the distance */ if (d > m) d = m; if (d < -dn) d = -dn; last += d; H[i] = last; } }
    for (int k = 0; k < 2; k++) for (i = 1; i < NH - 1; i++) H[i] = (H[i - 1] + 2 * H[i] + H[i + 1]) * .25f;
    for (int k = 0; k < 80; k++) for (i = 1; i < NH - 1; i++) { float q = (H[i - 1] + H[i + 1]) * .5f - H[i]; if (q > .016f) H[i] += q - .016f; }
    { float o = H[40]; for (i = 0; i < NH; i++) H[i] -= o; }
    for (i = 0; i < 30; i++) { float w = (30 - i) * STEP; if (w > 2) H[i] = H[30] + (w - 2) * 1.3f; }   /* wall behind the start */
}
static void place(void) {
    float x = 25, nf = 95; int g = 0; nitems = 0;
    while (x < (NH - 200) * STEP && nitems < MAXI - 12) {
        if (mode != MODE_RACE && x > nf) { Item *t = &items[nitems++]; t->kind = 1; { float q, bq = -9, bx = x; for (q = x; q < x + 26; q += .5f) { float sl = terrain(q + 2) - terrain(q - 2); if (sl > bq) { bq = sl; bx = q; } } t->x = x = bx; } t->y = terrain(x) + .75f; t->taken = 0; t->val = 0; nf = x + 92 + x * .115f; x += 9; continue; }
        { int n = 3 + hash2(g + stage * 977, 91) % 5, k, v = hash2(g + stage * 977, 92) % 100; float up = hash2(g + stage * 977, 93) % 4 == 0 ? 1.7f : .75f; int val = x < 200 ? 5 : x < 600 ? (v < 60 ? 5 : 25) : x < 1500 ? (v < 40 ? 25 : v < 90 ? 50 : 250) : (v < 50 ? 50 : v < 85 ? 100 : 500);
          for (k = 0; k < n; k++) { Item *t = &items[nitems++]; t->kind = 0; t->val = val; t->x = x + k * 1.05f; t->y = terrain(t->x) + up + (up > 1 ? sinf(k * PI / (n - 1)) * 1.1f : 0); t->taken = 0; } x += n * 1.05f; }
        x += 9 + hash2(g + stage * 977, 94) % 22; g++;
    }
}
void part_add(float x, float y, float vx, float vy, float life, float r, uint32_t c, int kind) { Part *p = &parts[partn = (partn + 1) % MAXP]; p->x = x; p->y = y; p->vx = vx; p->vy = vy; p->life = life; p->t = 0; p->r = r; p->c = c; p->kind = kind; }
static void rot(float a, float x, float y, float *ox, float *oy) { float c = cosf(a), s = sinf(a); *ox = x * c - y * s; *oy = x * s + y * c; }
static void place_player(Player *p, float x) {
    const CarDef *d = &cars[p->car]; int i; float sl = (terrain(x + 1.2f) - terrain(x - 1.2f)) / 2.4f, a = atanf(sl), ox, oy;
    p->b.x = x; p->b.a = a; p->b.y = terrain(x) + d->r[0] - d->wy + .25f + fabsf(sl) * .3f; p->b.vx = p->b.vy = p->b.w = 0;
    p->b.im = 1 / d->mass; { float L = d->wx[1] - d->wx[0] + .8f; p->b.ii = 1 / (d->mass * (L * L + 1) / 12 * 1.15f); }
    for (i = 0; i < 2; i++) { rot(a, d->wx[i], WY(d, i), &ox, &oy); p->w[i].x = x + ox; p->w[i].y = p->b.y + oy; p->w[i].a = 0; p->w[i].vx = p->w[i].vy = p->w[i].w = 0; p->w[i].im = 1 / d->wm; p->w[i].ii = 1 / (d->wm * d->r[i] * d->r[i] * .75f); p->susp[i] = 0; }
    p->dead = 0; p->deadt = p->stuckt = 0; p->headoff = p->headv = p->headoy = p->headvy = 0; p->airt = p->tipt = 0; p->rot = 0; p->lasta = a; p->invul = 1.5f;
}
void sim_start(int st, int md, int np) {
    int i; stage = st; mode = md; nplayers = np; gen(st); place(); memset(parts, 0, sizeof parts); game_time = 0; countdown = md == MODE_RACE ? 3.99f : 0;
    for (i = 0; i < np; i++) {
        Player *p = &P[i]; int car = p->car, who = p->who; const CarDef *d = &cars[car]; const int *u = upg[car];
        memset(p, 0, sizeof *p); p->car = car; p->who = who;
        p->torque = d->torque * .80f * (1 + u[0] * .20f); p->topw = d->topw * .84f * (1 + u[0] * .085f); p->k = d->k * (1 + u[1] * .05f); p->c = d->c * (1 + u[1] * .13f); p->grip = d->grip * (1 + u[2] * .075f) * stages[st].grip;
        p->fuelmax = p->fuel = d->fuel * (1 + u[3] * .14f);
        place_player(p, i && md != MODE_RACE ? 1.5f : 0); p->camx = p->b.x + 3; p->camy = p->b.y; p->camz = 46; p->invul = 0;
    }
}
static void say(Player *p, const char *m, int v) { snprintf(p->msg, sizeof p->msg, "%s", m); p->msgt = 1.7f; p->msgv = v; }
/* ---- contacts ---- */
typedef struct { Body *b; float rx, ry, nx, ny, pen, mu, jn, jt, bias, vt0; int wheel; } Con;
static void add_circle(Con *c, int *n, Body *b, float lx, float ly, float r, float mu, int wheel) {
    float x = b->x + lx, y = b->y + ly; int i0 = (int)((x - r) / STEP + 40), i1 = (int)((x + r) / STEP + 40), i, best = -1; float bp = -1, bx = 0, by = 0;
    if (i0 < 0) i0 = 0; if (i1 > NH - 2) i1 = NH - 2;
    for (i = i0; i <= i1; i++) {
        float ax = (i - 40) * STEP, ay = H[i], dx = STEP, dy = H[i + 1] - H[i], t = ((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy), px, py, ex, ey, d, l, nx, ny, pen;
        if (t < 0) t = 0; if (t > 1) t = 1; px = ax + dx * t; py = ay + dy * t; ex = x - px; ey = y - py; d = sqrtf(ex * ex + ey * ey); l = sqrtf(dx * dx + dy * dy);
        nx = -dy / l; ny = dx / l;
        if (ex * nx + ey * ny < 0) { d = -(ex * nx + ey * ny); if (t <= 0 || t >= 1) continue; pen = r + d; }
        else { if (d > r) continue; pen = r - d; if (d > 1e-4f) { nx = ex / d; ny = ey / d; } }
        if (pen > bp) { bp = pen; best = i; bx = nx; by = ny; }
        if (*n < 24 && best >= 0) {
            /* merge with an almost parallel contact of the same circle */
            int k, dup = 0; for (k = 0; k < *n; k++) if (c[k].b == b && c[k].wheel == wheel && c[k].nx * nx + c[k].ny * ny > .985f) { dup = 1; if (pen > c[k].pen) { c[k].pen = pen; c[k].nx = nx; c[k].ny = ny; c[k].rx = lx - nx * r; c[k].ry = ly - ny * r; } break; }
            if (!dup) { Con *q = &c[(*n)++]; q->b = b; q->nx = nx; q->ny = ny; q->pen = pen; q->rx = lx - nx * r; q->ry = ly - ny * r; q->mu = mu; q->jn = q->jt = 0; q->wheel = wheel; }
        }
    }
    (void)bx; (void)by;
}
static void imp(Body *b, float rx, float ry, float jx, float jy, float s) { b->vx += jx * b->im * s; b->vy += jy * b->im * s; b->w += (rx * jy - ry * jx) * b->ii * s; }
static void substep(Player *p, float dt) {
    const CarDef *d = &cars[p->car]; const Stage *S = &stages[stage]; Body *b = &p->b; Con con[24]; int nc = 0, i, it; float ca, sa; float g = S->grav;
    int alive = !p->dead, park = 0; float gas = alive ? p->gas : 0, brk = alive ? p->brk : 0;
    b->vy -= g * dt; for (i = 0; i < 2; i++) p->w[i].vy -= g * dt;
    ca = cosf(b->a); sa = sinf(b->a);
    float lean = remainderf(b->a - atanf((terrain(b->x + 1) - terrain(b->x - 1)) * .5f), 2 * PI);
    /* suspension springs along the chassis up axis, motors with reaction on the chassis */
    for (i = 0; i < 2; i++) {
        Body *w = &p->w[i]; float rx = d->wx[i] * ca - WY(d, i) * sa, ry = d->wx[i] * sa + WY(d, i) * ca, ux = -sa, uy = ca, dx = w->x - b->x - rx, dy = w->y - b->y - ry, s = dx * ux + dy * uy;
        float vr = (w->vx - (b->vx - b->w * (w->y - b->y))) * ux + (w->vy - (b->vy + b->w * (w->x - b->x))) * uy, f = -p->k * (s + .10f) - p->c * vr, T, tgt;
        if (s > d->trav) f -= (s - d->trav) * p->k * 9; if (s < -.34f) f -= (s + .34f) * p->k * 7;
        p->susp[i] = s; { float lim = 160 * d->mass; if (f > lim) f = lim; if (f < -lim) f = -lim; }
        imp(w, 0, 0, ux * f, uy * f, dt); imp(b, w->x - b->x, w->y - b->y, -ux * f, -uy * f, dt);
        T = 0; tgt = 0;
        if (gas > 0 && p->fuel > 0 && !(brk > .1f)) { tgt = -p->topw * d->r[0] / d->r[i]; T = p->torque * d->drive[i] * gas; }
        else if (brk > 0 && p->fuel > 0) { if (w->w < -1.5f) { tgt = 0; T = p->torque * .9f * brk; } else { tgt = p->topw * .45f * d->r[0] / d->r[i]; T = p->torque * d->drive[i] * .8f * brk; } }
        else { tgt = 0; T = (fabsf(b->vx) < .4f ? 2.2f : .22f) * d->mass; if (fabsf(b->vx) < .15f && fabsf(w->w) < 1) park |= 1 << i; }
        { float want = (tgt - w->w) / w->ii, mx = T * dt; float fall = gas > 0 && brk <= .1f ? 1 - .75f * fabsf(w->w) * d->r[i] / (p->topw * d->r[0]) : 1; if (fall < .1f) fall = .1f; mx *= fall; if (p->ground[i] > 0 && p->ground[!i] <= 0) { float q = (i ? -lean - .3f * b->w : lean + .3f * b->w) - .02f; if (q > 0) mx *= q > .15f ? 0 : 1 - q / .15f; } if (want > mx) want = mx; if (want < -mx) want = -mx; w->w += want * w->ii; b->w -= want * b->ii * .42f * (.35f + .65f * g / 13); }
    }
    /* in the air the pedals tilt the car */
    if (alive && p->ground[0] <= 0 && p->ground[1] <= 0) { float t = (gas - brk) * 9.f * (p->chassis_ground ? .5f : 1) * (d->mass > 1.5f ? .8f : 1); if (t * b->w < 0 || fabsf(b->w) < 6.2f) b->w += t * dt; }
    { float keep[2] = {p->w[0].ii, p->w[1].ii}; for (i = 0; i < 2; i++) if (park >> i & 1) { p->w[i].w = 0; p->w[i].ii = 0; }      /* parked: the wheel is locked while the contacts are solved, so nothing creeps down a slope */
    for (i = 0; i < 2; i++) add_circle(con, &nc, &p->w[i], 0, 0, d->r[i], p->grip * 1.15f, i);
    { int c0 = nc; for (i = 0; i < d->nh + 3; i++) { float rx, ry, u = (i - d->nh + 1) * .25f; if (i < d->nh) rot(b->a, d->hull[i * 2], d->hull[i * 2 + 1], &rx, &ry); else rot(b->a, d->hull[0] + (d->hull[2] - d->hull[0]) * u, d->hull[1] + (d->hull[3] - d->hull[1]) * u, &rx, &ry); add_circle(con, &nc, b, rx, ry, .06f, i < d->nh ? .35f : .03f, 10 + i); } p->chassis_ground = nc > c0; }
    if (alive) {
        float hx, hy, tx; rot(b->a, d->headx, d->heady + .12f, &hx, &hy); tx = terrain(b->x + hx);
        if (b->y + hy - .2f < tx && p->invul <= 0) { float cx = b->vx - b->w * hy, cy = b->vy + b->w * hx; if (cosf(b->a) < .55f || cx * cx + cy * cy > 9) { p->dead = DEAD_HEAD; p->deadt = 0; snd_play(SFX_CRASH, 1, 0); snd_play(SFX_OUCH, .8f, 0); for (i = 0; i < 14; i++) part_add(b->x + hx, tx + .2f, (rnd() - .5f) * 7, rnd() * 6, .8f, .16f, i & 1 ? RGB(255,220,90) : RGB(255,255,255), 1); } }
    }
    for (i = 0; i < nc; i++) { float b0 = (con[i].pen - .012f) * (.18f / dt); con[i].bias = b0 > 0 ? (b0 > 4 ? 4 : b0) : 0; { Con *q = &con[i]; q->vt0 = -(q->b->vx - q->b->w * q->ry) * q->ny + (q->b->vy + q->b->w * q->rx) * q->nx; } }
    for (it = 0; it < 7; it++) {
        for (i = 0; i < 2; i++) {      /* keep wheels on their axis */
            Body *w = &p->w[i]; float rx = w->x - b->x, ry = w->y - b->y, mx = d->wx[i] * ca - WY(d, i) * sa, my = d->wx[i] * sa + WY(d, i) * ca, tx = ca, ty = sa, err = (rx - mx) * tx + (ry - my) * ty;
            float v = (w->vx - b->vx + b->w * ry) * tx + (w->vy - b->vy - b->w * rx) * ty, rn = rx * ty - ry * tx, k = w->im + b->im + rn * rn * b->ii, j = -(v + err * .2f / dt) / k;
            w->vx += tx * j * w->im; w->vy += ty * j * w->im; imp(b, rx, ry, -tx * j, -ty * j, 1);
        }
        for (i = 0; i < nc; i++) {
            Con *c = &con[i]; Body *q = c->b; float vx = q->vx - q->w * c->ry, vy = q->vy + q->w * c->rx, vn = vx * c->nx + vy * c->ny, rn = c->rx * c->ny - c->ry * c->nx, k = q->im + rn * rn * q->ii, j = -(vn - c->bias) / k, o = c->jn, tx = -c->ny, ty = c->nx, vt, rt, m;
            c->jn = o + j > 0 ? o + j : 0; j = c->jn - o; imp(q, c->rx, c->ry, c->nx * j, c->ny * j, 1);
            vt = (q->vx - q->w * c->ry) * tx + (q->vy + q->w * c->rx) * ty; rt = c->rx * ty - c->ry * tx; k = q->im + rt * rt * q->ii; j = -vt / k; o = c->jt; m = c->mu * c->jn * (c->wheel < 2 && fabsf(c->vt0) > 1.5f ? S->kin : 1); o += j; if (o > m) o = m; if (o < -m) o = -m; j = o - c->jt; c->jt = o; imp(q, c->rx, c->ry, tx * j, ty * j, 1);
        }
    }
    for (i = 0; i < nc; i++) if (con[i].wheel < 2 && con[i].jn > 0) { Body *w = con[i].b; float tx = -con[i].ny, ty = con[i].nx, v = w->vx * tx + w->vy * ty, j = con[i].jn * (S->roll + S->visc * fabsf(v)), m = fabsf(v) / w->im; if (j > m) j = m; if (v > 0) j = -j; w->vx += tx * j * w->im; w->vy += ty * j * w->im; }
    for (i = 0; i < 2; i++) p->w[i].ii = keep[i]; }
    p->ground[0] -= dt; p->ground[1] -= dt;
    for (i = 0; i < nc; i++) if (con[i].wheel < 2 && con[i].jn > 0) {
        p->ground[con[i].wheel] = .06f;
        if (con[i].jn > .9f * d->mass && con[i].wheel == 0 && p->airt > .5f) { snd_play(SFX_THUD, .5f, 0); }
        { Body *w = &p->w[con[i].wheel]; float slip = fabsf(w->vx * con[i].ny - w->vy * con[i].nx + w->w * d->r[con[i].wheel]);
          if (slip > 2.5f && rnd() < .06f) part_add(w->x + con[i].rx, w->y + con[i].ry + .05f, -w->vx * .1f + w->w * .08f + (rnd() - .5f), .6f + rnd() * 1.6f, .7f, .18f + rnd() * .16f, stages[stage].top2, 0); }
    }
    for (i = 0; i < 3; i++) { Body *q = i ? &p->w[i - 1] : b; float m = 45; if (q->vx > m) q->vx = m; if (q->vx < -m) q->vx = -m; if (q->vy > m) q->vy = m; if (q->vy < -m) q->vy = -m; q->x += q->vx * dt; q->y += q->vy * dt; q->a += q->w * dt; if (q->x < -15) { q->x = -15; if (q->vx < 0) q->vx = 0; } if (q->x > (NH - 60) * STEP) { q->x = (NH - 60) * STEP; if (q->vx > 0) q->vx = 0; } }
    b->w *= 1 - .25f * dt; b->vx *= 1 - .012f * dt;
    if (b->w > 9) b->w = 9; if (b->w < -9) b->w = -9;
}
static void tick_player(Player *p, int idx) {
    const CarDef *d = &cars[p->car]; int s, k; float ovx = p->b.vx, ovy = p->b.vy, dt = 1 / 60.f;
    if (p->finished) { p->gas = 0; p->brk = p->b.vx > 1 ? .5f : 0; }
    if (countdown > 0) { p->gas = 0; p->brk = 0; }
    for (s = 0; s < 4; s++) substep(p, dt / 4);
    if (countdown > 0) { p->b.vx *= .8f; p->w[0].vx *= .8f; p->w[1].vx *= .8f; }
    if (!(p->b.x == p->b.x) || p->b.y < terrain(p->b.x) - 3) place_player(p, p->b.x == p->b.x ? p->b.x : p->maxd);
    if (p->invul > 0) p->invul -= dt;
    /* bobbing driver */
    { float ax = -(p->b.vx - ovx) * 1.1f, ay = -(p->b.vy - ovy) * .5f, c = cosf(p->b.a), sn = sinf(p->b.a); float lx = ax * c + ay * sn, ly = -ax * sn + ay * c;
      p->headv += lx - p->headoff * 120 * dt - p->headv * 9 * dt; p->headoff += p->headv * dt; p->headvy += ly - p->headoy * 190 * dt - p->headvy * 11 * dt; p->headoy += p->headvy * dt;
      if (p->headoff > .3f) p->headoff = .3f; if (p->headoff < -.3f) p->headoff = -.3f; if (p->headoy > .12f) p->headoy = .12f; if (p->headoy < -.14f) p->headoy = -.14f; }
    if (p->msgt > 0) p->msgt -= dt;
    { float r = fabsf(p->w[0].w) / p->topw, q; if (r > 1) r = 1; q = r * 4; if (d->engine == ENG_TRACTOR) q = r * 2; k = (int)q; if (k != p->gear) { if (q > p->gear + 1.04f) p->gear++; else if (q < p->gear - .12f) p->gear--; } if (p->gear > 3) p->gear = 3; if (p->gear < 0) p->gear = 0; q = q - p->gear; q = p->gear > 2 ? .44f + .34f * q : p->gear ? .42f + .55f * q : .06f + .9f * q; if (q > 1) q = 1; if (q < .04f) q = .04f; if (p->ground[0] <= 0 && p->gas > 0 && !p->dead) q = q < .90f ? .90f : q; p->rpm += ((p->dead || p->fuel <= 0 ? 0 : q) - p->rpm) * .16f; }
    { float sl = p->ground[0] > 0 ? fabsf(p->b.vx * cosf(p->b.a) + p->b.vy * sinf(p->b.a) + p->w[0].w * d->r[0]) : 0; snd_skid(idx, sl > 2.5f && !p->dead ? (sl - 2.5f) * .05f > .55f ? .55f : (sl - 2.5f) * .05f : 0); if (!idx) { float sp = sqrtf(p->b.vx * p->b.vx + p->b.vy * p->b.vy); snd_wind(sp > 8 ? (sp - 8) * .022f : 0); } snd_pan(idx, nplayers > 1 ? (idx ? -.35f : .35f) : 0); }
    snd_engine(idx, p->rpm, p->gas, p->dead || p->fuel <= 0 ? 0 : (nplayers > 1 ? .55f : .75f) * (.55f + .45f * p->gas), d->engine);
    if (p->b.x > p->maxd) p->maxd = p->b.x; p->dist = p->maxd < 0 ? 0 : p->maxd;
    /* tricks */
    if (!p->dead) {
        float da = p->b.a - p->lasta; p->lasta = p->b.a;
        if (p->ground[0] <= 0 && p->ground[1] <= 0 && !p->chassis_ground) { p->airt += dt; p->rot += da; }
        else {
            if (p->airt > .3f && p->b.x > p->maxd - 6) {      /* tricks pay only on the way forward */
                int f = (int)((fabsf(p->rot) + 1.1f) / (2 * PI)), v = 0; char m[96];
                if (f > 0) { v = f * 1000; snprintf(m, sizeof m, f > 1 ? "%s ×%d" : "%s", p->rot > 0 ? "گلبة ليورا!" : "گلبة لگدام!", f); p->flips += f; }
                else if (p->airt > 1.0f) { v = (int)(p->airt * 4) * 50; snprintf(m, sizeof m, p->airt > 2 ? "طرت يا بطل!" : "حلوة الطيرة!"); }
                if (v) { say(p, m, v); p->bonus += v; snd_play(SFX_TRICK, .7f, 0); }
            }
            p->airt = 0; p->rot = 0;
        }
        /* fuel */
        if (mode != MODE_RACE) { p->fuel -= dt * (.55f + .75f * (p->gas > p->brk ? p->gas : p->brk)); if (p->fuel <= 0) { p->fuel = 0; if (fabsf(p->b.vx) < .35f && (p->ground[0] > 0 || p->ground[1] > 0 || p->chassis_ground)) p->stuckt += dt; else p->stuckt = 0; if (p->stuckt > 1.2f) { p->dead = DEAD_FUEL; p->deadt = 0; } } else p->stuckt = 0;
            if (p->fuel < p->fuelmax * .22f && p->fuel > 0) { if (++p->fuelwarn % 75 == 1) snd_play(SFX_WARN, .5f, 0); } else p->fuelwarn = 0; }
        for (k = 0; k < nitems; k++) if (!(items[k].taken & (1 << idx))) {
            float dx = items[k].x - p->b.x, dy = items[k].y - p->b.y, c, sn, lx, ly; if (dx > 4) break; if (dx < -4) continue;
            c = cosf(p->b.a); sn = sinf(p->b.a); lx = dx * c + dy * sn; ly = -dx * sn + dy * c;
            if (lx > d->hull[0] - .55f && lx < -d->hull[0] + .55f && ly > (items[k].kind ? -4.f : -1.4f) && ly < d->heady + .6f) {
                items[k].taken |= 1 << idx;
                if (items[k].kind) { p->fuel = p->fuelmax; snd_play(SFX_FUEL, .9f, 0); say(p, "فوّلنا!", 0); }
                else { { static const int pay[NSTAGES] = {10, 16, 18, 14, 22}; p->coins += items[k].val * pay[stage] / 10; } snd_play(SFX_COIN, .55f, 0); for (s = 0; s < 4; s++) part_add(items[k].x, items[k].y, (rnd() - .5f) * 4, 1 + rnd() * 3, .4f, .09f, RGB(255, 226, 90), 1); }
            }
        }
        /* upside down with nowhere to go */
        if (cosf(p->b.a) < .35f && p->chassis_ground && p->ground[0] + p->ground[1] < .1f) { p->tipt += dt; if (p->tipt > 2.2f) { p->dead = DEAD_HEAD; p->deadt = 0; snd_play(SFX_CRASH, .8f, 0); } } else if (cosf(p->b.a) > .6f) p->tipt = 0;
        if (p->gas > 0 && p->fuel > 0 && rnd() < .12f) { float ex, ey; rot(p->b.a, d->hull[0] - .05f, d->hull[1] + .1f, &ex, &ey); part_add(p->b.x + ex, p->b.y + ey, p->b.vx * .4f - 1, .5f + rnd() * .5f, .6f, .1f + rnd() * .08f, RGB(120, 120, 125), 0); }
        if (mode == MODE_RACE && !p->finished && p->b.x >= race_len) { int o = P[!idx].finished; p->finished = 1; p->finish = game_time; p->place = nplayers > 1 && o ? 2 : 1; snd_play(p->place == 1 ? SFX_WIN : SFX_COIN, 1, 0); if (p->place == 1) p->bonus += 1500; }
    } else {
        p->deadt += dt;
        if (mode == MODE_RACE && p->deadt > 1.8f && !p->finished) { float q; p->respawnt = p->maxd < p->finish + 6 ? p->respawnt + 5 : 3; p->finish = p->maxd; q = p->maxd - (p->respawnt > 28 ? 28 : p->respawnt); place_player(p, q < 0 ? 0 : q); }      /* crashing again at the same spot: start further back each time */
        if (mode == MODE_TOGETHER && nplayers > 1 && !P[!idx].dead && p->deadt > 3.5f && (P[!idx].ground[0] > 0 || P[!idx].ground[1] > 0)) { place_player(p, P[!idx].b.x - 2.5f < 0 ? 0 : P[!idx].b.x - 2.5f); p->b.vx = p->w[0].vx = p->w[1].vx = P[!idx].b.vx * .8f; p->fuel = p->fuelmax * .5f; say(p, idx == 0 ? "صاحبك رجّعك!" : "صاحبك رجّعك!", 0); snd_play(SFX_SELECT, .8f, 0); }
    }
}
void sim_tick(void) {
    int i; static int lastc;
    if (countdown > 0) { int c = (int)countdown; if (c != lastc && c > 0) snd_play(SFX_BEEP, .8f, 0); lastc = c; countdown -= 1 / 60.f; if (countdown < 1) { countdown = 0; snd_play(SFX_GO, .9f, 0); } }
    else game_time += 1 / 60.f;
    for (i = 0; i < nplayers; i++) tick_player(&P[i], i);
    for (i = 0; i < MAXP; i++) if (parts[i].life > 0) { Part *q = &parts[i]; q->t += 1 / 60.f; if (q->t >= q->life) { q->life = 0; continue; } q->x += q->vx / 60; q->y += q->vy / 60; if (q->kind) q->vy -= 12 / 60.f; else { q->vx *= .97f; q->vy *= .97f; } }
}
int sim_over(void) {
    int i, d = 0; if (mode == MODE_RACE) { for (i = 0; i < nplayers; i++) d += P[i].finished; if (game_time > 30 + race_len * .15f) return 1; if (nplayers == 1) return d && game_time > P[0].finish + 2; return (d == nplayers && game_time > (P[0].finish > P[1].finish ? P[0].finish : P[1].finish) + 1.5f) || (d && game_time > (P[0].finished ? P[0].finish : P[1].finish) + 12); }
    for (i = 0; i < nplayers; i++) d += P[i].dead && P[i].deadt > 1.6f; return d == nplayers;
}
