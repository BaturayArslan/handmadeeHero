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

#define PI 3.141592f
