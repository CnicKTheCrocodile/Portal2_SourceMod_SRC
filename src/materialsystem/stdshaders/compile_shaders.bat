@echo off
rem portal2_src: builds the stdshaders shaders with SCell555's ShaderCompile
rem (downloaded automatically into src\devtools\bin on first use).
rem Output: game\mod_portal2\shaders\fxc (.vcs) and fxctmp9 (.inc)
setlocal
set GAMEDIR=%~dp0..\..\..\game\mod_portal2
for %%i in ("%GAMEDIR%") do set GAMEDIR=%%~fi
set PS=powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0..\..\devtools\bin\compile_shaders.ps1"
%PS% -ListName stdshader_dx9_20b -Ver 20b -GameDir "%GAMEDIR%" || goto fin
%PS% -ListName stdshader_dx9_30  -Ver 30  -GameDir "%GAMEDIR%" || goto fin
echo.
echo Shaders compiles dans "%GAMEDIR%\shaders\fxc"
:fin
pause
