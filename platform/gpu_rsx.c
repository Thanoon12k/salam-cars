/* PlayStation 3 (RSX) back end: two sun shadow maps, per-pixel sun, sky light and haze per vertex, 2x antialiasing, tone mapping in the shaders.
   Written for original PS3 hardware limits: everything static lives in the graphics memory, per-frame data in two rotating blocks of main memory. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <unistd.h>
#include <ppu-types.h>
#include <rsx/rsx.h>
#include <rsx/gcm_sys.h>
#include <sysutil/video.h>
#include <sysutil/sysutil.h>
#include "../common/r3d.h"
#include "../common/plat.h"
#define W 1280
#define H 720
#define SHW 2048
#define SHH 1024
#define CMD0 0x80000                      /* the library's own small command buffer, used only while starting */
#define CMD_SIZE (2 * 1024 * 1024)        /* one command list per frame, two of them in turn */
#define DYN_SIZE (2 * 1024 * 1024)
#define UI_SIZE ((W * H * 4 + 0xFFFF) & ~0xFFFF)
#define HOST_SIZE (17 * 1024 * 1024)
#define LABEL 254      /* and 255 */
#define T_S16N 1
#define T_F32 2
#define T_U8N 4
#define T_S16 5
#define T_CMP 6
static gcmContextData *ctx; static u32 dw, dh, dpitch, doff[2]; static int cur; static u32 label_val = 1, frame_label[2] = {1, 1}; static int fidx;
static u32 *cmdbuf[2], cmdoff[2]; static u32 *uibuf[2], uioff[2]; static u8 *dynp[2]; static u32 dynoff[2], dynused;
static u32 coloff, zoff, shoff; static u8 *quadv; static u32 quadoff;
static size_t vram_used;
static void *vram(u32 al, u32 n) { void *p = rsxMemalign(al, (n + 127) & ~127u); if (!p) { static int once; if (!once++) printf("graphics memory is full after %u KB\n", (unsigned)(vram_used >> 10)); return 0; } vram_used += n; return p; }
static u32 offs(const void *p) { u32 o = 0; if (p) rsxAddressToOffset(p, &o); return o; }

/* ---- shader programs ---- */
#define VP(X) X(lit) X(litn) X(litg) X(litgn) X(shadow) X(quad)
#define FP(X) X(flat) X(bump) X(bump2) X(splat) X(cut) X(paint) X(glass) X(skin) X(blend) X(water) X(sky) X(depth) X(depthcut) X(final)
#define E(n) extern const u8 n##_vpo[];
VP(E)
#undef E
#define E(n) extern const u8 n##_fpo[];
FP(E)
#undef E
enum { 
#define E(n) V_##n,
VP(E) NV,
#undef E
#define E(n) F_##n,
F_START = -1, FP(E) NF
#undef E
};
static const u8 *const vpd[NV] = {
#define E(n) n##_vpo,
VP(E)
#undef E
};
static const u8 *const fpd[NF] = {
#define E(n) n##_fpo,
FP(E)
#undef E
};
enum { U_uVP, U_uM, U_uK0, U_uK1, U_uK2, U_uK3, U_uEye, U_uSun, U_uSunC, U_uGnd, U_uFogC, U_uFogP, U_uFogQ, U_uSH, U_uSM0, U_uSM1, U_uOM, U_uOH, U_uLP, U_uLC, U_uLD, U_uR, NU };
static const char *uname_[NU] = {"uVP", "uM[0]", "uK0", "uK1", "uK2", "uK3", "uEye", "uSun", "uSunC", "uGnd", "uFogC", "uFogP", "uFogQ", "uSH[0]", "uSM0[0]", "uSM1[0]", "uOM[0]", "uOH[0]", "uLP[0]", "uLC[0]", "uLD[0]", "uR[0]"};
static struct { rsxVertexProgram *p; void *uc; int u[NU]; } vp[NV];
static struct { rsxFragmentProgram *p; void *uc; u32 off; rsxProgramConst *sun, *sunc, *gnd, *P, *rot, *dust, *up, *w, *fogc; } fp[NF];
static int curv, curf;
static int vconst(rsxVertexProgram *p, const char *n) { rsxProgramConst *c = rsxVertexProgramGetConst(p, n); return c ? (int)c->index : -1; }
static void shaders_init(void) {
    int i, k; u32 n; void *u;
    for (i = 0; i < NV; i++) { vp[i].p = (rsxVertexProgram *)vpd[i]; rsxVertexProgramGetUCode(vp[i].p, &vp[i].uc, &n); for (k = 0; k < NU; k++) vp[i].u[k] = vconst(vp[i].p, uname_[k]); }
    for (i = 0; i < NF; i++) { rsxFragmentProgram *p = (rsxFragmentProgram *)fpd[i]; fp[i].p = p; rsxFragmentProgramGetUCode(p, &u, &n); fp[i].uc = vram(256, n); if (!fp[i].uc) continue; memcpy(fp[i].uc, u, n); fp[i].off = offs(fp[i].uc);
        fp[i].sun = rsxFragmentProgramGetConst(p, "uSun"); fp[i].sunc = rsxFragmentProgramGetConst(p, "uSunC"); fp[i].gnd = rsxFragmentProgramGetConst(p, "uGnd"); fp[i].P = rsxFragmentProgramGetConst(p, "uP"); fp[i].rot = rsxFragmentProgramGetConst(p, "uRot"); fp[i].dust = rsxFragmentProgramGetConst(p, "uDust"); fp[i].up = rsxFragmentProgramGetConst(p, "uUp"); fp[i].w = rsxFragmentProgramGetConst(p, "uW"); fp[i].fogc = rsxFragmentProgramGetConst(p, "uFogC"); }
}
/* Written by hand: the library's own function leaves gaps in the list (it moves on by twice what it wrote), and old commands in the gaps would run again. */
static void vset(int u, const float *v, int n) { int r = vp[curv].u[u]; u32 *c; if (r < 0) return; c = ctx->current; while (n > 0) { int k = n > 8 ? 8 : n; c[0] = (u32)(k * 4 + 1) << 18 | 0x1EFC; c[1] = r; memcpy(c + 2, v, k * 16); c += 2 + k * 4; v += k * 4; r += k; n -= k; } ctx->current = c; }
/* Also by hand: the library skips half-precision parameters. The numbers sit inside the program itself, with their half words swapped. */
static void fset(int f, rsxProgramConst *c, float x, float y, float z, float w) {
    union { float f[4]; u32 u[4]; } v = {{x, y, z, w}}; const rsxConstOffsetTable *t; u32 i, k; if (!c || !fp[f].uc || c->index == ~0u) return; t = rsxFragmentProgramGetConstOffsetTable(fp[f].p, c->index); if (!t) return;
    for (k = 0; k < 4; k++) v.u[k] = v.u[k] >> 16 | v.u[k] << 16; for (i = 0; i < t->num; i++) rsxInlineTransfer(ctx, fp[f].off + t->offset[i], v.u, 4, GCM_LOCATION_RSX); }
