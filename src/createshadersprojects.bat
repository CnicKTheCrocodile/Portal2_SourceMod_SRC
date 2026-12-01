@echo off
REM Generates shaders.sln for Visual Studio 2022 (v143 toolset)
devtools\bin\vpc.exe /portal2 /2010 /define:NO_CEG +shaders /mksln shaders.sln
if errorlevel 1 goto :eof
powershell -NoProfile -ExecutionPolicy Bypass -File devtools\bin\vs2022_upgrade.ps1 shaders.sln
