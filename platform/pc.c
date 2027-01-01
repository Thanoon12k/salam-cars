/* Windows / Linux front end (SDL2). Dev flags: --shot N file.ppm script  (headless, see tools/) */
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../common/plat.h"
#include "../common/r3d.h"
#include "../common/gfx.h"
Pad pads[2]; int two_players, plat_stop;
uint32_t *fb; int fb_w = 1920, fb_h = 1080, fb_stride = 1920;
static int want_h = 1080; static SDL_GameController *gc[2]; static int used_pad[2];
static char save_path[1024], base_path[1024]; int r_w, r_h; static SDL_Window *mkwin(int w, int h, Uint32 fl) {
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3); SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE); SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1); SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
    { SDL_Window *x = SDL_CreateWindow(game_title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h, fl | SDL_WINDOW_OPENGL); if (!x || !SDL_GL_CreateContext(x) || !gpu_init(x)) { SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, game_title, "OpenGL 3.3 is needed. Update the graphics driver.", 0); return 0; } return x; }
}
const char *plat_asset(const char *f) { static char p[1200]; snprintf(p, sizeof p, "%sassets/%s", base_path, f); { FILE *t = fopen(p, "rb"); if (t) fclose(t); else snprintf(p, sizeof p, "assets/%s", f); } return p; }
int plat_is_console(void) { return 0; }
double plat_time(void) { return SDL_GetPerformanceCounter() / (double)SDL_GetPerformanceFrequency(); }
void plat_set_render_height(int h) { want_h = h; }
static const char *kl1[B_COUNT] = {"Space", "Q", "F", "E", "Z", "C", "S", "W", "Esc", "Tab", "R", "X", 0, 0, 0, 0};
static const char *kl2[B_COUNT] = {"Enter", "Bksp", ".", "/", ",", "M", "\1", "\1", "P", "O", "L", "K", 0, 0, 0, 0};
static const char *padl[B_COUNT] = {"A", "B", "X", "Y", "LB", "RB", "LT", "RT", "Start", "Back", "LS", "RS", 0, 0, 0, 0};
const char *plat_button_label(int p, int b) {
    const char *l;
    if (used_pad[p]) return padl[b];
    if (p == 1) { if (b == B_L2) return "\x02"; if (b == B_R2) return "\x01"; l = kl2[b]; } else { static const char *wasd[4] = {"W", "S", "A", "D"}; l = b >= B_UP && b <= B_RIGHT && two_players ? wasd[b - B_UP] : kl1[b]; }
    return l;
}
int plat_save(const char *t) { FILE *f = fopen(save_path, "wb"); if (!f) return 0; fputs(t, f); fclose(f); return 1; }
int plat_load(char *b, int cap) { FILE *f = fopen(save_path, "rb"); int n; if (!f) return 0; n = (int)fread(b, 1, cap - 1, f); b[n] = 0; fclose(f); return n; }
static void audio_cb(void *u, Uint8 *s, int len) { (void)u; game_audio((float *)s, len / 8); }
static float ax(SDL_GameController *c, int a) { float v = SDL_GameControllerGetAxis(c, a) / 32767.f; float m = v < 0 ? -v : v; if (m < .2f) return 0; m = (m - .2f) / .8f; return v < 0 ? -m : m; }
static void open_pads(void) {
    int i, n = 0; for (i = 0; i < 2; i++) if (gc[i]) { SDL_GameControllerClose(gc[i]); gc[i] = 0; }
    for (i = 0; i < SDL_NumJoysticks() && n < 2; i++) if (SDL_IsGameController(i) && (gc[n] = SDL_GameControllerOpen(i))) used_pad[n++] = 1;
}
static uint32_t prev_raw[2], edge[2]; static float fake_key[SDL_NUM_SCANCODES];
static void poll(void) {
    const Uint8 *k = SDL_GetKeyboardState(0); int p, b;
#define K(c) (k[c] || fake_key[c])
    static const int k1[B_COUNT] = {SDL_SCANCODE_SPACE, SDL_SCANCODE_Q, SDL_SCANCODE_F, SDL_SCANCODE_E, SDL_SCANCODE_Z, SDL_SCANCODE_C, SDL_SCANCODE_S, SDL_SCANCODE_W, SDL_SCANCODE_ESCAPE, SDL_SCANCODE_TAB, SDL_SCANCODE_R, SDL_SCANCODE_X, SDL_SCANCODE_W, SDL_SCANCODE_S, SDL_SCANCODE_A, SDL_SCANCODE_D};
    static const int k2[B_COUNT] = {SDL_SCANCODE_RETURN, SDL_SCANCODE_BACKSPACE, SDL_SCANCODE_PERIOD, SDL_SCANCODE_SLASH, SDL_SCANCODE_COMMA, SDL_SCANCODE_M, SDL_SCANCODE_DOWN, SDL_SCANCODE_UP, SDL_SCANCODE_P, SDL_SCANCODE_O, SDL_SCANCODE_L, SDL_SCANCODE_K, SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT};
    static const int g[B_COUNT] = {SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_B, SDL_CONTROLLER_BUTTON_X, SDL_CONTROLLER_BUTTON_Y, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, -1, -1, SDL_CONTROLLER_BUTTON_START, SDL_CONTROLLER_BUTTON_BACK, SDL_CONTROLLER_BUTTON_LEFTSTICK, SDL_CONTROLLER_BUTTON_RIGHTSTICK, SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_CONTROLLER_BUTTON_DPAD_DOWN, SDL_CONTROLLER_BUTTON_DPAD_LEFT, SDL_CONTROLLER_BUTTON_DPAD_RIGHT};
    for (p = 0; p < 2; p++) {
        Pad *q = &pads[p]; const int *m = p ? k2 : k1; uint32_t h = 0; q->lx = q->ly = q->rx = q->ry = q->gas = q->brake = 0;
        for (b = 0; b < B_COUNT; b++) if (K(m[b])) h |= BIT(b);
        if (!p && !two_players) { if (K(SDL_SCANCODE_UP)) h |= BIT(B_UP) | BIT(B_R2); if (K(SDL_SCANCODE_DOWN)) h |= BIT(B_DOWN) | BIT(B_L2); if (K(SDL_SCANCODE_LEFT)) h |= BIT(B_LEFT); if (K(SDL_SCANCODE_RIGHT)) h |= BIT(B_RIGHT); if (K(SDL_SCANCODE_RETURN)) h |= BIT(B_X); if (K(SDL_SCANCODE_BACKSPACE)) h |= BIT(B_O); }
        if (h) used_pad[p] = 0;
        if (h & BIT(B_LEFT)) q->lx -= 1; if (h & BIT(B_RIGHT)) q->lx += 1; if (h & BIT(B_UP)) q->ly -= 1; if (h & BIT(B_DOWN)) q->ly += 1;
        if (h & BIT(B_R2)) q->gas = 1; if (h & BIT(B_L2)) q->brake = 1;
        if (!p && !two_players) { if (K(SDL_SCANCODE_J)) q->rx = -1; if (K(SDL_SCANCODE_L)) q->rx = 1; if (K(SDL_SCANCODE_I)) q->ry = -1; if (K(SDL_SCANCODE_K)) q->ry = 1; }
        if (gc[p]) {
            uint32_t pk = 0; float v;
            for (b = 0; b < B_COUNT; b++) if (g[b] >= 0 && SDL_GameControllerGetButton(gc[p], g[b])) pk |= BIT(b);
            v = SDL_GameControllerGetAxis(gc[p], SDL_CONTROLLER_AXIS_TRIGGERRIGHT) / 32767.f; if (v > .08f) { q->gas = v; pk |= BIT(B_R2); }
            v = SDL_GameControllerGetAxis(gc[p], SDL_CONTROLLER_AXIS_TRIGGERLEFT) / 32767.f; if (v > .08f) { q->brake = v; pk |= BIT(B_L2); }
            float lx = ax(gc[p], 0), ly = ax(gc[p], 1), rx = ax(gc[p], 2), ry = ax(gc[p], 3);
            if (lx || ly) { q->lx = lx; q->ly = ly; pk |= 1u << 31; } if (rx || ry) { q->rx = rx; q->ry = ry; pk |= 1u << 31; }
            if (pk) used_pad[p] = 1; h |= pk & 0x7FFFFFFF;
            SDL_GameControllerRumble(gc[p], (Uint16)(q->rumble * 50000), (Uint16)(q->rumble * 30000), 100);
        }
        q->connected = 1; q->held = h; edge[p] |= h & ~prev_raw[p]; prev_raw[p] = h;
    }
}
/* F9: how fine the picture is, kept in a small file beside the save */
static double qual_t; static void quality_file(int write) { char fn[1100]; FILE *f; int q; snprintf(fn, sizeof fn, "%s.quality", save_path); if ((f = fopen(fn, write ? "w" : "r"))) { if (write) fprintf(f, "%d\n", r_quality); else if (fscanf(f, "%d", &q) == 1 && q >= 0 && q <= 2) r_quality = q; fclose(f); } }
static void quality_next(void) { r_quality = (r_quality + 2) % 3; qual_t = plat_time() + 2.5; quality_file(1); }
/* F10: pictures in the last second, and the longest one of them in thousandths of a second */
static int meter; static void draw_meter(void) {
    static double last, t0; static float worst, show; static int n, fps; double now = plat_time(); float d = (now - last) * 1000; char s[90]; last = now; if (d < 2000 && d > worst) worst = d; n++;
    if (now - t0 >= 1) { fps = (int)(n / (now - t0) + .5); show = worst; n = 0; worst = 0; t0 = now; }
    if (now < qual_t) { static const char *N[] = {"جودة الرسم: خفيفة", "جودة الرسم: وسط", "جودة الرسم: عالية"}; float w = g_textw(N[r_quality], 30) + 48; g_rrect(640 - w / 2, 330, w, 56, 14, 0xE6141E26); g_text(640, 358, 30, 0xFFF8F4EA, A_CENTER, N[r_quality]); }
    if (!meter) return;
    snprintf(s, sizeof s, "%d صورة بالثانية، أطول صورة %d ملي", fps, (int)(show + .5f)); { float w = g_textw(s, 18) + 24; g_rrect(640 - w / 2, 2, w, 26, 8, 0xE6141E26); g_text(640, 15, 18, 0xFFF8F4EA, A_CENTER, s); }
}
static void frame(void) { memset(fb, 0, fb_stride * fb_h * 4); gpu_frame_begin(r_w, r_h); game_draw(); draw_meter(); gpu_frame_end(fb, fb_w, fb_h); }
/* headless script: "frame:key[+dur];..." e.g. "10:Space;60:W+300" ; ends after N ticks */
typedef struct { int f, d, k; } Scr;
int main(int argc, char **argv) {
    int shots = 0, i, full = 1; const char *script = "", *prefix = "shot"; int every = 0; int bench = 0;
    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--window")) full = 0;
        if (!strcmp(argv[i], "--ticks") && i + 1 < argc) shots = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--every") && i + 1 < argc) every = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--script") && i + 1 < argc) script = argv[++i];
        else if (!strcmp(argv[i], "--out") && i + 1 < argc) prefix = argv[++i];
        else if (!strcmp(argv[i], "--height") && i + 1 < argc) want_h = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--bench")) bench = 1;
    }
    if (shots) SDL_setenv("SDL_AUDIODRIVER", "dummy", 1); meter = getenv("FPS") != 0;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER)) { SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "SDL", SDL_GetError(), 0); return 1; }
    { char *pp = SDL_GetPrefPath("SalamAhmad", game_id); snprintf(save_path, sizeof save_path, "%ssave.txt", pp ? pp : ""); SDL_free(pp); if (shots) snprintf(save_path, sizeof save_path, "%s.save", prefix); }
    { char *bp = SDL_GetBasePath(); snprintf(base_path, sizeof base_path, "%s", bp ? bp : ""); SDL_free(bp); }
    fb = calloc(2560 * 1440, 4);
    if (shots) {
        static Scr sc[256]; int n = 0; const char *s = script; double t0 = 0, tm = 0; int nd = 0; fb_h = want_h; fb_w = fb_stride = want_h * 16 / 9;
        while (*s && n < 256) { char key[32] = ""; int a = 0, d = 2; if (sscanf(s, "%d:%31[^+;]+%d", &a, key, &d) >= 2) { sc[n].f = a; sc[n].d = d; sc[n++].k = SDL_GetScancodeFromName(key); } s = strchr(s, ';'); if (!s) break; s++; }
        r_w = fb_w; r_h = fb_h; { SDL_Window *hw = mkwin(fb_w, fb_h, SDL_WINDOW_BORDERLESS); if (!hw) return 1; } { uint32_t *px = malloc(fb_w * fb_h * 4);
        srand(1); game_init();
        for (i = 0; i < shots; i++) {
            for (int j = 0; j < n; j++) fake_key[sc[j].k] = 0;
            for (int j = 0; j < n; j++) if (i >= sc[j].f && i < sc[j].f + sc[j].d) fake_key[sc[j].k] = 1;
            poll(); for (int p = 0; p < 2; p++) { pads[p].pressed = edge[p]; edge[p] = 0; } game_tick();
            { float tmp[1600]; game_audio(tmp, 800); }
            if (bench || (every && i % every == every - 1) || i == shots - 1) {
                t0 = plat_time(); frame(); if (bench) gpu_read(px); tm += plat_time() - t0; nd++;
                if ((every && i % every == every - 1) || i == shots - 1) {
                    char nm[600]; FILE *f; gpu_read(px); snprintf(nm, sizeof nm, "%s_%05d.ppm", prefix, i + 1); f = fopen(nm, "wb"); fprintf(f, "P6 %d %d 255\n", fb_w, fb_h);
                    for (int y = 0; y < fb_h; y++) for (int x = 0; x < fb_w; x++) { uint32_t c = px[y * fb_w + x]; fputc(c >> 16, f); fputc(c >> 8, f); fputc(c, f); } fclose(f);
                }
            }
        }
        } printf("avg draw %.2f ms over %d frames\n", tm / nd * 1000, nd); return 0;
    }
    quality_file(0);
    SDL_Window *w = mkwin(1280, 720, SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI | (full ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0)); if (!w) return 1;
    SDL_AudioSpec as = {0}; SDL_AudioDeviceID dev; double last, acc = 0; int run = 1; if (SDL_GL_SetSwapInterval(-1)) SDL_GL_SetSwapInterval(1);
    if (full) SDL_ShowCursor(0);
    fb_h = 720; fb_w = fb_stride = 1280; r_w = 1280; r_h = 720; memset(fb, 0, 1280 * 720 * 4); gpu_frame_begin(r_w, r_h); { extern void game_loading(void); game_loading(); } gpu_frame_end(fb, fb_w, fb_h); SDL_GL_SwapWindow(w);
    game_init(); open_pads();
    as.freq = 48000; as.format = AUDIO_F32SYS; as.channels = 2; as.samples = 1024; as.callback = audio_cb;
    dev = SDL_OpenAudioDevice(0, 0, &as, 0, 0); if (dev) SDL_PauseAudioDevice(dev, 0);
    last = plat_time();
    while (run && !game_wants_quit()) {
        SDL_Event e; double now; int ww, wh;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) run = 0;
            if ((e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_FOCUS_LOST) || e.type == SDL_CONTROLLERDEVICEREMOVED) plat_stop = 1;
            if (e.type == SDL_CONTROLLERDEVICEADDED || e.type == SDL_CONTROLLERDEVICEREMOVED) open_pads();
            if (e.type == SDL_KEYDOWN && !e.key.repeat && e.key.keysym.scancode == SDL_SCANCODE_F9) quality_next();
            if (e.type == SDL_KEYDOWN && !e.key.repeat && e.key.keysym.scancode == SDL_SCANCODE_F10) meter = !meter;
            if (e.type == SDL_KEYDOWN && e.key.keysym.scancode == SDL_SCANCODE_F11) { full = !full; SDL_SetWindowFullscreen(w, full ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0); SDL_ShowCursor(!full); }
        }
        now = plat_time(); acc += now - last; last = now; if (acc > .1) acc = .1;
        poll();
        while (acc >= 1 / 60.) { for (i = 0; i < 2; i++) { pads[i].pressed = edge[i]; edge[i] = 0; } game_tick(); plat_stop = 0; acc -= 1 / 60.; }
        SDL_GL_GetDrawableSize(w, &ww, &wh); r_h = ww * 9 / 16 > wh ? wh : ww * 9 / 16; if (r_h > want_h) r_h = want_h; if (r_quality == 0 && r_h > 720) r_h = 720; if (r_h < 240) r_h = 240; r_w = r_h * 16 / 9 & ~1; r_h &= ~1; fb_h = r_h > 1080 ? 1080 : r_h; fb_w = fb_stride = fb_h * 16 / 9;
        frame(); SDL_GL_SwapWindow(w);
    }
    if (dev) SDL_CloseAudioDevice(dev);
    SDL_Quit(); return 0;
}
