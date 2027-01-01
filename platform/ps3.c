/* PlayStation 3 (PSL1GHT) front end: pads, sound, saving and the main loop; the picture is made in gpu_rsx.c. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <math.h>
#include <unistd.h>
#include <ppu-types.h>
#include <sysutil/sysutil.h>
#include <io/pad.h>
#include <audio/audio.h>
#include <sys/thread.h>
#include <sys/process.h>
#include <sys/systime.h>
#include <sysmodule/sysmodule.h>
#include "../common/plat.h"
#include "../common/r3d.h"
SYS_PROCESS_PARAM(1001, 0x100000)
Pad pads[2]; int two_players;
uint32_t *fb; int fb_w = 1280, fb_h = 720, fb_stride = 1280;
int r_w = 1280, r_h = 720; uint32_t *gpu_ui(void); void gpu_finish(void); unsigned gpu_vram_kb(void);
static volatile int quit; volatile int plat_menu; int plat_stop;
const char *plat_asset(const char *f) { static char p[300]; snprintf(p, sizeof p, "/dev_hdd0/game/%s/USRDIR/assets/%s", game_id, f); return p; }
int plat_is_console(void) { return 1; }
double plat_time(void) { u64 s, n; sysGetCurrentTime(&s, &n); return (double)s + n * 1e-9; }
void plat_set_render_height(int h) { (void)h; }
const char *plat_button_label(int p, int b) { static const char *l[B_COUNT] = {0, 0, 0, 0, "L1", "R1", "L2", "R2", "START", "SELECT", "L3", "R3", 0, 0, 0, 0}; (void)p; return l[b]; }
static char path[256] = "/dev_hdd0/game/";
int plat_save(const char *t) {
    char tmp[300]; FILE *f; size_t n = strlen(t); int ok; snprintf(tmp, sizeof tmp, "%s.tmp", path);
    f = fopen(tmp, "wb"); if (!f) return 0; ok = fwrite(t, 1, n, f) == n; if (fclose(f)) ok = 0;
    if (!ok) return 0; remove(path); return rename(tmp, path) == 0;
}
int plat_load(char *b, int cap) { FILE *f = fopen(path, "rb"); int n; if (!f) { char tmp[300]; snprintf(tmp, sizeof tmp, "%s.tmp", path); f = fopen(tmp, "rb"); } if (!f) return 0; n = (int)fread(b, 1, cap - 1, f); if (n < 0) n = 0; b[n] = 0; fclose(f); return n; }
static void sys_cb(u64 st, u64 p, void *u) { (void)p; (void)u; if (st == SYSUTIL_EXIT_GAME) quit = 1; if (st == SYSUTIL_MENU_OPEN) plat_menu = plat_stop = 1; if (st == SYSUTIL_MENU_CLOSE) plat_menu = 0; }

static void picture(void (*draw)(void)) { gpu_frame_begin(r_w, r_h); fb = gpu_ui(); memset(fb, 0, 1280 * 720 * 4); draw(); gpu_frame_end(fb, 1280, 720); }
/* ---- audio ---- */
static u32 aport; static audioPortConfig acfg; static sys_event_queue_t aq; static sys_ipc_key_t akey; static sys_ppu_thread_t ath;
static void athread(void *a) {
    u32 blk = 0; static float buf[AUDIO_BLOCK_SAMPLES * 2]; (void)a;
    while (!quit) {
        sys_event_t e; u32 rd; if (sysEventQueueReceive(aq, &e, 40 * 1000)) continue;
        rd = (u32)*(vu64 *)(u64)acfg.readIndex;
        while (((blk - rd) & (AUDIO_BLOCK_8 - 1)) < 4) { game_audio(buf, AUDIO_BLOCK_SAMPLES); memcpy((float *)(u64)acfg.audioDataStart + blk * 2 * AUDIO_BLOCK_SAMPLES, buf, sizeof buf); blk = (blk + 1) & (AUDIO_BLOCK_8 - 1); }
    }
    sysThreadExit(0);
}
static int audio_ok;
static void audio_init_(void) {
    audioPortParam p; if (audioInit()) return;
    p.numChannels = AUDIO_PORT_2CH; p.numBlocks = AUDIO_BLOCK_8; p.attrib = AUDIO_PORT_INITLEVEL; p.level = 1.0f;
    if (audioPortOpen(&p, &aport)) return;
    audioGetPortConfig(aport, &acfg); audioCreateNotifyEventQueue(&aq, &akey); audioSetNotifyEventQueue(akey); sysEventQueueDrain(aq); audioPortStart(aport);
    audio_ok = !sysThreadCreate(&ath, athread, NULL, 300, 0x10000, THREAD_JOINABLE, (char *)"audio");
}
/* ---- pads ---- */
static uint32_t prev[2], edge_[2], heldc[2]; static float sx_[2][4], tr_[2][2]; static float lastr[2];
static float stick(int v) { float f = (v - 128) / 127.f, m = fabsf(f); if (m < .22f) return 0; m = (m - .22f) / .78f; if (m > 1) m = 1; return f < 0 ? -m : m; }
static int port[2] = {-1, -1};      /* the socket of each player: a pad stays with its player when the other one goes away */
static void poll(void) {
    padInfo inf; padData d; int i, q; memset(&inf, 0, sizeof inf); ioPadGetInfo(&inf);
    for (q = 0; q < 2; q++) if (port[q] >= 0 && !inf.status[port[q]]) { port[q] = -1; if (!q || two_players) plat_stop = 1; }
    if (!two_players && port[0] < 0 && port[1] >= 0) { port[0] = port[1]; port[1] = -1; }
    for (i = 0; i < 7; i++) if (inf.status[i] && port[0] != i && port[1] != i) { if (port[0] < 0) port[0] = i; else if (port[1] < 0) port[1] = i; }
    for (q = 0; q < 2; q++) {
        uint32_t h = 0; Pad *P = &pads[q]; i = port[q]; P->connected = i >= 0; if (i < 0 || plat_menu) { heldc[q] = prev[q] = edge_[q] = 0; memset(sx_[q], 0, sizeof sx_[q]); memset(tr_[q], 0, sizeof tr_[q]); P->rumble = 0; } if (i < 0) { P->held = 0; P->lx = P->ly = P->rx = P->ry = P->gas = P->brake = lastr[q] = 0; continue; }
        memset(&d, 0, sizeof d); ioPadGetData(i, &d); if (plat_menu) d.len = 0;
        if (d.len > 0) {
            int a = d.button[2], b = d.button[3];
            if (a & PAD_CTRL_LEFT) h |= BIT(B_LEFT); if (a & PAD_CTRL_RIGHT) h |= BIT(B_RIGHT); if (a & PAD_CTRL_UP) h |= BIT(B_UP); if (a & PAD_CTRL_DOWN) h |= BIT(B_DOWN);
            if (a & PAD_CTRL_START) h |= BIT(B_START); if (a & PAD_CTRL_SELECT) h |= BIT(B_SELECT); if (a & PAD_CTRL_L3) h |= BIT(B_L3); if (a & PAD_CTRL_R3) h |= BIT(B_R3);
            if (b & PAD_CTRL_CROSS) h |= BIT(B_X); if (b & PAD_CTRL_CIRCLE) h |= BIT(B_O); if (b & PAD_CTRL_SQUARE) h |= BIT(B_SQ); if (b & PAD_CTRL_TRIANGLE) h |= BIT(B_TR);
            if (b & PAD_CTRL_L1) h |= BIT(B_L1); if (b & PAD_CTRL_R1) h |= BIT(B_R1); if (b & PAD_CTRL_L2) h |= BIT(B_L2); if (b & PAD_CTRL_R2) h |= BIT(B_R2);
            sx_[q][0] = stick(d.button[6]); sx_[q][1] = stick(d.button[7]); sx_[q][2] = stick(d.button[4]); sx_[q][3] = stick(d.button[5]);
            tr_[q][0] = h & BIT(B_R2) ? (d.len >= 20 && d.button[19] ? .3f + .7f * d.button[19] / 255.f : 1) : 0; tr_[q][1] = h & BIT(B_L2) ? (d.len >= 20 && d.button[18] ? .3f + .7f * d.button[18] / 255.f : 1) : 0;
            heldc[q] = h; edge_[q] |= h & ~prev[q]; prev[q] = h;
        }
        P->held = heldc[q]; P->lx = sx_[q][0]; P->ly = sx_[q][1]; P->rx = sx_[q][2]; P->ry = sx_[q][3]; P->gas = tr_[q][0]; P->brake = tr_[q][1];
        if (P->held & BIT(B_LEFT)) P->lx = -1; if (P->held & BIT(B_RIGHT)) P->lx = 1; if (P->held & BIT(B_UP)) P->ly = -1; if (P->held & BIT(B_DOWN)) P->ly = 1;
        if (fabsf(P->rumble - lastr[q]) > .05f || (P->rumble == 0 && lastr[q] != 0)) { padActParam act; memset(&act, 0, sizeof act); act.small_motor = P->rumble > .5f; act.large_motor = (u8)(P->rumble * 220); ioPadSetActDirect(i, &act); lastr[q] = P->rumble; }
    }
}
int main(int argc, char **argv) {
    double last, acc = 0; int i; (void)argc; (void)argv;
    snprintf(path, sizeof path, "/dev_hdd0/game/%s/USRDIR/save.txt", game_id);
    r_lod = 15; if (!gpu_init(0)) return 1; ioPadInit(7); for (i = 0; i < 7; i++) ioPadSetPortSetting(i, PAD_SETTINGS_PRESS_ON);
    sysUtilRegisterCallback(SYSUTIL_EVENT_SLOT0, sys_cb, NULL);
    picture(game_loading); picture(game_loading); game_init(); printf("graphics memory in use: %u KB\n", gpu_vram_kb()); audio_init_(); last = plat_time();
    while (!quit && !game_wants_quit()) {
        double now; sysUtilCheckCallback(); now = plat_time(); acc += now - last; last = now; if (acc > .1) acc = .1;
        poll(); while (acc >= 1 / 60.) { for (i = 0; i < 2; i++) { pads[i].pressed = edge_[i]; edge_[i] = 0; } game_tick(); plat_stop = 0; acc -= 1 / 60.; }
        picture(game_draw);
    }
    quit = 1; if (audio_ok) { u64 r; sysThreadJoin(ath, &r); audioPortStop(aport); audioRemoveNotifyEventQueue(akey); audioPortClose(aport); sysEventQueueDestroy(aq, 0); audioQuit(); }
    gpu_finish(); ioPadEnd(); return 0;
}
