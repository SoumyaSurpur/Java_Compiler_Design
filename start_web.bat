@echo off
REM ─────────────────────────────────────────────────────────────────────────────
REM start_web.bat - launch the Java Compiler Playground web UI
REM The server prints its URL and opens the default browser automatically.
REM ─────────────────────────────────────────────────────────────────────────────
setlocal
cd /d "%~dp0"

where python >nul 2>nul
if errorlevel 1 (
    echo [!] Python 3 was not found on PATH.
    echo     Install Python 3, then run this file again.
    pause
    exit /b 1
)

if not exist "javacc.exe" (
    echo [!] javacc.exe not found. Run build.bat first.
    pause
    exit /b 1
)

python "web\server.py"
if errorlevel 1 pause
