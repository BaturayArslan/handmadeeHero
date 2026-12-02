#include <stdint.h>

#include "game.h"

void GameUpdateAndRender(GameBitmap *bitmap, uint32_t offsetX, uint32_t offsetY) {
  if (!bitmap->memory) {
    return;
  }

  const uint32_t BYTE_PER_PIXEL = bitmap->bit_per_pixel / 8;
  static_assert(BYTE_PER_PIXEL == 4,
                "This loop assumes every pixel is 32bit(4byte) long.");

  for (int y = 0; y < bitmap->height; y++) {
    uint32_t *p_rowBegin = (uint32_t *)bitmap->memory;
    p_rowBegin += y * bitmap->width;

    for (int x = 0; x < bitmap->width; x++) {
      // 0x xxrrggbb
      *(p_rowBegin + x) = ((uint32_t)0 | (uint8_t)(x + offsetX)) |
                          ((uint8_t)(y + offsetY) << 8) | ((uint8_t)0 << 8);
    }
  }
}