static void usev(int v) { if (curv != v) { curv = v; rsxLoadVertexProgram(ctx, vp[v].p, vp[v].uc); } }
static void usef(int f) { if (curf != f) { curf = f; rsxLoadFragmentProgramLocation(ctx, fp[f].p, fp[f].off, GCM_LOCATION_RSX); } }

/* ---- textures ---- */
typedef struct { gcmTexture t; u8 mips, gamma, clamp, zf; } RT; static RT rt[256]; static int nrt = 1; static int bound[8];
#define REMAP_ID ((GCM_TEXTURE_REMAP_TYPE_REMAP << GCM_TEXTURE_REMAP_TYPE_B_SHIFT) | (GCM_TEXTURE_REMAP_TYPE_REMAP << GCM_TEXTURE_REMAP_TYPE_G_SHIFT) | (GCM_TEXTURE_REMAP_TYPE_REMAP << GCM_TEXTURE_REMAP_TYPE_R_SHIFT) | (GCM_TEXTURE_REMAP_TYPE_REMAP << GCM_TEXTURE_REMAP_TYPE_A_SHIFT) \
 | (GCM_TEXTURE_REMAP_COLOR_B << GCM_TEXTURE_REMAP_COLOR_B_SHIFT) | (GCM_TEXTURE_REMAP_COLOR_G << GCM_TEXTURE_REMAP_COLOR_G_SHIFT) | (GCM_TEXTURE_REMAP_COLOR_R << GCM_TEXTURE_REMAP_COLOR_R_SHIFT) | (GCM_TEXTURE_REMAP_COLOR_A << GCM_TEXTURE_REMAP_COLOR_A_SHIFT))
static int addtex(int fmt, int w, int h, int mips, u32 off, u32 pitch, int loc) { RT *r; if (nrt >= 256) return 0; r = &rt[nrt]; r->t.format = fmt; r->t.mipmap = mips; r->t.dimension = GCM_TEXTURE_DIMS_2D; r->t.cubemap = GCM_FALSE; r->t.remap = REMAP_ID; r->t.width = w; r->t.height = h; r->t.depth = 1; r->t.location = loc; r->t.pitch = pitch; r->t.offset = off; r->mips = mips; r->clamp = 2; return nrt++; }
static int env_for[256];      /* reflection map made for a sky texture */
static void dxt_rgb(const u8 *b, int x, int y, float *o) { int c0 = b[0] | b[1] << 8, c1 = b[2] | b[3] << 8, k = b[4 + (y & 3)] >> ((x & 3) * 2) & 3, i; float a[3] = {(c0 >> 11) / 31.f, (c0 >> 5 & 63) / 63.f, (c0 & 31) / 31.f}, d[3] = {(c1 >> 11) / 31.f, (c1 >> 5 & 63) / 63.f, (c1 & 31) / 31.f}; for (i = 0; i < 3; i++) o[i] = k == 0 ? a[i] : k == 1 ? d[i] : c0 > c1 ? (k == 2 ? (2 * a[i] + d[i]) / 3 : (a[i] + 2 * d[i]) / 3) : k == 2 ? (a[i] + d[i]) / 2 : 0; }
static u32 morton(u32 x, u32 y) { u32 r = 0; int i; for (i = 0; i < 10; i++) r |= (x >> i & 1) << (2 * i) | (y >> i & 1) << (2 * i + 1); return r; }
/* A round 128 x 128 picture of the upper sky with ever softer mips, kept in the sky's own directions; stored as sqrt(c / (1 + c)), which is how the sky file is coded already. */
static int env_make(int w, int h, const u8 *d) {
    int n = 128, l, x, y, i, m, tot = 0, sz = 0; u32 *buf, *p; const u8 *mp[14]; int mw[14], mh[14]; for (i = 0; i < 12; i++) { mp[i] = d; mw[i] = w; mh[i] = h; d += ((w + 3) / 4) * ((h + 3) / 4) * 8; w = w > 1 ? w / 2 : 1; h = h > 1 ? h / 2 : 1; }
    for (l = 0; n >> l >= 1; l++) tot += (n >> l) * (n >> l) * 4; m = l; buf = vram(128, tot); if (!buf) return 0; p = buf;
    for (l = 0; l < m; l++) { int s = n >> l, ml = l + 4 > 9 ? 9 : l + 4, ww = mw[ml], hh = mh[ml]; 
        for (y = 0; y < s; y++) for (x = 0; x < s; x++) {
            float a = ((x + .5f) / s - .5f) / .47f, b = ((y + .5f) / s - .5f) / .47f, r2 = a * a + b * b, q[3] = {2 * a, 1 - r2 > .02f ? 1 - r2 : .02f, 2 * b}, ln = sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2]), u = atan2f(q[2], q[0]) / 6.2831853f, v = acosf(q[1] / ln) / 3.1415927f * 2, fx, fy, c[3] = {0, 0, 0}; int x0, y0, k, j, o[3];
            if (u < 0) u += 1; fx = u * ww - .5f; fy = v * hh - .5f; x0 = (int)floorf(fx); y0 = (int)floorf(fy); fx -= x0; fy -= y0;
            for (k = 0; k < 4; k++) { int xx = (x0 + (k & 1) + ww) % ww, yy = y0 + (k >> 1); float t[3], wt = (k & 1 ? fx : 1 - fx) * (k >> 1 ? fy : 1 - fy); if (yy < 0) yy = 0; if (yy >= hh) yy = hh - 1; dxt_rgb(mp[ml] + ((yy / 4) * ((ww + 3) / 4) + xx / 4) * 8, xx, yy, t); for (j = 0; j < 3; j++) c[j] += wt * powf(t[j], 2.2f); }
            for (j = 0; j < 3; j++) { float t = sqrtf(c[j] < .985f ? c[j] : .985f); o[j] = (int)(t * 255 + .5f); } p[morton(x, y)] = 0xFF000000u | o[0] << 16 | o[1] << 8 | o[2]; }
        p += s * s; sz += s * s; }
    return addtex(GCM_TEXTURE_FORMAT_A8R8G8B8 | GCM_TEXTURE_FORMAT_SWZ, n, n, m, offs(buf), n * 4, GCM_LOCATION_RSX);
}
/* tiling ripples for the water: a = slope in x, g = slope in z */
static int ripples(void) {
    enum { N = 128 }; static const signed char wv[9][2] = {{2, 1}, {-1, 3}, {4, -1}, {3, 4}, {-5, 2}, {6, 3}, {-2, -7}, {8, 1}, {5, -8}}; u32 *b, *p; int l, x, y, k, tot = 0; for (l = N; l; l >>= 1) tot += l * l * 4; b = p = vram(128, tot); if (!b) return 0;
    for (l = N; l; p += l * l, l >>= 1) for (y = 0; y < l; y++) for (x = 0; x < l; x++) {
        float a = 0, g = 0, step = (float)N / l; for (k = 0; k < 9; k++) { float kx = wv[k][0], kz = wv[k][1], ln = sqrtf(kx * kx + kz * kz), am = step * ln > 40 ? 0 : .36f / sqrtf(ln), c = cosf(6.2831853f * (kx * x + kz * y) / l + k * 37) * am; a += c * kx / ln; g += c * kz / ln; }
        a = a * 127 + 128; g = g * 127 + 128; a = a < 0 ? 0 : a > 255 ? 255 : a; g = g < 0 ? 0 : g > 255 ? 255 : g; p[morton(x, y)] = (u32)a << 24 | 128u << 16 | (u32)g << 8 | 128; }
    l = addtex(GCM_TEXTURE_FORMAT_A8R8G8B8 | GCM_TEXTURE_FORMAT_SWZ, N, N, 8, offs(b), N * 4, GCM_LOCATION_RSX); rt[l].clamp = 0; return l;
}
static int watern;
int gpu_tex(int fmt, int w, int h, int mips, const uint8_t *d, int size, int clamp) {
    void *p = vram(128, size); int i; if (!p) return 0; memcpy(p, d, size);
    i = addtex((fmt & 1 ? GCM_TEXTURE_FORMAT_DXT45 : GCM_TEXTURE_FORMAT_DXT1) | GCM_TEXTURE_FORMAT_SWZ, w, h, mips, offs(p), 0, GCM_LOCATION_RSX); if (!i) return 0; rt[i].gamma = fmt & 2 ? GCM_TEXTURE_GAMMA_R | GCM_TEXTURE_GAMMA_G | GCM_TEXTURE_GAMMA_B : 0; rt[i].clamp = clamp;
    if (w == 4 * h && w >= 2048) env_for[i] = env_make(w, h, d); return i;
}
static void bind(int u, int id) {
    RT *r = &rt[id]; if (bound[u] == id) return; bound[u] = id; if (!id) { rsxTextureControl(ctx, u, GCM_FALSE, 0, 0, 0); return; }
    rsxLoadTexture(ctx, u, &r->t); rsxTextureControl(ctx, u, GCM_TRUE, 0, (r->mips - 1) << 8, r->mips > 4 && u < 2 ? GCM_TEXTURE_MAX_ANISO_4 : GCM_TEXTURE_MAX_ANISO_1);
    rsxTextureFilter(ctx, u, 0, r->mips > 1 ? GCM_TEXTURE_LINEAR_MIPMAP_LINEAR : GCM_TEXTURE_LINEAR, GCM_TEXTURE_LINEAR, GCM_TEXTURE_CONVOLUTION_QUINCUNX);
    rsxTextureWrapMode(ctx, u, r->clamp > 1 ? GCM_TEXTURE_CLAMP_TO_EDGE : GCM_TEXTURE_REPEAT, r->clamp ? GCM_TEXTURE_CLAMP_TO_EDGE : GCM_TEXTURE_REPEAT, GCM_TEXTURE_CLAMP_TO_EDGE, 0, r->zf ? GCM_TEXTURE_ZFUNC_GEQUAL : GCM_TEXTURE_ZFUNC_NEVER, r->gamma);
}

