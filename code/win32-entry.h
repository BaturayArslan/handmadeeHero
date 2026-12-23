#ifndef _WIN32_ENTRY_H
#define _WIN32_ENTRY_H

#include <stdint.h>
#include <stdio.h>
#include <windows.h>
#include <windowsx.h>
#include <xaudio2.h>
#include <xinput.h>


struct Win32Bitmap {
  BITMAPINFO info;
  void *memory;
  uint32_t width = 0;
  uint32_t height = 0;
  static const uint32_t bit_per_pixel = 32; // should be multiple of 8.
};

struct Dimensions {
  uint32_t width;
  uint32_t height;
};

struct PlatformLayerState{
  bool isInputRecording;
  bool isInputPlaying;
  HANDLE handle;
};

#define internal static
#define global_variable static
#define local_persist static
#define XAudio2Create XAudio2Create_
#define KiloByte(value) ((value) * 1024LL)
#define MegaByte(value) (KiloByte((value)) * 1024)
#define GigaByte(value) (MegaByte((value)) * 1024)
#define TeraByte(value) (GigaByte((value)) * 1024)

typedef DWORD WINAPI x_input_get_state(DWORD dwUserIndex, XINPUT_STATE *pState);
typedef DWORD WINAPI x_input_set_state(DWORD dwUserIndex,
                                       XINPUT_VIBRATION *pVibration);
typedef HRESULT x_audio2_create(IXAudio2 **ppXAudio2, UINT32 Flags,
                                XAUDIO2_PROCESSOR XAudio2Processor);





#endif
