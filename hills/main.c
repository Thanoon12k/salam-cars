#include "hills.h"
const char *game_title = "Salam & Ahmad: Tal'at w Galbat", *game_id = "SLMHILL01";
enum { S_TITLE, S_MODE, S_STAGE, S_CAR, S_PLAY, S_PAUSE, S_RESULT, S_SET };
static int st = S_TITLE, sel, quitf, garage, winner_prev; static float T, fadein = 1;
static int money, own_car = 3, own_stage = 1, best[NSTAGES], bestrace[NSTAGES], total_flips, last_car[2] = {0, 1}, wins[2];
static int split = 1, music_on = 1, sfx_on = 1, rlen = 1;      /* split: 1 always split, 0 shared with auto split */
static int sel_stage, sel_mode, cur[2], ready[2], col[2]; static char toast[128]; static float toastt; static float shared_mix = 0; static int earned[2], newbest, demo;
static const uint32_t PC[2] = {RGB(38, 196, 172), RGB(248, 144, 52)};
static const char *PN[2] = {"سلام", "أحمد"};
static void save(void) {
    char b[1200]; int n = 0, i, j; n += sprintf(b + n, "v 1\nmoney %d\ncars %d\nstages %d\nflips %d\nopt %d %d %d %d\n", money, own_car, own_stage, total_flips, split, music_on, sfx_on, rlen);
    for (i = 0; i < NSTAGES; i++) n += sprintf(b + n, "best %d %d %d\n", i, best[i], bestrace[i]);
    for (i = 0; i < NCARS; i++) { n += sprintf(b + n, "upg %d", i); for (j = 0; j < NUPG; j++) n += sprintf(b + n, " %d", upg[i][j]); n += sprintf(b + n, "\n"); }
    plat_save(b);
}
static int cl(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static void load(void) {
    char b[2048], *p; int a[5]; if (plat_load(b, sizeof b) <= 0) return;
    for (p = strtok(b, "\n"); p; p = strtok(0, "\n")) {
        sscanf(p, "money %d", &money); sscanf(p, "cars %d", &own_car); sscanf(p, "stages %d", &own_stage); sscanf(p, "flips %d", &total_flips); sscanf(p, "opt %d %d %d %d", &split, &music_on, &sfx_on, &rlen);
        if (sscanf(p, "best %d %d %d", a, a + 1, a + 2) == 3 && a[0] >= 0 && a[0] < NSTAGES) { best[a[0]] = a[1]; bestrace[a[0]] = a[2]; }
        if (sscanf(p, "upg %d %d %d %d %d", a, a + 1, a + 2, a + 3, a + 4) == 5 && a[0] >= 0 && a[0] < NCARS) { int j; for (j = 0; j < NUPG; j++) upg[a[0]][j] = cl(a[j + 1], 0, MAXLVL); }
    }
    if (money < 0) money = 0; own_car |= 3; own_stage |= 1; rlen = cl(rlen, 0, 2);
}
static void apply_opt(void) { snd_vol_music = music_on ? .6f : 0; snd_vol_sfx = sfx_on ? .85f : 0; }
void game_init(void) { snd_init(); load(); apply_opt(); snd_music(0); sim_start(0, MODE_TOGETHER, 2); demo = 1; P[0].car = 0; P[1].car = 1; P[1].who = 1; sim_start(0, MODE_TOGETHER, 2); }
int game_wants_quit(void) { return quitf; }
void game_audio(float *lr, int n) { snd_mix(lr, n); }
static void go(int s) { st = s; sel = 0; fadein = 0; }
static void say(const char *s) { snprintf(toast, sizeof toast, "%s", s); toastt = 2.2f; }
static uint32_t anyp(void) { return pads[0].pressed | pads[1].pressed; }
/* stick as d-pad with repeat */
static int rep[2][4]; static uint32_t nav[2];
static void navs(void) { int p, i; for (p = 0; p < 2; p++) { int d[4] = {pads[p].ly < -.55f, pads[p].ly > .55f, pads[p].lx < -.55f, pads[p].lx > .55f}; nav[p] = pads[p].pressed & (BIT(B_X) | BIT(B_O) | BIT(B_TR) | BIT(B_SQ) | BIT(B_START)); for (i = 0; i < 4; i++) { if (d[i]) { if (rep[p][i] == 0 || (rep[p][i] > 22 && rep[p][i] % 7 == 0)) nav[p] |= BIT(B_UP + i); rep[p][i]++; } else rep[p][i] = 0; } } }
static void drive(void) {
    int i; for (i = 0; i < nplayers; i++) { Pad *q = &pads[i]; float g = q->gas, b = q->brake; if (q->held & (BIT(B_X) | BIT(B_RIGHT))) g = 1; if (q->held & (BIT(B_SQ) | BIT(B_LEFT))) b = 1; if (fabsf(q->rx) > .3f) { if (q->rx > 0) g = q->rx; else b = -q->rx; } P[i].gas = g; P[i].brk = b; }
}
static void ai(Player *p) { float sl = atanf((terrain(p->b.x + 2) - terrain(p->b.x - 1)) / 3), e = remainderf(p->b.a - sl, 2 * PI) + p->b.w * .3f; int ag = p->ground[0] <= 0 && p->ground[1] <= 0; p->gas = ag ? e < -.1f : p->b.vx > 9 ? .3f : 1; p->brk = ag && e > .1f; p->fuel = p->fuelmax; }
static float mx(float a, float b) { return a > b ? a : b; }
static void start(void) { int i, np = sel_mode ? 2 : 1; for (i = 0; i < np; i++) { P[i].car = cur[i]; P[i].who = np == 1 ? P[0].who : i; last_car[i] = cur[i]; } race_len = rlen == 0 ? 500 : rlen == 1 ? 1000 : 2000; sim_start(sel_stage, sel_mode, np); demo = 0; two_players = np > 1; snd_music(stages[sel_stage].music); go(S_PLAY); shared_mix = split ? 1 : 0; }
static int hero_solo;
static void cam(void) {
    int i; for (i = 0; i < nplayers; i++) { Player *p = &P[i]; float sp = sqrtf(p->b.vx * p->b.vx + p->b.vy * p->b.vy), tz = 50 - sp * .75f, tx = p->b.x + 3.2f + p->b.vx * .22f, ty = p->b.y + .5f; if (tz < 34) tz = 34; if (nplayers > 1) tz *= .84f; p->camx += (tx - p->camx) * .12f; p->camy += (ty - p->camy) * .1f; p->camz += (tz - p->camz) * .03f; }
}
static int upcost(int car, int u) { int l = upg[car][u]; return (int)(900 * (1 + .45f * car) * (l + 1) * (1 + l * .55f)) / 100 * 100; }
static void finish(void) {
    int i; earned[0] = earned[1] = 0; newbest = 0;
    for (i = 0; i < nplayers; i++) { int d = (int)P[i].dist; earned[i] = P[i].coins + P[i].bonus + d; money += earned[i]; total_flips += P[i].flips; if (mode != MODE_RACE) { if (d > best[stage]) { best[stage] = d; newbest = 1; } } else if (P[i].finished && rlen == 1) { int t = (int)(P[i].finish * 100); if (!bestrace[stage] || t < bestrace[stage]) { bestrace[stage] = t; newbest = 1; } } }
    winner_prev = -1; if (mode == MODE_RACE && nplayers > 1) { winner_prev = P[0].finished && (!P[1].finished || P[0].finish <= P[1].finish) ? 0 : 1; wins[winner_prev]++; } else if (nplayers > 1) winner_prev = P[0].dist >= P[1].dist ? 0 : 1;
    save(); snd_engine(0, 0, 0, 0, 0); snd_engine(1, 0, 0, 0, 0); if (newbest) snd_play(SFX_WIN, .8f, 0); else snd_play(SFX_LOSE, .6f, 0); go(S_RESULT); for (i = 0; i < 2; i++) pads[i].rumble = 0;
}
static void quiet(void) { snd_engine(0, 0, 0, 0, 0); snd_engine(1, 0, 0, 0, 0); pads[0].rumble = pads[1].rumble = 0; }
static void to_menu(int s) { quiet(); demo = 1; two_players = 0; P[0].car = 0; P[1].car = 1; P[0].who = 0; P[1].who = 1; sim_start(sel_stage, MODE_TOGETHER, 2); snd_music(0); go(s); }
#define OK (nv & BIT(B_X))
#define BACK (nv & BIT(B_O))
#define UP_ (nv & BIT(B_UP))
#define DN_ (nv & BIT(B_DOWN))
#define LF_ (nv & BIT(B_LEFT))
#define RT_ (nv & BIT(B_RIGHT))
static void mv(int *s, int d, int n) { *s = (*s + d + n) % n; snd_play(SFX_CLICK, .7f, 0); }
static void tick_car(void) {
    int i, np = sel_mode ? 2 : 1;
    for (i = 0; i < np; i++) {
        uint32_t nv = nav[i]; int c = cur[i], owned = own_car >> c & 1;
        if (np == 1) nv |= nav[1];
        if (BACK) { snd_play(SFX_BACK, .7f, 0); if (ready[i]) { ready[i] = 0; continue; } two_players = 0; go(garage ? S_MODE : S_STAGE); return; }
        if (ready[i]) continue;
        if (np == 1 && (nv & BIT(B_TR))) { hero_solo ^= 1; snd_play(SFX_SELECT, .6f, 0); }
        if (LF_ || RT_) mv(&cur[i], LF_ ? 1 : -1, NCARS);
        if (UP_) mv(&col[i], -1, 5); if (DN_) mv(&col[i], 1, 5);
        if (OK) {
            if (!owned) { if (money >= cars[c].price) { money -= cars[c].price; own_car |= 1 << c; snd_play(SFX_CASH, 1, 0); say("مبروك السيارة الجديدة!"); save(); } else { snd_play(SFX_BACK, .8f, 0); say("فلوسك ما تكفي، اطلعلك طلعة وارجع"); } }
            else if (col[i] == 0) { if (garage) continue; ready[i] = 1; snd_play(SFX_SELECT, .9f, 0); }
            else { int u = col[i] - 1, k = upcost(c, u); if (upg[c][u] >= MAXLVL) say("هذي واصلة الحد"); else if (money >= k) { money -= k; upg[c][u]++; snd_play(SFX_CASH, .9f, 0); save(); } else { snd_play(SFX_BACK, .8f, 0); say("فلوسك ما تكفي، اطلعلك طلعة وارجع"); } }
        }
    }
    if (st == S_CAR && ready[0] && (np == 1 || ready[1])) { P[0].who = np == 1 ? hero_solo : 0; start(); }
}
void game_tick(void) {
    uint32_t nv; navs(); nv = nav[0] | nav[1]; T += 1 / 60.f; if (fadein < 1) fadein += .06f; if (toastt > 0) toastt -= 1 / 60.f;
    if (demo) { int i; for (i = 0; i < 2; i++) ai(&P[i]); sim_tick(); quiet(); if (P[0].b.x > 1500 || (P[0].dead && P[1].dead)) sim_start(sel_stage, MODE_TOGETHER, 2); cam(); }
    switch (st) {
    case S_TITLE: if (OK || nv & BIT(B_START)) { snd_play(SFX_SELECT, .9f, 0); go(S_MODE); } break;
    case S_MODE: { int n = plat_is_console() ? 5 : 6;
        if (UP_) mv(&sel, -1, n); if (DN_) mv(&sel, 1, n); if (BACK) { snd_play(SFX_BACK, .7f, 0); go(S_TITLE); break; }
        if (OK) { snd_play(SFX_SELECT, .8f, 0); garage = 0; ready[0] = ready[1] = 0; col[0] = col[1] = 0; cur[0] = last_car[0]; cur[1] = last_car[1];
            if (sel < 3) { sel_mode = sel; go(S_STAGE); sel = sel_stage; } else if (sel == 3) { garage = 1; sel_mode = 0; go(S_CAR); } else if (sel == 4) go(S_SET); else quitf = 1; }
        break; }
    case S_STAGE: if (LF_) mv(&sel, 1, NSTAGES); if (RT_) mv(&sel, -1, NSTAGES); if (sel_mode == MODE_RACE && (UP_ || DN_)) { rlen = (rlen + (UP_ ? 1 : 2)) % 3; snd_play(SFX_CLICK, .7f, 0); }
        if (BACK) { snd_play(SFX_BACK, .7f, 0); go(S_MODE); break; }
        if (OK) { if (own_stage >> sel & 1) { sel_stage = sel; snd_play(SFX_SELECT, .8f, 0); two_players = sel_mode > 0; go(S_CAR); } else if (money >= stages[sel].price) { money -= stages[sel].price; own_stage |= 1 << sel; snd_play(SFX_CASH, 1, 0); say("انفتحت الخارطة!"); save(); } else { snd_play(SFX_BACK, .8f, 0); say("فلوسك ما تكفي، اطلعلك طلعة وارجع"); } }
        break;
    case S_CAR: tick_car(); break;
    case S_PLAY: { int i;
        if (anyp() & BIT(B_START)) { quiet(); snd_play(SFX_CLICK, .8f, 0); go(S_PAUSE); break; }
        drive(); for (i = 0; i < nplayers; i++) if (pads[i].pressed & BIT(B_TR)) snd_play(P[i].who ? SFX_HORN2 : SFX_HORN, .8f, i ? .4f : -.4f);
        sim_tick(); cam();
        for (i = 0; i < nplayers; i++) { float r = P[i].dead && P[i].deadt < .35f ? 1 : 0; if (P[i].ground[0] > 0 && P[i].airt == 0 && fabsf(P[i].headvy) > 1.2f) r = mx(r, .4f); pads[i].rumble = r; }
        if (nplayers > 1 && !split) { float gap = fabsf(P[0].b.x - P[1].b.x); float tg = shared_mix > .5f ? (gap > 13 ? 1 : 0) : (gap > 19 ? 1 : 0); shared_mix = tg; }
        if (sim_over()) finish(); break; }
    case S_PAUSE: if (UP_) mv(&sel, -1, 3); if (DN_) mv(&sel, 1, 3); if (nv & BIT(B_START) || BACK) { st = S_PLAY; break; } if (OK) { snd_play(SFX_SELECT, .8f, 0); if (sel == 0) st = S_PLAY; else if (sel == 1) start(); else to_menu(S_MODE); } break;
    case S_RESULT: if (fadein < 1) break; if (LF_ || RT_ || UP_ || DN_) mv(&sel, 1, 2); if (OK) { snd_play(SFX_SELECT, .8f, 0); if (sel == 0) start(); else { int m = mode; to_menu(S_CAR); sel_mode = m; two_players = m > 0; ready[0] = ready[1] = 0; garage = 0; } } if (BACK) to_menu(S_MODE); break;
    case S_SET: if (UP_) mv(&sel, -1, 4); if (DN_) mv(&sel, 1, 4); if (BACK) { snd_play(SFX_BACK, .7f, 0); save(); go(S_MODE); break; } if (OK || LF_ || RT_) { if (sel == 0) music_on ^= 1; else if (sel == 1) sfx_on ^= 1; else if (sel == 2) split ^= 1; else if (OK) { save(); go(S_MODE); break; } apply_opt(); snd_play(SFX_SELECT, .7f, 0); } break;
    }
}
/* ---------------- drawing ---------------- */
#define WH RGB(255, 255, 255)
#define INK RGB(28, 24, 40)
#define GOLD RGB(255, 210, 66)
static void panel(float x, float y, float w, float h, int hot) { g_rrect(x, y + 5, w, h, 18, ALPHA(RGB(0, 0, 0), 90)); g_rrect(x, y, w, h, 18, hot ? RGB(255, 206, 60) : ALPHA(RGB(30, 34, 58), 225)); }
static void moneybox(void) { char b[40]; float w; snprintf(b, sizeof b, "%d", money); w = g_textw(b, 32); panel(34, 26, w + 74, 52, 0); g_circle(62, 52, 17, RGB(190, 130, 20)); g_circle(62, 52, 14, GOLD); g_text(62, 52, 17, RGB(140, 90, 10), A_CENTER, "د"); g_text(88, 52, 32, WH, A_LEFT, b); }
static void hint(const char *s) { float w = g_textw(s, 22); g_rrect(640 - w / 2 - 22, 670, w + 44, 40, 20, ALPHA(RGB(16, 18, 32), 200)); g_text(640, 690, 22, WH, A_CENTER, s); }
static void title(const char *s) { g_texto(640, 60, 52, GOLD, INK, A_CENTER, s); }
static void dim(int a) { g_rect(-400, -400, 2080, 1520, ALPHA(RGB(14, 14, 32), a)); }
static View mkview(int i, float vx, float vy, float vw, float vh) { View v; Player *p = &P[i]; v.vx = vx; v.vy = vy; v.vw = vw; v.vh = vh; v.cx = vx + vw * .43f; v.cy = vy + vh * .58f; v.x = p->camx - 1.6f; v.y = p->camy; v.z = p->camz; return v; }
static void gauge(float x, float y, float r, float f, uint32_t c) { g_circle(x, y, r + 5, ALPHA(INK, 210)); g_arc(x, y, r - 5, 8, PI * .75f, PI * 2.25f, RGB(70, 74, 96)); if (f > .01f) g_arc(x, y, r - 5, 8, PI * .75f, PI * (.75f + 1.5f * f), c); { float a = PI * (.75f + 1.5f * f); g_line(x, y, x + cosf(a) * (r - 14), y + sinf(a) * (r - 14), 4, WH); } g_circle(x, y, 6, WH); }
static void hud(int i, float x, float y, float w, float h, int full, int side) {
    Player *p = &P[i]; char b[96]; float f = p->fuel / p->fuelmax, L = side == 2 ? x + w * .5f : x, W = side ? w * .5f : w, s = full ? 1 : .82f; uint32_t fc = f > .5f ? RGB(96, 220, 100) : f > .22f ? RGB(255, 196, 50) : RGB(240, 70, 60); int race = mode == MODE_RACE;
    /* portrait + name */
    g_rrect(L + 14, y + 12, 272 * s, 92 * s, 16, ALPHA(INK, 170)); g_circle(L + 58 * s + 4, y + 12 + 46 * s, 38 * s, PC[p->who]);
    { int a0, b0, c0, d0; g_viewport_px(&a0, &b0, &c0, &d0); g_viewport(L + 14, y + 12, 92 * s, 92 * s); draw_portrait(p->who, L + 58 * s + 4, y + 12 + 52 * s, 92 * s, p->dead ? 2 : p->airt > .5f ? 2 : 1); g_begin(); g_viewport(x, y, w, h); }
    if (!race) { g_rrect(L + 112 * s, y + 24, 160 * s, 24 * s, 9, RGB(60, 62, 84)); if (f > .02f && (f > .22f || ((int)(T * 6) & 1))) g_rrect(L + 115 * s, y + 24 + 3 * s, 154 * s * f, 18 * s, 7, fc); g_text(L + 192 * s, y + 24 + 12 * s, 16 * s, WH, A_CENTER, "بانزين"); g_circle(L + 124 * s, y + 24 + 50 * s, 12 * s, GOLD); snprintf(b, sizeof b, "%d", p->coins + p->bonus); g_text(L + 142 * s, y + 24 + 50 * s, 26 * s, WH, A_LEFT, b); }
    else { int place = nplayers > 1 && P[!i].b.x > p->b.x ? 2 : 1; if (p->finished) place = p->place; g_text(L + 270 * s, y + 38 * s, 30 * s, place == 1 ? GOLD : WH, A_RIGHT, nplayers < 2 ? "سباق" : place == 1 ? "الأول" : "الثاني"); snprintf(b, sizeof b, "%d.%02d", (int)(p->finished ? p->finish : game_time), (int)((p->finished ? p->finish : game_time) * 100) % 100); g_text(L + 270 * s, y + 76 * s, 26 * s, WH, A_RIGHT, b); }
    /* distance */
    { float dx = side == 1 ? L + W - 20 : x + w - 24; int d = (int)p->dist; if (side == 1) dx -= 10; snprintf(b, sizeof b, "%d م", race ? cl((int)(race_len - p->b.x), 0, 99999) : d); g_texto(dx, y + 36, 40 * s, WH, INK, A_RIGHT, b); if (!race) { if (best[stage]) snprintf(b, sizeof b, d > best[stage] ? "رقم جديد!" : "الأحسن %d م", best[stage]); else b[0] = 0; g_texto(dx, y + 36 + 34 * s, 20 * s, d > best[stage] && best[stage] ? GOLD : RGB(220, 226, 240), INK, A_RIGHT, b); } else g_texto(dx, y + 36 + 34 * s, 20 * s, RGB(220, 226, 240), INK, A_RIGHT, "باقي للخط"); }
    if (full) { float sp = sqrtf(p->b.vx * p->b.vx + p->b.vy * p->b.vy) * 3.6f; gauge(x + w - 74, y + h - 74, 48, p->rpm, PC[p->who]); snprintf(b, sizeof b, "%d", (int)sp); g_text(x + w - 74, y + h - 40, 20, WH, A_CENTER, b); }
    if (p->msgt > 0) { float k = p->msgt > 1.5f ? 1 + (p->msgt - 1.5f) * 2 : 1; float cx = side ? L + W / 2 : x + w / 2; g_texto(cx, y + h * .3f, 42 * k * s, GOLD, INK, A_CENTER, p->msg); if (p->msgv) { snprintf(b, sizeof b, "+%d", p->msgv); g_texto(cx, y + h * .3f + 40 * s, 32 * s, WH, INK, A_CENTER, b); } }
    { float cx = side ? L + W / 2 : x + w / 2, cy = y + h * .3f; if (p->dead) { g_texto(cx, cy, 50 * s, RGB(255, 110, 90), INK, A_CENTER, p->dead == DEAD_FUEL ? "خلص البانزين!" : p->who ? "أخ راسي! صاح أحمد" : "أخ راسي! صاح سلام"); if (mode == MODE_TOGETHER && nplayers > 1 && !P[!i].dead) g_texto(cx, cy + 46 * s, 26 * s, WH, INK, A_CENTER, "اصبر، صاحبك دا يرجّعك..."); }
      else if (p->fuel <= 0 && !race) g_texto(cx, cy, 34 * s, RGB(255, 150, 90), INK, A_CENTER, "خلص البانزين، ادعي بنزلة!"); if (p->finished) g_texto(cx, cy, 54 * s, GOLD, INK, A_CENTER, p->place == 1 ? "فزت بيها!" : "وصلت!"); }
}
#define H_ON (!demo && (st == S_PLAY || st == S_PAUSE))
static void draw_play(void) {
    int i;
    if (nplayers == 1) { View v = mkview(0, 0, 0, 1280, 720); draw_world(&v, 0); if (H_ON) hud(0, 0, 0, 1280, 720, 1, 0); }
    else if (shared_mix > .5f && !demo) { for (i = 0; i < 2; i++) { View v = mkview(i, 0, i * 361.f, 1280, 359); draw_world(&v, i); if (H_ON) hud(i, 0, i * 361.f, 1280, 359, 0, 0); } g_begin(); g_rect(0, 358, 1280, 4, INK); }
    else {
        View v = mkview(0, 0, 0, 1280, 720); float a = P[0].b.x, b = P[1].b.x, gap = fabsf(a - b); v.x = (a + b) * .5f + (demo ? 0 : 2.4f); v.y = (P[0].camy + P[1].camy) * .5f; v.cx = 640; v.z = 1280 / (gap + 17); if (v.z > 48) v.z = 48; { static float sz = 40; sz += (v.z - sz) * .06f; v.z = sz; } if (demo) { v.z = 44; v.x = P[0].camx; v.y = P[0].camy + 1.5f; }
        draw_world(&v, 0); if (H_ON) { hud(0, 0, 0, 1280, 720, 0, 2); hud(1, 0, 0, 1280, 720, 0, 1); }
    }
    g_begin();
    if (!demo && countdown > 0) { char b[8]; int c = (int)countdown; float f = countdown - c; snprintf(b, sizeof b, "%d", c); if (c > 0) g_texto(640, 330, 130 + f * 70, GOLD, INK, A_CENTER, b); } else if (!demo && mode == MODE_RACE && game_time < .9f) g_texto(640, 330, 150, RGB(120, 255, 140), INK, A_CENTER, "يلا!");
    if (!demo && game_time < 5 && mode != MODE_RACE && st == S_PLAY) { g_btn_player = 0; hint("\x08 أو \x01 بانزين، \x07 أو \x03 بريك ورجوع، وبالهوا يميّلون السيارة"); }
}
static void logo(float y, float s) { g_texto(640, y, 92 * s, GOLD, INK, A_CENTER, "سلام وأحمد"); g_texto(640, y + 82 * s, 50 * s, WH, INK, A_CENTER, "طلعات وگلبات"); }
static void menu_items(const char *const *it, int n, float y, float w, float h) { int i; for (i = 0; i < n; i++) { float yy = y + i * (h + 12); int hot = i == sel; float gx = hot ? sinf(T * 5) * 3 : 0; panel(640 - w / 2 - gx, yy, w + gx * 2, h, hot); g_text(640, yy + h / 2, h * .52f, hot ? INK : WH, A_CENTER, it[i]); } }
static void draw_carsel(void) {
    int i, np = sel_mode ? 2 : 1; dim(150); title(garage ? "الكراج" : "اختار سيارتك"); moneybox();
    for (i = 0; i < np; i++) {
        float w = np == 1 ? 860 : 590, x = np == 1 ? 210 : i ? 32 : 658, y = 108, h = 548; int c = cur[i], own = own_car >> c & 1, u, who = np == 1 ? hero_solo : i; const CarDef *d = &cars[c]; float cx = x + w / 2; char b[80];
        g_btn_player = i; panel(x, y, w, h, 0); g_rrect(x, y, w, 8, 4, PC[who]);
        { int a0 = 26; g_rrect(x + 20, y + 24, w - 40, 226, 14, RGB(66, 78, 118)); g_rrect(x + 20, y + 196, w - 40, 54, 14, RGB(88, 92, 104)); (void)a0; }
        g_viewport(x + 20, y + 24, w - 40, 226); draw_car_preview(c, who, cx, y + 170, np == 1 ? 78 : 66, T); g_begin();
        if (!own) { g_rrect(x + 20, y + 24, w - 40, 226, 14, ALPHA(RGB(10, 10, 24), 120)); snprintf(b, sizeof b, "%d دينار", d->price); g_texto(cx, y + 60, 34, money >= d->price ? RGB(140, 255, 140) : RGB(255, 150, 130), INK, A_CENTER, b); }
        g_text(x + w - 34, y + 48, 24, PC[who], A_RIGHT, PN[who]); g_tri(x + 34, y + 140, x + 54, y + 124, x + 54, y + 156, WH); g_tri(x + w - 34, y + 140, x + w - 54, y + 124, x + w - 54, y + 156, WH);
        g_text(cx, y + 278, 36, GOLD, A_CENTER, d->name); g_text(cx, y + 310, 20, RGB(206, 212, 232), A_CENTER, d->desc);
        if (own) {
            for (u = 0; u < 5; u++) { float ry = y + 334 + u * 40, rx = x + 24, rw = w - 48; int hot = col[i] == u && !ready[i], k; if (garage && u == 0) { if (hot) g_rrect(rx, ry, rw, 36, 10, ALPHA(WH, 50)); g_text(cx, ry + 18, 20, RGB(190, 198, 220), A_CENTER, "انزل حتى تطوّرها"); continue; }
                g_rrect(rx, ry, rw, 36, 10, hot ? RGB(255, 206, 60) : ALPHA(WH, 26));
                if (u == 0) g_text(cx, ry + 18, 24, ready[i] ? RGB(140, 255, 140) : hot ? INK : WH, A_CENTER, ready[i] ? "جاهز! ننتظر الثاني..." : "يلا نطلع!");
                else { int l = upg[c][u - 1]; g_text(rx + rw - 14, ry + 18, 21, hot ? INK : WH, A_RIGHT, upg_name[u - 1]); for (k = 0; k < MAXLVL; k++) g_rrect(rx + rw - 176 - k * 21, ry + 11, 17, 14, 4, k < l ? RGB(86, 214, 110) : hot ? RGB(196, 150, 40) : RGB(78, 84, 116)); if (l < MAXLVL) snprintf(b, sizeof b, "%d", upcost(c, u - 1)); else snprintf(b, sizeof b, "كامل"); g_text(rx + 14, ry + 18, 21, hot ? INK : l < MAXLVL && money < upcost(c, u - 1) ? RGB(240, 140, 120) : GOLD, A_LEFT, b); } }
        } else { g_rrect(cx - 150, y + 400, 300, 60, 16, money >= d->price ? RGB(70, 190, 90) : RGB(96, 100, 120)); g_text(cx, y + 430, 28, WH, A_CENTER, "\x01 اشتريها"); }
    }
    g_btn_player = 0; if (np == 1) hint("\x04 بدّل البطل      \x01 اختيار      \x02 رجوع"); else hint("كل لاعب يختار سيارته بيده، ومن يجهزون الاثنين نطلع");
}
void game_draw(void) {
    int i; g_begin(); if (fb_w * 9 != fb_h * 16) { int y; for (y = 0; y < fb_h; y++) memset(fb + y * fb_stride, 0, fb_w * 4); }
    draw_play();
    g_btn_player = 0;
    switch (st) {
    case S_TITLE: g_vgrad(0, 0, 1280, 330, ALPHA(RGB(20, 16, 50), 170), ALPHA(RGB(20, 16, 50), 0)); logo(130 + sinf(T * 2) * 5, 1.15f); { float a = .75f + .25f * sinf(T * 5); g_texto(640, 640, 34, ALPHA(WH, (int)(255 * a)), INK, A_CENTER, "اضغط \x01 حتى نطلع"); } break;
    case S_MODE: { static const char *it[] = {"طلعة لواحد", "نطلع سوية (لاعبين)", "سباق سلام وأحمد (لاعبين)", "الكراج", "الإعدادات", "طلوع"}; dim(110); logo(76, .72f); moneybox(); menu_items(it, plat_is_console() ? 5 : 6, 206, 520, 60); g_circle(180, 420, 120, PC[0]); g_circle(1100, 420, 120, PC[1]); g_viewport(60, 300, 240, 240); draw_portrait(0, 180, 440, 290, 1); g_begin(); g_viewport(980, 300, 240, 240); draw_portrait(1, 1100, 440, 290, 1); g_begin(); g_texto(180, 570, 38, PC[0], INK, A_CENTER, "سلام"); g_texto(1100, 570, 38, PC[1], INK, A_CENTER, "أحمد"); hint("\x01 اختيار      \x02 رجوع"); break; }
    case S_STAGE: { dim(150); title("وين نطلع؟"); moneybox(); for (i = 0; i < NSTAGES; i++) { static float sm[NSTAGES]; float tg = 640 - (i - sel) * 356.f, x, w, h, y; char b[80]; int own = own_stage >> i & 1; if (sm[i] == 0) sm[i] = tg; sm[i] += (tg - sm[i]) * .22f; x = sm[i]; w = i == sel ? 380 : 270; h = i == sel ? 262 : 186; y = 340 - h / 2; if (x < -200 || x > 1480) continue;
            g_rrect(x - w / 2 - 7, y - 7, w + 14, h + 14, 14, i == sel ? GOLD : RGB(60, 66, 100)); draw_stage_thumb(i, x - w / 2, y, w, h, T); if (!own) { g_rect(x - w / 2, y, w, h, ALPHA(RGB(10, 10, 24), 140)); snprintf(b, sizeof b, "%d دينار", stages[i].price); g_texto(x, y + h / 2, i == sel ? 36 : 26, money >= stages[i].price ? RGB(140, 255, 140) : RGB(255, 160, 140), INK, A_CENTER, b); }
            g_texto(x, y + h + 34, i == sel ? 36 : 24, i == sel ? GOLD : WH, INK, A_CENTER, stages[i].name); if (i == sel) { g_text(x, y + h + 72, 22, WH, A_CENTER, stages[i].desc); if (sel_mode != MODE_RACE) { if (best[i]) { snprintf(b, sizeof b, "أحسن مسافة: %d م", best[i]); g_text(x, y + h + 102, 22, RGB(170, 230, 255), A_CENTER, b); } } else { snprintf(b, sizeof b, "طول السباق: %d م", rlen == 0 ? 500 : rlen == 1 ? 1000 : 2000); g_text(x, y + h + 104, 26, RGB(170, 230, 255), A_CENTER, b); } } }
        hint(sel_mode == MODE_RACE ? "\x0d \x0e طول السباق      \x01 اختيار      \x02 رجوع" : "\x0f \x10 بدّل الخارطة      \x01 اختيار      \x02 رجوع"); break; }
    case S_CAR: draw_carsel(); break;
    case S_PAUSE: { static const char *it[] = {"كمّل", "من الأول", "القائمة"}; dim(150); title("استراحة چاي"); menu_items(it, 3, 230, 420, 70); break; }
    case S_RESULT: { static const char *it[] = {"مرة ثانية", "الكراج والسيارات"}; char b[96]; dim(165);
        title(mode == MODE_RACE && nplayers > 1 ? (winner_prev ? "فاز أحمد بالسباق!" : "فاز سلام بالسباق!") : newbest ? "رقم قياسي جديد!" : mode == MODE_RACE ? "خلص السباق" : P[0].dead == DEAD_FUEL ? "خلص البانزين" : "خلصت الطلعة");
        for (i = 0; i < nplayers; i++) { Player *p = &P[i]; float w = 480, x = nplayers == 1 ? 400 : i ? 130 : 670, y = 122; panel(x, y, w, 370, 0); g_rrect(x, y, w, 8, 4, PC[p->who]); g_circle(x + w - 76, y + 84, 56, PC[p->who]); g_viewport(x + w - 140, y + 20, 128, 122); draw_portrait(p->who, x + w - 76, y + 92, 130, nplayers > 1 && i != winner_prev ? 0 : 2); g_begin(); g_text(x + w - 150, y + 62, 36, PC[p->who], A_RIGHT, PN[p->who]); g_text(x + w - 150, y + 102, 21, RGB(200, 206, 226), A_RIGHT, cars[p->car].name);
#define ROW(k, l, ...) do { snprintf(b, sizeof b, __VA_ARGS__); g_text(x + w - 28, y + 176 + (k) * 38, 24, RGB(206, 212, 232), A_RIGHT, l); g_text(x + 28, y + 176 + (k) * 38, 26, WH, A_LEFT, b); } while (0)
            if (mode == MODE_RACE) { if (p->finished) ROW(0, "الوقت", "%d.%02d", (int)p->finish, (int)(p->finish * 100) % 100); else ROW(0, "الوقت", "ما وصل"); } else ROW(0, "المسافة", "%d م", (int)p->dist); ROW(1, "الفلوس", "%d", p->coins); ROW(2, "الحركات", "%d", p->bonus); if (nplayers > 1 && mode == MODE_RACE) ROW(3, "انتصارات اليوم", "%d", wins[i]); else ROW(3, "الگلبات", "%d", p->flips);
            g_rect(x + 28, y + 314, w - 56, 2, RGB(90, 98, 140)); snprintf(b, sizeof b, "+%d", earned[i]); g_text(x + w - 28, y + 342, 26, GOLD, A_RIGHT, "المجموع"); g_text(x + 28, y + 342, 32, GOLD, A_LEFT, b); }
        for (i = 0; i < 2; i++) { float x = i ? 330 : 650; int hot = sel == i; panel(x, 520, 300, 66, hot); g_text(x + 150, 553, 30, hot ? INK : WH, A_CENTER, it[i]); } moneybox(); hint("\x01 اختيار      \x02 القائمة"); break; }
    case S_SET: { char a[4][96]; const char *it[4]; dim(140); title("الإعدادات"); snprintf(a[0], 96, "الموسيقى: %s", music_on ? "شغّالة" : "مطفية"); snprintf(a[1], 96, "الأصوات: %s", sfx_on ? "شغّالة" : "مطفية"); snprintf(a[2], 96, "لعب اثنين: %s", split ? "شاشة مقسومة دايماً" : "شاشة وحدة، تنقسم من يبتعدون"); snprintf(a[3], 96, "رجوع"); for (i = 0; i < 4; i++) it[i] = a[i]; menu_items(it, 4, 200, 640, 66); hint("\x01 تغيير      \x02 رجوع"); break; }
    }
    if (toastt > 0 && st != S_PLAY) { float w = g_textw(toast, 28); g_rrect(640 - w / 2 - 30, 336, w + 60, 60, 20, RGB(20, 22, 40)); g_rrect(640 - w / 2 - 26, 340, w + 52, 52, 17, RGB(255, 206, 60)); g_text(640, 366, 28, INK, A_CENTER, toast); }
    if (fadein < 1) g_rect(-400, -400, 2080, 1520, ALPHA(RGB(14, 14, 32), (int)(190 * (1 - fadein))));
}
