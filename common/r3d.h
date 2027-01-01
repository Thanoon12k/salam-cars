/* Realistic 3D layer shared by both games: materials, meshes, sky lighting and views.
   Back ends: platform/gpu_gl.c (OpenGL 3.3) and platform/gpu_rsx.c (PS3 RSX). */
#ifndef R3D_H
#define R3D_H
#include <stdint.h>
#include <math.h>
typedef struct { float x, y, z; } v3;
typedef struct { float m[16]; } M4;                     /* column major */
typedef struct { float p[3]; int16_t n[4]; float uv[2]; uint8_t c[4]; } Vtx;   /* 32 bytes; n.w = wind weight; c.a = baked occlusion */
static inline v3 V(float x, float y, float z) { v3 r = {x, y, z}; return r; }
static inline v3 vadd(v3 a, v3 b) { return V(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline v3 vsub(v3 a, v3 b) { return V(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline v3 vmul(v3 a, float s) { return V(a.x * s, a.y * s, a.z * s); }
static inline float vdot(v3 a, v3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline v3 vcross(v3 a, v3 b) { return V(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline v3 vnorm(v3 a) { float l = sqrtf(vdot(a, a)); return l > 1e-8f ? vmul(a, 1 / l) : V(0, 1, 0); }
M4 m_ident(void); M4 m_mul(M4 a, M4 b); M4 m_trans(float x, float y, float z); M4 m_scale(float x, float y, float z);
M4 m_rotx(float a); M4 m_roty(float a); M4 m_rotz(float a); M4 m_look(v3 eye, v3 at, v3 up); M4 m_persp(float fovy, float asp, float n, float f); M4 m_ortho(float l, float r, float b, float t, float n, float f);
v3 m_point(const M4 *m, v3 p); v3 m_dir(const M4 *m, v3 p); M4 m_inv_rigid(M4 m);

/* material flags */
#define MF_CUTOUT 1      /* alpha tested foliage, two sided, translucent */
#define MF_PAINT 2       /* car paint: clear coat over a tinted base */
#define MF_GLASS 4       /* blended, mostly reflection */
#define MF_WIND 8
#define MF_EMIT 16
#define MF_NOSHADOW 32
#define MF_BLEND 64      /* soft particles / decals, unlit colour from texture * tint */
#define MF_WORLDUV 128   /* uv from world xz (ground) */
#define MF_METAL 256
#define MF_CLAMP 512
#define MF_TWOSIDED 1024
#define MF_SPLAT 4096    /* ground: normal.w blends towards a second texture */
#define MF_WATER 8192
#define MF_SKIN 2048     /* soft wrap lighting with a warm terminator */
typedef struct { int id; int w, h; } Tex;
typedef struct { Tex albedo, normal; float rough, uvscale; int flags; float tint[3]; float bump; Tex blend, blendn; float uv2; } Mtl;
typedef struct { int vb, ib, nidx, nvtx; float cx, cy, cz, rad, hx, hy, hz; void *gpu; int off; float ps; } Mesh;   /* ps > 0: one packed animation frame at byte off, positions in steps of ps */
typedef struct { int16_t p[3], pad; uint32_t n; } FVtx;   /* 12 bytes; n packed by gpu_packn */
typedef struct { int mtl; int first, count; } Part3;
typedef struct { Mesh mesh; int nparts; struct { char name[24]; Mtl *mtl; int first, count, lfirst, lcount; } part[24]; const Mesh *lo; } Model;      /* lo: lighter copy for the distance, from <name>_lo.mdl */
typedef struct { char name[8]; int first, count; } Clip3;
typedef struct { int nparts, nframes, nclips; struct { char name[24]; Mtl *mtl; int first, count; } part[8]; Clip3 clip[12]; Mesh *fr; } Anim3;
typedef struct { const Mesh *mesh, *mesh2, *lo; int lfirst, lcount; float blend; const Mtl *mtl; int first, count; M4 m; float tint[4]; float x, y, z, rad; int hid; } Item3;      /* hid: a house stands in front of all of it, only its shadow is drawn */
typedef struct { v3 sun, suncol, horizon, ground; v3 sh[9]; Tex tex; float rc, rs, gain; } Sky;   /* rc, rs: turn of the picture about y */
typedef struct {
    int x, y, w, h;               /* pixels, y down */
    v3 eye, at, up; float fovy, znear, zfar;
    v3 focus; float shadow_r;     /* centre and radius of the sharpest shadow cascade */
} View3;
typedef struct { float fog_density, fog_height; float exposure, sat; v3 fogcol; float wind, time, bloom, night; float dust[4], shafts, low[3], clouds, soft; int floor; } Env3;       /* dust: linear colour and amount on paint; shafts: sun rays; low: ground haze density, height, level; soft: how much wider than the bare sun the shadow edges are (0 = 1); floor: 1 = ground all round for at least 50 m, the PS3 then paints no sky under it */
typedef struct { M4 inv; float hl, hw, clear, top; } Occ3; extern Occ3 r_occ[4]; extern int r_nocc;   /* soft contact shade under vehicles, nearest first, cleared by r_begin */
typedef struct { float x, y, z, h; } Body3; extern Body3 r_body[6]; extern int r_nbody;   /* people: feet and height, nearest first; shade at the feet and from the street lamps */
Occ3 *r_occ_add(float d); Body3 *r_body_add(float d);   /* a place in the list for something d metres away, or 0 */
extern Sky r_sky; extern Env3 r_env;
#define MAX_LIGHTS 8
typedef struct { v3 p, c; float r; v3 d; float cone; } Light3;
extern Light3 r_lights[MAX_LIGHTS]; extern int r_nlights;

/* assets */
Tex r_tex(const char *name);                    /* cached; assets/<name>.tex */
Mtl *r_mtl(const char *name);                   /* named table entry, created on demand */
Mtl *r_mtl_def(const char *name, const char *tex, float uvscale, float rough, int flags, float r, float g, float b);
void r_sky_load(const char *name);
void r_sky_light(float gain, v3 sun, v3 ground_albedo);   /* after r_sky_load: sky brightness, sun colour, colour of the light bounced from the ground */
void r_sky_aim(float az);                       /* turn the sky so that the sun stands at this azimuth (from +x towards +z) */
Mtl *r_mtl_ground(const char *name, const char *base, float uv, const char *top, float uv2);
Model *r_model(const char *name);               /* cached; assets/<name>.mdl */
Mesh r_mesh(const Vtx *v, int nv, const uint16_t *idx, int ni);
void r_mesh_update(Mesh *m, const Vtx *v, int nv, const uint16_t *idx, int ni);   /* dynamic: safe once per frame */
void r_mesh_free(Mesh *m);
/* submission: r_begin, any number of r_draw, then r_view for each camera; list is kept until r_begin */
void r_begin(void);
void r_house(float x0, float z0, float x1, float z1, float top);   /* a closed block on the ground that hides what is behind it; top = its height. Once, while the map is built */
void r_house_top(float top);                    /* the last one has a parapet */
void r_draw(const Mesh *m, const Mtl *mt, int first, int count, const M4 *mm, uint32_t tint);
extern float r_lod;                             /* metres (at a 60 degree lens) from which the lighter copies are used */
int r_far(const Item3 *t, const View3 *v);
void r_draw_model(const Model *m, const M4 *mm, uint32_t paint);     /* paint tints MF_PAINT parts */
void r_view(const View3 *v);
Anim3 *r_anim(const char *name);                 /* cached; assets/<name>.anm */
void r_draw_anim(const Anim3 *a, const char *clip, float t, int loop, const M4 *mm, uint32_t tint);   /* t: 0..1 through the clip */
/* small mesh builder */
typedef struct { Vtx *v; uint16_t *i; int nv, ni, cv, ci; } MB;
void mb_init(MB *b, int cv, int ci); void mb_free(MB *b); void mb_reset(MB *b);
int mb_v(MB *b, v3 p, v3 n, float u, float v, uint32_t c, float wind);
void mb_tri(MB *b, int a, int c, int d); void mb_quad(MB *b, v3 a, v3 c, v3 d, v3 e, float u0, float v0, float u1, float v1, uint32_t col);
void mb_box(MB *b, v3 lo, v3 hi, float uvs, uint32_t col);
Mesh mb_mesh(MB *b);

/* back end */
int gpu_init(void *win);
int gpu_tex(int fmt /* 0 DXT1, 1 DXT5, +2 sRGB */, int w, int h, int mips, const uint8_t *data, int size, int clamp);
void gpu_mesh_create(Mesh *m, const Vtx *v, int nv, const uint16_t *i, int ni);
void gpu_mesh_update(Mesh *m, const Vtx *v, int nv, const uint16_t *i, int ni);
void gpu_mesh_free(Mesh *m);
uint32_t gpu_packn(float x, float y, float z);
void gpu_frames(Mesh *fr, int nf, const uint8_t *st /* per vertex: float uv[2], uint8 c[4] */, int nv, const uint16_t *i, int ni, const FVtx *f, float ps);   /* all frames share uv, colour and indices */
void gpu_frame_begin(int w, int h);
void gpu_view(const View3 *v, const Item3 *it, int n);
void gpu_frame_end(const uint32_t *ui, int uw, int uh);   /* composite premultiplied UI, present-ready */
void gpu_read(uint32_t *px);                               /* screenshot, pc only */
const char *plat_asset(const char *file);                  /* full path of an asset */
extern int r_quality;                                      /* 0 low .. 2 high */

void r_shared_mtls(void);       /* common/mtl.c: materials used by the models */
#endif
