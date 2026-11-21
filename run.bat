@echo off
REM Runs the program from the project folder so records/, datasets/ and reports/ are found.
cd /d "%~dp0"
if not exist wms.exe call build.bat
wms.exe
pause
