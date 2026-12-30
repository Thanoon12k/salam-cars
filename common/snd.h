/* Everything is synthesised: engines, effects and an original oud/darbuka score. */
#ifndef SND_H
#define SND_H
enum { SFX_COIN, SFX_FUEL, SFX_CRASH, SFX_THUD, SFX_CLICK, SFX_SELECT, SFX_BACK, SFX_WIN, SFX_LOSE, SFX_HORN, SFX_HORN2, SFX_TRICK, SFX_DOOR, SFX_STEP, SFX_OUCH, SFX_BEEP, SFX_GO, SFX_WARN, SFX_CASH, SFX_JUMP, SFX_SPLASH, SFX_COUNT };
void snd_init(void);
void snd_play(int sfx, float vol, float pan);      /* pan -1..1 */
void snd_engine(int slot, float rpm, float load, float vol, int kind);  /* rpm 0..1; slots 0..7; kind: ENG_*; vol 0: it coughs and dies, below 0: silent at once (pause) */
enum { ENG_CAR, ENG_TRIKE, ENG_PICKUP, ENG_BIKE, ENG_TRACTOR, ENG_ELECTRIC, ENG_V8, ENG_SPORT, ENG_SALOON, ENG_BUGGY, ENG_BUS };
void snd_engine_start(int slot);                   /* the starter turns, then it catches */
void snd_pan(int slot, float pan);                 /* -1..1 */
void snd_ambience(float traffic, float birds, float market);
void snd_skid(int slot, float vol);
void snd_siren(float vol);
void snd_wind(float vol);
void snd_music(int track);                         /* -1 off */
void snd_music_list(int mask);                     /* go on from the track that plays through these, one full round each; snd_music ends it */
extern float snd_vol_music, snd_vol_sfx;
void snd_mix(float *lr, int n);
#define TRACKS 5
extern const char *snd_track_name[TRACKS];
#endif
