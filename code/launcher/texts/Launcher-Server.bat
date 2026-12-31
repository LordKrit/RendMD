@ECHO OFF
REM MovieDuels dedicated server. Built into the launcher (code/launcher/texts/Launcher-Server.bat):
REM Start server writes it to %TEMP% and runs it with the game folder as the current folder.
REM The server settings are Launcher-Server.cfg in MD/Update9.pk3.
REM SET UP A SERVER (2026-12-05): the launcher sets MD_SERVER_CFG (Launcher-Host.cfg: the game type's preset
REM Launcher-<type>-Server.cfg and the host's choices) and MD_SERVER_DED (2 internet, 1 LAN). Run by hand: as before.
IF "%MD_SERVER_CFG%"=="" SET MD_SERVER_CFG=Launcher-Server.cfg
IF "%MD_SERVER_DED%"=="" SET MD_SERVER_DED=2
ECHO This batch file starts an MovieDuels dedicated server.
ECHO It will autorestart the server whenever it crashes.
ECHO To stop the restart cycle, just close this window.

ECHO Genuine MD-MP-SJE Combat System OK.

ECHO Starting Server...

ECHO Now Start MovieDuels-MP.x86_64 and Join the Server.
ECHO.
call ".\MovieDuels-DED.x86_64.exe" +set fs_game MD +set dedicated %MD_SERVER_DED% +exec %MD_SERVER_CFG%

ECHO.
ECHO Restarting Server...
ECHO.
ECHO.Please Wait

ECHO MovieDuels-Sabersystem-FFA-Server server auto-restarted: >> MD-MP.txt

DATE /t >> MD.txt
TIME /t >> MD.txt

call ".\MovieDuels-DED.x86_64.exe" +set fs_game MD +set dedicated %MD_SERVER_DED% +exec %MD_SERVER_CFG%

ECHO.
ECHO Restarting Server...
ECHO.
ECHO.Please Wait

ECHO MovieDuels-Sabersystem-FFA-Server server auto-restarted: >> MD-MP.txt

DATE /t >> MD.txt
TIME /t >> MD.txt

call ".\MovieDuels-DED.x86_64.exe" +set fs_game MD +set dedicated %MD_SERVER_DED% +exec %MD_SERVER_CFG%

ECHO.
ECHO Restarting Server...
ECHO.
ECHO.Please Wait

ECHO MovieDuels-Sabersystem-FFA-Server server auto-restarted: >> MD-MP.txt

DATE /t >> MD.txt
TIME /t >> MD.txt

call ".\MovieDuels-DED.x86_64.exe" +set fs_game MD +set dedicated %MD_SERVER_DED% +exec %MD_SERVER_CFG%
