#ifndef DFD2_PLANET_H
#define DFD2_PLANET_H
#include <stdint.h>
#include "engine.h"
void planet_init(void);                                   /* computes the ground: once, about 0.1 s */
void planet_move(float seconds);                          /* the picture's clock */
void planet_note(int voice, int note, int accent, int k); /* a note sounded; k = its step since the start */
void planet_draw(uint16_t *fb, int w, int h, int big, int height, const pat2 *patterns, const float *params);
#endif
