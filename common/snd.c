#include "snd.h"
#include <math.h>
#include <string.h>
#include <stdint.h>
#define SR 48000.f
float snd_vol_music = .7f, snd_vol_sfx = .8f;
const char *snd_track_name[TRACKS] = {"مقهى المحلة", "دبكة الونيت", "ليل الشط", "طريق الجبل", "سوگ الجمعة"};
static float sintab[1025]; static uint32_t rng = 12345;
static float noise(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (float)(int32_t)rng * (1 / 2147483648.f); }
static float fsin(float ph) { float x = ph * 1024; int i = (int)x; float f = x - i; i &= 1023; return sintab[i] + (sintab[i + 1] - sintab[i]) * f; }  /* ph in turns, >= 0 */
/* ---- one-shot voices ---- */
typedef struct { int id; float t, ph, ph2, lp, vol, pan; } Voice;
#define NV 14
static Voice vs[NV];
static volatile struct { int id; float vol, pan; } q[32]; static volatile unsigned qw, qr;
void snd_play(int id, float vol, float pan) { if (qw - qr >= 32) return; q[qw & 31].id = id; q[qw & 31].vol = vol; q[qw & 31].pan = pan; __sync_synchronize(); qw++; }
static float ex(float t, float d) { float x = 1 - t / d; return x <= 0 ? 0 : x * x * x; }
static float nlp(Voice *v, float k) { v->lp += (noise() - v->lp) * k; return v->lp; }
static float sfx(Voice *v, float *done) {
    float t = v->t, o = 0, f, L = .3f; v->t += 1 / SR;
#define OSC(fr) (v->ph += (fr) / SR, v->ph -= (int)v->ph, fsin(v->ph))
#define SQ(fr) (v->ph += (fr) / SR, v->ph -= (int)v->ph, v->ph < .5f ? 1.f : -1.f)
#define OSC2(fr) (v->ph2 += (fr) / SR, v->ph2 -= (int)v->ph2, fsin(v->ph2))
#define NLP(k) nlp(v, k)
    switch (v->id) {
    case SFX_COIN: L = .32f; o = (OSC(t < .06f ? 1175 : 1568) + .4f * OSC2(t < .06f ? 2350 : 3136)) * ex(t, L) * .35f; break;
    case SFX_FUEL: L = .55f; f = 300 + 500 * t + 60 * fsin(t * 9); o = OSC(f) * ex(t, L) * .5f + NLP(.2f) * ex(t, .3f) * .5f; break;
    case SFX_CRASH: L = .8f; o = NLP(.35f) * ex(t, .7f) * 1.5f + OSC(90 - 50 * t) * ex(t, .4f) * .9f + (fsin(t * 731) + fsin(t * 1187)) * ex(t, .3f) * .12f; break;
    case SFX_THUD: L = .22f; o = OSC(110 - 200 * t) * ex(t, L) * .9f + NLP(.1f) * ex(t, .08f); break;
    case SFX_CLICK: L = .05f; o = OSC(900) * ex(t, L) * .5f; break;
    case SFX_SELECT: L = .2f; o = OSC(t < .07f ? 660 : 990) * ex(t, L) * .4f; break;
    case SFX_BACK: L = .18f; o = OSC(t < .07f ? 660 : 440) * ex(t, L) * .4f; break;
    case SFX_WIN: { static const float N[5] = {587, 740, 880, 988, 1175}; int k = (int)(t / .13f); if (k > 4) k = 4; L = 1.5f; o = (OSC(N[k]) + .4f * OSC2(N[k] * 2)) * (k == 4 ? ex(t - .52f, .95f) : 1 - .5f * fmodf(t, .13f) / .13f) * .35f; break; }
    case SFX_LOSE: { static const float N[4] = {440, 392, 370, 294}; int k = (int)(t / .2f); if (k > 3) k = 3; L = 1.5f; o = (OSC(N[k]) + .3f * OSC2(N[k] * 1.005f)) * (k == 3 ? ex(t - .6f, .9f) : 1) * .35f; break; }
    case SFX_HORN: L = .38f; o = (SQ(415) + (OSC2(523) > 0 ? 1 : -1)) * .13f * (t > L - .03f ? (L - t) / .03f : 1); v->lp += (o - v->lp) * .3f; o = v->lp; break;
    case SFX_HORN2: L = .5f; o = SQ(t < .14f || (t > .2f && t < .5f) ? 622 : 1) * .2f; if (t > .14f && t < .2f) o = 0; v->lp += (o - v->lp) * .35f; o = v->lp * (t > L - .02f ? (L - t) / .02f : 1); break;
    case SFX_TRICK: L = .5f; o = (OSC(500 + 1400 * t) + .5f * OSC2(750 + 2100 * t)) * ex(t, L) * .35f; break;
    case SFX_DOOR: L = .2f; o = NLP(.18f) * ex(t, .07f) * 1.4f + OSC(150) * ex(t, .1f) * .6f + (t > .06f ? NLP(.4f) * ex(t - .06f, .05f) * .6f : 0); break;
    case SFX_STEP: L = .06f; o = NLP(.12f) * ex(t, L) * .8f; break;
    case SFX_OUCH: L = .28f; f = 330 - 420 * t; o = (OSC(f) + .5f * OSC2(f * 2.02f)) * ex(t, L) * .5f + NLP(.2f) * ex(t, .05f); break;
    case SFX_BEEP: L = .22f; o = OSC(587) * ex(t, L) * .5f; break;
    case SFX_GO: L = .6f; o = (OSC(1175) + .4f * OSC2(1762)) * ex(t, L) * .5f; break;
    case SFX_WARN: L = .3f; o = SQ(t < .1f || t > .15f ? 784 : 1) * .12f * (t > .1f && t < .15f ? 0 : 1) * (t > L - .02f ? (L - t) / .02f : 1); break;
    case SFX_CASH: L = .5f; o = (OSC(t < .09f ? 1319 : 1760) + .5f * OSC2(2637)) * ex(t, L) * .3f + (t < .05f ? noise() * .15f : 0); break;
    case SFX_JUMP: L = .2f; o = OSC(260 + 900 * t) * ex(t, L) * .3f; break;
    case SFX_SPLASH: L = .9f; o = NLP(.25f - .2f * t) * ex(t, L) * 1.8f; break;
    }
    *done = t >= L; return o;
}
/* ---- engines ---- */
#define SLOTS 8
static volatile struct { float rpm, load, vol, skid, pan; int kind, start; } eg[SLOTS];
static struct { float rpm, load, vol, skid, ph, ph2, e, l1, b1, l2, b2, st, run, vh, pn; int sl; } es[SLOTS];      /* st: seconds since the key was turned; run: 1 running, down to 0 as it dies */
/* fire: 24 slots per 720 degrees, digit = strength; f = 2 sin(pi fc / SR); q = 1 / Q; dk = pulse decay per sample */
typedef struct { const char *fire; float idle, red, dk, f1, q1, f2, q2, a2, nz, wh, lv; } Eng;
#define FC(h) ((h) * 1.309e-4f)
enum { NENG = 11 };
static const Eng eng[NENG] = {
    {"9.....8.....9.....8.....", 800, 6000, .985f, FC(170), .55f, FC(620), .45f, .9f, .5f, 0, 0.94f},   /* car, inline 4 */
    {"9.......................", 1100, 7500, .985f, FC(240), .40f, FC(1150), .35f, 1.1f, .6f, 0, 1.38f},  /* trike, single */
    {"9.....7.....8.....7.....", 650, 3400, .970f, FC(120), .50f, FC(1500), .60f, 1.3f, 1.4f, 0, 1.40f},  /* diesel, inline 4 */
    {"9........8..............", 1200, 10500, .975f, FC(330), .35f, FC(1700), .35f, 1.2f, .5f, 0, 0.96f}, /* motorbike, 270 degree twin */
    {"9.......7.......8.......", 450, 2300, .975f, FC(95), .40f, FC(520), .45f, 1.1f, 1.2f, 0, 1.82f},    /* tractor, 3 cylinder diesel */
    {"........................", 0, 1, 0, FC(100), 1, FC(100), 1, 0, 0, .8f, 0.21f},                      /* electric */
    {"9..6..9..9..6..9..6..6..", 600, 5800, .988f, FC(105), .35f, FC(380), .40f, .9f, .4f, 0, 0.91f},    /* big V8, uneven banks */
    {"9...8...9...8...9...8...", 1000, 9500, .960f, FC(480), .40f, FC(2300), .40f, 1.3f, .35f, 0, 0.58f}, /* sports six */
    {"9.....7.....9.....6.....", 720, 5400, .986f, FC(135), .50f, FC(480), .50f, .9f, .7f, 0, 1.02f},    /* Ahmad's old saloon, deeper */
    {"9...........8...........", 950, 6200, .984f, FC(205), .42f, FC(840), .38f, 1.1f, .7f, 0, 1.18f},   /* buggy, flat twin */
    {"9.....8.....8.....7.....", 620, 3000, .972f, FC(98), .50f, FC(1100), .60f, 1.2f, 1.5f, 0, 1.55f},  /* minibus diesel */
};
static volatile float siren_v, wind_v; static float siren_s, wind_s, siren_ph, siren_t, skid_ph, skid_n, sv, mv, lim = .9f, wlp, wlp2;
void snd_engine(int s, float rpm, float load, float vol, int k) { eg[s].rpm = rpm; eg[s].load = load; eg[s].vol = vol; if (vol > 0) eg[s].kind = k; }      /* a dying engine keeps its own voice */
void snd_engine_start(int s) { eg[s].start = 1; }
#define CRANK .52f
void snd_pan(int s, float p) { eg[s].pan = p; }
void snd_skid(int s, float v) { eg[s].skid = v; }
static volatile float amb_v[3]; void snd_ambience(float traffic, float birds, float market) { amb_v[0] = traffic; amb_v[1] = birds; amb_v[2] = market; }
void snd_siren(float v) { siren_v = v; }
void snd_wind(float v) { wind_v = v; }
/* ---- music: 16-step bars, Karplus-Strong oud, bass and darbuka ---- */
typedef struct { float buf[1024]; int len, pos; float amp, c, x1, y1; } Str;
static Str str_[8]; static int nstr;
static float dumT = 9, takT = 9, dumP, takLp, bassPh, bassF, bassA, bassE, padPh[3], padF[3], padA, clapT = 9;
static volatile int want_track = -1, list_m; static volatile unsigned mus_n; static unsigned mus_seen; static int cur_track = -1, list_t = -1, step; static float stept, fade = 0;
typedef struct { int bpm; const char *drum; int nb; const signed char *mel; const signed char *bass; int root; } Track;
/* semitone offsets from the root, -1 = rest ('hold'); all melodies written for this project */
#define R -1
static const signed char m0[] = { /* hijaz, relaxed */
 0,R,R,R,7,R,R,5,R,R,4,R,5,R,R,R,  8,R,R,7,R,R,4,R,1,R,R,R,0,R,R,R,  5,R,R,R,1,R,4,R,R,R,-2,R,R,R,1,R,  0,R,R,-5,R,R,0,R,R,R,R,R,4,R,5,R,
 8,R,R,R,12,R,R,8,R,R,5,R,R,R,8,R,  10,R,R,8,R,R,10,R,12,R,R,R,10,R,R,R,  7,R,R,5,R,R,10,R,R,R,1,R,-2,R,R,R,  0,R,R,R,7,R,R,R,0,R,R,R,R,R,R,R };
