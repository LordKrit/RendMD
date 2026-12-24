@echo off
title RendMD
cd /d "%~dp0"
if not exist "MovieDuels-RendMD-rend2_x86_64.dll" (
  echo MovieDuels-RendMD-rend2_x86_64.dll is missing from this folder.
  pause
  exit /b 1
)
rem The game only starts by itself when it thinks the launcher opened it
set MOVIEDUELS_LAUNCHER=md-launcher-7f3a9c21
start "" "MovieDuels-SP.x86_64.exe" +set cl_renderer MovieDuels-RendMD-rend2 +set com_rend2 1 %*
