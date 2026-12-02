@echo off
REM Starts the web GUI. Data entered in the browser is saved to records\*.txt
cd /d "%~dp0"
python server.py
if errorlevel 1 py server.py
pause