/* ---- meshes: vb, ib = offsets; ps > 0: packed frame, off = shared uv and colour; gpu = 1: per-frame data in main memory ---- */
static void put(Mesh *m, const Vtx *v, int nv, const uint16_t *ix, int ni, u8 *p, u32 off) { u32 a = (nv * 32 + 127) & ~127u; memcpy(p, v, nv * 32); memcpy(p + a, ix, ni * 2); m->vb = off; m->ib = off + a; m->ps = 0; }
void gpu_mesh_create(Mesh *m, const Vtx *v, int nv, const uint16_t *i, int ni) { u8 *p = nv ? vram(128, ((nv * 32 + 127) & ~127) + ni * 2) : 0; m->gpu = p; if (!p) { m->nidx = 0; return; } put(m, v, nv, i, ni, p, offs(p)); }
void gpu_mesh_update(Mesh *m, const Vtx *v, int nv, const uint16_t *i, int ni) { u32 n = (((nv * 32 + 127) & ~127) + ni * 2 + 127) & ~127; m->gpu = (void *)1; if (!nv || dynused + n > DYN_SIZE) { m->gpu = 0; return; } put(m, v, nv, i, ni, dynp[fidx] + dynused, dynoff[fidx] + dynused); dynused += n; }
/* the chip may still be drawing the last two frames, so memory goes back three frames later */
static struct { void *p; unsigned at; } late[512]; static int nlate; static unsigned frameno;
static void free_late(void) { int i, k = 0; for (i = 0; i < nlate; i++) if ((int)(frameno - late[i].at) >= 0) rsxFree(late[i].p); else late[k++] = late[i]; nlate = k; }
void gpu_mesh_free(Mesh *m) { if (m->gpu && m->gpu != (void *)1 && nlate < 512) { late[nlate].p = m->gpu; late[nlate++].at = frameno + 3; vram_used -= ((m->nvtx * 32 + 127) & ~127) + m->nidx * 2; } m->gpu = 0; }
uint32_t gpu_packn(float x, float y, float z) { return ((uint32_t)(int)lrintf(x * 1023) & 2047) | ((uint32_t)(int)lrintf(y * 1023) & 2047) << 11 | ((uint32_t)(int)lrintf(z * 511) & 1023) << 22; }
void gpu_frames(Mesh *fr, int nf, const uint8_t *st, int nv, const uint16_t *ix, int ni, const FVtx *f, float ps) {
    u8 *a = vram(128, nv * nf * 12), *b = vram(128, nv * 12), *c = vram(128, ni * 2); int i; if (!a || !b || !c) return; memcpy(a, f, nv * nf * 12); memcpy(b, st, nv * 12); memcpy(c, ix, ni * 2);
    for (i = 0; i < nf; i++) { Mesh *m = &fr[i]; m->gpu = a; m->vb = offs(a) + i * nv * 12; m->ib = offs(c); m->off = offs(b); m->ps = ps; m->nvtx = nv; m->nidx = ni; }
}
static u32 lastvb = ~0u, lastvb2 = ~0u;
static void attribs(const Mesh *m, const Mesh *q) {
    int loc = m->gpu == (void *)1 ? GCM_LOCATION_CELL : GCM_LOCATION_RSX; if (!q) q = m; if (lastvb == (u32)m->vb && lastvb2 == (u32)q->vb) return; lastvb = m->vb; lastvb2 = q->vb;
#define AT(i, o, s, n, t) rsxBindVertexArrayAttrib(ctx, i, 0, o, s, n, t, loc)
    if (m->ps > 0) { AT(0, m->vb, 12, 4, T_S16); AT(2, m->vb + 8, 12, 1, T_CMP); AT(8, m->off, 12, 2, T_F32); AT(3, m->off + 8, 12, 4, T_U8N); AT(9, q->vb, 12, 4, T_S16); AT(10, q->vb + 8, 12, 1, T_CMP); }
    else { AT(0, m->vb, 32, 3, T_F32); AT(2, m->vb + 12, 32, 4, T_S16N); AT(8, m->vb + 20, 32, 2, T_F32); AT(3, m->vb + 28, 32, 4, T_U8N); AT(9, q->vb, 32, 3, T_F32); AT(10, q->vb + 12, 32, 4, T_S16N); }
}
/* indexed triangles written by hand, 256 at a time, at most 2047 words behind one header */
static void draw_idx(u32 off, int count, int loc) {
    u32 *c = ctx->current, start = 0; int left = count; c[0] = 2u << 18 | 0x181C; c[1] = off; c[2] = 0x10 | loc; c[3] = 1u << 18 | 0x1808; c[4] = GCM_TYPE_TRIANGLES; c += 5;
    while (left > 0) { int k = (left + 255) >> 8; if (k > 2047) k = 2047; *c++ = 0x40000000u | (u32)k << 18 | 0x1824; while (k--) { int n = left > 256 ? 256 : left; *c++ = (u32)(n - 1) << 24 | start; start += n; left -= n; } }
    c[0] = 1u << 18 | 0x1808; c[1] = 0; ctx->current = c + 2;
}
static void geo(const Item3 *t, int lo) { const Mesh *m = lo ? t->lo : t->mesh; int first = lo ? t->lfirst : t->first, count = lo ? t->lcount : t->count; if (count <= 0) return; attribs(m, t->mesh2); draw_idx(m->ib + first * 2, count, m->gpu == (void *)1 ? GCM_LOCATION_CELL : GCM_LOCATION_RSX); }

