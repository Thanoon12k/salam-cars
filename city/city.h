/* "Wlid al-Mahalla": an original small open city, Umm al-Nakheel. World: x east, y up, z south, metres. */
#ifndef CITY_H
#define CITY_H
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include "../common/r3d.h"
#include "../common/gfx.h"
#include "../common/snd.h"
#define PI 3.14159265f
#define BP 64.f            /* block pitch */
#define NC 11
#define NR 9
#define CW (NC * BP)
#define CD (NR * BP)
#define RIVER 5            /* column taken by the river */
#define WATER_Y (-3.2f)
#define WALKW 2.5f         /* pavement */
#define CLAMP(x, a, b) ((x) < (a) ? (a) : (x) > (b) ? (b) : (x))
static inline uint32_t hash2(int a, int b) { uint32_t h = (uint32_t)a * 374761393u + (uint32_t)b * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
static inline float hf(int a, int b) { return (hash2(a, b) & 0xFFFF) / 65535.f; }
static inline float s01(float x) { return x <= 0 ? 0 : x >= 1 ? 1 : x * x * (3 - 2 * x); }
static inline float wrapa(float a) { return remainderf(a, 2 * PI); }
static inline float frnd(void) { return rand() / (float)RAND_MAX; }
/* ---- map ---- */
enum { SF_ASPHALT, SF_PAVE, SF_DIRT, SF_GRASS, SF_WATER, SF_WOOD };
typedef struct { float x0, z0, x1, z1, y0, y1; } Box;
typedef struct { const char *model; float x, y, z, ry, s; float far; uint32_t tint; } Inst;      /* far: draw distance */
typedef struct { const char *id, *name; float x, z, ry; } Place;                /* named spots used by the jobs */
extern const char city_map[NR][NC + 1];
void map_init(void);
float hwv(int c, int r), hwh(int r, int c);            /* half width of a road piece, 0: no road */
float ground(float x, float z, int *surf);
v3 ground_n(float x, float z);
int boxes_near(float x, float z, float rad, const Box **out, int max);
typedef struct { float x, z, ux, uz, half, face; } Shelf;      /* where a customer stands before an open shop: middle, direction along it, room to each side */
extern Shelf shelf[]; extern int nshelf;
float cam_clear(v3 a, v3 b);                            /* 0..1 along a-b until a wall */
void map_draw(v3 eye, float far, float night, float t);
const Place *place(const char *id); extern const Place places[]; extern const int nplaces;
v3 walk_corner(int c, int r, int k);                    /* pavement corner k = 0..3 (NW NE SE SW) of a block */
void nearest_road(float x, float z, float *rx, float *rz, float *ry);
int route(float x, float z, float tx, float tz, float *pts, int max);      /* way over the street crossings; returns the number of points */
int nearest_lamps(v3 p, v3 *out, int max);
/* ---- vehicles ---- */
typedef struct {
    const char *name, *model, *wr, *wf; float mr, mf; float x0, x1, r, tw;       /* axles (rear, front), wheel radius, half track */
    float M, h, L, W, H; float power, vmax, mu, drvF; int eng; int kind; float seat[4]; uint32_t paint; float sag, damp, lean;    /* kind 0 car, 1 trike, 2 two wheels, 3 tractor; seat x y z scale */
} VDef;
enum { V_SALAM, V_AHMAD, V_WANIT, V_SEDAN, V_SUV, V_MINIBUS, V_EV, V_MUSCLE, V_COUPE, V_SUPER, V_COMPACT, V_TRUCK, V_STUTA, V_MOTO, V_TRACTOR, V_TAXI, V_POLICE, NVD };
extern const VDef vdef[NVD];
typedef struct Veh {
    int on, def, mode;                /* mode 0 parked/player physics, 1 traffic on rails */
    uint32_t paint; v3 p, v, w, X, Y, Z; float ws[4], wa[4], cx_[4], N[4], slip[4], st, rpm, shift; int g;
    float gas, brk, steer; int hb; float speed; int drv[2];      /* player number + 1, or 0; [0] driver [1] passenger */
    int npc;                            /* driver when nobody plays: 0 none, 1.. people index */
    int cc, cr, dir, ndir, own; float s, sh; int leg; float tv, wait, away;     /* traffic: node, direction, distance, leg 0 road 1 turn */
    float hit, dmg, lean, horn, siren; int keep; int job;
} Veh;
#define MAXV 34
extern Veh veh[MAXV]; void veh_place(Veh *v, float x, float z, float ry); void veh_to_road(Veh *v); Veh *veh_new(int def, float x, float z, float ry, uint32_t paint); void veh_tick(float dt); void veh_draw(const Veh *v, v3 eye, float night); float veh_fwd(const Veh *v); void traffic_tick(float dt); uint32_t traffic_paint(int k);
int box_push(float *x, float *z, float r, float y);      /* keep a walker out of walls */
/* ---- people ---- */
typedef struct { float x, y, z, ry, v, ph, vy; int car; int seat; int who; float act, cool, hurt; const char *clip; float camyaw, campit, look; v3 eye, at; int money0; float say; const char *msg; int coins; } Hero;
extern Hero hero[2]; extern int nplay;
typedef struct { int on, kind, c, r, k, dir; float x, y, z, ry, v, ph, down, talk, flee, phase, rest, face, turn, best, late; const char *say; int cross, chat, mate, stepping, side; } Ped;      /* chat: 1 speaks, 2 listens; mate: who with */
#define MAXP 34
extern Ped ped[MAXP]; void ped_tick(float dt); void ped_draw(v3 eye); void hero_tick(int i, float dt); void hero_draw(int i);
void focus_point(int i, float *x, float *z, float *vx, float *vz);
/* ---- jobs, police ---- */
void jobs_init(void); void jobs_tick(float dt); void jobs_draw(void); int job_near(int i); void job_start(int j, int who); void job_cancel(void); void job_hud(int who, float oy); void job_retry(void); int job_can_retry(void); int job_need(int j); int job_lvl(int j); int job_load(const Veh *v); int job_next(int i); int job_aim(int i, float *x, float *z); int car_need(int def); int car_price(int def); extern int car_own, retry_j; extern float retry_t; extern unsigned char job_wins[16];
extern int job_on, job_done_mask, jobs_count; extern float job_time; extern int money; extern float wanted; const char *job_name(int j); const char *job_brief(int j); int job_target(float *x, float *z); int job_marker(int j, float *x, float *z); int job_pay(int j); const char *cash(int v); void offence(float k, int who);
void toast(const char *fmt, ...); void saybubble(const char *who, const char *s);
extern float day_t, city_time; float night_amount(void); extern const char *pname[2]; extern const uint32_t pcol[2];
#endif