static const signed char b0[] = {0,0,-2,0, 5,5,-2,0};
static const signed char m1[] = { /* fast dance, minor with raised 4th */
 0,R,0,3,R,2,0,R,7,R,6,3,R,2,0,R,  0,R,0,3,R,2,0,R,-2,R,0,2,R,0,R,R,  7,R,7,10,R,8,7,R,6,R,3,6,R,7,R,R,  3,R,2,0,R,-2,0,R,0,R,R,0,R,R,R,R,
 12,R,10,8,R,7,8,R,10,R,8,7,R,6,7,R,  7,R,6,3,R,2,3,R,6,R,3,2,R,0,2,R,  0,R,3,0,R,3,6,R,7,R,6,7,R,10,7,R,  6,R,3,2,R,0,-2,R,0,R,R,0,R,R,R,R };
static const signed char b1[] = {0,-2,3,0, 8,3,0,0};
static const signed char m2[] = { /* slow night, dorian */
 0,R,R,R,3,R,R,R,5,R,R,7,R,R,5,R,  3,R,R,R,2,R,R,R,0,R,R,R,R,R,R,R,  7,R,R,R,9,R,R,10,R,R,9,R,7,R,R,R,  5,R,R,3,R,R,5,R,R,R,R,R,R,R,R,R,
 10,R,R,9,R,R,7,R,5,R,R,R,7,R,R,R,  3,R,R,5,R,R,3,R,2,R,R,R,R,R,-2,R,  0,R,R,2,3,R,R,5,3,R,R,2,R,R,0,R,  -2,R,R,R,0,R,R,R,R,R,R,R,R,R,R,R };
