/* Everyday jobs of the quarter, the good name of the two friends, and the traffic warden's fines. */
#include "city.h"
int money = 5000, rep = 40, job_on = -1, job_done_mask, job_step; float job_time, wanted, job_q; int job_n; static float hold, qflash; static int race_cp[2], race_place, rival[2] = {-1, -1}, rcp[2]; static char dropname[2][8]; int job_who;
unsigned char job_wins[16]; int car_own; float retry_t; int retry_j;
static int retry_who, race_first = -1, hold_who; static float race_left; static int guest[8];      /* guest: rivals of earlier races, slot + 1 */ static void guests_home(int now);
/* each job opens after so many finished ones; every win makes it a level harder (up to 3) and better paid */
static const unsigned char need[] = {0, 2, 0, 1, 6, 3, 4, 5, 1, 0}; static const float par[] = {45, 53, 0, 0, 0, 0, 0, 40, 0, 0};
int job_lvl(int j) { return job_wins[j] > 3 ? 3 : job_wins[j]; } int job_need(int j) { int n = need[j], m = job_done_mask; for (; m; m &= m - 1) n--; return n > 0 ? n : 0; }
/* neighbours' cars: good name to borrow, price to keep; 0 is not for sale */
static const struct { int name, price; } deal[NVD] = {{0, 0}, {0, 0}, {0, 0}, {20, 20000}, {40, 45000}, {0, 0}, {50, 50000}, {60, 70000}, {45, 35000}, {75, 120000}, {10, 15000}, {0, 0}, {0, 0}, {20, 12000}, {30, 25000}, {0, 0}, {0, 0}};
int car_need(int d) { return deal[d].name; } int car_price(int d) { return deal[d].price; }
enum { GO_LOAD, GO_DROP, GO_PICK, GO_OUT, GO_CP };
enum { C_NONE, C_HOT, C_FRAGILE, C_ICE, C_PEOPLE };
typedef struct { const char *place; int kind; const char *text; } Step;
typedef struct { const char *name, *brief, *start; int def; int pay; float limit; int cargo, n; Step st[7]; } Job;
static const Job jobs[] = {
    {"الغدا قبل لا يبرد", "اخذ التمن والمرگ من المطعم لبيت أم نور وهو حار.", "rest", V_WANIT, 4000, 0, C_HOT, 1, {{"rest", GO_LOAD, "حمّل الغدا من المطعم"}, {"noor", GO_DROP, "وصّل الغدا لبيت أم نور"}}},
    {"عشر نفرات كباب", "الخطار وصلوا والكباب بعده بالمطعم، لحگ عليهم.", "kebab", V_WANIT, 5000, 0, C_HOT, 10, {{"kebab", GO_LOAD, "حمّل الكباب"}, {"guests", GO_DROP, "وصّل الكباب لبيت الخطار"}}},
    {"أول كروة", "شوف زبون ووصله لباب بيته، وعلى كيفك بالسياقة.", "cabs", V_TAXI, 8000, 0, C_PEOPLE, 1, {{"?0", GO_PICK, "روح للزبون"}, {"?1", GO_OUT, "وصّل الزبون"}}},
    {"الطالب المستعجل", "عنده امتحان وتأخر، وصله بالوقت وبلا دگ.", "new1", -1, 4000, 56, C_PEOPLE, 1, {{"new1", GO_PICK, "خلي الطالب يصعد"}, {"school", GO_OUT, "للمدرسة، بسرعة وبهدوء"}}},
    {"عبرية الصبح", "اخذ أربع ركاب من الكراج ونزل كل واحد بمكانه.", "garage", V_MINIBUS, 13000, 0, C_PEOPLE, 4, {{"garage", GO_PICK, "خلي الركاب يصعدون"}, {"mosque", GO_OUT, "نزّل الحجي يم الجامع"}, {"souq", GO_OUT, "نزّل الخالة بالسوگ"}, {"post", GO_OUT, "نزّل الموظف بالبريد"}, {"corn", GO_OUT, "نزّل الأخير بالكورنيش"}}},
    {"ستوتة الركي", "انقل الركي من العلوة للسوگ، ولا توگع وحدة.", "alwa", V_STUTA, 4000, 0, C_FRAGILE, 12, {{"alwa", GO_LOAD, "حمّل الركي"}, {"souq", GO_DROP, "وصّل الركي للسوگ، على كيفك"}}},
    {"بيت جديد", "انقل غراض الجيران بالستوتة، ودير بالك على الثلاجة.", "big", V_STUTA, 4000, 0, C_FRAGILE, 6, {{"big", GO_LOAD, "حمّل الغراض"}, {"new2", GO_DROP, "نزّل الغراض بالبيت الجديد"}}},
    {"الثلج دا يموع", "اخذ قوالب الثلج لأبو الشربت قبل لا تصير مي.", "east", V_WANIT, 4500, 0, C_ICE, 8, {{"east", GO_LOAD, "حمّل قوالب الثلج"}, {"sherbet", GO_DROP, "لأبو الشربت، الثلج دا يموع!"}}},
    {"جليكان بانزين", "صاحبنا انگطع بنص الشارع، اخذله بانزين.", "fuel", -1, 6500, 0, C_NONE, 1, {{"fuel", GO_LOAD, "عبّي الجليكان"}, {"stuck", GO_DROP, "صاحبنا واگف بالشارع العام"}}},
    {"سباق الكورنيش", "سباق للونسة، يعجبك ادخله وما يعجبك عوفه.", "corn", -1, 10000, 0, C_NONE, 1, {{"*", GO_CP, "الحگ على الأقواس"}}},
};
int jobs_count = sizeof jobs / sizeof *jobs;
/* race: down one bank, over the bridge, up the other bank and back */
static const float cps[][3] = {{5 * BP - 3.3f, 1.5f * BP, PI / 2}, {5 * BP - 3.3f, 3.5f * BP, PI / 2}, {5 * BP - 3.3f, 5.4f * BP, PI / 2}, {5.5f * BP, 6 * BP + 3.3f, 0}, {6 * BP + 3.3f, 5.4f * BP, -PI / 2}, {6 * BP + 3.3f, 3.5f * BP, -PI / 2}, {6 * BP + 3.3f, 2.5f * BP, -PI / 2}, {5.5f * BP, 2 * BP - 3.3f, PI}, {5 * BP - 3.3f, 2.6f * BP, PI / 2}, {5 * BP - 3.3f, 3.8f * BP, PI / 2}};
#define NCP ((int)(sizeof cps / sizeof *cps))
const char *job_name(int j) { return jobs[j].name; } const char *job_brief(int j) { return jobs[j].brief; } int job_pay(int j) { return (int)(jobs[j].pay * (1 + .15f * job_lvl(j)) / 250) * 250; } static float job_limit(const Job *J) { return J->limit > 0 ? J->limit - 6 * job_lvl((int)(J - jobs)) : 0; }
/* 125000 -> 125,000; good for four numbers in one line */
const char *cash(int v) { static char b[4][16]; static int k; char *s = b[k = (k + 1) & 3]; if (v >= 1000000) snprintf(s, 16, "%d,%03d,%03d", v / 1000000, v / 1000 % 1000, v % 1000); else if (v >= 1000) snprintf(s, 16, "%d,%03d", v / 1000, v % 1000); else snprintf(s, 16, "%d", v); return s; }
int job_marker(int j, float *x, float *z) { const Place *p = place(jobs[j].start); *x = p->x; *z = p->z; return 1; }
static const char *stplace(const Step *s) { return s->place[0] == '?' ? dropname[s->place[1] - '0'] : s->place; }
int job_target(float *x, float *z) { const Step *s; const Place *p; if (job_on < 0) return 0; s = &jobs[job_on].st[job_step]; if (s->kind == GO_CP) { int k = race_cp[0]; if (nplay > 1 && race_cp[1] > k) k = race_cp[1]; if (k >= NCP) k = NCP - 1; *x = cps[k][0]; *z = cps[k][1]; return 1; } p = place(stplace(s)); *x = p->x; *z = p->z; return 1; }
int job_target_for(int i, float *x, float *z) { if (job_on >= 0 && jobs[job_on].st[job_step].kind == GO_CP) { int k = race_cp[i]; if (k >= NCP) return 0; *x = cps[k][0]; *z = cps[k][1]; return 1; } return job_target(x, z); }
static Veh *myveh(int i);
static Veh *job_veh(void) { const Job *J; int i; if (job_on < 0) return 0; J = &jobs[job_on]; if (J->st[0].kind == GO_CP) return 0; for (i = 0; i < MAXV; i++) if (veh[i].on && veh[i].mode == 0 && (job_step > 0 ? veh[i].job != 0 : J->def >= 0 && veh[i].def == J->def && veh[i].keep)) return &veh[i]; return 0; }
static int need_ride(int i) { const Veh *v = myveh(i), *q = job_veh(); if (job_on < 0) return 0; if (q) return v != q && !(nplay > 1 && q->drv[0]); return !v; }      /* not in the vehicle this job is done with */
int job_next(int i) { int j, b = -1; float bd = 1e9f; for (j = 0; j < jobs_count; j++) if (!job_need(j)) { float x, z, d; job_marker(j, &x, &z); d = hypotf(x - hero[i].x, z - hero[i].z) + (job_done_mask >> j & 1 ? 1500 : 0) + (jobs[j].st[0].kind == GO_CP ? 700 : 0) - (!job_done_mask && j == 0 ? 9999 : 0); if (d < bd) { bd = d; b = j; } } return b; }
int job_aim(int i, float *x, float *z) { const Veh *q; if (job_on < 0) { int j = job_next(i); return j >= 0 ? job_marker(j, x, z) : 0; } if (need_ride(i) && (q = job_veh())) { *x = q->p.x; *z = q->p.z; return 1; } return job_target_for(i, x, z); }
void offence(float k, int who) { float w0 = wanted; rep = CLAMP((int)(rep - k * .8f - .5f), 0, 100); wanted += k * 5; if (wanted > 32 && w0 <= 32) { snd_play(SFX_WARN, .5f, 0); toast("المرور دا يباوع عليك %s، على كيفك!", pname[who]); } if (wanted > 60) { int f = money < 2500 ? money : 2500; money -= f; wanted = 0; snd_play(SFX_WARN, .8f, 0); if (f) toast("المرور غرّم %s %s دينار بسبب الدگ", pname[who], cash(f)); else toast("المرور سامح %s هالمرة", pname[who]); } }
static Veh *spawn_keep(int def, const char *pl, float off, int keep) { const Place *p = place(pl); Veh *v; float a = p->ry; int i; for (i = 0; i < 5; i++) { float x = p->x + cosf(a) * off, z = p->z - sinf(a) * off; int j, bad = 0; for (j = 0; j < MAXV; j++) if (veh[j].on && hypotf(veh[j].p.x - x, veh[j].p.z - z) < 5) { if (veh[j].mode == 1) veh[j].on = 0; else bad = 1; } if (!bad) { v = veh_new(def, x, z, a, 0); if (v) v->keep = keep; return v; } off += 6; } return 0; }
void jobs_init(void) {
    static const struct { int d; const char *p; float o; } park[] = {{V_COMPACT, "noor", 9}, {V_SUV, "guests", 10}, {V_MOTO, "souq", 12}, {V_COUPE, "east", -12}, {V_SUPER, "clinic", 10}, {V_TRACTOR, "farm", 12}, {V_EV, "new2", 9}, {V_MUSCLE, "big", -14}, {V_SEDAN, "school", 14}};
    int i; job_on = -1; wanted = 0; memset(guest, 0, sizeof guest); rival[0] = rival[1] = -1; for (i = 0; i < MAXV; i++) veh[i].on = 0; memset(ped, 0, sizeof ped); spawn_keep(V_SALAM, "home", -5.5f, 1); spawn_keep(V_AHMAD, "home", 4.5f, 1); spawn_keep(V_WANIT, "rest", -8, 1); spawn_keep(V_TAXI, "cabs", -7, 1); spawn_keep(V_MINIBUS, "garage", 7, 1); spawn_keep(V_STUTA, "alwa", -7, 1); { Veh *v = spawn_keep(V_POLICE, "police", -8, 0); (void)v; }
    { static const float slot[] = {12, 18, 24, -12, -18, -24}; int n = 0; for (i = 0; i < 9; i++) if (car_own >> park[i].d & 1) { Veh *v = n < 6 ? spawn_keep(park[i].d, "home", slot[n++], 1) : 0; if (!v) spawn_keep(park[i].d, park[i].p, park[i].o, 1); } else spawn_keep(park[i].d, park[i].p, park[i].o, 0); }
}
static Veh *myveh(int i) { return hero[i].car ? &veh[hero[i].car - 1] : 0; }
int job_near(int i) { int j; float x, z; if (job_on >= 0) return -1; for (j = 0; j < jobs_count; j++) { job_marker(j, &x, &z); if (!job_need(j) && hypotf(hero[i].x - x, hero[i].z - z) < 4.6f && (!hero[i].car ? hero[i].v < 2.5f : veh[hero[i].car - 1].speed < 2.5f)) return j; } return -1; }
void job_start(int j, int who) {
    const Job *J = &jobs[j]; int i; job_on = j; job_step = 0; job_time = 0; job_q = 1; job_n = 0; hold = 0; job_who = who; race_cp[0] = race_cp[1] = 0; race_place = 0; race_first = -1; retry_t = 0; snd_play(SFX_SELECT, .8f, 0);
    if (J->def == V_TAXI) { static const char *A[] = {"mosque", "park", "post", "clinic", "school", "souq", "corn", "pitch"}, *B[] = {"noor", "guests", "new1", "new2", "farm", "hills", "big", "alwa"}; snprintf(dropname[0], 8, "%s", A[rand() & 7]); snprintf(dropname[1], 8, "%s", B[rand() & 7]); }
    if (J->def >= 0) { int ok = 0; for (i = 0; i < MAXV; i++) if (veh[i].on && veh[i].def == J->def && veh[i].keep) { if (hypotf(veh[i].p.x - hero[who].x, veh[i].p.z - hero[who].z) < 40 || veh[i].drv[0]) ok = 1; else { veh[i].on = 0; } } if (!ok) spawn_keep(J->def, J->start, -6, 1); }
    if (J->st[0].kind == GO_CP) { for (i = 0; i < 2; i++) { static const int R[] = {V_COUPE, V_MUSCLE}; Veh *v; if (!i) guests_home(1); v = spawn_keep(R[i], "corn", -10 - 7 * i, 0); rcp[i] = 0; rival[i] = v ? (int)(v - veh) : -1; if (v) { v->mode = 2; v->npc = 1 + i; veh_place(v, v->p.x, v->p.z, -PI / 2); /* facing the first gate */ } } job_time = -3; }
    toast("%s", J->brief);
}
/* after a job: the same one again from its start, by whoever sits at the wheel of the right vehicle; -1 when nobody does */
int job_can_retry(void) { int k; if (retry_t <= 0 || job_on >= 0) return -1; for (k = 0; k < nplay; k++) { int w = k ? !retry_who : retry_who; const Veh *v = myveh(w); if (v && !hero[w].seat && (jobs[retry_j].def < 0 || (v->def == jobs[retry_j].def && v->keep))) return w; } return -1; }
void job_retry(void) { int j = retry_j, w = job_can_retry(); const Place *p = place(jobs[j].start); Veh *v; if (w < 0) return; v = myveh(w); { int i; for (i = 0; i < MAXV; i++) if (veh[i].on && &veh[i] != v && hypotf(veh[i].p.x - p->x, veh[i].p.z - p->z) < 7) { if (veh[i].mode == 1) veh[i].on = 0; else if (!veh[i].drv[0]) veh_place(&veh[i], veh[i].p.x - cosf(p->ry) * 9, veh[i].p.z + sinf(p->ry) * 9, p->ry); } } veh_place(v, p->x, p->z, p->ry); hero[w].x = p->x; hero[w].z = p->z; job_start(j, w); }
static void clear_rivals(void) { int i; for (i = 0; i < 2; i++) { if (rival[i] >= 0) { int k; veh[rival[i]].mode = 0; veh[rival[i]].npc = 0; veh[rival[i]].job = 0; for (k = 0; k < 8; k++) if (!guest[k]) { guest[k] = rival[i] + 1; break; } } rival[i] = -1; } }
/* a rival that has raced goes home as soon as nobody is near it (at the start of the next race at once), or the street fills up and later races have no rivals */
static void guests_home(int now) { int i, k; for (i = 0; i < 8; i++) if (guest[i]) { Veh *v = &veh[guest[i] - 1]; float m = 1e9f; if (!v->on || v->keep) { guest[i] = 0; continue; } if (v->drv[0] || v->drv[1] || v->job) continue; for (k = 0; k < nplay; k++) m = fminf(m, hypotf(v->p.x - hero[k].x, v->p.z - hero[k].z)); if (m > 80 || (now && v->own != 99)) { v->on = 0; guest[i] = 0; } } }
static void unload(void) { int i; for (i = 0; i < MAXV; i++) veh[i].job = 0; }
void job_cancel(void) { if (job_on < 0) return; job_on = -1; clear_rivals(); unload(); toast("عفنا الشغلة. نرجعلها بعدين"); snd_play(SFX_BACK, .7f, 0); }
extern int save_ask;
static void finish(int ok) {
    const Job *J = &jobs[job_on]; int p, race = J->st[0].kind == GO_CP; clear_rivals(); unload(); retry_j = job_on; retry_who = job_who; retry_t = 9;
    if (ok) { p = (int)(job_pay(job_on) * (.4f + .6f * job_q) / 250) * 250; money += p; rep = CLAMP(rep + 5 + (job_q > .85f ? 3 : 0), 0, 100); job_done_mask |= 1 << job_on; if (job_wins[job_on] < 9 && job_q > .7f) job_wins[job_on]++; snd_play(SFX_CASH, .9f, 0); snd_play(SFX_WIN, .7f, 0); if (race) toast("%s وصل %s! +%s دينار", pname[race_first < 0 ? job_who : race_first], job_q > .9f ? "الأول" : job_q > .5f ? "الثاني" : "الأخير", cash(p)); else toast("خلصت الشغلة! +%s دينار", cash(p)); }
    else { snd_play(SFX_LOSE, .8f, 0); toast(race ? "وصلوا گبلنا. نعيدها؟" : J->cargo == C_HOT ? "برد الأكل. نعيدها؟" : J->cargo == C_ICE ? "ماع الثلج. نعيدها؟" : J->cargo == C_FRAGILE ? "ما بقى حمل. نعيدها؟" : J->limit > 0 && job_time > job_limit(J) ? "راح الوقت. نعيدها؟" : "زعل الراكب ونزل. نعيدها؟"); }
    save_ask = 1; job_on = -1;
}
/* a rival drives the lane from gate to gate: straight on to the crossing, slow for the bend, round whatever stands in the way */
static void race_ai(int k, float dt) {
    Veh *v = &veh[rival[k]]; int n = rcp[k], i, bend = 0; float sp = veh_fwd(v), off = k ? 1.3f : -1.3f, tx, tz, ux, uz, a, tv = 11 + k * .8f + job_lvl(9) * 2.3f, free_ = 99; if (n >= NCP) { v->gas = 0; v->brk = .6f; v->steer = 0; return; }
    { const float *g = cps[n], *o = cps[n ? n - 1 : 0]; float gx = cosf(g[2]), gz = sinf(g[2]), left = (g[0] - v->p.x) * gx + (g[1] - v->p.z) * gz; ux = gx; uz = gz;
        if (left < 6 && hypotf(g[0] - v->p.x, g[1] - v->p.z) < 11) { rcp[k]++; if (rcp[k] == NCP) race_place++; return; }
        if (n && fabsf(wrapa(g[2] - o[2])) > .5f) { float ox = cosf(o[2]), oz = sinf(o[2]), cx = fabsf(ox) > .5f ? g[0] : o[0], cz = fabsf(ox) > .5f ? o[1] : g[1], rem; if (fabsf(ox) > .5f) cz = o[1]; rem = (cx - v->p.x) * ox + (cz - v->p.z) * oz; tv = fminf(tv, sqrtf(8.f * 8 + 2 * 4.5f * fmaxf(0, rem - 7))); if (rem > 8) { ux = ox; uz = oz; bend = 1; } }
        if (n + 1 < NCP && !bend && fabsf(wrapa(cps[n + 1][2] - g[2])) > .5f) { const float *q = cps[n + 1]; float rem = fabsf(gx) > .5f ? fabsf(q[0] - v->p.x) : fabsf(q[1] - v->p.z); tv = fminf(tv, sqrtf(64 + 9 * fmaxf(0, rem - 7))); }
        /* lane line through the gate (or through the last one while the bend is still ahead) */
        { const float *l = bend ? o : g; float look = 7 + fmaxf(sp, 0) * .55f, t; 
            for (i = 0; i < MAXV; i++) { const Veh *o2 = &veh[i]; float dx, dz, f, s; if (!o2->on || o2 == v) continue; dx = o2->p.x - v->p.x; dz = o2->p.z - v->p.z; f = dx * ux + dz * uz; if (f < 1 || f > 12 + sp * 1.6f) continue; s = (o2->p.x - l[0]) * -uz + (o2->p.z - l[1]) * ux; if (fabsf(s - off) < 2.4f) { off = s > .4f ? s - 2.7f : s + 2.7f; if (off > 1.9f) off = s - 2.7f; } s = -dx * uz + dz * ux; if (fabsf(s) < 1.7f) free_ = fminf(free_, f - 4.6f + fmaxf(0, vdot(o2->v, V(ux, 0, uz))) * .5f); }
            t = (v->p.x - l[0]) * ux + (v->p.z - l[1]) * uz + look; tx = l[0] + ux * t - uz * off; tz = l[1] + uz * t + ux * off; } }
    a = atan2f((tx - v->p.x) * v->Z.x + (tz - v->p.z) * v->Z.z, (tx - v->p.x) * v->X.x + (tz - v->p.z) * v->X.z); v->steer = CLAMP(a * 1.9f, -1, 1); if (free_ < 90) tv = fminf(tv, 3 + sqrtf(fmaxf(0, free_) * 9)); if (fabsf(a) > .6f) tv = fminf(tv, 7); if (job_time < 0) tv = 0;
    v->gas = CLAMP((tv - sp) * .4f, 0, 1); v->brk = CLAMP((sp - tv - 1) * .25f, 0, 1); v->hb = 0; if (job_time < 0) { v->gas = v->brk = 0; v->wait = 0; return; }
    if (v->wait > 10) { v->wait += dt; v->gas = 0; v->brk = 1; v->steer = -v->steer; if (v->wait > 11.6f) v->wait = 0; } else if (fabsf(sp) < .8f) { v->wait += dt; if (v->wait > 1.4f) v->wait = 10.01f; } else v->wait = 0;
}
void jobs_tick(float dt) {
    int i; const Job *J; const Step *s; float x, z; wanted = fmaxf(0, wanted - dt * 1.2f); qflash = fmaxf(0, qflash - dt); retry_t = fmaxf(0, retry_t - dt); guests_home(0); if (job_on < 0) return; J = &jobs[job_on]; s = &J->st[job_step]; { int c0 = job_time < 0 ? (int)ceilf(-job_time) : 0; job_time += dt; if (s->kind == GO_CP && job_time < 0 && (int)ceilf(-job_time) != c0) snd_play(SFX_BEEP, .8f, 0); if (s->kind == GO_CP && job_time >= 0 && job_time - dt < 0) snd_play(SFX_GO, .9f, 0); }
    /* cargo */
    if (job_step > 0 && J->cargo) { if ((J->cargo == C_HOT || J->cargo == C_ICE) && job_time > par[job_on] - 3 * job_lvl(job_on)) job_q -= dt / 60 * (J->cargo == C_ICE && (day_t < 9 || day_t > 18) ? .7f : 1); for (i = 0; i < nplay; i++) { Veh *v = myveh(i); if (!v || !v->job || hero[i].seat) continue; if (v->hit > 2.2f - .3f * job_lvl(job_on) && qflash <= 0) { qflash = 1; if (J->cargo == C_FRAGILE) { job_n -= v->hit > 5 ? 2 : 1; job_q = CLAMP(job_n / (float)J->n, 0, 1); toast(job_on == 5 ? "وگعت ركية! باقي %d" : "انكسرت غرضة! باقي %d", job_n < 0 ? 0 : job_n); } else job_q -= fminf(.34f, v->hit * .025f); } } if (job_q <= .02f || (J->cargo == C_FRAGILE && job_n <= 0)) { finish(0); return; } }
    if (J->limit > 0 && job_step > 0 && job_time > job_limit(J)) { finish(0); return; }
    if (s->kind == GO_CP) {
        for (i = 0; i < nplay; i++) if (race_cp[i] < NCP && hypotf(hero[i].x - cps[race_cp[i]][0], hero[i].z - cps[race_cp[i]][1]) < 9.5f && job_time > 0) {
            race_cp[i]++; snd_play(SFX_COIN, .7f, 0); if (race_cp[i] < NCP) continue; { int pl = ++race_place; if (race_first < 0) { race_first = i; race_left = 15; job_q = pl == 1 ? 1 : pl == 2 ? .55f : .2f; if (nplay > 1 && race_cp[!i] < NCP) toast(pl == 1 ? "%s طلع الأول! %s بعده بالسباق" : "%s وصل! %s بعده بالسباق", pname[i], pname[!i]); } } }
        if (race_first >= 0 && (race_left -= dt, nplay < 2 || race_cp[!race_first] >= NCP || race_left <= 0)) { finish(1); return; }
        for (i = 0; i < 2; i++) if (rival[i] >= 0) race_ai(i, dt); if (race_first < 0 && rcp[0] >= NCP && rcp[1] >= NCP) finish(0); return;
    }
    job_target(&x, &z); { int at = -1; for (i = 0; i < nplay; i++) { Veh *v = myveh(i); if (hypotf(hero[i].x - x, hero[i].z - z) < 5.2f && (!v || (v->speed < 1.2f && !hero[i].seat))) at = i; }
        if (at < 0) { hold = 0; return; } hold_who = at; { Veh *v = myveh(at); static float warn; warn -= dt; if (!v || (J->def >= 0 && v->def != J->def) || (job_step > 0 && !v->job)) { if (warn <= 0) { char b[96]; if (job_step > 0) toast("ارجع لسيارة الحمل"); else { snprintf(b, sizeof b, J->def >= 0 ? "هاي الشغلة تريد %s" : "تعال بسيارة", J->def >= 0 ? vdef[J->def].name : ""); toast("%s", b); } warn = 4; } hold = 0; return; }
            hold += dt; if (hold < 1.5f) return; hold = 0; snd_play(SFX_DOOR, .8f, 0); if (job_step == 0) job_time = 0; if (s->kind == GO_LOAD) { v->job = 8; /* cargo, nobody in the seat */ job_n = J->n; } else if (s->kind == GO_PICK) { v->job = J->n == 4 ? 2 : 1 + rand() % 2; job_n = J->n; if (J->limit > 0) job_time = 0; } else if (s->kind == GO_OUT) { job_n--; if (job_n <= 0) v->job = 0; } else v->job = 0; job_step++; if (job_step >= 7 || !J->st[job_step].place) finish(1); else snd_play(SFX_SELECT, .7f, 0); } }
}
/* the lanterns that mark a place, and loads on the vehicles */
void jobs_draw(void) {
    int j, i; float x, z; Model *L = r_model("lantern"); float t = r_env.time; M4 m;
    if (job_on < 0) { for (j = 0; j < jobs_count; j++) if (!job_need(j)) { job_marker(j, &x, &z); m = m_mul(m_trans(x, ground(x, z, 0) + 2.7f + sinf(t * 1.6f + j) * .15f, z), m_mul(m_roty(t * .7f + j), m_scale(1.5f, 1.5f, 1.5f))); r_draw_model(L, &m, ~0u); } }
    else for (i = 0; i < nplay; i++) if (job_aim(i, &x, &z)) { m = m_mul(m_trans(x, ground(x, z, 0) + 3.0f + sinf(t * 2) * .2f, z), m_mul(m_roty(t), m_scale(2.2f, 2.2f, 2.2f))); r_draw_model(L, &m, ~0u); if (jobs[job_on].st[job_step].kind == GO_CP && race_cp[i] < NCP) { int k = race_cp[i]; m = m_mul(m_trans(x, 0, z), m_roty(cps[k][2])); r_draw_model(r_model("arch"), &m, ~0u); } }
    for (i = 0; i < MAXV; i++) if (veh[i].on && veh[i].job && job_on >= 0 && jobs[job_on].cargo != C_PEOPLE) { const Veh *v = &veh[i]; const VDef *D = &vdef[v->def]; M4 b = m_ident(); int k, n = CLAMP(job_n, 1, 8); if (v->def != V_WANIT && v->def != V_STUTA && v->def != V_TRUCK) continue; b.m[0] = v->X.x; b.m[1] = v->X.y; b.m[2] = v->X.z; b.m[4] = v->Y.x; b.m[5] = v->Y.y; b.m[6] = v->Y.z; b.m[8] = v->Z.x; b.m[9] = v->Z.y; b.m[10] = v->Z.z; b.m[12] = v->p.x; b.m[13] = v->p.y; b.m[14] = v->p.z; for (k = 0; k < n; k++) { M4 q = m_mul(b, m_trans((v->def == V_STUTA ? -.70f : -1.05f) - (k % 4 / 2) * .62f, -D->h + (v->def == V_STUTA ? .82f : .78f) + (k / 4) * .44f, k & 1 ? .32f : -.32f)); r_draw_model(r_model("crate"), &q, ~0u); } }
}
/* heads up lines of the running job, drawn at the top of the picture */
void job_hud(int who, float oy) {
    const Job *J; const Step *s; char b[160]; const char *txt; float y = (oy > 0 ? 34 : 52) + oy, w; uint32_t WH = RGB(246, 240, 224), GOLD = RGB(240, 190, 80); if (job_on < 0) return; J = &jobs[job_on]; s = &J->st[job_step]; txt = s->text; if (need_ride(who)) { const Veh *q = job_veh(); if (q) { snprintf(b, sizeof b, job_step > 0 ? "ارجع لـ%s، الحمل بيها" : "بالأول اصعد: %s", vdef[q->def].name); txt = b; } else txt = "بالأول اصعد بسيارة"; } w = fmaxf(s->kind == GO_CP ? 366 : job_step > 0 && J->cargo && J->cargo != C_FRAGILE ? J->limit > 0 ? 356 : 270 : 0, g_textw(txt, 27)); w = fmaxf(w, g_textw(J->name, 22)) + 60; g_rrect(640 - w / 2, y - 22, w, J->cargo && job_step > 0 ? 92 : J->limit > 0 || s->kind == GO_CP ? 88 : 62, 14, ALPHA(RGB(18, 26, 34), 215)); g_text(640, y - 4, 22, GOLD, A_CENTER, J->name); g_text(640, y + 22, 27, need_ride(who) ? GOLD : WH, A_CENTER, txt); y += 52;
    if (s->kind == GO_CP) { if (job_time < 0) g_textf(640, (nplay > 1 ? 250 : 300) + oy, nplay > 1 ? 100 : 120, GOLD, A_CENTER, "%d", (int)ceilf(-job_time)); else { int c = race_cp[who], pl = 1, k, n = nplay > 1 ? 4 : 3; float me; if (c >= NCP) c = NCP - 1; me = c * 1000 - hypotf(hero[who].x - cps[c][0], hero[who].z - cps[c][1]); for (k = 0; k < 2; k++) if (rival[k] >= 0) { int r = rcp[k]; if (r >= NCP || r * 1000 - hypotf(veh[rival[k]].p.x - cps[r][0], veh[rival[k]].p.z - cps[r][1]) > me) pl++; } if (nplay > 1) { int r = race_cp[!who]; if (r >= NCP || r * 1000 - hypotf(hero[!who].x - cps[r][0], hero[!who].z - cps[r][1]) > me) pl++; } snprintf(b, sizeof b, "المركز %d من %d   القوس %d من %d   %d ث", pl, n, c + 1, NCP, (int)job_time); g_text(640, y, 22, pl == 1 ? GOLD : WH, A_CENTER, b); } }
    else if (job_step > 0 && J->cargo) { float q = job_q, bx = 640 - (J->limit > 0 ? 92 : 135); const char *lab = J->cargo == C_HOT ? (q > .45f ? "الأكل بعده حار" : "الأكل دا يبرد") : J->cargo == C_ICE ? (q > .45f ? "الثلج بعده زين" : "الثلج دا يموع") : J->cargo == C_PEOPLE ? (q > .6f ? "الراكب مرتاح" : "الراكب زعلان") : "الحمل"; if (J->cargo == C_FRAGILE) { snprintf(b, sizeof b, "الحمل: %d من %d", job_n, J->n); g_text(640, y + 2, 22, WH, A_CENTER, b); } else { g_text(bx + 154, y + 2, 22, WH, A_LEFT, lab); g_rrect(bx, y - 4, 140, 12, 6, ALPHA(0, 140)); g_rrect(bx, y - 4, 140 * CLAMP(q, .06f, 1), 12, 6, q > .45f ? RGB(120, 190, 110) : RGB(226, 110, 60)); } if (J->limit > 0) { int r = (int)(job_limit(J) - job_time); g_textf(bx - 20, y + 2, 24, r < 15 ? RGB(255, 150, 124) : WH, A_RIGHT, "%d:%02d", r / 60, r % 60); } }
    if (hold > 0 && who == hold_who) { float hy = oy + (nplay > 1 ? 246 : 400); g_ring(640, hy, 34, 8, ALPHA(0, 120)); g_arc(640, hy, 34, 8, -PI / 2, -PI / 2 + 2 * PI * hold / 1.5f, GOLD); }
}
#ifdef CITY_TEST
int dbg_race(int k) { return k == 0 ? race_cp[0] : k == 3 ? race_place : rcp[k - 1]; }
#endif
