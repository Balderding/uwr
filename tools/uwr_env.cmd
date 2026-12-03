@echo off
rem uwr_env.cmd: the compilers' environment for uwr's builds (2026-11-22, the move off C:; 2026-12-03 no folder of one
rem machine named in a tracked file). One variable: UWR_TOOLS, the folder of the compilers and SDKs (llvm, gcc, dxc,
rem vulkan-sdk, dlss-sdk, sdl3, Exhume ...). Settings come from the environment, else from the untracked <repo>\uwr.local
rem (KEY=VALUE lines, '#' a comment; tools\uwr_paths.py reads the same file), else: UWR_TOOLS the folder 'tools' beside
rem the repository, UWR_PYTHON <tools>\python315\python.exe, UV_CACHE_DIR <tools>\uv\cache.
rem Everything of uwr's own is found from this file's folder. clang targets MinGW (x86_64-w64-windows-gnu), its
rem headers and libraries from %UWR_TOOLS%\gcc\mingw64, the linker LLVM's lld; temporary files in build\tmp.
rem   clang   %CLANG_FLAGS% -o x.exe x.c
if exist "%~dp0..\uwr.local" for /f "usebackq eol=# tokens=1,* delims==" %%A in ("%~dp0..\uwr.local") do if not defined %%A set "%%A=%%B"
if not defined UWR_TOOLS for %%I in ("%~dp0..\..\tools") do set "UWR_TOOLS=%%~fI"
if not defined UWR_PYTHON set "UWR_PYTHON=%UWR_TOOLS%\python315\python.exe"
if not defined UV_CACHE_DIR set "UV_CACHE_DIR=%UWR_TOOLS%\uv\cache"
set UWR_TMP=%~dp0..\build\tmp
if not exist "%UWR_TMP%" mkdir "%UWR_TMP%"
set PATH=%UWR_TOOLS%\llvm\23.1.4\bin;%PATH%
set TMP=%UWR_TMP%
set TEMP=%UWR_TMP%
set TMPDIR=%UWR_TMP%
set CLANG_FLAGS=--target=x86_64-w64-windows-gnu --sysroot=%UWR_TOOLS:\=/%/gcc/mingw64 -fuse-ld=lld
