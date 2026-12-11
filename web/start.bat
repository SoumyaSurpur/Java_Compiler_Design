@echo off
REM Convenience launcher from inside the web folder.
setlocal
cd /d "%~dp0.."
python "web\server.py"
if errorlevel 1 pause
