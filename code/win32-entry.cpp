#include "win32-entry.h"
#include "simu.h"

global_variable Win32Bitmap g_bitmap = {};
global_variable bool g_running = false;

global_variable x_input_get_state *XInputGetState_;
global_variable x_input_set_state *XInputSetState_;
global_variable x_audio2_create *XAudio2Create_;
global_variable const uint32_t g_AUDIO_SAMPLE_RATE = 48000;
global_variable const uint32_t g_AUDIO_CHANNEL = 2;
global_variable const uint32_t g_AUDIO_BIT_PER_SAMPLE = 16;
global_variable const uint32_t g_AUDIO_LENGTH = 2; // in seconds.
global_variable const uint32_t g_AUDIO_DATA_SIZEBY =
    g_AUDIO_SAMPLE_RATE * g_AUDIO_CHANNEL * g_AUDIO_BIT_PER_SAMPLE *
    g_AUDIO_LENGTH / 8;
global_variable BYTE gp_AudioData[g_AUDIO_DATA_SIZEBY] = {};
global_variable int64_t g_queryPerformanceFreq;
global_variable uint32_t g_targetFPS = 60;
global_variable const char *g_recordFileName = "input-record.simu";
global_variable const char *g_gameStateFileName = "game-state-record.simu";

struct GameCode {
  HMODULE hModule;
  game_update *GameUpdate;
  bool isValid;
  FILETIME lastWriteTime;
};

internal FILETIME Win32GetFileWriteTime(const char *fileName) {
  WIN32_FILE_ATTRIBUTE_DATA data = {};
  GetFileAttributesExA(fileName, GetFileExInfoStandard, &data);
  return data.ftLastWriteTime;
}

internal GameCode Win32LoadGameCode(const char *fileName) {
  GameCode gameCode = {};
  gameCode.lastWriteTime = Win32GetFileWriteTime(fileName);

  const char *gameDllTmpPath =
      "C:/Users/batur/AppData/Roaming/handmadeHero/build/simu_tmp.dll";
  CopyFile(fileName, gameDllTmpPath, 0);

  HMODULE hModule = LoadLibrary("simu_tmp.dll");
  if (hModule) {
    gameCode.GameUpdate = (game_update *)GetProcAddress(hModule, "GameUpdate");
    gameCode.hModule = hModule;
    gameCode.isValid = true;
  }

  if (!gameCode.GameUpdate) {
    gameCode.GameUpdate = GameUpdateStub;
  }

  return gameCode;
}

internal bool Win32UnLoadCode(GameCode *gameCode) {
  if (gameCode->isValid) {
    return FreeLibrary(gameCode->hModule);
  }
  return false;
}

internal void Win32LoadXInput() {
  HMODULE hModule = LoadLibrary("xinput1_3.dll");
  if (hModule) {
    XInputGetState_ =
        (x_input_get_state *)GetProcAddress(hModule, "XInputGetState");
    XInputSetState_ =
        (x_input_set_state *)GetProcAddress(hModule, "XInputSetState");
  }
}

internal DWORD WINAPI Win32XInputGetState(DWORD dwUserIndex,
                                          XINPUT_STATE *pState) WIN_NOEXCEPT {
  if (XInputGetState_) {
    return XInputGetState_(dwUserIndex, pState);
  }

  return ERROR_DEVICE_NOT_CONNECTED;
}

internal DWORD WINAPI Win32XInputSetState(
    DWORD dwUserIndex, XINPUT_VIBRATION *pVibration) WIN_NOEXCEPT {
  if (XInputSetState_) {
    return XInputSetState_(dwUserIndex, pVibration);
  }
  return 0;
}

internal void PrintDebugString(const char *message, int errorCode) {
  char buffer[256];
  snprintf(buffer, sizeof(buffer), " with error code: %d\n", errorCode);
  OutputDebugString(message);
  OutputDebugString(buffer);
}

internal void Win32LoadXAudio2(void) {
  HMODULE hModule = LoadLibrary("xaudio2_9redist.dll");
  XAudio2Create_ = (x_audio2_create *)GetProcAddress(hModule, "XAudio2Create");
}

