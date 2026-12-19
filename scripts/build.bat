@echo off

mkdir "%~dp0..\build\" 2>nul
pushd "%~dp0..\build\"
cl -MT -nologo -EHa- -Gm- -GR- -WX -W4 -wd4100 -wd4189 -wd4505 -DSIMU_DEBUG=1 -DSIMU_INTERNAL=1 -DPLATFORM_WINDOWS=1 -FC -Zi -Od -Oi -Fm -I "..\build\includes\xaudio2" -FA "..\code\win32-entry.cpp" /link /OPT:REF user32.lib gdi32.lib Ole32.lib winmm.lib
popd
