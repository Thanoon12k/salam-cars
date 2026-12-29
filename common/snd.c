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
    case SFX_CLICK: L = .05f; o = OSC(900) * ex(t, L) * .3f; break;
    case SFX_SELECT: L = .2f; o = OSC(t < .07f ? 660 : 990) * ex(t, L) * .4f; break;
    case SFX_BACK: L = .18f; o = OSC(t < .07f ? 660 : 440) * ex(t, L) * .4f; break;
    case SFX_WIN: { static const float N[5] = {587, 740, 880, 988, 1175}; int k = (int)(t / .13f); if (k > 4) k = 4; L = 1.5f; o = (OSC(N[k]) + .4f * OSC2(N[k] * 2)) * (k == 4 ? ex(t - .52f, .95f) : 1 - .5f * fmodf(t, .13f) / .13f) * .35f; break; }
    case SFX_LOSE: { static const float N[4] = {440, 392, 370, 294}; int k = (int)(t / .2f); if (k > 3) k = 3; L = 1.5f; o = (OSC(N[k]) + .3f * OSC2(N[k] * 1.005f)) * (k == 3 ? ex(t - .6f, .9f) : 1) * .35f; break; }
    case SFX_HORN: L = .38f; o = (SQ(415) + (OSC2(523) > 0 ? 1 : -1)) * .13f * (t > L - .03f ? (L - t) / .03f : 1); v->lp += (o - v->lp) * .3f; o = v->lp; break;
    case SFX_HORN2: L = .5f; o = SQ(t < .14f || (t > .2f && t < .5f) ? 622 : 1) * .2f; if (t > .14f && t < .2f) o = 0; v->lp += (o - v->lp) * .35f; o = v->lp; break;
    case SFX_TRICK: L = .5f; o = (OSC(500 + 1400 * t) + .5f * OSC2(750 + 2100 * t)) * ex(t, L) * .35f; break;
    case SFX_DOOR: L = .2f; o = NLP(.18f) * ex(t, .07f) * 1.4f + OSC(150) * ex(t, .1f) * .6f + (t > .06f ? NLP(.4f) * ex(t - .06f, .05f) * .6f : 0); break;
    case SFX_STEP: L = .06f; o = NLP(.12f) * ex(t, L) * .8f; break;
    case SFX_OUCH: L = .28f; f = 330 - 420 * t; o = (OSC(f) + .5f * OSC2(f * 2.02f)) * ex(t, L) * .5f + NLP(.2f) * ex(t, .05f); break;
    case SFX_BEEP: L = .22f; o = OSC(587) * ex(t, L) * .5f; break;
    case SFX_GO: L = .6f; o = (OSC(1175) + .4f * OSC2(1762)) * ex(t, L) * .5f; break;
    case SFX_WARN: L = .3f; o = SQ(t < .1f || t > .15f ? 784 : 1) * .12f * (t > .1f && t < .15f ? 0 : 1); break;
    case SFX_CASH: L = .5f; o = (OSC(t < .09f ? 1319 : 1760) + .5f * OSC2(2637)) * ex(t, L) * .3f + (t < .05f ? noise() * .15f : 0); break;
    case SFX_JUMP: L = .2f; o = OSC(260 + 900 * t) * ex(t, L) * .3f; break;
    case SFX_SPLASH: L = .9f; o = NLP(.25f - .2f * t) * ex(t, L) * 1.8f; break;
    }
    *done = t >= L; return o;
}
/* ---- engines ---- */
static volatile struct { float rpm, load, vol, skid; int kind; } eg[4];
static struct { float rpm, load, vol, skid, ph, ph2, lp, nl; } es[4];
static volatile float siren_v, wind_v; static float siren_s, wind_s, siren_ph, siren_t, wlp, wlp2;
void snd_engine(int s, float rpm, float load, float vol, int k) { eg[s].rpm = rpm; eg[s].load = load; eg[s].vol = vol; eg[s].kind = k; }
void snd_skid(int s, float v) { eg[s].skid = v; }
void snd_siren(float v) { siren_v = v; }
void snd_wind(float v) { wind_v = v; }
/* ---- music: 16-step bars, Karplus-Strong oud, bass and darbuka ---- */
typedef struct { float buf[1024]; int len, pos; float lp, amp; } Str;
static Str str_[5]; static int nstr;
static float dumT = 9, takT = 9, dumP, takLp, bassPh, bassF, bassA, padPh[3], padF[3], padA, clapT = 9;
static volatile int want_track = -1; static int cur_track = -1, step; static float stept, fade = 0;
typedef struct { int bpm; const char *drum; int nb; const signed char *mel; const signed char *bass; int root; } Track;
/* semitone offsets from the root, -1 = rest ('hold'); all melodies written for this project */
#define R -1
static const signed char m0[] = { /* hijaz, relaxed */
 0,R,R,1,4,R,1,R,0,R,R,R,R,R,-3,R,  0,R,1,R,4,R,5,R,4,R,1,R,0,R,R,R,  7,R,R,8,7,R,5,R,4,R,5,R,1,R,R,R,  4,R,1,R,0,R,-3,R,0,R,R,R,R,R,R,R,
 7,R,8,R,10,R,8,7,8,R,7,R,5,R,4,R,  5,R,7,R,5,4,1,R,4,R,R,R,R,R,1,R,  0,R,1,4,5,R,4,R,1,R,4,1,0,R,R,R,  -3,R,0,R,1,R,0,R,0,R,R,R,R,R,R,R };
