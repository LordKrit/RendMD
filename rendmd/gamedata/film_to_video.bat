@echo off
rem Makes a video from the pictures of film_render. Needs ffmpeg (https://ffmpeg.org) in the PATH or next to this file.
rem   film_to_video.bat <name> [pictures a second, 24] [sound file]
setlocal
if "%~1"=="" ( echo film_to_video.bat ^<name^> [24] [sound.wav] & exit /b 1 )
set F=%~2
if "%F%"=="" set F=24
set P=%USERPROFILE%\Documents\My Games\MovieDuels-UD9\MD\films
if not exist "%P%\%~1\00001.png" set P=%~dp0MD\films
if not exist "%P%\%~1\00001.png" ( echo No pictures found for %~1 & exit /b 1 )
set S=
if not "%~3"=="" set S=-i "%~3" -c:a aac -b:a 256k -shortest
ffmpeg -y -framerate %F% -i "%P%\%~1\%%05d.png" %S% -c:v libx264 -crf 12 -preset slow -pix_fmt yuv420p "%P%\%~1.mp4" && echo Done: "%P%\%~1.mp4"
