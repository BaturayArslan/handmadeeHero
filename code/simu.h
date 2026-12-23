#ifndef _SIMU_H
#define _SIMU_H

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "list.h"
#include "utils.h"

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

#define SPACE_KEY 0x20

enum MouseModifiers : uint8_t {
  MOUSE_MODIFIER_NONE = 0,
  MOUSE_MODIFIER_LBUTTON = (1 << 0),
  MOUSE_MODIFIER_RBUTTON = (1 << 1),
  MOUSE_MODIFIER_MBUTTON = (1 << 2),
  MOUSE_MODIFIER_CONTROL = (1 << 3),
  MOUSE_MODIFIER_SHIFT = (1 << 4),
};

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

struct MouseInput {};

struct KeyboardInput {};

struct ControllerInput {};

enum InputTypes {
  INPUT_TYPE_NONE = 0,
  INPUT_TYPE_KEYBOARD,
  INPUT_TYPE_MOUSE,
  INPUT_TYPE_CONTROLLER,
};

struct Input {
  MouseInput mouse;
  KeyboardInput keyboard;
  ControllerInput controller;
  InputTypes inputType;
};

struct InputOld {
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

  uint32_t playerX;
  uint32_t playerY;
  float jumpTimer;
};

struct GameMemory {
  uint64_t permanentMemorySize;
  uint64_t transientMemorySize;
  void *permanentMemory;
  void *transientMemory;
  uint8_t isInited;
};

struct ThreadContext {
  int placeHolder;
};

/*
    Things  that platform layer provides to the game.
*/

#ifdef SIMU_DEBUG
struct FileReadResult {
  void *content;
  uint32_t size;
};

FileReadResult DebugPlatformReadEntireFile(const char *fileName,
                                           ThreadContext *thread);
typedef FileReadResult debug_platform_read_entire_file(const char *fileName,
                                                       ThreadContext *thread);

void DebugPlatformFreeFileMemory(FileReadResult *p_result,
                                 ThreadContext *thread);
typedef void debug_platform_free_file_memory(FileReadResult *p_result,
                                             ThreadContext *thread);

bool DebugPlatformWriteFile(const char *fileName, void *buffer, uint32_t size,
                            ThreadContext *thread);
typedef bool debug_platform_write_file(const char *fileName, void *buffer,
                                       uint32_t size, ThreadContext *thread);

struct PlatformDependencies {
  debug_platform_read_entire_file *DebugPlatformReadEntireFile;
  debug_platform_free_file_memory *DebugPlatformFreeFileMemory;
  debug_platform_write_file *DebugPlatformWriteFile;
};
#endif

/*
    Things that game provides to platform layer.
*/

// Warning(Baturay):: Don't use something causes InputList to trigger
// malloc/free. It would
//  crash because of the hotreload feature and -MT flag. -MT will cause .exe and
//  .dll to have different copy/state of CRT so that free/malloc would lead to
//  crash.
#define GAME_UPDATE(name)                                                      \
  void name(PlatformDependencies *platformDependencies,                        \
            GameMemory *gameMemory, InputList *inputQueue, GameBitmap *bitmap, \
            GameSoundBuffer *soundBuffer, ThreadContext *thread)
typedef GAME_UPDATE(game_update);
GAME_UPDATE(GameUpdateStub) {}

/*
    Things  that internal to game.cpp
*/
void GenerateGraphics(GameBitmap *bitmap, GameState *gameState);
void GenerateSound(GameSoundBuffer *soundBuffer);

#endif
