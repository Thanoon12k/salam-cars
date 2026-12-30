/* Portraits and stage pictures for the menus, taken from the game's own scenes -> assets/pic_*.img, thumb*.img
   build: gcc -O2 -o build/pics tools/pics.c hills/sim.c common/[a-z]*.c platform/pc.c platform/gpu_gl.c $(sdl2-config --cflags --libs) -lGL -lm
   run:   build/pics --ticks 7 --every 1 --height 720 --out DIR   then tools/pics.py DIR */
#include "../hills/draw.c"
const char *game_title = "pics", *game_id = "pics"; int demo; void city_mtls(void); void game_loading(void) {} int game_wants_quit(void) { return 0; } void game_tick(void) {} void game_audio(float *a, int n) { memset(a, 0, n * 8); }
void game_init(void) { draw_init(); }
void game_draw(void) {
    static int fr; int i; static const float at[5] = {96, 150, 210, 78, 120}; if (fr < 5) {
        View v; int k; sim_start(fr, MODE_SOLO, 1); game_time = 3; P[0].car = fr == 0 ? 0 : fr == 1 ? 4 : fr == 2 ? 7 : fr == 3 ? 5 : 8; sim_start(fr, MODE_SOLO, 1);
        P[0].b.x += at[fr]; P[0].b.y = terrain(P[0].b.x) + 1.0f; for (k = 0; k < 2; k++) { P[0].w[k].x += at[fr]; P[0].w[k].y = terrain(P[0].w[k].x) + cars[P[0].car].r[k]; } P[0].b.y = (P[0].w[0].y + P[0].w[1].y) / 2 - (WY(&cars[P[0].car], 0) + WY(&cars[P[0].car], 1)) / 2; P[0].b.a = atan2f(P[0].w[1].y - P[0].w[0].y, P[0].w[1].x - P[0].w[0].x);
        memset(&v, 0, sizeof v); v.vw = 1280; v.vh = 720; v.cx = 640; v.cy = 400; v.x = P[0].b.x + 1.2f; v.y = P[0].b.y + .4f; v.z = 88; draw_world(&v, 0);
    } else { int who = fr - 5; View3 q; float y; M4 h; if (stage != 0) sim_start(0, MODE_SOLO, 1); game_time = 2; set_sky(0); r_env.time = 2; r_env.clouds = 0; memset(&q, 0, sizeof q); q.w = r_w; q.h = r_h; r_begin(); scenery(4, 100, 100); y = terrain(4); h = m_mul(m_trans(4, y, 0), m_roty(-1.25f)); hero(who, "idle", .2f, 1, &h, 1);
        q.at = V(4.0f, y + 1.58f, 0); q.eye = V(3.55f, y + 1.66f, 2.6f); q.up = V(0, 1, 0); q.fovy = .27f; q.znear = .2f; q.zfar = 500; q.focus = V(4, y + 1.4f, 0); q.shadow_r = 3; r_view(&q); }
    fr++; (void)i;
}