internal void Win32InitXAudio2(void) {
  Win32LoadXAudio2();
  // TODO(baturay):: if COINIT_MULTITHREADED or  COINIT_APARTMENTTHREADED make
  // more sense for my situation.
  HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
  if (SUCCEEDED(hr)) {
    IXAudio2 *xaudio2;

    if (S_OK == XAudio2Create(&xaudio2, 0, XAUDIO2_DEFAULT_PROCESSOR)) {
      // IXAUDIO2 CREATED SUCCESFULLY
      IXAudio2MasteringVoice *p_masterVoice;
      hr = xaudio2->CreateMasteringVoice(&p_masterVoice, g_AUDIO_CHANNEL,
                                         g_AUDIO_SAMPLE_RATE);
      if (S_OK == hr) {
        // masterVoice created.
        XAUDIO2_BUFFER xBuffer = {};
        xBuffer.Flags = 0;
        xBuffer.AudioBytes = g_AUDIO_DATA_SIZEBY;
        xBuffer.pAudioData = gp_AudioData;
        xBuffer.PlayBegin = 0;
        xBuffer.PlayLength = 0;
        xBuffer.LoopBegin = 0;
        xBuffer.LoopLength = 0;
        xBuffer.LoopCount = XAUDIO2_LOOP_INFINITE;

        WAVEFORMATEX waveFormat = {};
        waveFormat.wFormatTag = WAVE_FORMAT_PCM;
        waveFormat.nChannels = g_AUDIO_CHANNEL;
        waveFormat.nSamplesPerSec = g_AUDIO_SAMPLE_RATE;
        waveFormat.nAvgBytesPerSec = g_AUDIO_DATA_SIZEBY / g_AUDIO_LENGTH;
        // TODO(baturay):: I don't know the logic behind this ? I'm doing like
        // this because  documentation say so.
        waveFormat.nBlockAlign = (g_AUDIO_CHANNEL * g_AUDIO_BIT_PER_SAMPLE) / 8;
        waveFormat.wBitsPerSample = g_AUDIO_BIT_PER_SAMPLE;
        waveFormat.cbSize = 0;

        IXAudio2SourceVoice *p_sourceVoice;
        hr = xaudio2->CreateSourceVoice(&p_sourceVoice,
                                        (WAVEFORMATEX *)&waveFormat);
        if (S_OK == hr) {
          // SOURCE VOICE CREATED.
          p_sourceVoice->SubmitSourceBuffer(&xBuffer);
          p_sourceVoice->Start(0);

          PrintDebugString("Everything created successfully", 0);
        } else {
          PrintDebugString("source voice creation failed", hr);
        }

      } else {
        // Logger (Master voice creation failed)
        PrintDebugString("Master voice creation failed", hr);
      }
    } else {
      // Logger (xudio creation failed)
      PrintDebugString("XAudio2 creation failed", hr);
    }

  } else {
    // Logger (COM init failed.)
    PrintDebugString("Com init failed", hr);
  }
}

internal Dimensions Win32GetClientDimensions(HWND hWindow) {
  RECT clientRect;
  GetClientRect(hWindow, &clientRect);
  uint32_t width = clientRect.right - clientRect.left;
  uint32_t height = clientRect.bottom - clientRect.top;
  Dimensions dimensions = {width, height};
  return dimensions;
}