static const signed char b0[] = {0,0,-2,0, 5,5,-2,0};
static const signed char m1[] = { /* fast dance, minor with raised 4th */
 0,R,0,3,R,2,0,R,7,R,6,3,R,2,0,R,  0,R,0,3,R,2,0,R,-2,R,0,2,R,0,R,R,  7,R,7,10,R,8,7,R,6,R,3,6,R,7,R,R,  3,R,2,0,R,-2,0,R,0,R,R,0,R,R,R,R,
 12,R,10,8,R,7,8,R,10,R,8,7,R,6,7,R,  7,R,6,3,R,2,3,R,6,R,3,2,R,0,2,R,  0,R,3,0,R,3,6,R,7,R,6,7,R,10,7,R,  6,R,3,2,R,0,-2,R,0,R,R,0,R,R,R,R };
static const signed char b1[] = {0,-2,3,0, 8,3,0,0};
static const signed char m2[] = { /* slow night, dorian */
 0,R,R,R,3,R,R,R,5,R,R,7,R,R,5,R,  3,R,R,R,2,R,R,R,0,R,R,R,R,R,R,R,  7,R,R,R,9,R,R,10,R,R,9,R,7,R,R,R,  5,R,R,3,R,R,5,R,R,R,R,R,R,R,R,R,
 10,R,R,9,R,R,7,R,5,R,R,R,7,R,R,R,  3,R,R,5,R,R,3,R,2,R,R,R,R,R,-2,R,  0,R,R,2,3,R,R,5,3,R,R,2,R,R,0,R,  -2,R,R,R,0,R,R,R,R,R,R,R,R,R,R,R };
static const signed char b2[] = {0,-2,5,5, 3,-2,-4,0};
static const signed char m3[] = { /* road theme, major pentatonic drive */
 0,R,4,R,7,R,9,R,7,R,4,R,R,2,4,R,  R,R,2,R,0,R,2,R,4,R,R,R,R,R,R,R,  0,R,4,R,7,R,9,R,12,R,9,R,R,7,9,R,  R,R,7,R,4,R,2,R,0,R,R,R,R,R,R,R,
 9,R,R,9,12,R,9,R,7,R,R,4,7,R,R,R,  5,R,R,5,9,R,7,R,4,R,R,R,R,R,2,R,  0,R,2,R,4,R,7,R,9,R,7,R,4,R,2,R,  4,R,2,R,0,R,-3,R,0,R,R,R,R,R,R,R };
static const signed char b3[] = {0,-5,0,-5, -3,5,0,-5};
static const signed char m4[] = { /* market shuffle, phrygian dominant, syncopated */
 R,R,7,R,8,7,R,5,R,4,R,5,4,R,1,R,  0,R,R,1,R,4,R,R,5,R,4,1,R,0,R,R,  R,R,7,R,8,7,R,10,R,8,R,7,8,R,7,R,  5,R,R,4,R,5,R,R,7,R,R,R,R,R,R,R,
 12,R,R,10,R,8,7,R,8,R,R,7,R,5,4,R,  5,R,R,4,R,1,0,R,1,R,4,R,5,R,4,R,  R,R,0,1,4,R,5,R,7,R,8,7,5,R,4,R,  1,R,4,1,0,R,R,R,0,R,R,R,R,R,R,R };