/* ---- targets ---- */
static void surface(u32 col, u32 cp, int aa, u32 z, u32 zp, int w, int h, int colour) {
    gcmSurface s; memset(&s, 0, sizeof s); s.type = GCM_SURFACE_TYPE_LINEAR; s.antiAlias = aa; s.colorFormat = GCM_SURFACE_A8R8G8B8; s.colorTarget = colour ? GCM_SURFACE_TARGET_0 : GCM_SURFACE_TARGET_NONE; s.colorLocation[0] = s.colorLocation[1] = s.colorLocation[2] = s.colorLocation[3] = GCM_LOCATION_RSX; s.colorOffset[0] = col; s.colorPitch[0] = cp; s.colorPitch[1] = s.colorPitch[2] = s.colorPitch[3] = 64;
    s.depthFormat = GCM_SURFACE_ZETA_Z24S8; s.depthLocation = GCM_LOCATION_RSX; s.depthOffset = z; s.depthPitch = zp; s.width = w; s.height = h; rsxSetSurface(ctx, &s);
}
static void viewport(int x, int y, int w, int h) { float sc[4] = {w * .5f, h * -.5f, .5f, 0}, of[4] = {x + w * .5f, y + h * .5f, .5f, 0}; rsxSetViewport(ctx, x, y, w, h, 0, 1, sc, of); rsxSetScissor(ctx, x, y, w, h); }
static double tick_ = 1 / 60.; extern volatile int plat_menu;      /* time between two pictures of the screen (an old set on the yellow cable runs at 50); the console's own menu is open */
static int shtex_, coltex, uitex[2];
static void wait_label(u32 v) { while ((s32)(*(vu32 *)gcmGetLabelAddress(LABEL) - v) < 0) usleep(50); }
uint32_t *gpu_ui(void) { return uibuf[fidx]; }
void gpu_size(int *w, int *h) { *w = dw; *h = dh; }
int gpu_init(void *u) {
    u8 *host = memalign(1024 * 1024, HOST_SIZE), *p; videoState st; videoConfiguration vc; videoResolution vr; int i; void *q; (void)u;
    if (rsxInit(&ctx, CMD0, HOST_SIZE, host)) return 0;
    videoGetState(0, 0, &st); videoGetResolution(st.displayMode.resolution, &vr); memset(&vc, 0, sizeof vc);
    if (videoGetResolutionAvailability(VIDEO_PRIMARY, VIDEO_RESOLUTION_720, VIDEO_ASPECT_AUTO, 0) == 1) { vc.resolution = VIDEO_RESOLUTION_720; videoGetResolution(VIDEO_RESOLUTION_720, &vr); } else vc.resolution = st.displayMode.resolution;
    vc.format = VIDEO_BUFFER_FORMAT_XRGB; vc.pitch = vr.width * 4; vc.aspect = VIDEO_ASPECT_AUTO; videoConfigure(0, &vc, NULL, 0); do { videoGetState(0, 0, &st); usleep(1000); } while (st.state == VIDEO_STATE_BUSY);
    if (st.displayMode.refreshRates == VIDEO_REFRESH_50HZ) tick_ = 1 / 50.;
    dw = vr.width; dh = vr.height; dpitch = (dw * 4 + 63) & ~63u; gcmSetFlipMode(GCM_FLIP_VSYNC);
    for (i = 0; i < 2; i++) { q = vram(64, dh * dpitch); memset(q, 0, dh * dpitch); doff[i] = offs(q); gcmSetDisplayBuffer(i, doff[i], dpitch, dw, dh); }
    coloff = offs(vram(64, 2 * W * 4 * H)); zoff = offs(vram(64, 2 * W * 4 * ((H + 31) & ~31))); shoff = offs(vram(64, SHW * SHH * 4)); if (!shoff) return 0;
    p = host + 0x100000; for (i = 0; i < 2; i++) { cmdbuf[i] = (u32 *)p; cmdoff[i] = offs(p); p += CMD_SIZE; uibuf[i] = (u32 *)p; uioff[i] = offs(p); memset(p, 0, UI_SIZE); p += UI_SIZE; dynp[i] = p; dynoff[i] = offs(p); p += DYN_SIZE; }
    { static const float tri[9] = {-1, -1, .99999f, 3, -1, .99999f, -1, 3, .99999f}; quadv = vram(128, 36); memcpy(quadv, tri, 36); quadoff = offs(quadv); }
    shtex_ = addtex(GCM_TEXTURE_FORMAT_DEPTH24_D8 | GCM_TEXTURE_FORMAT_LIN, SHW, SHH, 1, shoff, SHW * 4, GCM_LOCATION_RSX); rt[shtex_].zf = 1; coltex = addtex(GCM_TEXTURE_FORMAT_A8R8G8B8 | GCM_TEXTURE_FORMAT_LIN, 2 * W, H, 1, coloff, 2 * W * 4, GCM_LOCATION_RSX);
    for (i = 0; i < 2; i++) uitex[i] = addtex(GCM_TEXTURE_FORMAT_A8R8G8B8 | GCM_TEXTURE_FORMAT_LIN, W, H, 1, uioff[i], W * 4, GCM_LOCATION_CELL);
    shaders_init(); watern = ripples(); curv = curf = -1; *(vu32 *)gcmGetLabelAddress(LABEL) = label_val; gcmResetFlipStatus(); return 1;
}
static int first_view;
/* Every frame writes its commands into its own list: the end of the last list jumps to the start of this one, which the chip has finished with. */
/* A list may be written again only after the chip has left it. The frame label comes before the wait for the screen at the
   end of a list, so leaving is told by a second label, the first command of the list that follows. */