static const signed char b2[] = {0,-2,5,5, 3,-2,-4,0};
static const signed char m3[] = { /* road theme, bright mode with a flat seventh, long-short push */
 0,R,R,0,R,2,R,4,R,R,5,R,4,R,R,R,  R,R,2,R,-2,R,0,R,R,R,R,R,R,R,-3,R,  0,R,R,0,R,2,R,5,R,R,7,R,10,R,R,9,  R,R,7,R,R,5,R,R,7,R,R,R,R,R,R,R,
 10,R,R,R,9,R,10,R,R,7,R,R,5,R,R,R,  9,R,R,R,7,R,9,R,R,5,R,R,4,R,R,R,  5,R,R,4,R,R,2,R,R,5,R,R,-2,R,R,2,  R,R,0,R,R,R,R,R,0,R,2,0,R,R,R,R };
static const signed char b3[] = {0,-2,0,5, -2,5,-2,0};
static const signed char m4[] = { /* market shuffle, phrygian dominant, syncopated */
 0,R,7,R,R,4,R,7,R,R,1,R,5,R,4,R,  R,R,0,R,4,R,R,8,R,7,R,R,4,R,R,R,  0,R,7,R,R,4,R,7,R,R,12,R,8,R,10,R,  R,R,5,R,8,R,R,5,R,10,R,R,8,R,R,R,
 12,R,R,8,R,12,R,R,5,R,8,R,R,10,R,R,  10,R,R,5,R,10,R,R,1,R,5,R,R,4,R,R,  7,R,4,R,R,8,R,4,R,R,7,R,5,R,4,R,  R,R,0,R,4,R,0,R,R,R,7,R,0,R,R,R };
