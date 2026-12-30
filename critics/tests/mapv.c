/* street viewer for the original city map: CAMS="x,y,z,tx,ty,tz;..." one picture per tick */
#include "/home/user/salam-cars/city/city.h"
#include "/home/user/salam-cars/platform/../common/plat.h"
const char *game_title = "map", *game_id = "mapv"; static int tick = -1, ncam; static float cam[24][6];
void game_init(void) { const char *s = getenv("CAMS"); r_shared_mtls(); map_init(); while (s && *s && ncam < 24) { float *c = cam[ncam]; if (sscanf(s, "%f,%f,%f,%f,%f,%f", c, c + 1, c + 2, c + 3, c + 4, c + 5) == 6) ncam++; s = strchr(s, ';'); if (!s) break; s++; } }
void game_tick(void) { tick++; } void game_audio(float *l, int n) { memset(l, 0, n * 8); } int game_wants_quit(void) { return 0; } void game_loading(void) {}
void game_draw(void) {
    const float *c = cam[tick % (ncam ? ncam : 1)]; int m = getenv("SKYM") ? atoi(getenv("SKYM")) : 0; float n = m == 2; View3 v; memset(&v, 0, sizeof v);
    r_sky_load(m == 2 ? "night" : m == 1 ? "sunset" : "day"); r_sky_aim(-.7f); r_sky_light(m == 2 ? .09f : 1, m == 2 ? V(.09f, .13f, .22f) : m == 1 ? V(2.6f, 1.25f, .45f) : V(2.25f, 2.1f, 1.75f), V(.16f, .155f, .15f));
    r_env.exposure = m == 0 ? .82f : m == 1 ? .95f : 1.0f; r_env.sat = m == 2 ? .9f : m ? 1 : .95f; r_env.fog_density = m == 0 ? .0022f : m == 1 ? .0035f : .003f; r_env.fog_height = m ? 40 : 60; r_env.fogcol = m == 0 ? V(.65f, .59f, .51f) : m == 1 ? V(.74f, .42f, .22f) : V(.023f, .036f, .08f); r_env.bloom = .07f; r_env.wind = .5f; r_env.time = tick * .3f; r_env.shafts = .4f; r_env.clouds = m ? 0 : .35f; r_env.dust[3] = .2f; r_nlights = 0;
    r_begin(); map_draw(V(c[0], c[1], c[2]), 420, n, r_env.time);
    if (m == 2) { v3 L[8]; int i, k = nearest_lamps(V(c[0], 0, c[2]), L, 8); for (i = 0; i < k; i++) { Light3 *q = &r_lights[r_nlights++]; q->p = L[i]; q->c = V(8, 6, 3.8f); q->r = 22; q->d = V(0, -1, 0); q->cone = .2f; } }
    v.w = r_w; v.h = r_h; v.eye = V(c[0], c[1], c[2]); v.at = V(c[3], c[4], c[5]); v.up = V(0, 1, 0); v.fovy = .9f; v.znear = .3f; v.zfar = 900; v.focus = vadd(v.eye, vmul(vnorm(vsub(v.at, v.eye)), 12)); v.shadow_r = 14; r_view(&v);
}
