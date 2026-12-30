/* Thin platform layer. Games implement game_*; platform/pc.c and platform/ps3.c implement plat_*. */
#ifndef PLAT_H
#define PLAT_H
#include <stdint.h>
typedef uint32_t u32_t;
enum { B_X, B_O, B_SQ, B_TR, B_L1, B_R1, B_L2, B_R2, B_START, B_SELECT, B_L3, B_R3, B_UP, B_DOWN, B_LEFT, B_RIGHT, B_COUNT };
#define BIT(b) (1u << (b))
typedef struct {
    uint32_t held, pressed;     /* pressed: edges, valid for exactly one tick */
    float lx, ly, rx, ry;       /* sticks, -1..1, y down */
    float gas, brake;           /* analog triggers / dedicated keys */
    int connected;
    float rumble;               /* written by the game, 0..1 */
} Pad;
extern Pad pads[2];
extern int plat_stop;           /* one tick long: a pad went away, the console's own menu opened or the window lost the focus; a running game goes to its pause screen */
extern int two_players;         /* set by the game: how to split the keyboard */

/* provided by the game */
extern const char *game_title, *game_id;
void game_init(void);
void game_tick(void);           /* fixed 60 Hz */
void game_draw(void);           /* r_view() calls, then the overlay into fb */
void game_loading(void);        /* overlay only, shown while game_init runs */
void game_audio(float *lr, int frames);  /* interleaved stereo, 48 kHz, called from the audio thread */
int  game_wants_quit(void);

/* provided by the platform */
extern uint32_t *fb; extern int fb_w, fb_h, fb_stride;   /* overlay (HUD, menus): premultiplied ARGB8888, cleared every frame */
extern int r_w, r_h;                                     /* size of the 3D picture in pixels */
const char *plat_button_label(int player, int b);        /* NULL => draw the pad symbol */
void plat_set_render_height(int h);                       /* applied on the next frame */
int  plat_save(const char *text);
int  plat_load(char *buf, int cap);
double plat_time(void);
int  plat_is_console(void);
#endif
