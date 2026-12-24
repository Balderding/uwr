@echo off
rem Build uo-new with clang (plain C17, MinGW target, lld). Output in build\.
rem   build.cmd          shaders (DXC), check.exe and uw.exe
rem   build.cmd debug    the same with undefined-behaviour traps and no optimisation
call "%~dp0tools\uwr_env.cmd"
cd /d "%~dp0"
if not exist build mkdir build
if not exist build\gen mkdir build\gen
call tools\shaders.cmd build\gen || exit /b 1
set OPT=-O2
if "%1"=="debug" set OPT=-O0 -g -fsanitize=undefined -fsanitize-trap=undefined
rem build.cmd new: build\uw_new.exe (when uw.exe is running and cannot be replaced)
set EXE=uw.exe
if "%1"=="new" set EXE=uw_new.exe
set CF=%CLANG_FLAGS% -std=c17 -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers %OPT% -I src -I dlss\include -I build\gen -I %UWR_TOOLS%\vulkan-sdk\1.4.363.1\Include
set COMMON=src\base.c src\png.c src\gr.c src\audio.c src\conv.c src\extract.c src\level.c src\normals.c src\lights.c src\world.c src\models.c src\objdata.c src\orig.c src\xmidi.c src\sound.c src\sfx.c src\songs.c src\collide.c
rem Munt (the Roland emulator) as build\mt32emu.dll, made once
if not exist build\mt32emu.dll call external\mt32emu\build-mt32emu.cmd || exit /b 1
cd /d "%~dp0"
clang %CF% -o build\rtest.exe tests\rtest.c src\orig.c src\sfx.c src\songs.c src\collide.c || exit /b 1
rem the level hunters' pure parts (underworld-exhumed, port only) and their C tests, run by tools\verify.cmd
clang %CLANG_FLAGS% -std=c17 -O2 -Wall -o build\hunternav_test.exe underworld-exhumed\uw1\tests\hunternav_test.c underworld-exhumed\uw1\src\port\sys\hunternav.c || exit /b 1
rem the original's 3D models decoded from game\UW.EXE (src\models.c): every model runs to its end (tests\models_test.c)
clang %CLANG_FLAGS% -std=c17 -O2 -Wall -I src -o build\models_test.exe tests\models_test.c src\models.c src\base.c || exit /b 1
build\models_test.exe game || exit /b 1
clang %CLANG_FLAGS% -std=c17 -O2 -Wall -o build\hunterfile_test.exe underworld-exhumed\uw1\tests\hunterfile_test.c underworld-exhumed\uw1\src\port\sys\hunterfile.c || exit /b 1
rem the keyboard's ring (underworld-exhumed's port\sys\keyqueue.c) with seg063 stubbed, run by tools\verify.cmd;
rem port.h is Exhume's runtime's (port_setw), portgame.h underworld-exhumed's
clang %CLANG_FLAGS% -std=c17 -O2 -Wall -I%UWR_TOOLS%\Exhume\runtime\port -Iunderworld-exhumed\uw1\src\port -o build\keyqueue_test.exe underworld-exhumed\uw1\tests\keyqueue_test.c underworld-exhumed\uw1\src\port\sys\keyqueue.c || exit /b 1
rem the window's input module (port\win32\uwinput.c, pure C) and its test, run by tools\verify.cmd
clang %CLANG_FLAGS% -std=c17 -O2 -Wall -Iport\win32 -o build\uwinput_test.exe tests\uwinput_test.c port\win32\uwinput.c || exit /b 1
rem the rules core: underworld-exhumed's byte-matched C as it is (tools\core.py: build\core\core.a and the stubs), and
rem build\coretest.exe, which the proofs drive (tools\proofs.cmd)
uv run --no-project python -I tools\core.py || exit /b 1
clang %CLANG_FLAGS% -O1 -w -o build\coretest.exe tests\coretest.c build\gen\core_tab.c build\gen\core_stubs.c build\core\core.a || echo (build\coretest.exe is in use by a proof: left as it was)
clang %CF% -Iport\win32 -o build\check.exe port\win32\rlog.c src\check.c %COMMON% -lwinmm || exit /b 1
clang %CF% -Iport\win32 -o build\%EXE% port\win32\rlog.c src\main.c src\render_vk.c src\vk_load.c src\ngx_vk.c src\game.c src\inventory.c src\ui.c src\smoothtext.c %COMMON% build\gen\core_stubs.c build\core\core.a -ldxgi -ldxguid -luser32 -lgdi32 -ladvapi32 -lwinmm || exit /b 1
echo built
