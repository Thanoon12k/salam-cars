/* PlayStation 3 (PSL1GHT) front end: CPU-rendered frame in mapped main memory, RSX blit + scale, libaudio, libpad. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <math.h>
#include <unistd.h>
#include <ppu-types.h>
#include <rsx/rsx.h>
#include <rsx/gcm_sys.h>
#include <sysutil/video.h>
#include <sysutil/sysutil.h>
#include <io/pad.h>
#include <audio/audio.h>
#include <sys/thread.h>
#include <sys/process.h>
#include <sys/systime.h>
#include <sysmodule/sysmodule.h>
#include "../common/plat.h"
SYS_PROCESS_PARAM(1001, 0x100000)
Pad pads[2]; int two_players;
uint32_t *fb; int fb_w = 1280, fb_h = 720, fb_stride = 1280;
#define MAXW 1280
#define MAXH 720
#define HOST_SIZE (32 * 1024 * 1024)
static gcmContextData *ctx; static u32 dw, dh, dpitch; static u32 *disp[2]; static u32 doff[2]; static int cur; static u32 *src[2]; static u32 soff[2]; static int sidx;
static volatile int quit; static int want_h = 720;
#define LABEL 255
static u32 label_val = 1;
int plat_is_console(void) { return 1; }
double plat_time(void) { u64 s, n; sysGetCurrentTime(&s, &n); return (double)s + n * 1e-9; }
void plat_set_render_height(int h) { if (h > MAXH) h = MAXH; want_h = h; }
const char *plat_button_label(int p, int b) { static const char *l[B_COUNT] = {0, 0, 0, 0, "L1", "R1", "L2", "R2", "START", "SELECT", "L3", "R3", 0, 0, 0, 0}; (void)p; return l[b]; }
static char path[256] = "/dev_hdd0/game/";
int plat_save(const char *t) {
    char tmp[300]; FILE *f; size_t n = strlen(t); int ok; snprintf(tmp, sizeof tmp, "%s.tmp", path);
    f = fopen(tmp, "wb"); if (!f) return 0; ok = fwrite(t, 1, n, f) == n; if (fclose(f)) ok = 0;
    if (!ok) return 0; remove(path); return rename(tmp, path) == 0;
}
int plat_load(char *b, int cap) { FILE *f = fopen(path, "rb"); int n; if (!f) return 0; n = (int)fread(b, 1, cap - 1, f); if (n < 0) n = 0; b[n] = 0; fclose(f); return n; }
static void sys_cb(u64 st, u64 p, void *u) { (void)p; (void)u; if (st == SYSUTIL_EXIT_GAME) quit = 1; }

static void wait_label(u32 v) { while (*(vu32 *)gcmGetLabelAddress(LABEL) != v) usleep(30); }
static void finish(void) { rsxSetWriteBackendLabel(ctx, LABEL, ++label_val); rsxFlushBuffer(ctx); wait_label(label_val); }
static void video_init(void) {
    void *host = memalign(1024 * 1024, HOST_SIZE); videoState st; videoConfiguration vc; videoResolution vr; int i; u8 *p;
    rsxInit(&ctx, 0x80000, HOST_SIZE, host);
    videoGetState(0, 0, &st); videoGetResolution(st.displayMode.resolution, &vr);
    memset(&vc, 0, sizeof vc);
    /* prefer 720p when the TV offers it: cheapest scale-out */
    if (videoGetResolutionAvailability(VIDEO_PRIMARY, VIDEO_RESOLUTION_720, VIDEO_ASPECT_AUTO, 0) == 1) { vc.resolution = VIDEO_RESOLUTION_720; videoGetResolution(VIDEO_RESOLUTION_720, &vr); }
    else vc.resolution = st.displayMode.resolution;
    vc.format = VIDEO_BUFFER_FORMAT_XRGB; vc.pitch = vr.width * 4; vc.aspect = VIDEO_ASPECT_AUTO;
    videoConfigure(0, &vc, NULL, 0); do { videoGetState(0, 0, &st); usleep(1000); } while (st.state == VIDEO_STATE_BUSY);
    dw = vr.width; dh = vr.height; dpitch = dw * 4;
    gcmSetFlipMode(GCM_FLIP_VSYNC);
    for (i = 0; i < 2; i++) { disp[i] = (u32 *)rsxMemalign(64, dh * dpitch); rsxAddressToOffset(disp[i], &doff[i]); gcmSetDisplayBuffer(i, doff[i], dpitch, dw, dh); memset(disp[i], 0, dh * dpitch); }
    p = (u8 *)host + 2 * 1024 * 1024;        /* the first part of the host area is the command buffer */
    for (i = 0; i < 2; i++) { src[i] = (u32 *)p; p += (MAXW * MAXH * 4 + 0xFFFFF) & ~0xFFFFF; rsxAddressToOffset(src[i], &soff[i]); memset(src[i], 0, MAXW * MAXH * 4); }
    fb = src[0]; *(vu32 *)gcmGetLabelAddress(LABEL) = label_val; gcmResetFlipStatus();
}
static void present(void) {
    gcmTransferScale sc; gcmTransferSurface sf; u32 ow = dw, oh = dh;
    if (dw * 9 > dh * 16) ow = dh * 16 / 9;
    __asm__ volatile("sync");
    wait_label(label_val);                                   /* the previous blit has finished with its source */
    memset(&sc, 0, sizeof sc); memset(&sf, 0, sizeof sf);
    sc.conversion = GCM_TRANSFER_CONVERSION_TRUNCATE; sc.format = GCM_TRANSFER_SCALE_FORMAT_X8R8G8B8; sc.operation = GCM_TRANSFER_OPERATION_SRCCOPY;
    sc.clipX = sc.outX = (dw - ow) / 2; sc.clipY = sc.outY = 0; sc.clipW = sc.outW = ow; sc.clipH = sc.outH = oh;
    sc.ratioX = rsxGetFixedSint32((float)fb_w / ow); sc.ratioY = rsxGetFixedSint32((float)fb_h / oh);
    sc.inW = fb_w; sc.inH = fb_h; sc.pitch = fb_stride * 4; sc.origin = GCM_TRANSFER_ORIGIN_CORNER; sc.interp = (u32)fb_w == ow ? GCM_TRANSFER_INTERPOLATOR_NEAREST : GCM_TRANSFER_INTERPOLATOR_LINEAR; sc.offset = soff[sidx]; sc.inX = sc.inY = 0;
    sf.format = GCM_TRANSFER_SURFACE_FORMAT_A8R8G8B8; sf.pitch = dpitch; sf.offset = doff[cur];
    rsxSetTransferScaleMode(ctx, GCM_TRANSFER_MAIN_TO_LOCAL, GCM_TRANSFER_SURFACE); rsxSetTransferScaleSurface(ctx, &sc, &sf);
    rsxSetWriteBackendLabel(ctx, LABEL, ++label_val);
    gcmSetFlip(ctx, cur); rsxFlushBuffer(ctx); gcmSetWaitFlip(ctx);
    while (gcmGetFlipStatus() != 0) usleep(100);
    gcmResetFlipStatus(); cur ^= 1; sidx ^= 1; fb = src[sidx];
}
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
static void poll(void) {
    padInfo inf; padData d; int i, n = 0; ioPadGetInfo(&inf);
    pads[0].connected = pads[1].connected = 0;
    for (i = 0; i < 7 && n < 2; i++) if (inf.status[i]) {
        uint32_t h = 0; int q = n++; Pad *P = &pads[q]; P->connected = 1; memset(&d, 0, sizeof d);
        ioPadGetData(i, &d);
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
    for (i = n; i < 2; i++) { memset(&pads[i], 0, sizeof(Pad)); heldc[i] = prev[i] = edge_[i] = 0; memset(sx_[i], 0, sizeof sx_[i]); memset(tr_[i], 0, sizeof tr_[i]); }
}
int main(int argc, char **argv) {
    double last, acc = 0; int i; (void)argc; (void)argv;
    snprintf(path, sizeof path, "/dev_hdd0/game/%s/USRDIR/save.txt", game_id);
    video_init(); ioPadInit(7); for (i = 0; i < 7; i++) ioPadSetPortSetting(i, PAD_SETTINGS_PRESS_ON);
    sysUtilRegisterCallback(SYSUTIL_EVENT_SLOT0, sys_cb, NULL);
    game_init(); audio_init_(); last = plat_time();
    while (!quit && !game_wants_quit()) {
        double now; sysUtilCheckCallback(); now = plat_time(); acc += now - last; last = now; if (acc > .1) acc = .1;
        poll(); while (acc >= 1 / 60.) { for (i = 0; i < 2; i++) { pads[i].pressed = edge_[i]; edge_[i] = 0; } game_tick(); acc -= 1 / 60.; }
        fb_h = want_h; fb_w = fb_stride = want_h * 16 / 9; game_draw(); present();
    }
    quit = 1; if (audio_ok) { u64 r; sysThreadJoin(ath, &r); audioPortStop(aport); audioRemoveNotifyEventQueue(akey); audioPortClose(aport); sysEventQueueDestroy(aq, 0); audioQuit(); }
    finish(); ioPadEnd(); return 0;
}
