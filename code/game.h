#ifndef _GAME_H
#define _GAME_H

#include <stdint.h>

struct GameBitmap {
  void *memory;
  uint32_t width = 0;
  uint32_t height = 0;
  static const uint32_t bit_per_pixel = 32; // should be multiple of 8.
};

void GameUpdateAndRender(GameBitmap *bitmap, uint32_t offsetX, uint32_t offsetY);


#endif
