/* Everything is synthesised: engines, effects and an original oud/darbuka score. */
#ifndef SND_H
#define SND_H
enum { SFX_COIN, SFX_FUEL, SFX_CRASH, SFX_THUD, SFX_CLICK, SFX_SELECT, SFX_BACK, SFX_WIN, SFX_LOSE, SFX_HORN, SFX_HORN2, SFX_TRICK, SFX_DOOR, SFX_STEP, SFX_OUCH, SFX_BEEP, SFX_GO, SFX_WARN, SFX_CASH, SFX_JUMP, SFX_SPLASH, SFX_COUNT };
void snd_init(void);
void snd_play(int sfx, float vol, float pan);      /* pan -1..1 */
void snd_engine(int slot, float rpm, float load, float vol, int kind);  /* rpm 0..1; slots 0..3; kind: 0 car 1 trike 2 diesel */
void snd_skid(int slot, float vol);
void snd_siren(float vol);
void snd_wind(float vol);
void snd_music(int track);                         /* -1 off */
extern float snd_vol_music, snd_vol_sfx;
void snd_mix(float *lr, int n);
#define TRACKS 5
extern const char *snd_track_name[TRACKS];
#endif
