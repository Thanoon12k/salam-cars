/* Salam, Ahmad and the people of the quarter: walking, talking, stepping aside, borrowing cars. */
#include "city.h"
Hero hero[2]; Ped ped[MAXP]; int nplay = 1;
const char *pname[2] = {"سلام", "أحمد"}; const uint32_t pcol[2] = {0xFF2FA79A, 0xFFE08A3C};
static const char *talk[] = {
    "شلونك عيني؟", "هلا بيك، وين رايح؟", "على كيفك، أكو جهال بالشارع!", "الله يساعدك.", "تكسي! وگف يمعود!", "حر اليوم يسوي البيض مگلي.", "هورنك گعد المحلة كلها!", "تشرب چاي؟", "ريحة الكباب واصلة لهنا.", "شكو ماكو؟",
    "السوگ اليوم زحمة.", "خوش سيارة، مبروك عليك!", "دير بالك من الطسة!", "وين أقرب بانزينخانة؟", "إجت الكهرباء!", "انطينا درب، نريد نعبر.", "الصمون حار، لحگ عليه!", "عندك خردة؟", "لا تستعجل، الدنيا ما تطير.", "باچر نطلع سوية للنهر؟",
};
static const char *angry[] = {"ولك شوف گدامك!", "يابه على كيفك!", "هاي شنو هالسياقة!", "كسرتلي ظهري يمعود!"};
static const char *PM[] = {"man1", "man2", "woman1", "woman2", "worker", "cook", "police"}, *PF[] = {"man1_far", "man2_far", "woman1_far", "woman2_far", "worker_far", "cook_far", "police_far"};      /* lighter copies further away */
 static const float WS[] = {1.30f, 1.27f, 1.17f, 1.17f, 1.30f, 1.25f, 1.33f}, RS[] = {2.09f, 2.08f, 1.91f, 1.91f, 2.08f, 2.00f, 2.13f};      /* metres per walking and running cycle */
