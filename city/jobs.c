/* Everyday jobs of the quarter, the good name of the two friends, and the traffic warden's fines. */
#include "city.h"
int money = 5000, rep = 40, job_on = -1, job_done_mask, job_step; float job_time, wanted, job_q; int job_n; static float hold, qflash; static int race_cp[2], race_place, rival[2] = {-1, -1}, rcp[2]; static char dropname[2][8]; int job_who;
enum { GO_LOAD, GO_DROP, GO_PICK, GO_OUT, GO_CP };
enum { C_NONE, C_HOT, C_FRAGILE, C_ICE, C_PEOPLE };
typedef struct { const char *place; int kind; const char *text; } Step;
typedef struct { const char *name, *brief, *start; int def; int pay; float limit; int cargo, n; Step st[7]; } Job;
static const Job jobs[] = {
    {"الغدا قبل لا يبرد", "اخذ التمن والمرگ من المطعم لبيت أم نور وهو حار.", "rest", V_WANIT, 4000, 0, C_HOT, 1, {{"rest", GO_LOAD, "حمّل الغدا من المطعم"}, {"noor", GO_DROP, "وصّل الغدا لبيت أم نور"}}},
    {"عشر نفرات كباب", "الخطار وصلوا والكباب بعده بالمطعم، لحگ عليهم.", "kebab", V_WANIT, 6500, 0, C_HOT, 10, {{"kebab", GO_LOAD, "حمّل الكباب"}, {"guests", GO_DROP, "وصّل الكباب لبيت الخطار"}}},
    {"أول كروة", "شوف زبون ووصله لباب بيته، وعلى كيفك بالسياقة.", "cabs", V_TAXI, 3500, 0, C_PEOPLE, 1, {{"?0", GO_PICK, "روح للزبون"}, {"?1", GO_OUT, "وصّل الزبون"}}},
    {"الطالب المستعجل", "عنده امتحان وتأخر، وصله بالوقت وبلا دگ.", "new1", -1, 5000, 95, C_PEOPLE, 1, {{"new1", GO_PICK, "خلي الطالب يصعد"}, {"school", GO_OUT, "للمدرسة، بسرعة وبهدوء"}}},
    {"عبرية الصبح", "اخذ أربع ركاب من الكراج ونزل كل واحد بمكانه.", "garage", V_MINIBUS, 8000, 0, C_PEOPLE, 4, {{"garage", GO_PICK, "خلي الركاب يصعدون"}, {"mosque", GO_OUT, "نزّل الحجي يم الجامع"}, {"souq", GO_OUT, "نزّل الخالة بالسوگ"}, {"post", GO_OUT, "نزّل الموظف بالبريد"}, {"corn", GO_OUT, "نزّل الأخير بالكورنيش"}}},
    {"ستوتة الركي", "انقل الركي من العلوة للسوگ، ولا توگع وحدة.", "alwa", V_STUTA, 6000, 0, C_FRAGILE, 12, {{"alwa", GO_LOAD, "حمّل الركي"}, {"souq", GO_DROP, "وصّل الركي للسوگ، على كيفك"}}},
    {"بيت جديد", "انقل غراض الجيران بالستوتة، ودير بالك على الثلاجة.", "big", V_STUTA, 7500, 0, C_FRAGILE, 6, {{"big", GO_LOAD, "حمّل الغراض"}, {"new2", GO_DROP, "نزّل الغراض بالبيت الجديد"}}},
    {"الثلج دا يموع", "اخذ قوالب الثلج لأبو الشربت قبل لا تصير مي.", "east", V_WANIT, 7000, 0, C_ICE, 8, {{"east", GO_LOAD, "حمّل قوالب الثلج"}, {"sherbet", GO_DROP, "لأبو الشربت، الثلج دا يموع!"}}},
    {"جليكان بانزين", "صاحبنا انگطع بنص الشارع، اخذله بانزين.", "fuel", -1, 5500, 0, C_NONE, 1, {{"fuel", GO_LOAD, "عبّي الجليكان"}, {"stuck", GO_DROP, "صاحبنا واگف بالشارع العام"}}},
    {"سباق الكورنيش", "سباق للونسة، يعجبك ادخله وما يعجبك عوفه.", "corn", -1, 10000, 0, C_NONE, 1, {{"*", GO_CP, "الحگ على الأقواس"}}},
};
int jobs_count = sizeof jobs / sizeof *jobs;
/* race: down one bank, over the bridge, up the other bank and back */
static const float cps[][3] = {{5 * BP - 3.3f, 1.5f * BP, PI / 2}, {5 * BP - 3.3f, 3.5f * BP, PI / 2}, {5 * BP - 3.3f, 5.4f * BP, PI / 2}, {5.5f * BP, 6 * BP + 3.3f, 0}, {6 * BP + 3.3f, 5.4f * BP, -PI / 2}, {6 * BP + 3.3f, 3.5f * BP, -PI / 2}, {6 * BP + 3.3f, 2.5f * BP, -PI / 2}, {5.5f * BP, 2 * BP - 3.3f, PI}, {5 * BP - 3.3f, 2.6f * BP, PI / 2}, {5 * BP - 3.3f, 3.8f * BP, PI / 2}};
#define NCP ((int)(sizeof cps / sizeof *cps))
const char *job_name(int j) { return jobs[j].name; } const char *job_brief(int j) { return jobs[j].brief; } int job_pay(int j) { return jobs[j].pay; }
int job_marker(int j, float *x, float *z) { const Place *p = place(jobs[j].start); *x = p->x; *z = p->z; return 1; }
static const char *stplace(const Step *s) { return s->place[0] == '?' ? dropname[s->place[1] - '0'] : s->place; }
int job_target(float *x, float *z) { const Step *s; const Place *p; if (job_on < 0) return 0; s = &jobs[job_on].st[job_step]; if (s->kind == GO_CP) { int k = race_cp[0]; if (nplay > 1 && race_cp[1] > k) k = race_cp[1]; if (k >= NCP) k = NCP - 1; *x = cps[k][0]; *z = cps[k][1]; return 1; } p = place(stplace(s)); *x = p->x; *z = p->z; return 1; }
int job_target_for(int i, float *x, float *z) { if (job_on >= 0 && jobs[job_on].st[job_step].kind == GO_CP) { int k = race_cp[i]; if (k >= NCP) return 0; *x = cps[k][0]; *z = cps[k][1]; return 1; } return job_target(x, z); }
void offence(float k, int who) { rep = CLAMP((int)(rep - k * .8f - .5f), 0, 100); wanted += k * 5; if (wanted > 60) { int f = money < 2500 ? money : 2500; money -= f; wanted = 0; snd_play(SFX_WARN, .8f, 0); toast("المرور غرّم %s %d دينار بسبب الدگ", pname[who], f); } }
static Veh *spawn_keep(int def, const char *pl, float off, int keep) { const Place *p = place(pl); Veh *v; float a = p->ry; int i; for (i = 0; i < 5; i++) { float x = p->x + cosf(a) * off, z = p->z - sinf(a) * off; int j, bad = 0; for (j = 0; j < MAXV; j++) if (veh[j].on && hypotf(veh[j].p.x - x, veh[j].p.z - z) < 5) { if (veh[j].mode == 1) veh[j].on = 0; else bad = 1; } if (!bad) { v = veh_new(def, x, z, a, 0); if (v) v->keep = keep; return v; } off += 6; } return 0; }
void jobs_init(void) {
    static const struct { int d; const char *p; float o; } park[] = {{V_COMPACT, "noor", 9}, {V_SUV, "guests", 10}, {V_MOTO, "souq", 12}, {V_COUPE, "east", -12}, {V_SUPER, "clinic", 10}, {V_TRACTOR, "farm", 12}, {V_EV, "new2", 9}, {V_MUSCLE, "big", -14}, {V_SEDAN, "school", 14}};
    int i; job_on = -1; wanted = 0; for (i = 0; i < MAXV; i++) veh[i].on = 0; memset(ped, 0, sizeof ped); spawn_keep(V_SALAM, "home", -5.5f, 1); spawn_keep(V_AHMAD, "home", 4.5f, 1); spawn_keep(V_WANIT, "rest", -8, 1); spawn_keep(V_TAXI, "cabs", -7, 1); spawn_keep(V_MINIBUS, "garage", 7, 1); spawn_keep(V_STUTA, "alwa", -7, 1); { Veh *v = spawn_keep(V_POLICE, "police", -8, 0); (void)v; }
    for (i = 0; i < 9; i++) spawn_keep(park[i].d, park[i].p, park[i].o, 0);
}
static Veh *myveh(int i) { return hero[i].car ? &veh[hero[i].car - 1] : 0; }
int job_near(int i) { int j; float x, z; if (job_on >= 0) return -1; for (j = 0; j < jobs_count; j++) { job_marker(j, &x, &z); if (hypotf(hero[i].x - x, hero[i].z - z) < 4.6f && (!hero[i].car || veh[hero[i].car - 1].speed < 2.5f)) return j; } return -1; }
void job_start(int j, int who) {
    const Job *J = &jobs[j]; int i; job_on = j; job_step = 0; job_time = 0; job_q = 1; job_n = 0; hold = 0; job_who = who; race_cp[0] = race_cp[1] = 0; race_place = 0; snd_play(SFX_SELECT, .8f, 0);
    if (J->def == V_TAXI) { static const char *A[] = {"mosque", "park", "post", "clinic", "school", "souq", "corn", "pitch"}, *B[] = {"noor", "guests", "new1", "new2", "farm", "hills", "big", "alwa"}; snprintf(dropname[0], 8, "%s", A[rand() & 7]); snprintf(dropname[1], 8, "%s", B[rand() & 7]); }
    if (J->def >= 0) { int ok = 0; for (i = 0; i < MAXV; i++) if (veh[i].on && veh[i].def == J->def && veh[i].keep) { if (hypotf(veh[i].p.x - hero[who].x, veh[i].p.z - hero[who].z) < 40 || veh[i].drv[0]) ok = 1; else { veh[i].on = 0; } } if (!ok) spawn_keep(J->def, J->start, -6, 1); }
    if (J->st[0].kind == GO_CP) { for (i = 0; i < 2; i++) { static const int R[] = {V_COUPE, V_MUSCLE}; Veh *v = spawn_keep(R[i], "corn", -10 - 7 * i, 0); rcp[i] = 0; rival[i] = v ? (int)(v - veh) : -1; if (v) { v->mode = 2; v->npc = 1 + i; } } job_time = -3; }
    toast("%s", J->brief);
}
static void clear_rivals(void) { int i; for (i = 0; i < 2; i++) { if (rival[i] >= 0) { veh[rival[i]].mode = 0; veh[rival[i]].npc = 0; veh[rival[i]].job = 0; } rival[i] = -1; } }
static void unload(void) { int i; for (i = 0; i < MAXV; i++) veh[i].job = 0; }
void job_cancel(void) { if (job_on < 0) return; job_on = -1; clear_rivals(); unload(); toast("عفنا الشغلة. نرجعلها بعدين"); snd_play(SFX_BACK, .7f, 0); }
extern int save_ask;
static void finish(int ok) { const Job *J = &jobs[job_on]; int p; clear_rivals(); unload(); if (ok) { p = (int)(J->pay * (.4f + .6f * job_q) / 250) * 250; money += p; rep = CLAMP(rep + 5 + (job_q > .85f ? 3 : 0), 0, 100); job_done_mask |= 1 << job_on; snd_play(SFX_CASH, .9f, 0); snd_play(SFX_WIN, .7f, 0); toast("خلصت الشغلة! +%d دينار", p); save_ask = 1; } else { snd_play(SFX_LOSE, .8f, 0); toast("ما ضبطت. نعيدها؟"); } job_on = -1; }
static void race_ai(int k, float dt) {
    Veh *v = &veh[rival[k]]; float tx, tz, dx, dz, a, d, sp = veh_fwd(v), tv; (void)dt; if (rcp[k] >= NCP) { v->gas = 0; v->brk = .6f; return; } tx = cps[rcp[k]][0] + (k ? 1.6f : -1.2f) * fabsf(sinf(cps[rcp[k]][2])); tz = cps[rcp[k]][1] + (k ? 1.6f : -1.2f) * fabsf(cosf(cps[rcp[k]][2])); dx = tx - v->p.x; dz = tz - v->p.z; d = hypotf(dx, dz); if (d < 12) { rcp[k]++; if (rcp[k] == NCP) race_place++; return; }
    a = atan2f(dx * v->Z.x + dz * v->Z.z, dx * v->X.x + dz * v->X.z); v->steer = CLAMP(a * 1.7f, -1, 1); tv = 20 + k * 1.5f; { int n = rcp[k] + 1; if (n < NCP) { float t = fabsf(wrapa(cps[n][2] - cps[rcp[k]][2])); if (t > .5f && d < 34) tv = 8.5f; } } if (fabsf(a) > .5f) tv = fminf(tv, 7); if (job_time < 0) tv = 0; v->gas = CLAMP((tv - sp) * .4f, 0, 1); v->brk = CLAMP((sp - tv - 1) * .25f, 0, 1); v->hb = 0; if (sp < .6f && job_time > 2) { v->wait += dt; if (v->wait > 2.5f) { v->gas = 0; v->brk = 1; v->steer = -v->steer; if (v->wait > 4.2f) v->wait = 0; } } else if (v->wait < 2.5f) v->wait = 0; if (v->wait > 2.5f) { v->wait += dt; v->gas = 0; v->brk = 1; if (v->wait > 4.2f) v->wait = 0; }
}
void jobs_tick(float dt) {
    int i; const Job *J; const Step *s; float x, z; wanted = fmaxf(0, wanted - dt * 1.2f); qflash = fmaxf(0, qflash - dt); if (job_on < 0) return; J = &jobs[job_on]; s = &J->st[job_step]; { int c0 = job_time < 0 ? (int)ceilf(-job_time) : 0; job_time += dt; if (s->kind == GO_CP && job_time < 0 && (int)ceilf(-job_time) != c0) snd_play(SFX_BEEP, .8f, 0); if (s->kind == GO_CP && job_time >= 0 && job_time - dt < 0) snd_play(SFX_GO, .9f, 0); }
    /* cargo */
    if (job_step > 0 && J->cargo) { for (i = 0; i < nplay; i++) { Veh *v = myveh(i); if (!v || !v->job || hero[i].seat) continue; if (J->cargo == C_HOT) job_q -= dt / 150; if (J->cargo == C_ICE) job_q -= dt / 115 * (day_t > 9 && day_t < 18 ? 1.15f : .8f); if (v->hit > 2.2f && qflash <= 0) { qflash = 1; if (J->cargo == C_FRAGILE) { job_n -= v->hit > 5 ? 2 : 1; job_q = CLAMP(job_n / (float)J->n, 0, 1); toast(job_on == 5 ? "وگعت ركية! باقي %d" : "انكسرت غرضة! باقي %d", job_n < 0 ? 0 : job_n); } else job_q -= fminf(.34f, v->hit * .025f); } } if (job_q <= .02f || (J->cargo == C_FRAGILE && job_n <= 0)) { finish(0); return; } }
    if (J->limit > 0 && job_step > 0 && job_time > J->limit) { toast("راح الوقت"); finish(0); return; }
    if (s->kind == GO_CP) {
        for (i = 0; i < nplay; i++) if (race_cp[i] < NCP) { if (hypotf(hero[i].x - cps[race_cp[i]][0], hero[i].z - cps[race_cp[i]][1]) < 9.5f && job_time > 0) { race_cp[i]++; snd_play(SFX_COIN, .7f, 0); if (race_cp[i] == NCP) { int pl = ++race_place; job_q = pl == 1 ? 1 : pl == 2 ? .55f : .2f; toast(pl == 1 ? "%s طلع الأول!" : "%s وصل للنهاية", pname[i]); finish(1); return; } } }
        for (i = 0; i < 2; i++) if (rival[i] >= 0) race_ai(i, dt); if (race_place >= 2 && race_cp[0] < NCP) { finish(0); } return;
    }
    job_target(&x, &z); { int at = -1; for (i = 0; i < nplay; i++) { Veh *v = myveh(i); if (hypotf(hero[i].x - x, hero[i].z - z) < 5.2f && (!v || (v->speed < 1.2f && !hero[i].seat))) at = i; }
        if (at < 0) { hold = 0; return; } { Veh *v = myveh(at); static float warn; warn -= dt; if (!v || (J->def >= 0 && v->def != J->def) || (job_step > 0 && !v->job)) { if (warn <= 0) { char b[96]; if (job_step > 0) toast("ارجع لسيارة الحمل"); else { snprintf(b, sizeof b, J->def >= 0 ? "هاي الشغلة تريد %s" : "تعال بسيارة", J->def >= 0 ? vdef[J->def].name : ""); toast("%s", b); } warn = 4; } hold = 0; return; }
            hold += dt; if (hold < 1.5f) return; hold = 0; snd_play(SFX_DOOR, .8f, 0); if (s->kind == GO_LOAD) { v->job = 1; job_n = J->n; } else if (s->kind == GO_PICK) { v->job = J->n == 4 ? 2 : 1 + rand() % 2; job_n = J->n; if (J->limit > 0) job_time = 0; } else if (s->kind == GO_OUT) { job_n--; if (job_n <= 0) v->job = 0; } else v->job = 0; job_step++; if (job_step >= 7 || !J->st[job_step].place) finish(1); else snd_play(SFX_SELECT, .7f, 0); } }
}
/* the lanterns that mark a place, and loads on the vehicles */
void jobs_draw(void) {
    int j, i; float x, z; Model *L = r_model("lantern"); float t = r_env.time; M4 m;
    if (job_on < 0) { for (j = 0; j < jobs_count; j++) { job_marker(j, &x, &z); m = m_mul(m_trans(x, ground(x, z, 0) + 2.7f + sinf(t * 1.6f + j) * .15f, z), m_mul(m_roty(t * .7f + j), m_scale(1.5f, 1.5f, 1.5f))); r_draw_model(L, &m, ~0u); } }
    else for (i = 0; i < nplay; i++) if (job_target_for(i, &x, &z)) { m = m_mul(m_trans(x, ground(x, z, 0) + 3.0f + sinf(t * 2) * .2f, z), m_mul(m_roty(t), m_scale(2.2f, 2.2f, 2.2f))); r_draw_model(L, &m, ~0u); if (jobs[job_on].st[job_step].kind == GO_CP) { int k = race_cp[i]; m = m_mul(m_trans(x, 0, z), m_roty(cps[k][2])); r_draw_model(r_model("arch"), &m, ~0u); } }
    for (i = 0; i < MAXV; i++) if (veh[i].on && veh[i].job && job_on >= 0 && jobs[job_on].cargo != C_PEOPLE) { const Veh *v = &veh[i]; const VDef *D = &vdef[v->def]; M4 b = m_ident(); int k, n = CLAMP(job_n, 1, 8); if (v->def != V_WANIT && v->def != V_STUTA && v->def != V_TRUCK) continue; b.m[0] = v->X.x; b.m[1] = v->X.y; b.m[2] = v->X.z; b.m[4] = v->Y.x; b.m[5] = v->Y.y; b.m[6] = v->Y.z; b.m[8] = v->Z.x; b.m[9] = v->Z.y; b.m[10] = v->Z.z; b.m[12] = v->p.x; b.m[13] = v->p.y; b.m[14] = v->p.z; for (k = 0; k < n; k++) { M4 q = m_mul(b, m_trans((v->def == V_STUTA ? -.70f : -1.05f) - (k % 4 / 2) * .62f, -D->h + (v->def == V_STUTA ? .82f : .78f) + (k / 4) * .44f, k & 1 ? .32f : -.32f)); r_draw_model(r_model("crate"), &q, ~0u); } }
}
/* heads up lines of the running job, drawn at the top of the picture */
void job_hud(void) {
    const Job *J; const Step *s; char b[160]; float y = 34, w; uint32_t WH = RGB(246, 240, 224), GOLD = RGB(240, 190, 80); if (job_on < 0) return; J = &jobs[job_on]; s = &J->st[job_step]; w = fmaxf(g_textw(s->text, 27), g_textw(J->name, 20)) + 60; g_rrect(640 - w / 2, 12, w, J->cargo && job_step > 0 ? 92 : J->limit > 0 || s->kind == GO_CP ? 88 : 62, 14, ALPHA(RGB(18, 26, 34), 170)); g_text(640, y - 4, 19, GOLD, A_CENTER, J->name); g_text(640, y + 22, 27, WH, A_CENTER, s->text); y += 52;
    if (s->kind == GO_CP) { if (job_time < 0) g_textf(640, 300, 120, GOLD, A_CENTER, "%d", (int)ceilf(-job_time)); else { snprintf(b, sizeof b, "القوس %d من %d", race_cp[0] + 1 > NCP ? NCP : race_cp[0] + 1, NCP); g_text(640, y, 20, WH, A_CENTER, b); } }
    else if (job_step > 0 && J->cargo) { float q = job_q, bx = 640 - 70; const char *lab = J->cargo == C_HOT ? (q > .45f ? "الأكل بعده حار" : "الأكل دا يبرد") : J->cargo == C_ICE ? (q > .45f ? "الثلج بعده زين" : "الثلج دا يموع") : J->cargo == C_PEOPLE ? (q > .6f ? "الراكب مرتاح" : "الراكب زعلان") : "الحمل"; if (J->cargo == C_FRAGILE) { snprintf(b, sizeof b, "الحمل: %d من %d", job_n, J->n); g_text(640, y + 2, 20, WH, A_CENTER, b); } else { g_text(bx + 150, y + 2, 18, WH, A_LEFT, lab); g_rrect(bx, y - 4, 140, 12, 6, ALPHA(0, 140)); g_rrect(bx, y - 4, 140 * CLAMP(q, .06f, 1), 12, 6, q > .45f ? RGB(120, 190, 110) : RGB(226, 110, 60)); } if (J->limit > 0) { int r = (int)(J->limit - job_time); g_textf(bx - 20, y + 2, 22, r < 15 ? RGB(240, 100, 70) : WH, A_RIGHT, "%d:%02d", r / 60, r % 60); } }
    if (hold > 0) { g_ring(640, 400, 34, 8, ALPHA(0, 120)); g_arc(640, 400, 34, 8, -PI / 2, -PI / 2 + 2 * PI * hold / 1.5f, GOLD); }
}
#ifdef CITY_TEST
int dbg_race(int k) { return k == 0 ? race_cp[0] : k == 3 ? race_place : rcp[k - 1]; }
#endif
