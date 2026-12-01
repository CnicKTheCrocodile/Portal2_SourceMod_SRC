@echo off
REM Generates tools.sln for Visual Studio 2022 (v143 toolset)
devtools\bin\vpc.exe /portal2 /2010 /define:NO_CEG +tools /mksln tools.sln
if errorlevel 1 goto :eof
powershell -NoProfile -ExecutionPolicy Bypass -File devtools\bin\vs2022_upgrade.ps1 tools.sln
