/* Software 2D: anti-aliased polygons and SDF text on a 1280x720 virtual canvas. */
#ifndef GFX_H
#define GFX_H
#include "plat.h"
#define RGB(r,g,b) (0xFF000000u | ((uint32_t)(r) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(b))
#define ALPHA(c,a) (((c) & 0xFFFFFFu) | ((uint32_t)(a) << 24))
enum { A_LEFT, A_CENTER, A_RIGHT };
extern float g_s, g_ox, g_oy;               /* virtual -> pixel */
void g_begin(void);                          /* full canvas, 1280x720 virtual */
void g_viewport(float x, float y, float w, float h);   /* clip only (virtual coords) */
void g_viewport_px(int *x0, int *y0, int *x1, int *y1);
void g_poly(const float *xy, int n, uint32_t c);
void g_poly_grad(const float *xy, int n, float y0, uint32_t c0, float y1, uint32_t c1);
void g_rect(float x, float y, float w, float h, uint32_t c);
void g_vgrad(float x, float y, float w, float h, uint32_t c0, uint32_t c1);
void g_rrect(float x, float y, float w, float h, float r, uint32_t c);
void g_circle(float x, float y, float r, uint32_t c);
void g_ellipse(float x, float y, float rx, float ry, float rot, uint32_t c);
void g_ring(float x, float y, float r, float w, uint32_t c);
void g_arc(float x, float y, float r, float w, float a0, float a1, uint32_t c);
void g_line(float x0, float y0, float x1, float y1, float w, uint32_t c);
void g_tri(float x0, float y0, float x1, float y1, float x2, float y2, uint32_t c);
uint32_t g_mix(uint32_t a, uint32_t b, float t);
/* text: utf-8, y is the visual middle of the line. \x01..\x10 are button icons (1 + B_*) */
float g_textw(const char *s, float size);
void g_text(float x, float y, float size, uint32_t c, int align, const char *s);
void g_texto(float x, float y, float size, uint32_t c, uint32_t outline, int align, const char *s);
void g_textf(float x, float y, float size, uint32_t c, int align, const char *fmt, ...);
int  g_text_wrap(float x, float y, float size, float maxw, uint32_t c, int align, const char *s);
extern int g_btn_player;
void g_button(float x, float y, float size, int b);
/* pictures: ARGB assets (IMG1), drawn smoothly scaled; r > 0 rounds the corners */
typedef struct { int w, h; uint32_t *px; } Img;
Img *g_img(const char *name);
void g_image(const Img *m, float x, float y, float w, float h, float r, int alpha);
void g_clear(float x, float y, float w, float h);      /* hole in the overlay */
/* rasterise a string to an 8-bit mask (used for 3D signs) */
void g_text_mask(uint8_t *dst, int w, int h, const char *s);
#endif