static u32 left_val, left_at[2]; static int lastlist = -1;
static void new_list(void) {
    u32 *old = ctx->current; volatile u32 *l = gcmGetLabelAddress(LABEL + 1); if (!left_val) *l = 0;
    while (left_at[fidx] && (int)(*l - left_at[fidx]) < 0) usleep(100);
    ctx->begin = ctx->current = cmdbuf[fidx]; ctx->end = cmdbuf[fidx] + CMD_SIZE / 4 - 1024; *old = 0x20000000u | cmdoff[fidx]; __asm__ volatile("sync");
    rsxSetWriteCommandLabel(ctx, LABEL + 1, ++left_val); if (lastlist >= 0 && lastlist != fidx) left_at[lastlist] = left_val; lastlist = fidx;
}
static int list_full(void) { return ctx->current + 8192 > ctx->end; }
/* ---- size of the 3D picture ----
   Keeps the game at 30 pictures a second or more: when half a second was slower than that, the 3D picture gets a step smaller (writing and maps are another layer and stay sharp).
   One long picture among them (a file, a save) does not count; neither do pictures without a 3D view, nor those under the console's own menu.
   It grows again at once when the machine runs at 60, otherwise as a trial after a quiet time that doubles with every trial that failed. */
static const short SIZE_[4][2] = {{1280, 720}, {1152, 648}, {1024, 576}, {896, 504}}; static int step_, fixed_ = -1;
static void pace(void) {
    static double last, sum, quiet, since, hold = 8; static int n, up; double now = plat_time(), d = now - last; last = now;
#ifdef EMU
    if (fixed_ == -1) { char fn[300]; FILE *f; snprintf(fn, sizeof fn, "/dev_hdd0/game/%s/USRDIR/step.txt", game_id); fixed_ = -2; if ((f = fopen(fn, "rb"))) { int c = fgetc(f); if (c >= '0' && c <= '3') fixed_ = c - '0'; fclose(f); } }      /* test builds: a size to look at */
#endif
    if (fixed_ >= 0) step_ = fixed_; else if (d > 0 && d < .25 && !first_view && !plat_menu) {      /* longer: loading */
        sum += d < 3 * tick_ ? d : 3 * tick_; since += d; if (++n >= 15) { double a = sum / n; n = 0; sum = 0;
            if (a > 2.16 * tick_) { quiet = 0; if (step_ < 3) { step_++; if (up && since < 3) hold = hold < 60 ? hold * 2 : 120; } up = 0; }
            else { quiet += a * 15; if (step_ && (a < 1.2 * tick_ || quiet > hold)) { step_--; quiet = since = 0; up = 1; } if (a < 1.2 * tick_ || (up && since > 6)) hold = 8, up = 0; } }
    }
    r_w = SIZE_[step_][0]; r_h = SIZE_[step_][1];
}
void gpu_frame_begin(int w, int h) {
    int i; (void)w; (void)h; wait_label(frame_label[fidx]); pace(); new_list(); frameno++; free_late(); dynused = 0; first_view = 1; curv = curf = -1; lastvb = lastvb2 = ~0u; for (i = 0; i < 8; i++) bound[i] = -1;
    rsxInvalidateVertexCache(ctx); rsxInvalidateTextureCache(ctx, GCM_INVALIDATE_TEXTURE); rsxSetDepthFunc(ctx, GCM_LEQUAL); rsxSetFrontFace(ctx, GCM_FRONTFACE_CCW); rsxSetCullFace(ctx, GCM_CULL_BACK); rsxSetShadeModel(ctx, GCM_SHADE_MODEL_SMOOTH); rsxSetBlendEquation(ctx, GCM_FUNC_ADD, GCM_FUNC_ADD); rsxSetZMinMaxControl(ctx, GCM_TRUE, GCM_FALSE, GCM_FALSE);
    for (i = 0; i < 8; i++) rsxSetViewportClip(ctx, i, 4095, 4095); rsxSetAlphaTestEnable(ctx, GCM_FALSE); rsxSetStencilTestEnable(ctx, GCM_FALSE); rsxSetDitherEnable(ctx, GCM_TRUE); rsxSetDepthFormat(ctx, GCM_DEPTH_FORMAT_FIXED);
    surface(coloff, 2 * W * 4, GCM_SURFACE_DIAGONAL_CENTERED_2, zoff, 2 * W * 4, W, H, 1); viewport(0, 0, r_w, r_h); rsxSetColorMask(ctx, GCM_COLOR_MASK_R | GCM_COLOR_MASK_G | GCM_COLOR_MASK_B | GCM_COLOR_MASK_A); rsxSetDepthWriteEnable(ctx, GCM_TRUE); rsxSetClearColor(ctx, 0); rsxSetClearDepthStencil(ctx, 0xFFFFFF00); rsxClearSurface(ctx, GCM_CLEAR_M);
}
static float pl[6][4];
static void planes(const M4 *m) { int i, k; for (i = 0; i < 6; i++) { float s = i & 1 ? -1 : 1, l; int r = i / 2; for (k = 0; k < 4; k++) pl[i][k] = m->m[k * 4 + 3] + s * m->m[k * 4 + r]; l = 1 / sqrtf(pl[i][0] * pl[i][0] + pl[i][1] * pl[i][1] + pl[i][2] * pl[i][2]); for (k = 0; k < 4; k++) pl[i][k] *= l; } }
static int vis(const Item3 *t, int np) { int i; for (i = 0; i < np; i++) if (pl[i][0] * t->x + pl[i][1] * t->y + pl[i][2] * t->z + pl[i][3] < -t->rad) return 0; return 1; }
/* lamps reach only so far: whatever stands outside of all of them is drawn with the day program, half as long and the same picture */
static u8 lamp[6000]; static int lamplit(const Item3 *t) { int i; for (i = 0; i < r_nlights; i++) { const Light3 *l = &r_lights[i]; float x = t->x - l->p.x, y = t->y - l->p.y, z = t->z - l->p.z, r = l->r + t->rad + 1; if (x * x + y * y + z * z < r * r) return 1; } return 0; }
static int order[6000]; static float okey[6000]; static int cmp(const void *a, const void *b) { float x = okey[*(int *)a], y = okey[*(int *)b]; return x < y ? -1 : x > y; }
static void rows4(const M4 *m, float *o) { int r, c; for (r = 0; r < 4; r++) for (c = 0; c < 4; c++) o[r * 4 + c] = m->m[c * 4 + r]; }
static void fogvars(float *p) { p[0] = r_env.fog_density; p[1] = r_env.fog_height > 0 ? r_env.fog_height : 1; p[2] = r_env.low[0]; p[3] = r_env.low[1] > 0 ? r_env.low[1] : 1; }
static float vfrac(float t) { return t - floorf(t); }
static void frame_consts(void) {      /* fragment constants are the same for every view of a frame */
    int i; float g = r_sky.gain > 0 ? r_sky.gain : 1; v3 up = V(r_sky.sh[0].x * .282095f + r_sky.sh[1].x * .488603f + r_sky.sh[6].x * .630784f, r_sky.sh[0].y * .282095f + r_sky.sh[1].y * .488603f + r_sky.sh[6].y * .630784f, r_sky.sh[0].z * .282095f + r_sky.sh[1].z * .488603f + r_sky.sh[6].z * .630784f);
    for (i = 0; i < NF; i++) { fset(i, fp[i].sun, r_sky.sun.x, r_sky.sun.y, r_sky.sun.z, 0); fset(i, fp[i].sunc, r_sky.suncol.x, r_sky.suncol.y, r_sky.suncol.z, 0); fset(i, fp[i].gnd, r_sky.ground.x, r_sky.ground.y, r_sky.ground.z, 0); fset(i, fp[i].P, r_env.exposure, r_env.sat, g, 0); fset(i, fp[i].rot, r_sky.rc, r_sky.rs, .8f * fminf(1, r_env.fog_density * 400), 0); fset(i, fp[i].dust, r_env.dust[0], r_env.dust[1], r_env.dust[2], 0); fset(i, fp[i].up, up.x, up.y, up.z, 0); fset(i, fp[i].fogc, r_env.fogcol.x, r_env.fogcol.y, r_env.fogcol.z, 0); fset(i, fp[i].w, vfrac(r_env.time * .021f), vfrac(r_env.time * .013f), vfrac(r_env.time * -.008f), vfrac(r_env.time * .010f)); }
    curf = -1;
}
static float shc[2][12], shtexel[2]; static M4 vpm; static const View3 *vw;
static void view_consts(void) {      /* after every change of the vertex program */
    float f[36 * 4]; int i, k; v3 *h = r_sky.sh; rows4(&vpm, f); vset(U_uVP, f, 4); f[0] = vw->eye.x; f[1] = vw->eye.y; f[2] = vw->eye.z; f[3] = 0; vset(U_uEye, f, 1); f[0] = r_sky.sun.x; f[1] = r_sky.sun.y; f[2] = r_sky.sun.z; f[3] = shtexel[0]; vset(U_uSun, f, 1); f[0] = r_sky.suncol.x; f[1] = r_sky.suncol.y; f[2] = r_sky.suncol.z; f[3] = shtexel[1]; vset(U_uSunC, f, 1);
    f[0] = r_sky.ground.x; f[1] = r_sky.ground.y; f[2] = r_sky.ground.z; f[3] = 0; vset(U_uGnd, f, 1); f[0] = r_env.fogcol.x; f[1] = r_env.fogcol.y; f[2] = r_env.fogcol.z; vset(U_uFogC, f, 1); fogvars(f); vset(U_uFogP, f, 1); f[0] = r_env.low[2]; f[1] = r_env.time; f[2] = f[3] = 0; vset(U_uFogQ, f, 1);
#define C3(v) {(v).x, (v).y, (v).z}
    { float s[9][3] = {C3(h[0]), C3(h[1]), C3(h[2]), C3(h[3]), C3(h[4]), C3(h[5]), C3(h[6]), C3(h[7]), C3(h[8])}; const float c = r_sky.rc, n = r_sky.rs;      /* turn the sky light with the sky: x' = cx - nz, z' = nx + cz */
      for (k = 0; k < 3; k++) { float lx = .488603f * (s[3][k] * c + s[2][k] * n), lz = .488603f * (s[2][k] * c - s[3][k] * n), xy = 1.092548f * s[4][k], yz = 1.092548f * s[5][k], xz = 1.092548f * s[7][k], dd = .546274f * s[8][k];
          f[k * 4] = lx; f[k * 4 + 1] = .488603f * s[1][k]; f[k * 4 + 2] = lz; f[k * 4 + 3] = .282095f * s[0][k] - .315392f * s[6][k];
          f[12 + k * 4] = xy * c + yz * n; f[12 + k * 4 + 1] = yz * c - xy * n; f[12 + k * 4 + 2] = xz * (c * c - n * n) - 4 * dd * c * n; f[12 + k * 4 + 3] = .946176f * s[6][k]; f[24 + k] = dd * (c * c - n * n) + xz * c * n; } f[27] = 0; vset(U_uSH, f, 7); }
    vset(U_uSM0, shc[0], 3); vset(U_uSM1, shc[1], 3);
    if (vp[curv].u[U_uOM] >= 0) { float o[48], q[16]; for (i = 0; i < 4; i++) { if (i < r_nocc) { float r[16]; rows4(&r_occ[i].inv, r); memcpy(&o[i * 12], r, 48); q[i * 4] = r_occ[i].hl; q[i * 4 + 1] = r_occ[i].hw; q[i * 4 + 2] = r_occ[i].clear; q[i * 4 + 3] = r_occ[i].top; } else { memset(&o[i * 12], 0, 48); o[i * 12 + 3] = 1e4f; o[i * 12 + 7] = 1e4f; q[i * 4] = q[i * 4 + 1] = q[i * 4 + 2] = 0; q[i * 4 + 3] = 1; } } vset(U_uOM, o, 12); vset(U_uOH, q, 4); }
    if (vp[curv].u[U_uLP] >= 0) { float a[32], b[32], d[32]; memset(a, 0, sizeof a); memset(b, 0, sizeof b); memset(d, 0, sizeof d); for (i = 0; i < 8; i++) { d[i * 4 + 3] = -2; a[i * 4 + 1] = -1e4f; a[i * 4 + 3] = 1; if (i < r_nlights) { Light3 *l = &r_lights[i]; a[i * 4] = l->p.x; a[i * 4 + 1] = l->p.y; a[i * 4 + 2] = l->p.z; a[i * 4 + 3] = 1 / (l->r * l->r); b[i * 4] = l->c.x; b[i * 4 + 1] = l->c.y; b[i * 4 + 2] = l->c.z; d[i * 4] = l->d.x; d[i * 4 + 1] = l->d.y; d[i * 4 + 2] = l->d.z; d[i * 4 + 3] = l->cone > -1 ? l->cone : -2; } } vset(U_uLP, a, 8); vset(U_uLC, b, 8); vset(U_uLD, d, 8); }
}
static void item_consts(const Item3 *t) { const Mtl *m = t->mtl; const float *a = t->m.m; int fl = m->flags; float dust = fl & MF_PAINT ? r_env.dust[3] : 0;
    float f[28] = {a[0], a[4], a[8], a[12], a[1], a[5], a[9], a[13], a[2], a[6], a[10], a[14],
        m->uvscale, t->mesh2 ? t->blend : 0, t->mesh->ps > 0 ? t->mesh->ps : 1, fl & MF_WIND ? r_env.wind : 0,
        m->rough, m->bump, fl & MF_EMIT ? 2 : 0, fl & MF_WORLDUV ? 1 : 0,
        m->uv2, r_env.time, fl & MF_METAL ? 1 : 0, dust,
        t->tint[0] * m->tint[0], t->tint[1] * m->tint[1], t->tint[2] * m->tint[2], t->tint[3] * (fl & MF_GLASS ? (m->bump > 0 ? m->bump : .55f) : 1)};
    vset(U_uM, f, 7); }      /* uM, uK0, uK1, uK2, uK3 follow each other in the constant table */