static const signed char b4[] = {0,0,0,5, 5,-2,0,0};
#undef R
/* rests are written as -1 above; real -1 is never used as a pitch */
static const Track tr[TRACKS] = {
    {92, "D.t.t.k.D.k.T.k.", 8, m0, b0, 50}, {128, "D..tD.t.D.tkT.tk", 8, m1, b1, 50}, {78, "D...t..kD...T...", 8, m2, b2, 48},
    {112, "D.k.T.k.D.DkT.kk", 8, m3, b3, 52}, {104, "DkT.tkD.D.tkT.ct", 8, m4, b4, 50}};
void snd_music(int t) { want_track = t; }
static float mtof(float m) { return 440.f * powf(2, (m - 69) / 12.f); }
static void pluck(float f, float amp) {
    Str *s = &str_[nstr]; int i; float l = 0; nstr = (nstr + 1) % 5; s->len = (int)(SR / f); if (s->len > 1023) s->len = 1023; s->pos = 0; s->lp = 0; s->amp = amp;
    for (i = 0; i < s->len; i++) { l += (noise() - l) * .55f; s->buf[i] = l; }
}
static float music(float *r) {
    float o = 0, d, sp; int i; const Track *T;
    if (want_track != cur_track) { fade -= 1 / (SR * .35f); if (fade <= 0) { cur_track = want_track; step = 0; stept = 0; fade = 0; bassA = padA = 0; for (i = 0; i < 5; i++) str_[i].amp = 0; } }
    else if (fade < 1) fade += 1 / (SR * .5f);
    if (cur_track < 0) { *r = 0; return 0; }
    T = &tr[cur_track]; stept -= 1 / SR;
    if (stept <= 0) {
        int st = step % 16, bar = (step / 16) % T->nb, rep = (step / (16 * T->nb)) & 3; char c = T->drum[st]; int n = T->mel[bar * 16 + st];
        float sw = (cur_track == 4 || cur_track == 1) ? .06f : 0; stept += 60.f / T->bpm / 4 * (st & 1 ? 1 - sw : 1 + sw);
        if (c == 'D') dumT = 0; else if (c == 'T') { takT = 0; takLp = 1; } else if (c == 't') { takT = 0; takLp = .55f; } else if (c == 'k') { takT = 0; takLp = .28f; } else if (c == 'c') clapT = 0;
        if (rep == 3 && (st & 1) && bar == T->nb - 1) { takT = 0; takLp = .5f; }
        if (n != -1 && !(rep == 2 && bar < 4 && cur_track != 2)) { pluck(mtof(T->root + 12 + n), .8f); if (rep & 1) pluck(mtof(T->root + n), .45f); }
        else if (n == -1 && cur_track != 2 && (st & 3) == 2) pluck(mtof(T->root), .16f);
        if (st % 4 == 0 || (st == 14 && cur_track != 2)) { bassF = mtof(T->root - 12 + T->bass[bar]); bassA = st ? .75f : 1; }
        if (st == 0) { float b = T->root + 12 + T->bass[bar]; padF[0] = mtof(b); padF[1] = mtof(b + 7); padF[2] = mtof(b + 12); }
        step++;
    }
    for (i = 0; i < 5; i++) if (str_[i].amp > 0) { Str *s = &str_[i]; int nx = s->pos + 1 >= s->len ? 0 : s->pos + 1; float y = s->buf[s->pos]; s->buf[s->pos] = (y + s->buf[nx]) * .4975f; s->pos = nx; o += y * s->amp * .85f; }
    *r = o * .75f; sp = o;
    dumT += 1 / SR; takT += 1 / SR; clapT += 1 / SR; d = 0;
    if (dumT < .35f) { dumP += (62 + 90 * ex(dumT, .06f)) / SR; dumP -= (int)dumP; d += fsin(dumP) * ex(dumT, .35f) * .85f; }
    if (takT < .09f) { float n = noise(); d += (n * .5f + fsin(fmodf(takT * 1900, 1)) * .4f) * ex(takT, .09f) * takLp * .55f; }
    if (clapT < .12f) d += noise() * ex(clapT, .12f) * .3f;
    bassA *= .99993f; bassPh += bassF / SR; bassPh -= (int)bassPh; d += (fsin(bassPh) + .25f * fsin(fmodf(bassPh * 2, 1))) * bassA * .3f;
    if (cur_track == 2 || cur_track == 3) { padA += (.05f - padA) * .00003f; for (i = 0; i < 3; i++) { padPh[i] += padF[i] * (1 + i * .0015f) / SR; padPh[i] -= (int)padPh[i]; d += (padPh[i] * 2 - 1) * padA * .5f; } }
    *r = (*r + d) * fade * .42f; return (sp + d) * fade * .42f;
}
void snd_init(void) { int i; for (i = 0; i <= 1024; i++) sintab[i] = sinf(i / 1024.f * 6.2831853f); for (i = 0; i < NV; i++) vs[i].id = -1; }
static float soft(float x) { return x > 1.5f ? 1 : x < -1.5f ? -1 : x - x * x * x * .148148f; }
void snd_mix(float *lr, int n) {
    int i, j;
    while (qr != qw) {
        int b = 0; float bt = -1; for (i = 0; i < NV; i++) { if (vs[i].id < 0) { b = i; break; } if (vs[i].t > bt) { bt = vs[i].t; b = i; } }
        memset(&vs[b], 0, sizeof(Voice)); vs[b].id = q[qr & 31].id; vs[b].vol = q[qr & 31].vol; vs[b].pan = q[qr & 31].pan; __sync_synchronize(); qr++;
    }
    for (i = 0; i < n; i++) {
        float L = 0, Rr = 0, mr, ml, nz = noise();
        for (j = 0; j < NV; j++) if (vs[j].id >= 0) { float dn = 0, s = sfx(&vs[j], &dn) * vs[j].vol, p = vs[j].pan; L += s * (p > 0 ? 1 - p * .8f : 1); Rr += s * (p < 0 ? 1 + p * .8f : 1); if (dn) vs[j].id = -1; }
        for (j = 0; j < 4; j++) {
            float k = .0006f, f, s, a; es[j].rpm += (eg[j].rpm - es[j].rpm) * k; es[j].load += (eg[j].load - es[j].load) * k; es[j].vol += (eg[j].vol - es[j].vol) * k * 2; es[j].skid += (eg[j].skid - es[j].skid) * k * 3;
            if (es[j].vol > .002f) {
                int kd = eg[j].kind; f = (kd == 1 ? 38 + es[j].rpm * 150 : kd == 2 ? 24 + es[j].rpm * 62 : 30 + es[j].rpm * 105);
                es[j].ph += f / SR; if (es[j].ph >= 1) { es[j].ph -= 1; es[j].nl = .85f + .15f * nz; } es[j].ph2 += f * .5f / SR; es[j].ph2 -= (int)es[j].ph2;
                a = es[j].ph; s = (a < .3f ? a / .3f : 1 - (a - .3f) / .7f) * 2 - 1; s = s * es[j].nl + .6f * fsin(es[j].ph2) + (kd == 1 ? (a < .12f ? 1.2f : 0) : .3f * fsin(fmodf(a * 3, 1))) + nz * (kd == 2 ? .16f : .06f);
                es[j].lp += (s - es[j].lp) * (.05f + .16f * es[j].load + .1f * es[j].rpm); s = es[j].lp * es[j].vol * (.16f + .12f * es[j].load);
                L += s * (j & 1 ? .8f : 1); Rr += s * (j & 1 ? 1 : .8f);
            }
            if (es[j].skid > .01f) { float s2 = (fsin(fmodf(i * .0f + es[j].ph2 * 0 + (siren_t * 830), 1)) * .3f + nz * .35f) * es[j].skid * .22f; L += s2; Rr += s2; }
        }
        siren_t += 1 / SR; if (siren_t > 1000) siren_t = 0; siren_s += (siren_v - siren_s) * .0003f; wind_s += (wind_v - wind_s) * .0003f;
        if (siren_s > .003f) { float f = 700 + 330 * fsin(fmodf(siren_t * .55f, 1)); siren_ph += f / SR; siren_ph -= (int)siren_ph; mr = (fsin(siren_ph) + .3f * fsin(fmodf(siren_ph * 3, 1))) * siren_s * .16f; L += mr; Rr += mr; }
        if (wind_s > .003f) { wlp += (nz - wlp) * .04f; wlp2 += (wlp - wlp2) * .1f; mr = wlp2 * wind_s * 1.3f; L += mr; Rr += mr; }
        ml = music(&mr);
        lr[i * 2] = soft(L * snd_vol_sfx + ml * snd_vol_music); lr[i * 2 + 1] = soft(Rr * snd_vol_sfx + mr * snd_vol_music);
    }
}