static const signed char b4[] = {0,0,0,5, 5,-2,0,0};
#undef R
/* rests are written as -1 above; real -1 is never used as a pitch */
static const Track tr[TRACKS] = {
    {92, "D.t.t.k.D.k.T.k.", 8, m0, b0, 50}, {128, "D..tD.t.D.tkT.tk", 8, m1, b1, 50}, {78, "D...t..kD...T...", 8, m2, b2, 48},
    {112, "D.k.T.k.D.DkT.kk", 8, m3, b3, 52}, {104, "DkT.tkD.D.tkT.ct", 8, m4, b4, 50}};
void snd_music(int t) { list_m = 0; want_track = t; __sync_synchronize(); mus_n++; }
void snd_music_list(int mask) { list_m = mask; }
static float mtof(float m) { return 440.f * powf(2, (m - 69) / 12.f); }
static void pluck(float f, float amp) {
    Str *s = &str_[nstr]; int i; float l = 0, P = SR / f, d, m = 0, e = 0; nstr = (nstr + 1) % 8; s->len = (int)(P + .2f); if (s->len > 1023) s->len = 1023; d = P + .5f - s->len; s->c = (1 - d) / (1 + d); s->x1 = s->y1 = 0; s->pos = 0; s->amp = amp;
    for (i = 0; i < s->len; i++) { l += (noise() - l) * .55f; s->buf[i] = l; m += l; }
    m /= s->len; for (i = 0; i < s->len; i++) { s->buf[i] -= m; e += s->buf[i] * s->buf[i]; }
    e = .33f / sqrtf(e / s->len + 1e-9f); for (i = 0; i < s->len; i++) s->buf[i] *= e;
}
static float music(float *r) {
    float o = 0, d, sp; int i; const Track *T;
    if (mus_seen != mus_n) { mus_seen = mus_n; __sync_synchronize(); list_t = want_track; }
    if (list_t != cur_track) { fade -= 1 / (SR * .35f); if (fade <= 0) { cur_track = list_t; step = 0; stept = 0; fade = 0; bassA = padA = 0; for (i = 0; i < 8; i++) str_[i].amp = 0; } }
    else if (fade < 1) fade += 1 / (SR * .5f);
    if (cur_track < 0) { *r = 0; return 0; }
    T = &tr[cur_track]; stept -= 1 / SR;
    if (stept <= 0 && list_m && step >= 64 * T->nb) { for (i = 1; i <= TRACKS; i++) if (list_m >> (list_t + i) % TRACKS & 1) { list_t = (list_t + i) % TRACKS; break; } cur_track = list_t; T = &tr[cur_track]; step = 0; stept = 1.6f; }      /* a breath, then the next tune */
    if (stept <= 0) {
        int st = step % 16, bar = (step / 16) % T->nb, rep = (step / (16 * T->nb)) & 3; char c = T->drum[st]; int n = T->mel[bar * 16 + st];
        float sw = (cur_track == 4 || cur_track == 1) ? .06f : 0; stept += 60.f / T->bpm / 4 * (st & 1 ? 1 - sw : 1 + sw);
        if (c == 'D') dumT = dumP = 0; else if (c == 'T') { takT = 0; takLp = 1; } else if (c == 't') { takT = 0; takLp = .55f; } else if (c == 'k') { takT = 0; takLp = .28f; } else if (c == 'c') clapT = 0;
        if (rep == 3 && (st & 1) && bar == T->nb - 1) { takT = 0; takLp = .5f; }
        if (n != -1 && !(rep == 2 && bar < 4 && cur_track != 2)) { pluck(mtof(T->root + 12 + n), .8f); if (rep & 1) pluck(mtof(T->root + n), .45f); }
        else if (n == -1 && cur_track != 2 && (st & 3) == 2) pluck(mtof(T->root), .16f);
        if (st % 4 == 0 || (st == 14 && cur_track != 2)) { bassF = mtof(T->root - 12 + T->bass[bar]); bassA = st ? .75f : 1; }
        if (st == 0) { float b = T->root + 12 + T->bass[bar]; padF[0] = mtof(b); padF[1] = mtof(b + 7); padF[2] = mtof(b + 12); }
        step++;
    }
    for (i = 0; i < 8; i++) if (str_[i].amp > 0) { Str *s = &str_[i]; int nx = s->pos + 1 >= s->len ? 0 : s->pos + 1; float x, y = s->buf[s->pos]; x = (y + s->buf[nx]) * .4975f; s->y1 = s->c * (x - s->y1) + s->x1; s->x1 = x; s->buf[s->pos] = s->y1; s->pos = nx; o += y * s->amp * .85f; }
    *r = o * .75f; sp = o;
    dumT += 1 / SR; takT += 1 / SR; clapT += 1 / SR; d = 0;
    if (dumT < .35f) { dumP += (62 + 90 * ex(dumT, .06f)) / SR; dumP -= (int)dumP; d += fsin(dumP) * ex(dumT, .35f) * .85f; }
    if (takT < .09f) { float n = noise(); d += (n * .5f + fsin(fmodf(takT * 1900, 1)) * .4f) * ex(takT, .09f) * takLp * .55f; }
    if (clapT < .12f) d += noise() * ex(clapT, .12f) * .3f;
    bassA *= .99993f; bassE += (bassA - bassE) * .005f; bassPh += bassF / SR; bassPh -= (int)bassPh; d += (fsin(bassPh) + .25f * fsin(fmodf(bassPh * 2, 1))) * bassE * .3f;
    padA += ((step > 0 && (cur_track == 2 || cur_track == 3) ? .05f : 0) - padA) * .00003f; if (padA < 1e-5f && step == 0) padA = 0;
    if (padA > 0) { for (i = 0; i < 3; i++) { padPh[i] += padF[i] * (1 + i * .0015f) / SR; padPh[i] -= (int)padPh[i]; d += (padPh[i] * 2 - 1) * padA * .5f; } }
    *r = (*r + d) * fade * .42f; return (sp + d) * fade * .42f;
}
void snd_init(void) { int i; for (i = 0; i <= 1024; i++) sintab[i] = sinf(i / 1024.f * 6.2831853f); for (i = 0; i < NV; i++) vs[i].id = -1; }
/* ---- place sounds, all synthesised ---- */
typedef struct { float ph, f0, f1, f2, t1, t2, syl, sr, l1, b1, l2, b2, pan, on; } Talk;
static Talk tk[6]; static float th1, th2, thl, thb, tht, thg = .5f, bt, bph, bd, bf, bgap = .5f, bamp, bpan; static int bn;
static float rnd01(void) { return noise() * .5f + .5f; }
static void ambience(float traffic, float birds, float market, float *L, float *Rr) {
    int i; float n = noise(), o;
    /* traffic hum: brown noise under 220 Hz, a 95 Hz body and a slow swell every 4 to 9 s */
    th1 += (n - th1) * FC(220) * .5f; th2 += (th1 - th2) * FC(220) * .5f; thl += FC(95) * thb; thb += FC(95) * (th1 - thl - .7f * thb);
    if ((tht -= 1 / SR) <= 0) { tht = 4 + 5 * rnd01(); thg = .45f + .55f * rnd01(); } { static float g = .5f; g += (thg - g) * .00002f; o = (th2 * 1.4f + thb * 1.6f) * g * traffic; } *L += o; *Rr += o;
    /* birds: 3 to 7 chirps of 45 to 90 ms, 2.8 to 4.6 kHz, falling or rising a third, phrase gap 2 to 6 s */
    bt += 1 / SR;
    if (bn > 0 && bt >= bd + bgap) { bn--; bt = 0; bd = .045f + .045f * rnd01(); bgap = bn ? .03f + .05f * rnd01() : 2 + 4 * rnd01(); } else if (bn == 0 && bt >= bd + bgap) { bn = 3 + (int)(4.9f * rnd01()); bt = 0; bf = 2800 + 1800 * rnd01(); bpan = noise() * .8f; bamp = .5f + .5f * rnd01(); bd = .05f; bgap = .04f; }
    if (bt < bd) { float u = bt / bd, e = 4 * u * (1 - u); bph += (bf * (1.12f - .24f * u) + 60 * fsin(fmodf(bt * 38, 1))) / SR; bph -= (int)bph; o = fsin(bph) * e * e * bamp * .10f * birds; *L += o * (1 - .5f * (bpan > 0 ? bpan : 0)); *Rr += o * (1 + .5f * (bpan < 0 ? bpan : 0)); }
    /* market murmur: 6 buzz voices, two wandering vowels each, 3 to 5.5 syllables a second, no consonants so no words */
    for (i = 0; i < 6; i++) { Talk *t = &tk[i]; float x, e;
        if (t->f0 == 0) { t->f0 = 105 + 24 * i; t->sr = 3 + 2.5f * rnd01(); t->f1 = t->t1 = 500; t->f2 = t->t2 = 1300; t->pan = (i - 2.5f) / 3; t->syl = rnd01(); }
        t->syl += t->sr / SR; if (t->syl >= 1) { t->syl -= 1; t->on = rnd01() < .72f; t->t1 = 330 + 450 * rnd01(); t->t2 = 900 + 1100 * rnd01(); t->sr = 3 + 2.5f * rnd01(); }
        t->f1 += (t->t1 - t->f1) * .0006f; t->f2 += (t->t2 - t->f2) * .0006f; e = 4 * t->syl * (1 - t->syl) * t->on;
        t->ph += t->f0 * (1 + .06f * e) / SR; t->ph -= (int)t->ph; x = ((t->ph * 2 - 1) * .8f + n * .25f) * e + 1e-9f * n;
        t->l1 += FC(t->f1) * t->b1; t->b1 += FC(t->f1) * (x - t->l1 - .25f * t->b1); t->l2 += FC(t->f2) * t->b2; t->b2 += FC(t->f2) * (x - t->l2 - .3f * t->b2);
        o = (t->b1 + .45f * t->b2) * .035f * market; *L += o * (1 - .6f * (t->pan > 0 ? t->pan : 0)); *Rr += o * (1 + .6f * (t->pan < 0 ? t->pan : 0)); }
}
void snd_mix(float *lr, int n) {
    int i, j;
    while (qr != qw) {
        int b = 0; float bt = -1; for (i = 0; i < NV; i++) { if (vs[i].id < 0) { b = i; break; } if (vs[i].t > bt) { bt = vs[i].t; b = i; } }
        memset(&vs[b], 0, sizeof(Voice)); vs[b].id = q[qr & 31].id; vs[b].vol = q[qr & 31].vol; vs[b].pan = q[qr & 31].pan; __sync_synchronize(); qr++;
    }
    for (i = 0; i < n; i++) {
        float L = 0, Rr = 0, mr, ml, nz = noise();
        skid_n += (nz - skid_n) * .02f; skid_ph += (880 + 900 * skid_n) / SR; skid_ph -= (int)skid_ph; sv += (snd_vol_sfx - sv) * .002f; mv += (snd_vol_music - mv) * .002f;
        for (j = 0; j < NV; j++) if (vs[j].id >= 0) { float dn = 0, s = sfx(&vs[j], &dn) * vs[j].vol, p = vs[j].pan; L += s * (p > 0 ? 1 - p * .8f : 1); Rr += s * (p < 0 ? 1 + p * .8f : 1); if (dn) vs[j].id = -1; }
        for (j = 0; j < SLOTS; j++) {
            float k = .0006f, s; es[j].rpm += (eg[j].rpm - es[j].rpm) * k; es[j].load += (eg[j].load - es[j].load) * k; if (eg[j].start) { eg[j].start = 0; es[j].st = .0001f; } if (es[j].st > 0) { es[j].st += 1 / SR; if (es[j].st > 1.4f) es[j].st = 0; }
            if (eg[j].vol > 0) { es[j].run = 1; es[j].vol += (eg[j].vol - es[j].vol) * k * 2; es[j].vh = es[j].vol; } else if (eg[j].vol < 0) { es[j].run = 0; es[j].vol -= es[j].vol * k; } else if (es[j].run > 0) { es[j].run -= 1 / (.9f * SR); if (es[j].run < 0) es[j].run = 0; es[j].vol = es[j].vh * (es[j].run < .4f ? es[j].run * 2.5f : 1); } else es[j].vol = 0;      /* an engine coughs and dies, it is not cut off */
            es[j].skid += (eg[j].skid - es[j].skid) * k * 3; es[j].pn += (eg[j].pan - es[j].pn) * k * 2;
            if (es[j].vol < 1e-5f) es[j].vol = 0; if (es[j].rpm < 1e-5f) es[j].rpm = 0; if (es[j].load < 1e-5f) es[j].load = 0; if (es[j].skid < 1e-5f) es[j].skid = 0;
            if (es[j].vol > .002f) {
                const Eng *E = &eng[(unsigned)eg[j].kind < NENG ? eg[j].kind : 0]; float rv = E->idle + (E->red - E->idle) * es[j].rpm, x, y, crank = 0; int sl;
                if (es[j].st > 0 && E->dk > 0) { if (es[j].st < CRANK) { crank = 1; rv = 230 + 70 * fsin(es[j].ph * 4); } else { float fl = E->idle * (2.1f - 1.25f * (es[j].st - CRANK)); if (fl > rv) rv = fl; } } else if (es[j].run < 1) rv *= .2f + .8f * es[j].run;
                es[j].ph += rv / (120 * SR); if (es[j].ph >= 1) es[j].ph -= 1; sl = (int)(es[j].ph * 24);
                if (sl != es[j].sl) { es[j].sl = sl; if (E->fire[sl] != '.' && !(es[j].run < .8f && nz > .5f)) { es[j].e = (E->fire[sl] - '0') * (.111f + .02f * nz) * (crank > 0 ? .3f : 1); } }
                es[j].e *= E->dk; x = es[j].e * (1 + E->nz * nz * (.4f + .6f * es[j].load));
                es[j].l1 += E->f1 * es[j].b1; es[j].b1 += E->f1 * (x - es[j].l1 - E->q1 * es[j].b1);
                es[j].l2 += E->f2 * es[j].b2; es[j].b2 += E->f2 * (x - es[j].l2 - E->q2 * es[j].b2);
                y = es[j].b1 + es[j].b2 * E->a2 * (.45f + .55f * es[j].load);
                if (E->wh > 0) { es[j].ph2 += (90 + 2100 * es[j].rpm) / SR; es[j].ph2 -= (int)es[j].ph2; y += (fsin(es[j].ph2) + .35f * fsin(es[j].ph2 * 2) + .2f * fsin(es[j].ph2 * 3)) * E->wh; }
                if (crank > 0) { es[j].ph2 += (300 + rv) / SR; es[j].ph2 -= (int)es[j].ph2; y += (fsin(es[j].ph2) + .6f * fsin(es[j].ph2 * 2) + .3f * fsin(es[j].ph2 * 3) + nz * .25f) * .16f * (es[j].st < .03f ? es[j].st / .03f : es[j].st > CRANK - .03f ? (CRANK - es[j].st) / .03f : 1); }      /* starter motor */
                else if (es[j].st > 0 && E->wh > 0) { float t = es[j].st; y += (t < .16f ? fsin(t * 660) : t < .5f ? fsin(105.6f + (t - .16f) * 990) : 0) * ex(t, .5f) * 1.6f; }      /* electric: two soft notes */
                y *= E->lv; y = y > 1.5f ? 1 : y < -1.5f ? -1 : y - y * y * y * .148148f;
                s = y * es[j].vol * (.28f + .24f * es[j].load);
                { float pn = es[j].pn; L += s * (pn > 0 ? 1 - .7f * pn : 1); Rr += s * (pn < 0 ? 1 + .7f * pn : 1); }
            }
            if (es[j].skid > .01f) { float s2 = (fsin(skid_ph) * (.35f + skid_n * 2) + nz * .10f) * es[j].skid * .22f; L += s2; Rr += s2; }
        }
        siren_t += .55f / SR; siren_t -= (int)siren_t; siren_s += (siren_v - siren_s) * .0003f; wind_s += (wind_v - wind_s) * .0003f; if (siren_s < 1e-5f) siren_s = 0; if (wind_s < 1e-5f) wind_s = 0;
        if (siren_s > .003f) { float f = 700 + 330 * fsin(siren_t); siren_ph += f / SR; siren_ph -= (int)siren_ph; mr = (fsin(siren_ph) + .3f * fsin(fmodf(siren_ph * 3, 1))) * siren_s * .16f; L += mr; Rr += mr; }
        if (wind_s > .003f) { wlp += (nz - wlp) * .04f; wlp2 += (wlp - wlp2) * .1f; mr = wlp2 * wind_s * 1.3f; L += mr; Rr += mr; }
        { static float av[3]; for (j = 0; j < 3; j++) { av[j] += (amb_v[j] - av[j]) * .0001f; if (av[j] < 1e-5f) av[j] = 0; } if (av[0] + av[1] + av[2] > 0) ambience(av[0], av[1], av[2], &L, &Rr); }
        ml = music(&mr);
        L = L * sv + ml * mv; Rr = Rr * sv + mr * mv; { float p = fabsf(L) > fabsf(Rr) ? fabsf(L) : fabsf(Rr), g; lim = .9f + (lim - .9f) * .99985f; if (p > lim) lim = p; g = .9f / lim; lr[i * 2] = L * g; lr[i * 2 + 1] = Rr * g; }
    }
}
