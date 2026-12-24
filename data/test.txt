#include "simu.h"

extern "C" GAME_UPDATE(GameUpdate) {
  GameState *gameState = (GameState *)gameMemory->permanentMemory;
#if SIMU_DEBUG
  Assert(sizeof(GameState) <= gameMemory->permanentMemorySize)
#endif

      if (!gameMemory->isInited) {
    const char *fileName = __FILE__;
    FileReadResult fileReadResult =
        platformDependencies->DebugPlatformReadEntireFile(fileName, thread);
    platformDependencies->DebugPlatformWriteFile(
        "C:/Users/batur/AppData/Roaming/handmadeHero/data/test.txt",
        fileReadResult.content, fileReadResult.size, thread);
    platformDependencies->DebugPlatformFreeFileMemory(&fileReadResult, thread);
    gameMemory->isInited = true;
  }

  Input input = {};
  ReverseInputList(inputQueue);
  while (PopInputList(inputQueue, &input)) {
    if (input.inputType == INPUT_TYPE_KEYBOARD) {
      KeyboardInput kInput = input.type.keyboard;
      uint32_t key = kInput.key;
      uint8_t isDown = kInput.isDown;

      if (key == 'W') {
        gameState->moveUp = isDown;
      }
      if (key == 'S') {
        gameState->moveDown = isDown;
      }
      if (key == 'A') {
        gameState->moveLeft = isDown;
      }
      if (key == 'D') {
        gameState->moveRight = isDown;
      }

      if (key == KEYBOARD_SPACE_KEY && isDown) {
        gameState->jumpTimer = 2.0f * PI;
      }

    } else if (input.inputType == INPUT_TYPE_MOUSE) {
      MouseInput mInput = input.type.mouse;
      RenderPlayer(bitmap, mInput.mouseX, mInput.mouseY);

    } else if (input.inputType == INPUT_TYPE_CONTROLLER) {
      ControllerInput cInput = input.type.controller;

      if (cInput.LThumbPosX > CONTROLLER_LEFT_THUMB_DEADZONE) {
        gameState->offsetX++;
      } else if (cInput.LThumbPosX < -CONTROLLER_LEFT_THUMB_DEADZONE) {
        gameState->offsetX--;
      }

      if (cInput.LThumbPosY > CONTROLLER_LEFT_THUMB_DEADZONE) {
        gameState->offsetY--;
      } else if (cInput.LThumbPosY < -CONTROLLER_LEFT_THUMB_DEADZONE) {
        gameState->offsetY++;
      }
    }
  }

  if (gameState->moveUp) {
    gameState->playerY -= 4;
  }
  if (gameState->moveDown) {
    gameState->playerY += 4;
  }
  if (gameState->moveLeft) {
    gameState->playerX -= 4;
  }
  if (gameState->moveRight) {
    gameState->playerX += 4;
  }
  
  if (gameState->jumpTimer > 0.0f) {
    gameState->playerY += (uint32_t)(10.0f * sinf(gameState->jumpTimer));
    gameState->jumpTimer -= 0.60f;
  }

  GenerateGraphics(bitmap, gameState);
  // GenerateSound(soundBuffer);
  if (input.inputType == INPUT_TYPE_MOUSE) {
    MouseInput mInput = input.type.mouse;
    if ((mInput.modifiers & MOUSE_MODIFIER_LBUTTON)) {
      gameState->playerX = mInput.mouseX;
      gameState->playerY = mInput.mouseY;
    }
  }
}

void RenderBackGroundGradient(GameBitmap *bitmap, uint32_t offsetX,
                              uint32_t offsetY) {
  if (!bitmap->memory) {
    return;
  }

  const uint32_t BYTE_PER_PIXEL = bitmap->bit_per_pixel / 8;
  static_assert(BYTE_PER_PIXEL == 4,
                "This loop assumes every pixel is 32bit(4byte) long.");

  for (unsigned int y = 0; y < bitmap->height; y++) {
    uint32_t *p_rowBegin = (uint32_t *)bitmap->memory;
    p_rowBegin += y * bitmap->width;

    for (unsigned int x = 0; x < bitmap->width; x++) {
      // 0x xxrrggbb
      *(p_rowBegin + x) = ((uint32_t)0 | (uint8_t)(x + offsetX)) |
                          ((uint8_t)(y + offsetY) << 8) | ((uint8_t)0 << 16);
    }
  }
}

void RenderPlayer(GameBitmap *bitmap, uint32_t playerX, uint32_t playerY) {
  uint32_t *memoryStart = (uint32_t *)bitmap->memory;
  uint32_t *memoryEnd =
      (uint32_t *)bitmap->memory + (bitmap->width * bitmap->height);

  for (uint32_t y = playerY; y < playerY + 10; y++) {
    uint32_t *p_rowBegin = (uint32_t *)bitmap->memory + (bitmap->width * y);
    for (uint32_t x = playerX; x < playerX + 10; x++) {
      uint32_t color = 0xFFFFFFFF;
      uint32_t *writePos = p_rowBegin + x;
      if (writePos < memoryStart || writePos > memoryEnd) {
        continue;
      }
      *writePos = color;
    }
  }
}

void GenerateGraphics(GameBitmap *bitmap, GameState *gameState) {
  RenderBackGroundGradient(bitmap, gameState->offsetX, gameState->offsetY);
  RenderPlayer(bitmap, gameState->playerX, gameState->playerY);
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
