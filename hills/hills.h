#ifndef HILLS_H
#define HILLS_H
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "../common/gfx.h"
#include "../common/snd.h"
#define NCARS 6
#define NSTAGES 5
#define NUPG 4
#define MAXLVL 8
#define STEP .5f
#define NH 16384
#define PI 3.14159265f
typedef struct { float x, y, a, vx, vy, w, im, ii; } Body;
typedef struct {
    const char *name, *desc; int price;
    float mass, wm, wx[2], wy, r[2], drive[2];     /* wheel mounts (local), radii, torque split */
    float torque, topw, k, c, grip, fuel, headx, heady; int engine;
    int nh; float hull[16];
} CarDef;
typedef struct {
    const char *name, *desc; int price; float grav, grip; int music;
    uint32_t sky0, sky1, far0, far1, mid, top, top2, soil0, soil1, soil2;
} Stage;
extern const CarDef cars[NCARS]; extern const Stage stages[NSTAGES]; extern const char *upg_name[NUPG];
enum { MODE_SOLO, MODE_TOGETHER, MODE_RACE };
enum { DEAD_NONE, DEAD_HEAD, DEAD_FUEL };
typedef struct {
    int car, who;                       /* who: 0 Salam, 1 Ahmad */
    Body b, w[2]; float ground[2]; int chassis_ground;
    float susp[2];                      /* current spring extension, for drawing */
    float headoff, headv, headoy, headvy; /* bobbing driver */
    float gas, brk, fuel, fuelmax, torque, topw, k, c, grip;
    int dead; float deadt, stuckt, tipt; float dist, maxd; int coins, bonus;
    float airt, rot, lasta; int flips; int airborne;
    float finish; int finished, place; float invul; float rpm; float respawnt; int fuelwarn;
    float camx, camy, camz;
    char msg[96]; float msgt; int msgv;
} Player;
typedef struct { float x, y; int kind, val; unsigned char taken; } Item;   /* kind 0 coin 1 fuel */
typedef struct { float x, y, vx, vy, t, life, r; uint32_t c; int kind; } Part;
#define MAXI 4096
#define MAXP 200
extern float H[NH]; extern Item items[MAXI]; extern int nitems; extern Part parts[MAXP];
extern Player P[2]; extern int nplayers, mode, stage; extern float race_len, game_time, countdown;
extern int upg[NCARS][NUPG];
void sim_start(int stage, int mode, int nplayers);
void sim_tick(void);
float terrain(float x);
int  sim_over(void);
void part_add(float x, float y, float vx, float vy, float life, float r, uint32_t c, int kind);
float rnd(void);
uint32_t hash2(int a, int b);
/* draw.c */
typedef struct { float x, y, z, cx, cy, vx, vy, vw, vh; } View;   /* centre world, zoom px/m, centre screen, viewport */
void draw_world(const View *v, int focus);
void draw_car(const View *v, const Player *p, int ghost);
void draw_car_preview(int car, int who, float x, float y, float zoom, float t);
void draw_portrait(int who, float x, float y, float s, int mood);
void draw_stage_thumb(int st, float x, float y, float w, float h, float t);
#endif
