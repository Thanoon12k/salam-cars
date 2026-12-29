/* model viewer used while making assets: MODELS="car0,car1" CAM="yaw,pitch,dist,height" SKY=day build/view --ticks 1 --out x */
#include "../common/plat.h"
#include "../common/r3d.h"
#include "../common/gfx.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
const char *game_title = "view", *game_id = "view"; static Mesh floor_; static float yaw = .7f, pit = .25f, dist = 7, hgt = .6f, gap = 5, fov = .6f; static uint32_t PC[] = {0xFFB01E22, 0xFF1C5A9A, 0xFFE8E4DA, 0xFF1F6B4A, 0xFFD9A514, 0xFF303338};
void city_mtls(void); void game_loading(void) {} int game_wants_quit(void) { return 0; } void game_tick(void) {} void game_audio(float *a, int n) { memset(a, 0, n * 8); }
void game_init(void) { MB b; char *c = getenv("CAM"); if (c) sscanf(c, "%f,%f,%f,%f,%f,%f", &yaw, &pit, &dist, &hgt, &gap, &fov); r_sky_load(getenv("SKY") ? getenv("SKY") : "day"); r_shared_mtls(); mb_init(&b, 100, 100); mb_quad(&b, V(-60, 0, 60), V(60, 0, 60), V(60, 0, -60), V(-60, 0, -60), 0, 0, 30, 30, 0xFFFFFFFF); floor_ = mb_mesh(&b); r_mtl_def("floor", getenv("FLOOR") ? getenv("FLOOR") : "asphalt", 1, 1, 0, 1, 1, 1); }
void game_draw(void) {
    static int fr; char s[400], *t; int n = 0, i = 0; M4 m = m_ident(); View3 v; r_begin(); r_draw(&floor_, r_mtl("floor"), 0, floor_.nidx, &m, 0xFFFFFFFF); snprintf(s, 400, "%s", getenv("MODELS") ? getenv("MODELS") : "car0"); for (t = s; *t; t++) n += *t == ','; n++;
    for (t = strtok(s, ","); t; t = strtok(0, ","), i++) { m = m_trans((i - (n - 1) * .5f) * gap * (getenv("SIDE") ? 1 : 0), 0, (i - (n - 1) * .5f) * gap * (getenv("SIDE") ? 0 : 1)); if (t[0] == '@') { char nm[24]; char cl[12]; float ph; if (sscanf(t, "@%23[^:]:%11[^:]:%f", nm, cl, &ph) == 3) { M4 k = m_mul(m, m_roty(0)); r_draw_anim(r_anim(nm), cl, ph, 1, &k, 0xFFFFFFFF); } continue; } { Model *q = r_model(t); if (q) { r_draw_model(q, &m, PC[i % 6]); if (getenv("WH")) { float a, b, r, z; char wn[24]; int k; if (sscanf(getenv("WH"), "%23[^:]:%f:%f:%f:%f", wn, &a, &b, &r, &z) == 5) for (k = 0; k < 4; k++) { M4 w = m_mul(m, m_mul(m_trans(k & 1 ? b : a, r, k & 2 ? z : -z), m_roty(k & 2 ? 0 : 3.14159f))); r_draw_model(r_model(wn), &w, 0xFFFFFFFF); } } } } }
    yaw += getenv("SPIN") ? .8f * (fr > 0) : 0; fr++; memset(&v, 0, sizeof v); v.w = r_w; v.h = r_h; v.at = V(0, hgt, 0); v.eye = V(cosf(yaw) * cosf(pit) * dist, hgt + sinf(pit) * dist, sinf(yaw) * cosf(pit) * dist); v.up = V(0, 1, 0); v.fovy = fov; v.znear = .1f; v.zfar = 400; v.focus = V(0, .5f, 0); v.shadow_r = 5; r_env.time = 1; r_view(&v);
}
