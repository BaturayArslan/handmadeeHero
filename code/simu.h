#ifndef _SIMU_H
#define _SIMU_H

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "list.h"

/* #define CONTROLLER_DPAD_UP          0x0001 */
/* #define CONTROLLER_DPAD_DOWN        0x0002 */
/* #define CONTROLLER_DPAD_LEFT        0x0004 */
/* #define CONTROLLER_DPAD_RIGHT       0x0008 */
/* #define CONTROLLER_START            0x0010 */
/* #define CONTROLLER_BACK             0x0020 */
/* #define CONTROLLER_LEFT_THUMB       0x0040 */
/* #define CONTROLLER_RIGHT_THUMB      0x0080 */
#define CONTROLLER_LEFT_SHOULDER 0x1000
#define CONTROLLER_RIGHT_SHOULDER 0x2000
#define CONTROLLER_A 0x3000
#define CONTROLLER_B 0x4000
#define CONTROLLER_X 0x5000
#define CONTROLLER_Y 0x6000

#define CONTROLLER_LEFT_THUMB_DEADZONE 7849
#define CONTROLLER_RIGHT_THUMB_DEADZONE 8689
#define CONTROLLER_TRIGGER_THRESHOLD 30

#if PLATFORM_WINDOWS
#include <Windows.h>
#define Assert(expression)                                                     \
  if (!(expression))                                                           \
    DebugBreak();
#else
#define Assert(expression)                                                     \
  if (!(expression))                                                           \
    *(int *)0 = 2;
#endif

/*
    Things that the game provides to the platform layer.
*/
struct GameBitmap {
  void *memory;
  uint32_t width = 0;
  uint32_t height = 0;
  static const uint32_t bit_per_pixel = 32; // should be multiple of 8.
};

struct GameSoundBuffer {
  unsigned char *samples;
  uint32_t duration;
  uint32_t sampleRate;
};

struct Input {
  union {
    struct {
      uint32_t key;
      uint32_t button;
    } digital;
    struct {
      int16_t LThumbPosX;
      int16_t LThumbPosY;
      int16_t RThumbPosX;
      int16_t RThumbPosY;
    } analog;
  };
  uint8_t isAnalog;
  uint8_t isPressed;
};
DEFINE_LIST(Input, Input)

struct GameState {
  uint32_t offsetX;
  uint32_t offsetY;
};

struct GameMemory {
  uint64_t permanentMemorySize;
  uint64_t transientMemorySize;
  void *permanentMemory;
  void *transientMemory;
  uint8_t isInited;
};

/*
    Things  that platform layer provides to the game.
*/

#ifdef SIMU_DEBUG
struct FileReadResult {
  void *content;
  uint32_t size;
};

FileReadResult DebugPlatformReadEntireFile(const char *fileName);
typedef FileReadResult debug_platform_read_entire_file(const char *fileName);

void DebugPlatformFreeFileMemory(FileReadResult *p_result);
typedef void debug_platform_free_file_memory(FileReadResult *p_result);

bool DebugPlatformWriteFile(const char *fileName, void *buffer, uint32_t size);
typedef bool debug_platform_write_file(const char *fileName, void *buffer,
                                       uint32_t size);

struct PlatformDependencies {
  debug_platform_read_entire_file *DebugPlatformReadEntireFile;
  debug_platform_free_file_memory *DebugPlatformFreeFileMemory;
  debug_platform_write_file *DebugPlatformWriteFile;
};
#endif

/*
    Things that game provides to platform layer.
*/
#define GAME_UPDATE(name)                                                      \
  void name(PlatformDependencies *platformDependencies, GameMemory *gameMemory, \
            InputList *inputQueue, GameBitmap *bitmap,                         \
            GameSoundBuffer *soundBuffer)
typedef GAME_UPDATE(game_update);
GAME_UPDATE(GameUpdateStub) {}



/*
    Things  that internal to game.cpp
*/
void GenerateGraphics(GameBitmap *bitmap, uint32_t offsetX, uint32_t offsetY);
void GenerateSound(GameSoundBuffer *soundBuffer);

#endif
