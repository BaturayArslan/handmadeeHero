@echo off

mkdir "%~dp0..\build\" 2>nul
pushd "%~dp0..\build\"
del simu_*.pdb > NUL 2> NUL

set COMMON-FLAGS=-MTd -nologo -EHa- -Gm- -GR- -WX -W4 -wd4100 -wd4189 -wd4505 -DSIMU_DEBUG=1 -DSIMU_INTERNAL=1 -DPLATFORM_WINDOWS=1 -FC -Zi -Od -Oi -Fm -FA
set LINKER-FLAGS=/link /OPT:REF /INCREMENTAL:NO 

cl %COMMON-FLAGS% -I "..\build\includes\xaudio2" "..\code\win32-entry.cpp" %LINKER-FLAGS% user32.lib gdi32.lib Ole32.lib winmm.lib
cl %COMMON-FLAGS% "..\code\simu.cpp" -LD %LINKER-FLAGS% /DLL /EXPORT:GameUpdate /PDB:simu_%random%.pdb
popd
