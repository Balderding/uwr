@echo off
rem buildview.cmd: our renderer as build\uwview.dll for the original game's port (src\uwview.c over src\render_vk.c;
rem Vulkan, whose loader is opened at run time: no Vulkan library is linked). tools\portwin32.py runs it.
call "%~dp0uwr_env.cmd"
cd /d "%~dp0.."
rem UWR_AREA=NAME (the user, 2026-11-17: every session builds in its own private area): everything this makes goes
rem to build/areas/NAME instead of build, so sessions build at the same time without the build lock
set B=build
if not "%UWR_AREA%"=="" set B=build\areas\%UWR_AREA%
call tools\shaders.cmd %B%\gen || exit /b 1
set CF=%CLANG_FLAGS% -std=c17 -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers -O2 -I src -I dlss\include -I %B%\gen -I %UWR_TOOLS%\vulkan-sdk\1.4.363.1\Include
set COMMON=src\base.c src\png.c src\gr.c src\audio.c src\conv.c src\extract.c src\level.c src\normals.c src\lights.c src\world.c src\models.c src\objdata.c src\orig.c src\xmidi.c src\sound.c src\sfx.c src\songs.c src\collide.c
rem the shared logger (port\win32\rlog.c) is in every renderer build; its header is found by -I port\win32
set RLOG=port\win32\rlog.c -I port\win32
set VIEW=src\uwview.c src\render_vk.c src\vk_load.c src\ngx_vk.c src\ui.c src\menu_draw.c src\smoothtext.c src\uwinv_draw.c src\uwconv_draw.c src\uwrec.c %COMMON%
set LIBS=-ldxgi -ldxguid -luser32 -lgdi32 -ladvapi32 -lwinmm -lmfplat -lmfreadwrite -lmfuuid -lole32 -lshell32
clang %CF% -shared -o %B%\uwview.dll %RLOG% %VIEW% %LIBS% || exit /b 1
echo built uwview.dll
rem the tour: the renderer with no game, every level and pictures of its items (tests\uwtour.c)
clang %CF% -o %B%\uwtour.exe %RLOG% tests\uwtour.c %VIEW% %LIBS% || exit /b 1
echo built uwtour.exe
