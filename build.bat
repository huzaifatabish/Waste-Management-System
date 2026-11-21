@echo off
REM Builds wms.exe from all source files. Run this from the project folder.
cd /d "%~dp0"
g++ -std=c++11 -Wall -Wextra -Iinclude src\*.cpp -o wms.exe
if errorlevel 1 (
    echo Build FAILED.
    exit /b 1
)
echo Build OK: wms.exe
