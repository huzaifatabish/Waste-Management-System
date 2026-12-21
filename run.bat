@echo off
REM Rebuilds (so new code changes are used), then runs the program from the project folder.
cd /d "%~dp0"
call "%~dp0build.bat"
if errorlevel 1 (
    pause
    exit /b 1
)
"%~dp0wms.exe"
pause
