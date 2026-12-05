#include <stdint.h>

#include "game.h"

void GameUpdate(InputList *inputQueue, GameBitmap *bitmap,
                GameSoundBuffer *soundBuffer) {

  static uint32_t offsetX = 0;
  static uint32_t offsetY = 0;
  
  Input input = {};
  ReverseInputList(inputQueue);
  while(PopInputList(inputQueue, &input)){
    if (!input.isAnalog && input.isPressed) {
      if (input.digital.key == 'A') {
        offsetX += 10;
      }
      if (input.digital.key == 'S') {
        offsetY -= 10;
      }
      if (input.digital.key == 'D') {
        offsetX -= 10;
      }
      if (input.digital.key == 'Q') {
      }
      if (input.digital.key == 'W') {
        offsetY += 10;
      }

      if (input.isAnalog) {
        if (input.analog.LThumbPosX > CONTROLLER_LEFT_THUMB_DEADZONE) {
          offsetX++;
        } else if (input.analog.LThumbPosX < -CONTROLLER_LEFT_THUMB_DEADZONE) {
          offsetX--;
        }

        if (input.analog.LThumbPosY > CONTROLLER_LEFT_THUMB_DEADZONE) {
          offsetY--;
        } else if (input.analog.LThumbPosY < -CONTROLLER_LEFT_THUMB_DEADZONE) {
          offsetY++;
        }
      }
    }
  }
  GenerateGraphics(bitmap, offsetX, offsetY);
  GenerateSound(soundBuffer);
}

void GenerateGraphics(GameBitmap *bitmap, uint32_t offsetX, uint32_t offsetY) {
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

void GenerateSound(GameSoundBuffer *soundBuffer) {
  int16_t *samples = (int16_t *)soundBuffer->samples;
  uint32_t frames = soundBuffer->sampleRate * soundBuffer->duration;

  for (uint32_t i = 0; i < frames; ++i) {
    int16_t v = ((i / 48) % 2) ? 8000 : -8000; // ~500 Hz
    samples[2 * i + 0] = v;
    samples[2 * i + 1] = v;
  }
}