internal void Win32ResizeDIBSection(int width, int height) {
  if (g_bitmap.memory) {
    // Delete first and then create new one.
    VirtualFree(g_bitmap.memory, 0, MEM_RELEASE);
  }

  g_bitmap.info.bmiHeader.biSize = sizeof(g_bitmap.info.bmiHeader);
  g_bitmap.info.bmiHeader.biWidth = width;
  g_bitmap.info.bmiHeader.biHeight = -height;
  g_bitmap.info.bmiHeader.biPlanes = 1;
  g_bitmap.info.bmiHeader.biBitCount = g_bitmap.bit_per_pixel;
  g_bitmap.info.bmiHeader.biCompression = BI_RGB;
  g_bitmap.info.bmiHeader.biSizeImage = 0;
  g_bitmap.info.bmiHeader.biXPelsPerMeter = 0;
  g_bitmap.info.bmiHeader.biYPelsPerMeter = 0;
  g_bitmap.info.bmiHeader.biClrUsed = 0;
  g_bitmap.info.bmiHeader.biClrImportant = 0;

  g_bitmap.width = width;
  g_bitmap.height = height;

  size_t g_bitmapMemorySize = width * height * (g_bitmap.bit_per_pixel / 8);
  g_bitmap.memory = VirtualAlloc(0, g_bitmapMemorySize,
                                 MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
}

internal void Win32UpdateWindow(HDC hdc, RECT *clientRect, int x = 0, int y = 0,
                                int width = 0, int height = 0) {

  int clientWidth = clientRect->right - clientRect->left;
  int clientHeight = clientRect->bottom - clientRect->top;
  StretchDIBits(hdc, 0, 0, g_bitmap.width, g_bitmap.height, 0, 0,
                g_bitmap.width, g_bitmap.height, g_bitmap.memory,
                &g_bitmap.info, DIB_RGB_COLORS, SRCCOPY);
}

internal uint32_t SafeTruncateUint64(uint64_t value) {
  Assert(value <= 0xFFFFFFFF) return (uint32_t)value;
}

FileReadResult DebugPlatformReadEntireFile(const char *fileName,
                                           ThreadContext *thread) {
  FileReadResult fileResult = {};
  HANDLE fileHandle = CreateFileA(fileName, GENERIC_READ, FILE_SHARE_READ, 0,
                                  OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
  if (fileHandle == INVALID_HANDLE_VALUE) {
    PrintDebugString("CreateFileA failed with", GetLastError());
    return fileResult;
  }

  LARGE_INTEGER fileSize = {};
  if (GetFileSizeEx(fileHandle, &fileSize) && fileSize.QuadPart) {
    uint32_t fileSize32 = SafeTruncateUint64(fileSize.QuadPart);
    LPVOID buffer =
        VirtualAlloc(0, fileSize32, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    unsigned long numberOfBytesRead = 0;
    if (buffer &&
        ReadFile(fileHandle, buffer, fileSize32, &numberOfBytesRead, 0) &&
        fileSize32 == numberOfBytesRead) {
      fileResult.content = buffer;
      fileResult.size = fileSize32;
    } else {
      PrintDebugString(
          "ReadFile failed inside DebugPlatformReadEntireFile function", 0);
    }
  }

  CloseHandle(fileHandle);
  return fileResult;
}

bool DebugPlatformWriteFile(const char *fileName, void *buffer, uint32_t size,
                            ThreadContext *thread) {
  bool result = false;
  HANDLE fileHandle = CreateFileA(fileName, GENERIC_WRITE, 0, 0, CREATE_ALWAYS,
                                  FILE_ATTRIBUTE_NORMAL, 0);
  if (fileHandle == INVALID_HANDLE_VALUE) {
    PrintDebugString("CreateFileA failed  in DebugPlatformWriteFile",
                     GetLastError());
    return result;
  }

  DWORD numberOfBytesWritten = 0;
  if (WriteFile(fileHandle, buffer, size, &numberOfBytesWritten, 0)) {
    result = (size == numberOfBytesWritten);
  } else {
    PrintDebugString("WriteFile failed in DebugPlatformWriteFile", 0);
  }

  CloseHandle(fileHandle);
  return result;
}

void DebugPlatformFreeFileMemory(FileReadResult *p_result,
                                 ThreadContext *thread) {
  VirtualFree(p_result->content, 0, MEM_RELEASE);
}

internal LARGE_INTEGER Win32GetTimeCounter() {
  LARGE_INTEGER counter;
  QueryPerformanceCounter(&counter);
  return counter;
}

internal float Win32GetTimeElapsedMs(LARGE_INTEGER start, LARGE_INTEGER end) {
  int64_t counterDelta = end.QuadPart - start.QuadPart;
  return ((1000.0f) * (float)counterDelta / (float)g_queryPerformanceFreq);
}

internal void Win32RecordGameState(GameMemory *gameMemory) {
  bool result = false;
  HANDLE fileHandle = CreateFileA(g_gameStateFileName, GENERIC_WRITE, 0, 0,
                                  CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
  if (fileHandle == INVALID_HANDLE_VALUE) {
    Assert(false);
  }

  DWORD bytesWritten = 0;
  if (WriteFile(fileHandle, gameMemory->permanentMemory,
                (DWORD)gameMemory->permanentMemorySize, &bytesWritten, 0) &&
      bytesWritten == gameMemory->permanentMemorySize) {
    result = true;
  }

  CloseHandle(fileHandle);
  Assert(result);
}

internal void Win32LoadGameState(GameMemory *gameMemory) {
  bool result = false;
  HANDLE fileHandle = CreateFileA(g_gameStateFileName, GENERIC_READ, 0, 0,
                                  OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);

  if (fileHandle == INVALID_HANDLE_VALUE) {
    Assert(false);
  }

  DWORD bytesRead = 0;
  if (ReadFile(fileHandle, gameMemory->permanentMemory,
               (DWORD)gameMemory->permanentMemorySize, &bytesRead, 0) &&
      gameMemory->permanentMemorySize == bytesRead) {
    result = true;
  }

  CloseHandle(fileHandle);
  Assert(result);
}

internal void Win32StopInputPlaying(PlatformLayerState *state) {
  if (state->isInputPlaying) {
    if (CloseHandle(state->handle)) {
      state->handle = 0;
    } else {
      Assert(false);
    }
    state->isInputPlaying = false;
  }
}

internal void Win32StartInputRecording(PlatformLayerState *state) {
  state->isInputRecording = true;
  Win32StopInputPlaying(state);

  HANDLE fileHandle = CreateFileA(g_recordFileName, GENERIC_WRITE, 0, 0,
                                  CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);

  if (fileHandle == INVALID_HANDLE_VALUE) {
    Assert(false);
  }
  state->handle = fileHandle;
}

internal void Win32StopInputRecording(PlatformLayerState *state) {
  if (state->isInputRecording) {
    if (CloseHandle(state->handle)) {
      state->handle = 0;
    } else {
      Assert(false);
    }
    state->isInputRecording = false;
  }
}

internal void Win32StartInputPlaying(PlatformLayerState *state,
                                     GameMemory *gameMemory) {
  state->isInputPlaying = true;
  Win32StopInputRecording(state);
  Win32LoadGameState(gameMemory);

  HANDLE fileHandle = CreateFileA(g_recordFileName, GENERIC_READ, 0, 0,
                                  OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);

  if (fileHandle == INVALID_HANDLE_VALUE) {
    Assert(false);
  }
  state->handle = fileHandle;
}

internal void Win32RecordInput(PlatformLayerState *state,
                               InputList *inputQueue) {
  unsigned int inputCount = GetLengthInputList(inputQueue);
  unsigned long numberOfBytesWritten = 0;
  bool result = false;
  if (WriteFile(state->handle, &inputCount, sizeof(unsigned int),
                &numberOfBytesWritten, 0)) {
    if (inputCount == 0) {
      result = true;
    } else {
      if (WriteFile(state->handle, inputQueue->_container,
                    inputCount * sizeof(*(inputQueue->_container)),
                    &numberOfBytesWritten, 0)) {
        result = true;
      }
    }
  }

  Assert(result);
}

internal void Win32PlayInput(PlatformLayerState *state, InputList *inputQueue,
                             GameMemory *gameMemory) {
  unsigned long numberOfBytesRead = 0;
  unsigned int inputCount = 0;
  bool result = false;
  if (ReadFile(state->handle, &inputCount, sizeof(unsigned int),
               &numberOfBytesRead, 0)) {

    if (numberOfBytesRead == 0) {
      // EOF
      Win32StopInputPlaying(state);
      Win32StartInputPlaying(state, gameMemory);
      ReadFile(state->handle, &inputCount, sizeof(unsigned int),
               &numberOfBytesRead, 0);
    }

    if (numberOfBytesRead == sizeof(unsigned int)) {
      ClearInputList(inputQueue);

      if (inputCount == 0) {
        result = true;
      } else {
        InputList *recordedInputList = MakeInputList(inputCount);
        DWORD readLength =
            inputCount * sizeof(*(recordedInputList->_container));

        if (ReadFile(state->handle, recordedInputList->_container, readLength,
                     &numberOfBytesRead, 0) &&
            readLength == numberOfBytesRead) {
          for (unsigned int x = 0; x < inputCount; x++) {
            AddInputList(inputQueue, &recordedInputList->_container[x]);
          }
          DestroyInputList(&recordedInputList);
          result = true;
        }
      }
    }
  }

  Assert(result);
}

internal void Win32ProcessKeyboardMessages(
    WPARAM wparam, LPARAM lparam, InputList *inputQueue,
    PlatformLayerState *platformLayerState, GameMemory *gameMemory) {
  uint64_t VKCode = wparam;
  // 11(repeated down), 10 (falling edge transition), 01(raising edge
  // transition), 11(repeadted up)
  bool isDown = ((lparam & (1 << 31)) == 0);
  bool wasDown = ((lparam & (1 << 30)) != 0);
  if (isDown != wasDown) { // Ignores windows auto-repeat
    Input input = {};
    input.inputType = INPUT_TYPE_KEYBOARD;

    KeyboardInput keyboardInput = {};
    keyboardInput.key = (uint32_t)VKCode;
    keyboardInput.isDown = isDown;

    input.type.keyboard = keyboardInput;
    AddInputList(inputQueue, &input);

    if (keyboardInput.key == 'L' && keyboardInput.isDown) {
      if (!platformLayerState->isInputRecording) {
        Win32RecordGameState(gameMemory);
        Win32StartInputRecording(platformLayerState);
      } else {
        Win32StopInputRecording(platformLayerState);
      }
    }

    if (keyboardInput.key == 'P' && keyboardInput.isDown) {
      if (!platformLayerState->isInputPlaying) {
        Win32StartInputPlaying(platformLayerState, gameMemory);
      } else {
        Win32StopInputPlaying(platformLayerState);
      }
    }
  }
}

internal void Win32ProcessMouseMessages(WPARAM wparam, LPARAM lparam,
                                        InputList *inputQueue,
                                        PlatformLayerState *platformLayerState,
                                        GameMemory *gameMemory) {
  Input input = {};
  input.inputType = INPUT_TYPE_MOUSE;

  int mouseX = GET_X_LPARAM(lparam);
  int mouseY = GET_Y_LPARAM(lparam);

  uint8_t CModifier = ((wparam & MK_CONTROL) != 0);
  uint8_t LModifier = ((wparam & MK_LBUTTON) != 0);
  uint8_t RModifier = ((wparam & MK_RBUTTON) != 0);
  uint8_t MModifier = ((wparam & MK_MBUTTON) != 0);
  uint8_t SModifier = ((wparam & MK_SHIFT) != 0);

  uint8_t mouseMoveModifiers = (uint8_t)0 | (LModifier) | (RModifier << 1) |
                               (MModifier << 2) | (CModifier << 3) |
                               (SModifier << 4);

  int scrollDelta = GET_WHEEL_DELTA_WPARAM(wparam);

  MouseInput mouseInput = {};
  mouseInput.mouseX = mouseX;
  mouseInput.mouseY = mouseY;
  mouseInput.modifiers = mouseMoveModifiers;
  mouseInput.scrollDelta = scrollDelta;

  input.type.mouse = mouseInput;
  AddInputList(inputQueue, &input);
}

internal void Win32ProcessControllerMessages(InputList *inputQueue) {
  // Input loop
  DWORD dwResult;
  for (DWORD i = 0; i < XUSER_MAX_COUNT; i++) {
    XINPUT_STATE state;
    ZeroMemory(&state, sizeof(XINPUT_STATE));

    // Simply get the state of the controller from XInput.
    dwResult = Win32XInputGetState(i, &state);

    // WoooW !!!
    // XINPUT_VIBRATION vibration;
    // vibration.wLeftMotorSpeed = 0xFFFF;
    // vibration.wRightMotorSpeed = 0xFFF;
    // Win32XInputSetState(i, &vibration);

    if (dwResult == ERROR_SUCCESS) {
      // Controller is connected
      DWORD stateIndex = state.dwPacketNumber;
      XINPUT_GAMEPAD *gamepad = &state.Gamepad;

      WORD isUpPressed = (gamepad->wButtons & XINPUT_GAMEPAD_DPAD_UP);
      WORD isDownPressed = (gamepad->wButtons & XINPUT_GAMEPAD_DPAD_DOWN);
      WORD isLeftPressed = (gamepad->wButtons & XINPUT_GAMEPAD_DPAD_LEFT);
      WORD isRightPressed = (gamepad->wButtons & XINPUT_GAMEPAD_DPAD_RIGHT);
      WORD isStartPressed = (gamepad->wButtons & XINPUT_GAMEPAD_START);
      WORD isBackPressed = (gamepad->wButtons & XINPUT_GAMEPAD_BACK);
      WORD isLeftShoulderPressed =
          (gamepad->wButtons & XINPUT_GAMEPAD_LEFT_SHOULDER);
      WORD isrightShoulderPressed =
          (gamepad->wButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER);

      Input input = {};
      input.inputType = INPUT_TYPE_CONTROLLER;

      ControllerInput controllerInput = {};

      WORD isAPressed = (gamepad->wButtons & XINPUT_GAMEPAD_A);
      if (isAPressed) {
        controllerInput.button |= CONTROLLER_BUTTON_A;
      }

      WORD isBPressed = (gamepad->wButtons & XINPUT_GAMEPAD_B);
      if (isBPressed) {
        controllerInput.button |= CONTROLLER_BUTTON_B;
      }

      WORD isXPressed = (gamepad->wButtons & XINPUT_GAMEPAD_X);
      if (isXPressed) {
        controllerInput.button |= CONTROLLER_BUTTON_X;
      }

      WORD isYPressed = (gamepad->wButtons & XINPUT_GAMEPAD_Y);
      if (isYPressed) {
        controllerInput.button |= CONTROLLER_BUTTON_Y;
      }

      BYTE leftTriggerValue = gamepad->bLeftTrigger;
      BYTE rightTriggerValue = gamepad->bRightTrigger;

      SHORT thumbLeftPosX = gamepad->sThumbLX;
      SHORT thumbLeftPosY = gamepad->sThumbLY;
      SHORT thumbRightPosX = gamepad->sThumbRX;
      SHORT thumbRightPosY = gamepad->sThumbRY;

      controllerInput.LThumbPosX = thumbLeftPosX;
      controllerInput.LThumbPosY = thumbLeftPosY;
      controllerInput.RThumbPosX = thumbRightPosX;
      controllerInput.RThumbPosY = thumbRightPosY;

      input.type.controller = controllerInput;
      AddInputList(inputQueue, &input);
    } else {
      // Controller is not connected
    }
  }
}

internal LRESULT CALLBACK Win32MainWindowCallback(HWND hWindow, UINT message,
                                                  WPARAM wParam,
                                                  LPARAM lParam) {
  LRESULT result = 0;
  switch (message) {
  case WM_SIZE: {
    // OutputDebugString("WM_RESIZE\n");
    break;
  }
  case WM_CREATE: {
    // OutputDebugString("WM_CREATE\n");
    break;
  }
  case WM_DESTROY: {
    g_running = false;
    // OutputDebugString("WM_DESTROY\n");
    break;
  }
  case WM_KEYDOWN:
  case WM_KEYUP:
  case WM_SYSKEYDOWN:
  case WM_SYSKEYUP: {
    result = DefWindowProc(hWindow, message, wParam, lParam);
    break;
  }
  case WM_CLOSE: {
    // OutputDebugString("WM_CLOSE\n");
    DestroyWindow(hWindow);
    break;
  }
  case WM_ACTIVATEAPP: {
    if (wParam) {
      // Activated
      ShowWindow(hWindow, SW_SHOW);
    } else {
      ShowWindow(hWindow, SW_MINIMIZE);
    }
    // OutputDebugString("WM_ACTIVATEAPP\n");
    break;
  }
  case WM_PAINT: {
    PAINTSTRUCT ps = {};
    HDC hdc = BeginPaint(hWindow, &ps);
    int x = ps.rcPaint.left;
    int y = ps.rcPaint.top;
    int width = ps.rcPaint.right - ps.rcPaint.left;
    int height = ps.rcPaint.bottom - ps.rcPaint.top;

    RECT clientRect;
    GetClientRect(hWindow, &clientRect);
    Win32UpdateWindow(hdc, &clientRect, x, y, width, height);

    EndPaint(hWindow, &ps);
    break;
  }
  default: {
    result = DefWindowProc(hWindow, message, wParam, lParam);
  }
  }

  return result;
}

int APIENTRY wWinMain(HINSTANCE hInst, HINSTANCE hinstprev, PWSTR cmdline,
                      int cmdshow) {
  Win32InitXAudio2();
  Win32LoadXInput();
  const char *gameCodeFileName =
      "C:/Users/batur/AppData/Roaming/handmadeHero/build/simu.dll";
  GameCode gameCode = Win32LoadGameCode(gameCodeFileName);

  PlatformLayerState platformLayerState = {};

  LARGE_INTEGER queryPerformanceFreqStruct;
  QueryPerformanceFrequency(&queryPerformanceFreqStruct);
  g_queryPerformanceFreq = queryPerformanceFreqStruct.QuadPart;

  bool sleepIsGranular = (timeBeginPeriod(1) == TIMERR_NOERROR);

  LARGE_INTEGER lastCounter = Win32GetTimeCounter();
  uint64_t lastCycle = __rdtsc();

  ThreadContext thread = {};

  GameMemory gameMemory = {};
  gameMemory.permanentMemorySize = MegaByte(2);
  gameMemory.transientMemorySize = GigaByte(2);
  uint64_t totalMemorySize =
      gameMemory.permanentMemorySize + gameMemory.transientMemorySize;

  LPVOID baseAddress = 0;
#if SIMU_INTERNAL
  baseAddress = (LPVOID)TeraByte(2);
#endif
  LPVOID gameMemoryAddress = VirtualAlloc(
      baseAddress, totalMemorySize, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);

  if (!gameMemoryAddress) {
    OutputDebugString("Couldn't reserve memory for game.\n");
    exit(1);
  }

  gameMemory.permanentMemory = gameMemoryAddress;
  gameMemory.transientMemory =
      (uint8_t *)gameMemoryAddress + gameMemory.permanentMemorySize;

  WNDCLASS windowClass = {};
  windowClass.style = CS_OWNDC | CS_VREDRAW | CS_HREDRAW;
  windowClass.lpfnWndProc = Win32MainWindowCallback;
  windowClass.hInstance = hInst;
  windowClass.lpszClassName = "HandmadeHeroClass";

  ATOM registerResult = RegisterClass(&windowClass);
  if (!registerResult) {
    // Something went wrong.
    OutputDebugString("Couldn't register class\n");
    exit(1);
  }

  HWND windowHandle = CreateWindowEx(
      0, "HandmadeHeroClass", "Zero to Hero", WS_OVERLAPPEDWINDOW | WS_VISIBLE,
      CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, 0, 0, hInst,
      0);

  if (!windowHandle) {
    // Something went wrong.
    DWORD Error = GetLastError();
    PrintDebugString("CreateWindowEx failed", Error);
    exit(1);
  }

  Dimensions clientWindowDimensions = Win32GetClientDimensions(windowHandle);
  Win32ResizeDIBSection(clientWindowDimensions.width,
                        clientWindowDimensions.height);

  // Game loop
  MSG msg = {};
  g_running = true;
  InputList *inputQueue = MakeInputList(10);
  while (g_running) {
    while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {

      switch (msg.message) {
      case WM_KEYDOWN:
      case WM_KEYUP:
      case WM_SYSKEYDOWN:
      case WM_SYSKEYUP: {
        Win32ProcessKeyboardMessages(msg.wParam, msg.lParam, inputQueue,
                                     &platformLayerState, &gameMemory);
        break;
      }

      case WM_MOUSEMOVE:
      case WM_LBUTTONDOWN:
      case WM_LBUTTONUP:
      case WM_RBUTTONDOWN:
      case WM_RBUTTONUP:
      case WM_MBUTTONDOWN:
      case WM_MBUTTONUP:
      case WM_XBUTTONDOWN:
      case WM_XBUTTONUP: {
        Win32ProcessMouseMessages(msg.wParam, msg.lParam, inputQueue,
                                  &platformLayerState, &gameMemory);
        break;
      }
      default:
        TranslateMessage(&msg);
        DispatchMessage(&msg);
        break;
      }
    }

    Win32ProcessControllerMessages(inputQueue);

    FILETIME newWriteTime = Win32GetFileWriteTime(gameCodeFileName);
    if (CompareFileTime(&gameCode.lastWriteTime, &newWriteTime)) {
      Win32UnLoadCode(&gameCode);
      gameCode = Win32LoadGameCode(gameCodeFileName);
    }

    GameBitmap gameBitmap = {};
    gameBitmap.memory = g_bitmap.memory;
    gameBitmap.width = g_bitmap.width;
    gameBitmap.height = g_bitmap.height;

    GameSoundBuffer soundBuffer = {};
    soundBuffer.samples = gp_AudioData;
    soundBuffer.sampleRate = g_AUDIO_SAMPLE_RATE;
    soundBuffer.duration = g_AUDIO_LENGTH;

    PlatformDependencies platformDependencies = {};
    platformDependencies.DebugPlatformFreeFileMemory =
        DebugPlatformFreeFileMemory;
    platformDependencies.DebugPlatformReadEntireFile =
        DebugPlatformReadEntireFile;
    platformDependencies.DebugPlatformWriteFile = DebugPlatformWriteFile;

    if (platformLayerState.isInputRecording) {
      Win32RecordInput(&platformLayerState, inputQueue);
    }

    if (platformLayerState.isInputPlaying) {
      Win32PlayInput(&platformLayerState, inputQueue, &gameMemory);
    }

    PrintDebugString("Length of inputQueue", inputQueue->_length);
    gameCode.GameUpdate(&platformDependencies, &gameMemory, inputQueue,
                        &gameBitmap, &soundBuffer, &thread);

    float targetMSPerFrame = 1000.0f * 1.0f / g_targetFPS;
    float gameLoopTimeElapsedMs =
        Win32GetTimeElapsedMs(lastCounter, Win32GetTimeCounter());

    if (gameLoopTimeElapsedMs < targetMSPerFrame) {
      if (sleepIsGranular) {
        DWORD sleepMS = (DWORD)(targetMSPerFrame - gameLoopTimeElapsedMs);
        if (sleepMS > 1) {
          Sleep(sleepMS - 1);
        }
      }

      while (Win32GetTimeElapsedMs(lastCounter, Win32GetTimeCounter()) <
             targetMSPerFrame) {
      }
    }

    // Calculate time elapsed for single loop iteration in milisecons and
    // calculate FPS and how many mega cpu clock cycle is spent for single
    // iteration.
    LARGE_INTEGER endCounter = Win32GetTimeCounter();

    uint64_t endCycle = __rdtsc();
    uint64_t deltaCycle = endCycle - lastCycle;
    float megaDeltaCycle = (float)deltaCycle / (1000.0f * 1000.0f);
    lastCycle = endCycle;

    float MSPerFrame = Win32GetTimeElapsedMs(lastCounter, endCounter);
    uint32_t FPS = (uint32_t)(g_queryPerformanceFreq /
                              (endCounter.QuadPart - lastCounter.QuadPart));

    HDC dc = GetDC(windowHandle);
    RECT clientRect;
    GetClientRect(windowHandle, &clientRect);
    Win32UpdateWindow(dc, &clientRect);
    ReleaseDC(windowHandle, dc);

    char buffer[256];
    snprintf(buffer, sizeof(buffer), " %.02f ms/f -- %d f/s -- %.02f MC/f \n",
             MSPerFrame, FPS, megaDeltaCycle);
    OutputDebugString(buffer);

    lastCounter = endCounter;
  }

  return 0;
}
