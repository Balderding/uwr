@echo off
rem The Underworld Editor's MCP server (<editor>\src\UwEditor.Mcp; the editor's folder UWR_EDITOR, else uw-editor beside
rem the repository; settings as tools\uwr_env.cmd reads them).
rem   editor_mcp build   builds it (Release)
rem   editor_mcp test    runs its tests on copies of work\testlevel\gamedata\UW
rem   editor_mcp apptest the app's Let Claude work here test (headless)
rem   editor_mcp         runs the server on stdio, only on work\testlevel\game
rem   editor_mcp app     passes stdio through to the editor app (its Level menu, Let Claude work here)
rem Through dotnet.exe in <tools> (Defender's ASR rule blocks a new exe); nothing on C:.
call "%~dp0uwr_env.cmd"
if not defined UWR_EDITOR for %%I in ("%~dp0..\..\uw-editor") do set "UWR_EDITOR=%%~fI"
set TL=%~dp0..\work\testlevel
set DOTNET_CLI_HOME=%UWR_TOOLS%\dotnet10\home
set NUGET_PACKAGES=%UWR_TOOLS%\dotnet10\home\.nuget\packages
set DOTNET_CLI_TELEMETRY_OPTOUT=1
set DOTNET_NOLOGO=1
set ED=%UWR_EDITOR%
set DN=%UWR_TOOLS%\dotnet10\dotnet.exe
if "%1"=="build" "%DN%" build "%ED%\src\UwEditor.Mcp.Server" -c Release -nologo -v q & goto :eof
if "%1"=="apptest" set TESTS=%ED%\tests\UwEditor.App.Tests& set FILTER=--filter FullyQualifiedName~McpWindow
if "%1"=="test" set TESTS=%ED%\tests\UwEditor.Mcp.Tests& set FILTER=
if defined TESTS (
  set UW_GAMEDATA=%TL%\gamedata
  set UW_MCP_TMP=%TL%\tmp
  if not exist "%TL%\tmp" mkdir "%TL%\tmp"
  set TMP=%TL%\tmp
  set TEMP=%TL%\tmp
  "%DN%" test "%TESTS%" -c Release -nologo %FILTER% %2 %3 %4
  goto :eof
)
if "%1"=="app" "%DN%" "%ED%\src\UwEditor.Mcp.Server\bin\Release\net10.0\UwEditor.Mcp.Server.dll" --app & goto :eof
"%DN%" "%ED%\src\UwEditor.Mcp.Server\bin\Release\net10.0\UwEditor.Mcp.Server.dll" --only "%TL%\game"