void focus_point(int i, float *x, float *z, float *vx, float *vz) { *x = hero[i].x; *z = hero[i].z; *vx = hero[i].at.x - hero[i].eye.x; *vz = hero[i].at.z - hero[i].eye.z; { float l = sqrtf(*vx * *vx + *vz * *vz) + 1e-5f; *vx /= l; *vz /= l; } }
static int cell_ok(int c, int r) { return c >= 0 && r >= 0 && c < NC && r < NR && city_map[r][c] != '~' && city_map[r][c] != 'D' && city_map[r][c] != 'F'; }
static void ped_new(Ped *p, int fresh) {      /* fresh: the quarter is still empty, so people may also start in view */
    int t; for (t = 0; t < 14; t++) { float px, pz, vx, vz; int c, r, k, q, near = 0; v3 a, b, o; focus_point((int)(frnd() * (nplay - .01f)), &px, &pz, &vx, &vz); c = (int)floorf((px + (frnd() - .5f) * 170) / BP); r = (int)floorf((pz + (frnd() - .5f) * 170) / BP); if (!cell_ok(c, r)) continue; k = rand() & 3; a = walk_corner(c, r, k); b = walk_corner(c, r, (k + 1) & 3); o = vadd(a, vmul(vsub(b, a), frnd()));
        for (q = 0; q < nplay; q++) { float d; focus_point(q, &px, &pz, &vx, &vz); d = hypotf(o.x - px, o.z - pz); if (d < (fresh ? 7 : 24) || (!fresh && d < 75 && (o.x - px) * vx + (o.z - pz) * vz > d * .4f)) near = 1; if (d > 110) near |= 2; } if (near & 1) continue;
        memset(p, 0, sizeof *p); p->on = 1; { static const int K[] = {0, 1, 2, 3, 0, 1, 4, 0, 1, 2, 3, 5, 0, 1, 4, 6}; p->kind = K[rand() & 15]; } p->c = c; p->r = r; p->dir = rand() & 1 ? 1 : 3; p->k = p->dir == 1 ? k : (k + 1) & 3; p->x = o.x; p->z = o.z; p->y = .14f; p->v = 1.15f + frnd() * .4f; p->ph = frnd(); p->phase = frnd() * 9; return; }
}
static v3 ped_goal(const Ped *p) { return walk_corner(p->c, p->r, (p->k + p->dir) & 3); }
void ped_tick(float dt) {
    int i, j, want = 26, on = 0; static int fresh; for (i = 0; i < MAXP; i++) on += ped[i].on; if (on < 3) fresh = 1; else if (on > 18) fresh = 0; if (day_t < 6 || day_t > 22) want = 10; if (nplay > 1) want += 6;
    for (i = 0; i < MAXP; i++) {
        Ped *p = &ped[i]; float m = 1e9f, dx, dz, d; v3 g; if (!p->on) { if (i < want && (fresh || frnd() < dt * 4)) ped_new(p, fresh); continue; }
        for (j = 0; j < nplay; j++) m = fminf(m, hypotf(p->x - hero[j].x, p->z - hero[j].z)); if (m > 125 || (i >= want && m > 60)) { p->on = 0; continue; }
        if (p->down > 0) { p->down -= dt; if (p->down <= 0) { p->say = angry[rand() & 3]; p->talk = 2.5f; } continue; } if (p->talk > 0) { p->talk -= dt; if (p->talk <= 0) p->say = 0; }
        /* cars that come too close: jump aside; a real hit knocks down (they get up again) */
        for (j = 0; j < MAXV; j++) { const Veh *v = &veh[j]; const VDef *D; float ox, oz, f, s, sp; if (!v->on || v->speed < 1.2f) continue; D = &vdef[v->def]; ox = p->x - v->p.x; oz = p->z - v->p.z; if (ox * ox + oz * oz > 200) continue; f = ox * v->X.x + oz * v->X.z; s = ox * v->Z.x + oz * v->Z.z; sp = veh_fwd(v); if (sp < 0) { f = -f; }
            if (fabsf(f) < D->L / 2 + .25f && fabsf(s) < D->W / 2 + .2f && fabsf(p->y - (v->p.y - D->h)) < 1.5f) { float si = s > 0 ? 1 : -1; p->x += v->Z.x * si * .25f; p->z += v->Z.z * si * .25f; if (v->speed > 3.2f) { p->down = 3.2f; p->ry = atan2f(-v->X.z, v->X.x); p->x += v->X.x * .5f; p->z += v->X.z * .5f; snd_play(SFX_OUCH, .7f, 0); if (v->drv[0]) offence(3, v->drv[0] - 1); } break; }
            if (f > 0 && f < D->L / 2 + v->speed * .75f && fabsf(s) < D->W / 2 + .9f && v->speed > 3 && p->flee <= 0) { float si = s > 0 ? 1 : -1; p->flee = .9f; p->ry = atan2f(-v->Z.z * si, v->Z.x * si); if (v->drv[0] && frnd() < .5f) { p->say = angry[rand() & 1]; p->talk = 1.8f; } } }
        if (p->down > 0) continue;
        if (p->flee > 0) { p->flee -= dt; p->x += cosf(p->ry) * 4.6f * dt; p->z -= sinf(p->ry) * 4.6f * dt; p->ph += dt * 4.6f / RS[p->kind]; box_push(&p->x, &p->z, .3f, p->y); p->y = ground(p->x, p->z, 0); continue; }
        if (p->talk > 0 && m < 4) { p->ph += dt * .5f; continue; }
        /* now and then somebody stops for a while; two who stop close together chat */
        if (p->rest > 0) { p->rest -= dt; p->cross = 1; p->ry += CLAMP(wrapa(p->face - p->ry), -3 * dt, 3 * dt); if (p->rest <= 0) p->chat = 0; continue; }
        if (frnd() < dt * .035f) { p->rest = 5 + frnd() * 9; p->face = p->ry + (rand() & 1 ? 1.4f : -1.4f); for (j = 0; j < MAXP; j++) { Ped *q = &ped[j]; float ox = q->x - p->x, oz = q->z - p->z; if (j != i && q->on && q->down <= 0 && q->flee <= 0 && ox * ox + oz * oz < 6) { p->face = atan2f(-oz, ox); q->face = atan2f(oz, -ox); q->rest = p->rest; p->chat = 1; q->chat = 0; break; } } continue; }
        g = ped_goal(p); dx = g.x - p->x; dz = g.z - p->z; d = hypotf(dx, dz);
        if (d < .5f) { p->k = (p->k + p->dir) & 3; if (frnd() < .45f) { static const int CX[4][2] = {{-1, 0}, {1, 0}, {1, 0}, {-1, 0}}, CK[4] = {1, 0, 3, 2}; int c = p->c + CX[p->k][0]; if (cell_ok(c, p->r)) { p->c = c; p->k = (CK[p->k] - p->dir) & 3; } } if (frnd() < .5f) p->dir = 4 - p->dir; continue; }
        { float w = atan2f(-dz, dx), a = wrapa(w - p->ry), sp = p->v; p->ry += CLAMP(a, -4 * dt, 4 * dt); for (j = 0; j < MAXV; j++) { const Veh *v = &veh[j]; float ox, oz, f, s; if (!v->on) continue; ox = v->p.x - p->x; oz = v->p.z - p->z; if (ox * ox + oz * oz > 60) continue; f = ox * cosf(p->ry) - oz * sinf(p->ry); s = ox * sinf(p->ry) + oz * cosf(p->ry); if (f > 0 && f < 4.5f && fabsf(s) < 2.6f && v->speed > .6f) sp = 0; }
            for (j = 0; j < MAXP; j++) if (j != i && ped[j].on) { float ox = p->x - ped[j].x, oz = p->z - ped[j].z, q = ox * ox + oz * oz; if (q < .45f && q > 1e-4f) { q = sqrtf(q); p->x += ox / q * dt * .8f; p->z += oz / q * dt * .8f; } }
            p->x += cosf(p->ry) * sp * dt; p->z -= sinf(p->ry) * sp * dt; box_push(&p->x, &p->z, .26f, p->y); { float gy = ground(p->x, p->z, 0); p->y += (gy - p->y) * fminf(1, dt * 14); } p->ph += sp * dt / WS[p->kind]; p->cross = sp < .1f; }
    }
}
void ped_draw(v3 eye) {
    int i; for (i = 0; i < MAXP; i++) { const Ped *p = &ped[i]; float D, a; M4 m; const char *clip = "walk"; float t = p->ph; if (!p->on) continue; D = hypotf(p->x - eye.x, p->z - eye.z); if (D > 105) continue; a = p->ry; if (p->down > 0) { clip = "lie"; t = 0; } else if (p->flee > 0) clip = "run"; else if (p->talk > 0 && p->say) { int j, n = 0; float b = 1e9f; clip = "talk"; for (j = 0; j < nplay; j++) { float q = hypotf(hero[j].x - p->x, hero[j].z - p->z); if (q < b) { b = q; n = j; } } if (b < 5) a = atan2f(-(hero[n].z - p->z), hero[n].x - p->x); else clip = "walk"; } else if (p->cross) { clip = p->chat && p->rest > 0 ? "talk" : "idle"; t = city_time * (p->chat ? .45f : .22f + p->phase * .008f) + p->phase; }
        m = m_mul(m_trans(p->x, p->y, p->z), m_roty(a)); r_draw_anim(r_anim(D > r_lod * .8f ? PF[p->kind] : PM[p->kind]), clip, t, 1, &m, ~0u); }
}
/* ---- the two heroes ---- */
static float key(int i, int b) { return pads[i].pressed & BIT(b) ? 1 : 0; }
static int pad_of(int i) { return i; }
static Veh *nearest_veh(const Hero *h, float *best, int *seat) {
    int i; Veh *r = 0; *best = 1e9f; for (i = 0; i < MAXV; i++) { Veh *v = &veh[i]; const VDef *D; float dx, dz, f, s, d; if (!v->on || v->mode == 1 || v->def == V_POLICE || v->Y.y < .2f) continue; if (v->drv[0] && (v->drv[1] || v->speed > 2)) continue; D = &vdef[v->def]; dx = h->x - v->p.x; dz = h->z - v->p.z; f = dx * v->X.x + dz * v->X.z; s = dx * v->Z.x + dz * v->Z.z; f = fmaxf(0, fabsf(f) - D->L / 2 + .5f); s = fmaxf(0, fabsf(s) - D->W / 2); d = hypotf(f, s); if (d < 2.6f && d < *best) { *best = d; r = v; *seat = v->drv[0] ? 1 : 0; } } return r;
}
static void leave(int i) {
    Hero *h = &hero[i]; Veh *v = &veh[h->car - 1]; const VDef *D = &vdef[v->def]; int k; float s = h->seat ? 1 : -1; for (k = 0; k < 4; k++) { float q = k & 1 ? -s : s, f = k < 2 ? 0 : -D->L / 2 - .7f, x = v->p.x + v->Z.x * q * (k < 2 ? D->W / 2 + .55f : 0) + v->X.x * f, z = v->p.z + v->Z.z * q * (k < 2 ? D->W / 2 + .55f : 0) + v->X.z * f, x0 = x, z0 = z; box_push(&x, &z, .3f, ground(x, z, 0)); if (hypotf(x - x0, z - z0) < .5f || k == 3) { h->x = x; h->z = z; break; } }
    h->y = ground(h->x, h->z, 0); h->ry = atan2f(-v->X.z, v->X.x); h->v = 0; if (h->seat == 0) { v->drv[0] = v->drv[1]; v->drv[1] = 0; if (v->drv[0]) hero[v->drv[0] - 1].seat = 0; } else v->drv[1] = 0; h->car = 0; h->cool = .5f; snd_play(SFX_DOOR, .8f, 0);
}
extern int rep;
void hero_tick(int i, float dt) {
    Hero *h = &hero[i]; Pad *p = &pads[pad_of(i)]; float mx = p->lx, my = p->ly, yaw; int k; h->cool = fmaxf(0, h->cool - dt); h->hurt = fmaxf(0, h->hurt - dt); if (h->say > 0) { h->say -= dt; if (h->say <= 0) h->msg = 0; }
    if (h->car) {
        Veh *v = &veh[h->car - 1]; const VDef *D = &vdef[v->def]; h->x = v->p.x; h->z = v->p.z; h->y = v->p.y - D->h; h->ry = atan2f(-v->X.z, v->X.x);
        if (h->seat == 0) { float st = CLAMP(mx, -1, 1); if (st > -1 && st < 1) st = st * fabsf(st) * .5f + st * .5f; v->steer += CLAMP(st - v->steer, -dt * 5, dt * 5); v->gas = p->gas; v->brk = p->brake; if (p->gas < .05f && p->brake < .05f && !(p->held & (BIT(B_R2) | BIT(B_L2)))) { if (p->held & BIT(B_X)) v->gas = 1; } v->hb = (p->held & BIT(B_R1)) != 0; if (p->held & BIT(B_SQ)) v->horn = .12f; if (key(i, B_SQ)) snd_play(D->eng == ENG_TRIKE || D->eng == ENG_BIKE ? SFX_HORN2 : SFX_HORN, .7f, 0); if (v->Y.y < .35f && v->speed < 2) { h->act += dt; if (h->act > 1.4f) { veh_place(v, v->p.x - v->X.x * 0, v->p.z, atan2f(-v->X.z, v->X.x)); h->act = 0; toast("%s عدّل السيارة", pname[i]); } } else if (v->gas + v->brk > .5f && !v->hb && v->speed < .4f) { h->act += dt * .35f; if (h->act > 1.4f) { float x, z, ry; nearest_road(v->p.x, v->p.z, &x, &z, &ry); veh_place(v, x, z, ry); h->act = 0; toast("رجّعنا السيارة للشارع"); } } else h->act = v->speed > 3 ? 0 : fmaxf(0, h->act - dt * .2f); if (job_on >= 0 && job_time < 0) { v->gas = v->brk = 0; v->hb = 1; } }
        if (key(i, B_TR) && h->cool <= 0) { if (v->speed < 3.5f) leave(i); else if (h->seat == 0) toast("وگف السيارة بالأول"); }
        h->look = p->held & BIT(B_L1) ? 1 : 0; return;
    }
    if (h->act > 0) { h->act -= dt; h->clip = "lie"; h->ph = 0; return; }      /* knocked over */
    yaw = h->camyaw; { float l = hypotf(mx, my), run = p->held & BIT(B_X) ? 1 : 0, sp, w; if (l > 1) l = 1; if (l > .12f) { float fx = cosf(yaw), fz = -sinf(yaw), rx = sinf(yaw), rz = cosf(yaw), dx = fx * -my + rx * mx, dz = fz * -my + rz * mx; w = atan2f(-dz, dx); h->ry += CLAMP(wrapa(w - h->ry), -10 * dt, 10 * dt); sp = (run ? 5.4f : 1.75f) * (run ? 1 : fmaxf(l, .6f)); } else sp = 0; h->v += CLAMP(sp - h->v, -18 * dt, 11 * dt); }
    h->x += cosf(h->ry) * h->v * dt; h->z -= sinf(h->ry) * h->v * dt; for (k = 0; k < 2; k++) box_push(&h->x, &h->z, .28f, h->y);
    for (k = 0; k < MAXV; k++) { Veh *v = &veh[k]; const VDef *D; float dx, dz, f, s; if (!v->on) continue; D = &vdef[v->def]; dx = h->x - v->p.x; dz = h->z - v->p.z; if (dx * dx + dz * dz > 16) continue; f = dx * v->X.x + dz * v->X.z; s = dx * v->Z.x + dz * v->Z.z; if (fabsf(f) < D->L / 2 + .26f && fabsf(s) < D->W / 2 + .26f) { float ef = D->L / 2 + .26f - fabsf(f), es = D->W / 2 + .26f - fabsf(s); if (es < ef) { float q = s > 0 ? es : -es; h->x += v->Z.x * q; h->z += v->Z.z * q; } else { float q = f > 0 ? ef : -ef; h->x += v->X.x * q; h->z += v->X.z * q; } if (v->speed > 4) { h->act = 1.6f; h->x += v->v.x * .06f; h->z += v->v.z * .06f; h->v = 0; snd_play(SFX_OUCH, .8f, 0); p->rumble = 1; } } }
    { int s; float g = ground(h->x, h->z, &s); if (s == SF_WATER) { float x, z, ry; nearest_road(h->x, h->z, &x, &z, &ry); snd_play(SFX_SPLASH, .9f, 0); h->x = x; h->z = z; h->y = 0; h->v = 0; toast("%s طلع من الشط مبلل!", pname[i]); return; } if (h->y > g + .05f) { h->vy -= 15 * dt; h->y += h->vy * dt; if (h->y < g) h->y = g, h->vy = 0; } else { h->y += (g - h->y) * fminf(1, dt * 18); h->vy = 0; } }
    h->ph += h->v * dt / (h->v > 3 ? (i ? 2.13f : 2.22f) : (i ? 1.27f : 1.36f));      /* metres per cycle of each hero, so that the feet stay put */ if (h->v > 3) h->clip = "run"; else if (h->v > .15f) h->clip = "walk"; else { h->clip = h->say > 0 ? "talk" : "idle"; } if (h->v < .15f) h->ph = city_time * (h->say > 0 ? .5f : .25f) + i * .43f;
    { static float sf[2]; sf[i] += h->v * dt; if (sf[i] > (h->v > 3 ? 1.35f : .72f)) { sf[i] = 0; snd_play(SFX_STEP, h->v > 3 ? .30f : .16f, 0); } }
    if (key(i, B_TR) && h->cool <= 0) { float d; int seat = 0; Veh *v = nearest_veh(h, &d, &seat); if (v) { if (!v->keep && !seat && v->own != 99 && rep < car_need(v->def)) { toast("%s تريد سمعة %d وسمعتنا %d. ساعد الناس بالأول", vdef[v->def].name, car_need(v->def), rep); snd_play(SFX_BACK, .7f, 0); return; } if (!v->keep && !seat && !v->job && v->own != 99) { toast("استعرت %s من الجيران. رجعها بلا دگ!", vdef[v->def].name); v->own = 99; } v->drv[seat] = i + 1; h->car = (int)(v - veh) + 1; h->seat = seat; h->cool = .5f; h->v = 0; v->away = 0; snd_play(SFX_DOOR, .8f, 0); if (!seat) snd_engine_start(i); return; } }
    if (key(i, B_SQ) && h->cool <= 0) { float d; int seat = 0; Veh *v = nearest_veh(h, &d, &seat); if (v && !v->keep && !seat && car_price(v->def)) { h->cool = .4f; if (rep < car_need(v->def)) toast("صاحبها يريد سمعة %d بالأول", car_need(v->def)); else if (money < car_price(v->def)) toast("تنقصنا %d دينار", car_price(v->def) - money); else { extern int save_ask; money -= car_price(v->def); car_own |= 1 << v->def; v->keep = 1; save_ask = 1; snd_play(SFX_CASH, 1, 0); toast("مبروك! %s صارت مالتنا", vdef[v->def].name); return; } snd_play(SFX_BACK, .7f, 0); } }
    if (key(i, B_O) && h->cool <= 0) { Ped *b = 0; float bd = 3.2f; for (k = 0; k < MAXP; k++) if (ped[k].on && ped[k].down <= 0) { float d = hypotf(ped[k].x - h->x, ped[k].z - h->z); if (d < bd) { bd = d; b = &ped[k]; } } if (b) { b->say = talk[rand() % 20]; b->talk = 3.2f; h->say = 1.2f; h->ry = atan2f(-(b->z - h->z), b->x - h->x); h->cool = .4f; snd_play(SFX_CLICK, .5f, 0); } }
}
void hero_draw(int i) { const Hero *h = &hero[i]; M4 m; if (h->car) return; m = m_mul(m_trans(h->x, h->y, h->z), m_roty(h->ry)); r_draw_anim(r_anim(i ? "ahmad" : "salam"), h->act > 0 ? "lie" : h->clip ? h->clip : "idle", h->ph, 1, &m, ~0u); }
