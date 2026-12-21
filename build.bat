@echo off
REM Builds wms.exe from all source files. Works from any folder.
cd /d "%~dp0"

REM Windows cannot overwrite wms.exe while it is running, so offer to close the old copy first.
call :is_running
if errorlevel 1 goto compile
echo wms.exe is still open in another window, so it cannot be rebuilt.
"%SystemRoot%\System32\choice.exe" /C YN /M "Close it and continue"
if not "%errorlevel%"=="1" goto still_open
"%SystemRoot%\System32\taskkill.exe" /F /IM wms.exe >nul 2>&1
"%SystemRoot%\System32\ping.exe" -n 2 127.0.0.1 >nul
call :is_running
if errorlevel 1 goto compile

:still_open
echo Build FAILED: wms.exe is still running. Choose 8 (Exit) in its main menu, then build again.
exit /b 1

:compile
g++ -std=c++11 -Wall -Wextra -Iinclude src\*.cpp -o wms.exe
if errorlevel 1 (
    echo Build FAILED.
    exit /b 1
)
echo Build OK: wms.exe
exit /b 0

REM Returns 0 if wms.exe is running, 1 if it is not.
:is_running
"%SystemRoot%\System32\tasklist.exe" /FI "IMAGENAME eq wms.exe" 2>nul | "%SystemRoot%\System32\find.exe" /I "wms.exe" >nul
exit /b %errorlevel%
