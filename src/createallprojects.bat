@echo off
REM Generates everything.sln for Visual Studio 2022 (v143 toolset)
devtools\bin\vpc.exe /portal2 /2010 /define:NO_CEG +everything /mksln everything.sln
if errorlevel 1 goto :eof
powershell -NoProfile -ExecutionPolicy Bypass -File devtools\bin\vs2022_upgrade.ps1 everything.sln
