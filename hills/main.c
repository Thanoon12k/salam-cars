#include "hills.h"
const char *game_title = "Salam & Ahmad: Tal'at w Galbat", *game_id = "SLMHILL01";
enum { S_TITLE, S_MODE, S_STAGE, S_CAR, S_PLAY, S_PAUSE, S_RESULT, S_SET };
static int st = S_TITLE, sel, quitf, garage, winner_prev; static float T, fadein = 1;
static int money, own_car = 3, own_stage = 1, best[NSTAGES], bestrace[NSTAGES], total_flips, last_car[2] = {0, 1}, wins[2];
static int split = 1, music_on = 1, sfx_on = 1, rlen = 1;      /* split: 1 always split, 0 shared with auto split */
static int sel_stage, sel_mode, cur[2], ready[2], col[2]; static char toast[128]; static float toastt; static float shared_mix = 0; static int earned[2], newbest, demo;
static const uint32_t PC[2] = {RGB(92, 196, 201), RGB(240, 145, 62)};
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
    if (money < 0) money = 0; own_car = (own_car | 3) & ((1 << NCARS) - 1); own_stage = (own_stage | 1) & ((1 << NSTAGES) - 1); rlen = cl(rlen, 0, 2);
}
static void apply_opt(void) { snd_vol_music = music_on ? .6f : 0; snd_vol_sfx = sfx_on ? .85f : 0; }
void game_init(void) { snd_init(); load(); if (getenv("HILL_OPEN")) { own_car = (1 << NCARS) - 1; own_stage = (1 << NSTAGES) - 1; money = 90000; }      /* test switch: everything open */
    apply_opt(); snd_music(0); sim_start(0, MODE_SOLO, 1); draw_init(); demo = 1; }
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
static float mx(float a, float b) { return a > b ? a : b; }
static void start(void) { int i, np = sel_mode ? 2 : 1; for (i = 0; i < np; i++) { P[i].car = cur[i]; P[i].who = np == 1 ? P[0].who : i; last_car[i] = cur[i]; } race_len = rlen == 0 ? 500 : rlen == 1 ? 1000 : 2000; sim_start(sel_stage, sel_mode, np); for (i = 0; i < np; i++) snd_engine_start(i); demo = 0; two_players = np > 1; snd_music(stages[sel_stage].music); go(S_PLAY); shared_mix = split ? 1 : 0; }
static int hero_solo;
static void cam(void) {
    int i; for (i = 0; i < nplayers; i++) { Player *p = &P[i]; float sp = sqrtf(p->b.vx * p->b.vx + p->b.vy * p->b.vy), tz = 62 - sp * .9f, tx = p->b.x + 3.2f + p->b.vx * .22f, ty = p->b.y + .5f; if (tz < 40) tz = 40; if (nplayers > 1) tz *= .84f; p->camx += (tx - p->camx) * .12f; p->camy += (ty - p->camy) * .1f; p->camz += (tz - p->camz) * .03f; }
}
static int upcost(int car, int u) { int l = upg[car][u]; return (int)(900 * (1 + .45f * car) * (l + 1) * (1 + l * .55f)) / 100 * 100; }
static void quiet(void) { snd_engine(0, 0, 0, -1, 0); snd_engine(1, 0, 0, -1, 0); snd_skid(0, 0); snd_skid(1, 0); snd_wind(0); pads[0].rumble = pads[1].rumble = 0; }
static void finish(void) {
    int i; earned[0] = earned[1] = 0; newbest = 0;
    for (i = 0; i < nplayers; i++) { int d = (int)P[i].dist; earned[i] = P[i].coins + P[i].bonus + d; money += earned[i]; total_flips += P[i].flips; if (mode != MODE_RACE) { if (d > best[stage]) { best[stage] = d; newbest = 1; } } else if (P[i].finished && rlen == 1) { int t = (int)(P[i].finish * 100); if (!bestrace[stage] || t < bestrace[stage]) { bestrace[stage] = t; newbest = 1; } } }
    winner_prev = -1; if (mode == MODE_RACE && nplayers > 1) { winner_prev = !P[0].finished && !P[1].finished ? (P[0].dist >= P[1].dist ? 0 : 1) : P[0].finished && (!P[1].finished || P[0].finish <= P[1].finish) ? 0 : 1; wins[winner_prev]++; } else if (nplayers > 1) winner_prev = P[0].dist >= P[1].dist ? 0 : 1;
    save(); quiet(); if (newbest) snd_play(SFX_WIN, .8f, 0); else if (mode == MODE_RACE && (P[0].finished || P[1].finished)) snd_play(SFX_CASH, .7f, 0);      /* the winner had his tune at the line */ else snd_play(SFX_LOSE, .6f, 0); go(S_RESULT); for (i = 0; i < 2; i++) pads[i].rumble = 0;
}
static void payout(void) { int i; if (demo) return; for (i = 0; i < nplayers; i++) { money += P[i].coins + P[i].bonus + (int)P[i].dist; total_flips += P[i].flips; if (mode != MODE_RACE && (int)P[i].dist > best[stage]) best[stage] = (int)P[i].dist; } save(); }      /* leaving from the pause menu keeps what was earned */
static void to_menu(int s) { quiet(); demo = 1; two_players = 0; P[0].car = 0; P[0].who = 0; sim_start(0, MODE_SOLO, 1); snd_music(0); go(s); }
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
        if (UP_) mv(&col[i], -1, 5); if (DN_) mv(&col[i], 1, 5); if (garage && !col[i]) col[i] = UP_ ? 4 : 1;
        if (OK) {
            if (!owned) { if (money >= cars[c].price) { money -= cars[c].price; own_car |= 1 << c; snd_play(SFX_CASH, 1, 0); say("مبروك السيارة الجديدة!"); save(); } else { snd_play(SFX_BACK, .8f, 0); say("فلوسك ما تكفي، اطلعلك طلعة وارجع"); } }
            else if (col[i] == 0) { if (garage) continue; ready[i] = 1; snd_play(SFX_SELECT, .9f, 0); }
            else { int u = col[i] - 1, k = upcost(c, u); if (upg[c][u] >= MAXLVL) say("هاي وصلت حدها"); else if (money >= k) { money -= k; upg[c][u]++; snd_play(SFX_CASH, .9f, 0); save(); } else { snd_play(SFX_BACK, .8f, 0); say("فلوسك ما تكفي، اطلعلك طلعة وارجع"); } }
        }
    }
    if (st == S_CAR && ready[0] && (np == 1 || ready[1])) { P[0].who = np == 1 ? hero_solo : 0; start(); }
}
void game_tick(void) {
    uint32_t nv; navs(); nv = nav[0] | nav[1]; T += 1 / 60.f; if (fadein < 1) fadein += .06f; if (toastt > 0) toastt -= 1 / 60.f;
    switch (st) {
    case S_TITLE: if (OK || nv & BIT(B_START)) { snd_play(SFX_SELECT, .9f, 0); go(S_MODE); } break;
    case S_MODE: { int n = plat_is_console() ? 5 : 6;
        if (UP_) mv(&sel, -1, n); if (DN_) mv(&sel, 1, n); if (BACK) { snd_play(SFX_BACK, .7f, 0); go(S_TITLE); break; }
        if (OK) { snd_play(SFX_SELECT, .8f, 0); garage = 0; ready[0] = ready[1] = 0; col[0] = col[1] = 0; cur[0] = last_car[0]; cur[1] = last_car[1];
            if (sel < 3) { sel_mode = sel; go(S_STAGE); sel = sel_stage; } else if (sel == 3) { garage = 1; col[0] = 1; sel_mode = 0; go(S_CAR); } else if (sel == 4) go(S_SET); else quitf = 1; }
        break; }
    case S_STAGE: if (LF_) mv(&sel, 1, NSTAGES); if (RT_) mv(&sel, -1, NSTAGES); if (sel_mode == MODE_RACE && (UP_ || DN_)) { rlen = (rlen + (UP_ ? 1 : 2)) % 3; snd_play(SFX_CLICK, .7f, 0); }
        if (BACK) { snd_play(SFX_BACK, .7f, 0); go(S_MODE); break; }
        if (OK) { if (own_stage >> sel & 1) { sel_stage = sel; snd_play(SFX_SELECT, .8f, 0); two_players = sel_mode > 0; go(S_CAR); } else if (money >= stages[sel].price) { money -= stages[sel].price; own_stage |= 1 << sel; snd_play(SFX_CASH, 1, 0); say("انفتحت الخارطة!"); save(); } else { snd_play(SFX_BACK, .8f, 0); say("فلوسك ما تكفي، اطلعلك طلعة وارجع"); } }
        break;
    case S_CAR: tick_car(); break;
    case S_PLAY: { int i;
        if (anyp() & BIT(B_START) || plat_stop) { quiet(); snd_play(SFX_CLICK, .8f, 0); go(S_PAUSE); break; }
        drive(); for (i = 0; i < nplayers; i++) if (pads[i].pressed & BIT(B_TR)) snd_play(P[i].who ? SFX_HORN2 : SFX_HORN, .8f, nplayers > 1 ? (i ? -.4f : .4f) : 0);
        sim_tick(); cam();
        for (i = 0; i < nplayers; i++) { float r = P[i].dead && P[i].deadt < .35f ? 1 : 0; if (P[i].ground[0] > 0 && P[i].airt == 0 && fabsf(P[i].headvy) > 1.2f) r = mx(r, .4f); pads[i].rumble = r; }
        if (nplayers > 1 && !split) { float gap = fabsf(P[0].b.x - P[1].b.x); float tg = shared_mix > .5f ? (gap > 13 ? 1 : 0) : (gap > 19 ? 1 : 0); shared_mix = tg; }
        if (sim_over()) finish(); break; }
    case S_PAUSE: if (UP_) mv(&sel, -1, 3); if (DN_) mv(&sel, 1, 3); if (nv & BIT(B_START) || BACK) { st = S_PLAY; break; } if (OK) { snd_play(SFX_SELECT, .8f, 0); if (sel == 0) st = S_PLAY; else if (sel == 1) { payout(); start(); } else { payout(); to_menu(S_MODE); } } break;
    case S_RESULT: { static float held; static int was; if (was != S_RESULT || fadein < 1) held = 0; was = fadein < 1 ? 0 : S_RESULT; held += 1 / 60.f; if (fadein < 1) break; if (LF_ || RT_) mv(&sel, 1, 2); if (held < .6f) break; } if (OK) { snd_play(SFX_SELECT, .8f, 0); if (sel == 0) start(); else { int m = mode; to_menu(S_CAR); sel_mode = m; two_players = m > 0; ready[0] = ready[1] = 0; garage = 0; } } if (BACK) to_menu(S_MODE); break;
    case S_SET: if (UP_) mv(&sel, -1, 4); if (DN_) mv(&sel, 1, 4); if (BACK) { snd_play(SFX_BACK, .7f, 0); save(); go(S_MODE); break; } if (OK || LF_ || RT_) { if (sel == 0) music_on ^= 1; else if (sel == 1) sfx_on ^= 1; else if (sel == 2) split ^= 1; else if (OK) { save(); go(S_MODE); break; } apply_opt(); snd_play(SFX_SELECT, .7f, 0); } break;
    }
}
/* ---------------- drawing ---------------- */
/* safe area on a television: x 64..1216, y 36..684; no text under 24 px */
#define WH RGB(244, 241, 232)
#define INK RGB(14, 26, 32)
#define SUB RGB(185, 196, 198)
#define GOLD RGB(240, 185, 76)
#define GOOD RGB(143, 208, 138)
#define BAD RGB(255, 122, 104)
#define PAN ALPHA(INK, 212)
static void panel(float x, float y, float w, float h, int hot) { g_rrect(x, y + 3, w, h, 14, ALPHA(RGB(0, 0, 0), 70)); g_rrect(x, y, w, h, 14, hot ? GOLD : PAN); }
static void num(char *b, int n, int v) { if (v >= 1000000) snprintf(b, n, "%d,%03d,%03d", v / 1000000, v / 1000 % 1000, v % 1000); else if (v >= 1000) snprintf(b, n, "%d,%03d", v / 1000, v % 1000); else snprintf(b, n, "%d", v); }
static void purse(float x, float y) { char b[40]; num(b, sizeof b, money); panel(x, y, g_textw(b, 30) + 70, 48, 0); g_circle(x + 28, y + 24, 14, RGB(170, 118, 30)); g_circle(x + 28, y + 24, 11, GOLD); g_text(x + 52, y + 24, 30, WH, A_LEFT, b); }
static void hintat(float cx, float y, const char *s) { float w = g_textw(s, 24); g_rrect(cx - w / 2 - 20, y - 22, w + 40, 44, 14, PAN); g_text(cx, y, 24, WH, A_CENTER, s); }
static void hint(const char *s) { if (toastt > 0) { float w = g_textw(toast, 28); g_rrect(640 - w / 2 - 26, 638, w + 52, 46, 14, GOLD); g_text(640, 661, 28, INK, A_CENTER, toast); } else hintat(640, 662, s); }
static void title(const char *s) { g_texto(640, 66, 48, WH, INK, A_CENTER, s); }
static void dim(int a) { g_rect(-400, -400, 2080, 1520, ALPHA(INK, a)); }
static View mkview(int i, float vx, float vy, float vw, float vh) { View v; Player *p = &P[i]; v.vx = vx; v.vy = vy; v.vw = vw; v.vh = vh; v.cx = vx + vw * .43f; v.cy = vy + vh * .60f; v.x = p->camx - 1.6f; v.y = p->camy; v.z = p->camz; return v; }
static void gauge(float x, float y, float r, float f, uint32_t c) { g_circle(x, y, r + 6, PAN); g_arc(x, y, r - 5, 7, PI * .75f, PI * 2.25f, RGB(66, 82, 90)); if (f > .01f) g_arc(x, y, r - 5, 7, PI * .75f, PI * (.75f + 1.5f * f), c); }
/* one player's display inside the rectangle; the driver sits on the right, as the text runs */
static void hud(int i, float x, float y, float w, float h, int full) {
    Player *p = &P[i]; char b[96]; float f = p->fuel / p->fuelmax, R = x + w, cx = x + w / 2, cy = y + h * .30f; int race = mode == MODE_RACE; if (st == S_RESULT) return; uint32_t fc = f > .5f ? RGB(111, 178, 106) : f > .22f ? RGB(226, 168, 58) : RGB(224, 88, 72);
    panel(R - 318, y, 318, 88, 0); g_ring(R - 46, y + 44, 38, 4, PC[p->who]); draw_portrait(p->who, R - 46, y + 44, 35, p->dead ? 2 : 1);
    if (!race) { float bx = R - 302, bw = 206; g_rrect(bx, y + 12, bw, 30, 8, RGB(48, 62, 70)); if (f > .03f && (f > .22f || ((int)(T * 5) & 1))) g_rrect(bx + 3, y + 15, (bw - 6) * f, 24, 6, fc); g_texto(bx + bw / 2, y + 27, 24, WH, INK, A_CENTER, "بانزين"); g_circle(R - 288, y + 64, 11, GOLD); num(b, sizeof b, p->coins + p->bonus); g_text(R - 270, y + 64, 28, WH, A_LEFT, b); g_text(R - 96, y + 64, 24, PC[p->who], A_RIGHT, PN[p->who]); }
    else { int place = nplayers > 1 && P[!i].b.x > p->b.x ? 2 : 1; float t = p->finished ? p->finish : game_time; if (p->finished) place = p->place; g_text(R - 96, y + 28, 30, place == 1 ? GOLD : WH, A_RIGHT, nplayers < 2 ? "سباق" : place == 1 ? "الأول" : "الثاني"); snprintf(b, sizeof b, "%d.%02d", (int)t, (int)(t * 100) % 100); g_text(R - 302, y + 28, 28, WH, A_LEFT, b); g_text(R - 96, y + 64, 24, PC[p->who], A_RIGHT, PN[p->who]); }
    { int d = (int)p->dist, nb = !race && best[stage] && d > best[stage]; const char *l = b + 40; snprintf(b, 40, "%d م", race ? cl((int)(race_len - p->b.x), 0, 99999) : d); if (race) l = "باقي للخط"; else if (nb) l = "رقم جديد!"; else if (best[stage]) snprintf(b + 40, 50, "الأحسن %d م", best[stage]); else b[40] = 0;
      g_texto(x, y + 22, 42, WH, INK, A_LEFT, b); if (*l) g_texto(x, y + 60, 24, nb ? GOLD : SUB, INK, A_LEFT, l); }
    if (full) { float sp = sqrtf(p->b.vx * p->b.vx + p->b.vy * p->b.vy) * 3.6f; gauge(x + 58, y + h - 58, 52, p->rpm, PC[p->who]); snprintf(b, sizeof b, "%d", (int)sp); g_text(x + 58, y + h - 62, 36, WH, A_CENTER, b); g_texto(x + 124, y + h - 24, 24, SUB, INK, A_LEFT, "كم بالساعة"); }
    if (st != S_PLAY) return;
    if (p->dead) { g_texto(cx, cy, 44, BAD, INK, A_CENTER, p->dead == DEAD_FUEL ? "خلص البانزين!" : p->who ? "أخ راسي! صاح أحمد" : "أخ راسي! صاح سلام"); if (mode == MODE_TOGETHER && nplayers > 1 && !P[!i].dead) g_texto(cx, cy + 44, 26, WH, INK, A_CENTER, "اصبر، صاحبك دا يرجعك..."); }
    else if (p->finished) g_texto(cx, cy, 52, GOLD, INK, A_CENTER, p->place == 1 ? "فزت بيها!" : "وصلت!");
    else if (p->msgt > 0) { float k = p->msgt > 1.5f ? 1 + (p->msgt - 1.5f) * 1.2f : 1; g_texto(cx, cy, 38 * k, GOLD, INK, A_CENTER, p->msg); if (p->msgv) { snprintf(b, sizeof b, "+%d", p->msgv); g_texto(cx, cy + 40, 30, WH, INK, A_CENTER, b); } }
    else if (p->fuel <= 0 && !race) g_texto(cx, cy, 32, BAD, INK, A_CENTER, "خلص البانزين، ادعي بنزلة!");
}
static void keys(int who, float cx, float y) { g_btn_player = who; if (nplayers > 1) { hintat(cx + 158, y, "\x08 بانزين   \x07 بريك ورجوع   \x04 هورن   \x09 استراحة"); hintat(cx - 250, y, "بالهوا: \x08 و \x07 يميلون السيارة"); g_btn_player = 0; return; } hintat(cx, y - 48, "\x08 بانزين   \x07 بريك ورجوع   \x04 هورن   \x09 استراحة"); hintat(cx, y, "بالهوا: \x08 و \x07 يميلون السيارة"); g_btn_player = 0; }
static void tags(void) { float x[2], y[2]; int i; for (i = 0; i < 2; i++) { Player *p = &P[i]; if (!draw_project(p->b.x, p->b.y + cars[p->car].heady + .55f, i ? -1.35f : 1.35f, &x[i], &y[i])) return; } if (fabsf(x[0] - x[1]) < 90 && fabsf(y[0] - y[1]) < 30) y[y[1] < y[0]] -= 30; for (i = 0; i < 2; i++) g_texto(x[i], y[i], 24, PC[P[i].who], INK, A_CENTER, PN[P[i].who]); }
static void draw_play(void) {
    int i, help = st == S_PLAY && (game_time < (best[0] == 0 ? 22 : 5) || countdown > 0);
    if (nplayers == 1) { View v = mkview(0, 0, 0, 1280, 720); draw_world(&v, 0); hud(0, 64, 36, 1152, 648, 1); if (help) keys(0, 640, 662); }
    else if (shared_mix > .5f) { for (i = 0; i < 2; i++) { View v = mkview(i, 0, i * 361.f, 1280, 359); draw_world(&v, i); hud(i, 64, i ? 377 : 36, 1152, 306, 0); if (help) keys(i, 640, i ? 662 : 332); } g_rect(0, 359, 1280, 2, INK); }
    else {
        View v = mkview(0, 0, 0, 1280, 720); float a = P[0].b.x, b = P[1].b.x, gap = fabsf(a - b); static float sz = 40; v.x = (a + b) * .5f + 2.4f; v.y = (P[0].camy + P[1].camy) * .5f; v.cx = 640; v.z = 1280 / (gap + 17); if (v.z > 48) v.z = 48; sz += (v.z - sz) * .06f; v.z = sz;
        draw_world(&v, 0); tags(); hud(0, 660, 36, 556, 648, 0); hud(1, 64, 36, 556, 648, 0); if (help) { keys(0, 940, 662); keys(1, 340, 662); }
    }
    if (countdown > 0) { char b[8]; int c = (int)countdown; float f = countdown - c; snprintf(b, sizeof b, "%d", c); if (c > 0) { if (nplayers > 1 && shared_mix > .5f) { g_texto(640, 176, 90 + f * 40, GOLD, INK, A_CENTER, b); g_texto(640, 536, 90 + f * 40, GOLD, INK, A_CENTER, b); } else g_texto(640, 330, 120 + f * 50, GOLD, INK, A_CENTER, b); } } else if (mode == MODE_RACE && game_time < .9f) g_texto(640, 330, 130, GOOD, INK, A_CENTER, "يلا!");
}
static void logo(float y, float s) { g_texto(640, y, 88 * s, WH, INK, A_CENTER, "سلام وأحمد"); g_texto(640, y + 74 * s, 44 * s, GOLD, INK, A_CENTER, "طلعات وگلبات"); }
static void menu_items(const char *const *it, int n, float cx, float y, float w, float h) { int i; for (i = 0; i < n; i++) { float yy = y + i * (h + 10); int hot = i == sel; panel(cx - w / 2, yy, w, h, hot); g_text(cx, yy + h / 2, 30, hot ? INK : WH, A_CENTER, it[i]); } }
static void draw_carsel(void) {
    int i, np = sel_mode ? 2 : 1; g_vgrad(-400, -400, 2080, 1520, RGB(24, 42, 50), RGB(11, 20, 26)); title(garage ? "الكراج" : np > 1 ? "كل واحد يختار سيارته، ومن تجهزون نطلع" : "اختار سيارتك"); if (np == 1) purse(64, 40); else { char b[40]; num(b, sizeof b, money); g_circle(76, 66, 11, GOLD); g_text(94, 66, 28, WH, A_LEFT, b); }
    for (i = 0; i < np; i++) {
        int c = cur[i], own = own_car >> c & 1, u, who = np == 1 ? hero_solo : i; const CarDef *d = &cars[c]; char b[80];
        float x = np == 1 ? 64 : i ? 64 : 656, w = np == 1 ? 1152 : 560, vx = x, vy = 108, vw = np == 1 ? 700 : w, vh = np == 1 ? 512 : 218, tx = np == 1 ? 784 : x, tw = np == 1 ? 432 : w, tc = tx + tw / 2, ty = np == 1 ? 132 : 350;
        g_btn_player = i; panel(np == 1 ? tx : x, 108, np == 1 ? tw : w, 512, 0); g_clear(vx, vy, vw, vh); draw_garage(c, who, vx, vy, vw, vh, T + i * 9);
        g_rect(vx, vy + vh - 4, vw, 4, PC[who]); g_texto(vx + vw - 18, vy + 26, 28, PC[who], INK, A_RIGHT, PN[who]);
        { float my = vy + vh / 2; g_circle(vx + 34, my, 20, PAN); g_circle(vx + vw - 34, my, 20, PAN); g_tri(vx + 24, my, vx + 40, my - 11, vx + 40, my + 11, WH); g_tri(vx + vw - 24, my, vx + vw - 40, my - 11, vx + vw - 40, my + 11, WH); }
        if (!own) { num(b, 40, d->price); strcat(b, " دينار"); g_texto(vx + vw / 2, vy + vh - 34, 32, money >= d->price ? GOOD : BAD, INK, A_CENTER, b); }
        g_text(tc, ty, 34, GOLD, A_CENTER, d->name); g_text(tc, ty + 34, 24, SUB, A_CENTER, d->desc);
        if (own) for (u = garage; u < 5; u++) {
            float rh = np == 1 ? 66 : 38, ry = ty + (np == 1 ? 66 : 54) + u * (rh + (np == 1 ? 10 : 4)), rx = tx + 16, rw = tw - 32; int hot = col[i] == u && !ready[i], k; uint32_t tc2 = hot ? INK : WH;
            g_rrect(rx, ry, rw, rh, 10, hot ? GOLD : ALPHA(WH, 22));
            if (u == 0) g_text(tc, ry + rh / 2, 26, ready[i] ? GOOD : tc2, A_CENTER, ready[i] ? "جاهز! ننتظر الثاني..." : "يلا نطلع!");
            else { int l = upg[c][u - 1]; float ly = np == 1 ? ry + 22 : ry + rh / 2, by = np == 1 ? ry + 46 : ry + rh / 2 - 7, bx = np == 1 ? rx + rw - 14 : rx + rw - 176, bw = np == 1 ? 34 : 22; g_text(rx + rw - 14, ly, 24, tc2, A_RIGHT, upg_name[u - 1]); for (k = 0; k < MAXLVL; k++) g_rrect(bx - (k + 1) * bw + 4, by, bw - 5, 14, 4, k < l ? hot ? RGB(40, 92, 60) : GOOD : hot ? RGB(196, 146, 52) : RGB(62, 78, 86)); if (l < MAXLVL) num(b, sizeof b, upcost(c, u - 1)); else snprintf(b, sizeof b, "كامل"); g_text(rx + 14, ly, 24, hot ? INK : l < MAXLVL && money < upcost(c, u - 1) ? BAD : GOLD, A_LEFT, b); }
        } else { float ry = ty + (np == 1 ? 190 : 110); g_rrect(tc - 150, ry, 300, 60, 14, money >= d->price ? GOOD : RGB(150, 160, 164)); g_text(tc, ry + 30, 28, INK, A_CENTER, "\x01 اشتري"); }
        if (np > 1) hintat(x + w / 2, 662, own ? "\x0f \x10 السيارة  \x0d \x0e التطوير  \x01 اختيار  \x02 رجوع" : "\x0f \x10 السيارة  \x01 اشتري  \x02 رجوع");
    }
    g_btn_player = 0; if (np == 1) hint(!(own_car >> cur[0] & 1) ? "\x0f \x10 السيارة   \x04 تبديل البطل   \x01 اشتري   \x02 رجوع" : garage ? "\x0f \x10 السيارة   \x0d \x0e القطعة   \x04 تبديل البطل   \x01 تطوير   \x02 رجوع" : "\x0f \x10 السيارة   \x0d \x0e التطوير   \x04 تبديل البطل   \x01 اختيار   \x02 رجوع"); else if (toastt > 0) { float w = g_textw(toast, 28); g_rrect(640 - w / 2 - 26, 84, w + 52, 46, 14, GOLD); g_text(640, 107, 28, INK, A_CENTER, toast); }
}
void game_loading(void) { g_begin(); g_rect(-400, -400, 2080, 1520, INK); g_text(640, 330, 72, WH, A_CENTER, "سلام وأحمد"); g_text(640, 404, 36, GOLD, A_CENTER, "دا نسخن المكاين..."); }
void game_draw(void) {
    int i; g_begin(); g_btn_player = 0;
    if (!demo && st != S_CAR) draw_play(); else if (st != S_CAR) draw_lineup(T);
    g_begin();
    switch (st) {
    case S_TITLE: g_vgrad(0, 0, 1280, 300, ALPHA(INK, 150), ALPHA(INK, 0)); logo(104, 1.1f); hintat(640, 650, "اضغط \x01 حتى نطلع"); break;
    case S_MODE: { static const char *it[] = {"طلعة لواحد", "نطلع سوية (لاعبين)", "سباق سلام وأحمد (لاعبين)", "الكراج", "الإعدادات", "اطلع من اللعبة"}; dim(60); logo(84, .8f); purse(64, 40); menu_items(it, plat_is_console() ? 5 : 6, 640, 208, 430, 58); hint("\x0d \x0e فوگ وجوه      \x01 اختيار      \x02 رجوع"); break; }
    case S_STAGE: { dim(150); title("وين نطلع؟"); purse(64, 40); for (i = 0; i < NSTAGES; i++) { static float sm[NSTAGES]; float tg = 640 - (i - sel) * 392.f, x, w, h, y, k; char b[80]; int own = own_stage >> i & 1; if (sm[i] == 0) sm[i] = tg; sm[i] += (tg - sm[i]) * .22f; x = sm[i]; k = 1 - fabsf(x - 640) / 392; if (k < 0) k = 0; w = 320 + 160 * k; h = w * 9 / 16; y = 300 - h / 2; if (x < -300 || x > 1580) continue;
            g_rrect(x - w / 2 - 5, y - 5, w + 10, h + 10, 15, i == sel ? GOLD : RGB(58, 74, 82)); draw_stage_thumb(i, x - w / 2, y, w, h, own); if (!own) { num(b, 40, stages[i].price); strcat(b, " دينار"); g_texto(x, y + h / 2, 34, money >= stages[i].price ? GOOD : BAD, INK, A_CENTER, b); }
            g_texto(x, y + h + 36, i == sel ? 36 : 28, i == sel ? GOLD : WH, INK, A_CENTER, stages[i].name); if (i == sel) { g_text(x, y + h + 76, 26, WH, A_CENTER, stages[i].desc); b[0] = 0; if (sel_mode == MODE_RACE) snprintf(b, sizeof b, "طول السباق: %d م", rlen == 0 ? 500 : rlen == 1 ? 1000 : 2000); else if (best[i]) snprintf(b, sizeof b, "أحسن مسافة: %d م", best[i]); if (b[0]) g_text(x, y + h + 114, 26, PC[0], A_CENTER, b); } }
        hint(!(own_stage >> sel & 1) ? "\x0f \x10 تبديل الخارطة      \x01 افتحها      \x02 رجوع" : sel_mode == MODE_RACE ? "\x0f \x10 الخارطة      \x0d \x0e طول السباق      \x01 اختيار      \x02 رجوع" : "\x0f \x10 تبديل الخارطة      \x01 اختيار      \x02 رجوع"); break; }
    case S_CAR: draw_carsel(); break;
    case S_PAUSE: { static const char *it[] = {"نكمل", "من الأول", "القائمة"}; dim(150); title("استراحة چاي"); menu_items(it, 3, 640, 240, 420, 66); hint("\x0d \x0e فوگ وجوه      \x01 اختيار      \x02 رجوع"); break; }
    case S_RESULT: { static const char *it[] = {"مرة ثانية", "الكراج والسيارات"}; char b[96]; dim(165);
        title(mode == MODE_RACE && nplayers > 1 ? (winner_prev ? "فاز أحمد بالسباق!" : "فاز سلام بالسباق!") : newbest ? "رقم قياسي جديد!" : mode == MODE_RACE ? "خلص السباق" : P[0].dead == DEAD_FUEL ? "خلص البانزين" : "خلصت الطلعة");
        for (i = 0; i < nplayers; i++) { Player *p = &P[i]; float w = 500, x = nplayers == 1 ? 390 : i ? 110 : 670, y = 112; int k = 0; panel(x, y, w, 424, 0); g_ring(x + w - 74, y + 72, 55, 4, PC[p->who]); draw_portrait(p->who, x + w - 74, y + 72, 52, 1); g_text(x + w - 146, y + 54, 36, PC[p->who], A_RIGHT, PN[p->who]); g_text(x + w - 146, y + 94, 24, SUB, A_RIGHT, cars[p->car].name);
#define ROW(l, ...) do { snprintf(b, sizeof b, __VA_ARGS__); g_text(x + w - 28, y + 166 + k * 40, 26, SUB, A_RIGHT, l); g_text(x + 28, y + 166 + k * 40, 28, WH, A_LEFT, b); k++; } while (0)
            if (mode == MODE_RACE) { if (p->finished) ROW("الوقت", "%d.%02d", (int)p->finish, (int)(p->finish * 100) % 100); else ROW("الوقت", "ما وصل"); } ROW("المسافة", "%d م", (int)p->dist); { char q[24]; num(q, sizeof q, p->coins); ROW("الفلوس", "%s", q); num(q, sizeof q, p->bonus); ROW("الحركات", "%s", q); } if (nplayers > 1 && mode == MODE_RACE) ROW("مرات الفوز", "%d", wins[i]); else ROW("الگلبات", "%d", p->flips);
            g_rect(x + 28, y + 366, w - 56, 2, RGB(70, 86, 94)); b[0] = '+'; num(b + 1, sizeof b - 1, earned[i]); g_text(x + w - 28, y + 396, 28, GOLD, A_RIGHT, "المجموع"); g_text(x + 28, y + 396, 32, GOLD, A_LEFT, b); }
        for (i = 0; i < 2; i++) { float x = i ? 330 : 650; int hot = sel == i; panel(x, 556, 300, 60, hot); g_text(x + 150, 586, 30, hot ? INK : WH, A_CENTER, it[i]); } purse(64, 40); hint("\x0f \x10 تبديل      \x01 اختيار      \x02 القائمة"); break; }
    case S_SET: { char a[4][96]; const char *it[4]; dim(110); title("الإعدادات"); snprintf(a[0], 96, "الموسيقى: %s", music_on ? "شغالة" : "مطفية"); snprintf(a[1], 96, "الأصوات: %s", sfx_on ? "شغالة" : "مطفية"); snprintf(a[2], 96, "لعب اثنين: %s", split ? "شاشة مقسومة دايما" : "شاشة وحدة، تنقسم من يبتعدون"); snprintf(a[3], 96, "رجوع"); for (i = 0; i < 4; i++) it[i] = a[i]; menu_items(it, 4, 640, 210, 640, 66); hint("\x0d \x0e فوگ وجوه      \x01 تغيير      \x02 رجوع"); break; }
    }
    if (fadein < 1) dim((int)(190 * (1 - fadein)));
}
