#include "/home/user/salam-cars/common/plat.h"
#include "/home/user/salam-cars/common/r3d.h"
#include "/home/user/salam-cars/common/gfx.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
/* CARS="model:sx:sy:sz:sc:driver:clip:passenger:clip:wheel:x0:x1:r:tw;..." one picture per tick, CAM="yaw,h,dist,aty,atx" */
const char *game_title = "car", *game_id = "car"; static Mesh floor_; static char S[8000], *it[40]; static int n;
void game_loading(void) {} int game_wants_quit(void) { return 0; } void game_tick(void) {} void game_audio(float *a, int k) { memset(a, 0, k * 8); }
void game_init(void) { MB b; char *t; r_sky_load("day"); r_shared_mtls(); mb_init(&b, 100, 100); mb_quad(&b, V(-60, 0, 60), V(60, 0, 60), V(60, 0, -60), V(-60, 0, -60), 0, 0, 30, 30, 0xFFFFFFFF); floor_ = mb_mesh(&b); r_mtl_def("floor", "asphalt", 1, 1, 0, 1, 1, 1); snprintf(S, sizeof S, "%s", getenv("CARS")); for (t = strtok(S, ";"); t && n < 40; t = strtok(0, ";")) it[n++] = t; }
void game_draw(void) {
    static int fr; char md[24], d[24], c1[12], p[24], c2[12], w[24]; float sx, sy, sz, sc, x0, x1, r, tw, yw = .4f, h = .5f, D = 3, aty = .7f, atx = 0, fov = .5f, nr = .1f; M4 id = m_ident(), m; View3 v; int k, i = fr < n ? fr : n - 1; fr++;
    if (sscanf(it[i], "%23[^:]:%f:%f:%f:%f:%23[^:]:%11[^:]:%23[^:]:%11[^:]:%23[^:]:%f:%f:%f:%f", md, &sx, &sy, &sz, &sc, d, c1, p, c2, w, &x0, &x1, &r, &tw) != 14) { printf("bad %s\n", it[i]); exit(1); }
    if (getenv("CAM")) sscanf(getenv("CAM"), "%f,%f,%f,%f,%f,%f,%f", &yw, &h, &D, &aty, &atx, &fov, &nr);
    r_begin(); r_draw(&floor_, r_mtl("floor"), 0, floor_.nidx, &id, ~0u); r_draw_model(r_model(md), &id, 0xFF7E8285);
    for (k = 0; k < 4; k++) { float q = r / (!strcmp(w, "w_steel") ? .29f : !strcmp(w, "w_van") ? .34f : !strcmp(w, "w_moto") ? .31f : .33f); m = m_mul(m_trans(k & 1 ? x1 : x0, r, k & 2 ? tw : -tw), m_mul(m_roty(k & 2 ? 0 : 3.14159f), m_scale(q, q, q))); r_draw_model(r_model(w), &m, ~0u); }
    if (d[0] != '-') { { float le = getenv("LEAN") ? atof(getenv("LEAN")) : .04f; if (!strcmp(md, "super")) le = .18f; if (!strcmp(md, "tractor") || !strcmp(md, "buggy")|| !strcmp(md, "minibus")) le = 0; m = m_mul(m_mul(m_trans(sx, sy, -sz), m_rotz(le)), m_scale(sc, sc, sc)); } r_draw_anim(r_anim(d), c1, getenv("ST") ? atof(getenv("ST")) : .5f, 0, &m, ~0u); }
    if (p[0] != '-') { m = m_mul(m_trans(sx, sy, sz), m_scale(sc, sc, sc)); r_draw_anim(r_anim(p), c2, .5f, 0, &m, ~0u); }
    memset(&v, 0, sizeof v); v.w = r_w; v.h = r_h; v.at = V(sx + atx, aty, 0); v.eye = V(sx + atx + sinf(yw) * D, aty + h, cosf(yw) * D); v.up = V(0, 1, 0); v.fovy = fov; v.znear = nr; v.zfar = 400; v.focus = V(0, .5f, 0); v.shadow_r = 4; r_env.time = 1; r_view(&v);
}
