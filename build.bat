@echo off
REM Builds wms.exe from all source files. Run this from the project folder.
cd /d "%~dp0"

REM Windows cannot overwrite wms.exe while it is running, so the build would silently keep the OLD version.
"%SystemRoot%\System32\tasklist.exe" /FI "IMAGENAME eq wms.exe" 2>nul | "%SystemRoot%\System32\find.exe" /I "wms.exe" >nul
if not errorlevel 1 (
    echo Build FAILED: wms.exe is still running. Close the program window ^(choose 0 to exit^) and build again.
    exit /b 1
)

g++ -std=c++11 -Wall -Wextra -Iinclude src\*.cpp -o wms.exe
if errorlevel 1 (
    echo Build FAILED.
    exit /b 1
)
echo Build OK: wms.exe
