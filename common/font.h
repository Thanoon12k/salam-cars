#ifndef FONT_H
#define FONT_H
typedef struct { int cp; unsigned char form; short x, y, w, h, ox, oy; float adv; } FontGlyph;
extern const int font_em, font_spread, font_aw, font_ah, font_n;
extern const FontGlyph font_glyphs[];
extern const unsigned char font_atlas[];
#endif