static void full_tri(void) { lastvb = lastvb2 = ~0u; rsxBindVertexArrayAttrib(ctx, 0, 0, quadoff, 12, 3, T_F32, GCM_LOCATION_RSX); rsxDrawVertexArray(ctx, GCM_TYPE_TRIANGLES, 0, 3); }
static int flatn = -1;
void gpu_view(const View3 *v, const Item3 *it, int n) {
    int c, i, k, no = 0; M4 view = m_look(v->eye, v->at, v->up), pr = m_persp(v->fovy, (float)v->w / v->h, v->znear, v->zfar); static const float mul[2] = {1.15f, 7}; v3 f = vnorm(vsub(v->at, v->eye)); float q[12]; if (flatn < 0) flatn = r_tex("flat_n").id;
    if (first_view) { frame_consts(); first_view = 0; }
    vw = v; vpm = m_mul(pr, view);
    /* ---- shadow maps ---- */
    rsxSetBlendEnable(ctx, GCM_FALSE); rsxSetDepthTestEnable(ctx, GCM_TRUE); rsxSetDepthWriteEnable(ctx, GCM_TRUE); surface(coloff, 2 * W * 4, GCM_SURFACE_CENTER_1, shoff, SHW * 4, SHW, SHH, 0); rsxSetColorMask(ctx, 0); viewport(0, 0, SHW, SHH); rsxSetClearDepthStencil(ctx, 0xFFFFFF00); rsxClearSurface(ctx, GCM_CLEAR_Z);
    rsxSetCullFaceEnable(ctx, GCM_FALSE); rsxSetPolygonOffsetFillEnable(ctx, GCM_TRUE); rsxSetPolygonOffset(ctx, 1.6f, 4); usev(V_shadow);
    for (c = 0; c < 2; c++) {
        float r = v->shadow_r * mul[c], texel = 2 * r / SHH, dep = r + 160, rw[16]; v3 ctr = c ? vadd(v->focus, vmul(V(f.x, 0, f.z), r * .55f)) : v->focus, up = fabsf(r_sky.sun.y) > .98f ? V(1, 0, 0) : V(0, 1, 0), p; M4 lv = m_look(r_sky.sun, V(0, 0, 0), up), sm; p = m_dir(&lv, ctr); p.x = floorf(p.x / texel) * texel; p.y = floorf(p.y / texel) * texel; lv.m[12] = -p.x; lv.m[13] = -p.y; lv.m[14] = -p.z; sm = m_mul(m_ortho(-r, r, -r, r, -dep, dep), lv); rows4(&sm, rw); vset(U_uVP, rw, 4); planes(&sm); shtexel[c] = texel;
        for (k = 0; k < 4; k++) { shc[c][k] = rw[k] * .25f + (k == 3 ? .25f + .5f * c : 0); shc[c][4 + k] = rw[4 + k] * -.5f + (k == 3 ? .5f : 0); shc[c][8 + k] = rw[8 + k] * .5f + (k == 3 ? .5f - (c ? .0009f : .0004f) : 0); }
        viewport(c * SHH, 0, SHH, SHH);
        for (k = 0; k < 2; k++) for (i = 0; i < n; i++) { const Item3 *t = &it[i]; const Mtl *m = t->mtl; int fl = m->flags; const float *a = t->m.m; float g[24]; if (list_full()) break; if (!t->mesh->gpu || !!(fl & MF_CUTOUT) != k || (fl & (MF_NOSHADOW | MF_BLEND | MF_GLASS)) || t->rad < (c ? 5 : 1.5f) * texel || !vis(t, 4)) continue;
            if (k) { usef(F_depthcut); bind(0, m->albedo.id); } else usef(F_depth); { float h[12] = {a[0], a[4], a[8], a[12], a[1], a[5], a[9], a[13], a[2], a[6], a[10], a[14]}; memcpy(g, h, 48); } vset(U_uM, g, 3); q[0] = m->uvscale; q[1] = t->mesh2 ? t->blend : 0; q[2] = t->mesh->ps > 0 ? t->mesh->ps : 1; q[3] = fl & MF_WIND ? r_env.wind : 0; vset(U_uK0, q, 1); q[0] = 0; q[1] = r_env.time; q[2] = q[3] = 0; vset(U_uK2, q, 1); geo(t, t->lo && (c || r_far(t, v))); }
    }
    rsxSetPolygonOffsetFillEnable(ctx, GCM_FALSE); rsxSetWaitForIdle(ctx); rsxInvalidateTextureCache(ctx, GCM_INVALIDATE_TEXTURE);
    /* ---- colour ---- */
    surface(coloff, 2 * W * 4, GCM_SURFACE_DIAGONAL_CENTERED_2, zoff, 2 * W * 4, W, H, 1); rsxSetColorMask(ctx, GCM_COLOR_MASK_R | GCM_COLOR_MASK_G | GCM_COLOR_MASK_B | GCM_COLOR_MASK_A); viewport(v->x, v->y, v->w, v->h); rsxClearSurface(ctx, GCM_CLEAR_Z); planes(&vpm); for (i = 0; i < 8; i++) bound[i] = -1;
    for (i = 0; i < n; i++) if (it[i].mesh->gpu && !it[i].hid && vis(&it[i], 6)) { v3 d = V(it[i].x - v->eye.x, it[i].y - v->eye.y, it[i].z - v->eye.z); int fl = it[i].mtl->flags; float ds = vdot(d, d); order[no++] = i; lamp[i] = r_nlights && (fl & (MF_GLASS | MF_BLEND) || lamplit(&it[i])); okey[i] = fl & (MF_GLASS | MF_BLEND) ? 4e9f - ds : (fl & (MF_WORLDUV | MF_SPLAT) ? 2e9f + ds : fl & MF_CUTOUT ? 1e9f + ds : ds) + (r_nlights && !lamp[i] ? 5e8f : 0); }
    qsort(order, no, sizeof(int), cmp); bind(2, shtex_); bind(3, env_for[r_sky.tex.id & 255]); { int sky = 0, mode = -1; const Mtl *last = 0;
      for (k = 0; k <= no; k++) {
        const Item3 *t = k < no ? &it[order[k]] : 0; int fl = t ? t->mtl->flags : 0, tr = !t || (fl & (MF_GLASS | MF_BLEND)), night = t && lamp[order[k]], m, F, vpn;
        if (tr && !sky) { v3 s = vnorm(vcross(f, v->up)), u = vcross(s, f); float ty = tanf(v->fovy / 2), tx = ty * v->w / v->h; sky = 1; usev(V_quad); usef(F_sky); s = vmul(s, tx); u = vmul(u, ty); q[0] = s.x; q[1] = s.y; q[2] = s.z; q[3] = 0; q[4] = u.x; q[5] = u.y; q[6] = u.z; q[7] = 0; q[8] = f.x; q[9] = f.y; q[10] = f.z; q[11] = 0; vset(U_uR, q, 3); bind(0, r_sky.tex.id); rsxSetCullFaceEnable(ctx, GCM_FALSE); rsxSetDepthWriteEnable(ctx, GCM_FALSE); rsxSetBlendEnable(ctx, GCM_FALSE);
            { int y = v->h; if (r_env.floor) for (; y > 8; y -= 8) { float e = (1 - 2.f * (y - 8) / v->h), d = f.y + u.y * e, a = f.x + u.x * e, b = f.z + u.z * e; if (d > 0 || d * d < (a * a + b * b + tx * tx) * (v->eye.y + 3) * (v->eye.y + 3) * .0004f) break; }      /* rows that look down on the ground nearer than 50 m; 162 steps saved for every pixel in them */
              rsxSetScissor(ctx, v->x, v->y, v->w, y); full_tri(); rsxSetScissor(ctx, v->x, v->y, v->w, v->h); } mode = -1; last = 0; }
        if (!t || list_full()) break;
        m = tr ? 2 : fl & (MF_CUTOUT | MF_TWOSIDED) ? 1 : 0; if (m != mode) { mode = m; rsxSetBlendEnable(ctx, m == 2); if (m == 2) rsxSetBlendFunc(ctx, GCM_SRC_ALPHA, GCM_ONE_MINUS_SRC_ALPHA, GCM_ONE, GCM_ONE_MINUS_SRC_ALPHA); rsxSetDepthWriteEnable(ctx, m != 2); rsxSetCullFaceEnable(ctx, m != 1); }
        vpn = fl & (MF_WORLDUV | MF_SPLAT) && !(fl & MF_WATER) && r_nocc ? (night ? V_litgn : V_litg) : night ? V_litn : V_lit; if (vpn != curv) { usev(vpn); view_consts(); }
        F = fl & MF_BLEND ? F_blend : fl & MF_WATER ? F_water : fl & MF_SPLAT ? F_splat : fl & MF_CUTOUT ? F_cut : fl & MF_PAINT ? F_paint : fl & MF_GLASS ? F_glass : fl & MF_SKIN ? F_skin : t->mtl->bump > 0 && t->mtl->normal.id != flatn ? (fl & MF_TWOSIDED ? F_bump2 : F_bump) : F_flat; usef(F);
        if (t->mtl != last) { last = t->mtl; bind(0, last->albedo.id); if (F == F_water) bind(1, watern); else if (F != F_flat && F != F_cut && F != F_blend && F != F_paint && F != F_glass) bind(1, last->normal.id); if (fl & MF_SPLAT) { bind(4, last->blend.id); bind(5, last->blendn.id); } }
        item_consts(t); geo(t, r_far(t, v));
      } }
    rsxSetDepthWriteEnable(ctx, GCM_TRUE); rsxSetBlendEnable(ctx, GCM_FALSE);
}
#ifdef EMU
/* test builds: walks the finished list and names the first broken command */
static void check_list(void) {
    u32 *c = cmdbuf[fidx], *e = ctx->current, *l = c; static int bad;
    while (c < e && !bad) { u32 h = *c, n = h >> 18 & 2047, m = h & 0x3FFFF; if (h == 0) { c++; continue; } if ((h >> 29 && (h & 0xE0000000u) != 0x40000000u) || (m & 3) || m >= 0x10000) { bad = 1; printf("broken command at %d of %d words: %08x; before it, %d words back: %08x %08x %08x\n", (int)(c - cmdbuf[fidx]), (int)(e - cmdbuf[fidx]), h, (int)(c - l), l[0], l[1], l[2]); } l = c; c += n + 1; }
    { static int most; int w = (int)(e - cmdbuf[fidx]); if (w > most + most / 8) { most = w; printf("command list %d words\n", w); } }
}
#endif
void gpu_frame_end(const uint32_t *ui, int uw, int uh) {
    float q[12] = {0}, sx = r_w / (float)W, sy = r_h / (float)H, ox = r_w < W ? .5f / (2 * W) : 0, oy = r_w < W ? .5f / H : 0; u32 ow = dw; int i; (void)ui; (void)uw; (void)uh; __asm__ volatile("sync");
    rsxSetWaitForIdle(ctx); rsxInvalidateTextureCache(ctx, GCM_INVALIDATE_TEXTURE); for (i = 0; i < 8; i++) bound[i] = -1; bind(2, 0); bind(3, 0); bind(4, 0); bind(5, 0);
    surface(doff[cur], dpitch, GCM_SURFACE_CENTER_1, zoff, 2 * W * 4, dw, dh, 1); if (dw * 9 > dh * 16 + 64) ow = dh * 16 / 9; viewport(0, 0, dw, dh); rsxSetClearColor(ctx, 0); rsxClearSurface(ctx, GCM_CLEAR_R | GCM_CLEAR_G | GCM_CLEAR_B | GCM_CLEAR_A); viewport((dw - ow) / 2, 0, ow, dh);
    rsxSetDepthTestEnable(ctx, GCM_FALSE); rsxSetDepthWriteEnable(ctx, GCM_FALSE); rsxSetBlendEnable(ctx, GCM_FALSE); rsxSetCullFaceEnable(ctx, GCM_FALSE); usev(V_quad); q[0] = sx * .5f - ox; q[5] = oy - sy * .5f; q[8] = sx * .5f; q[9] = sy * .5f; vset(U_uR, q, 3); usef(F_final);      /* the part of the picture that was drawn, half a pixel inside its edge */ bind(0, coltex); bind(1, uitex[fidx]); full_tri(); rsxSetDepthTestEnable(ctx, GCM_TRUE);
    
#ifdef EMU
    check_list();
#endif
    frame_label[fidx] = ++label_val; rsxSetWriteBackendLabel(ctx, LABEL, label_val);
    { static int shown; if (shown) while (gcmGetFlipStatus() != 0) usleep(100); shown = 1; gcmResetFlipStatus(); } gcmSetFlip(ctx, cur); rsxFlushBuffer(ctx); gcmSetWaitFlip(ctx); cur ^= 1; fidx ^= 1;
}
void gpu_finish(void) { rsxFinish(ctx, 2); }
unsigned gpu_vram_kb(void) { return (unsigned)(vram_used >> 10); }
void gpu_read(uint32_t *px) { (void)px; }
