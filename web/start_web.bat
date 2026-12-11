@echo off
REM --------------------------------------------------------------------------------
REM start_web.bat - Launch the Java Compiler Playground web UI
REM --------------------------------------------------------------------------------
setlocal
cd /d "%~dp0\.."

where python >nul 2>nul
if errorlevel 1 (
    echo [!] Python 3 was not found on PATH.
    echo     Install Python 3 from https://www.python.org/ and try again.
    pause
    exit /b 1
)

if not exist "javacc.exe" (
    echo [!] javacc.exe not found in the project root.
    echo     Run build.bat in the project root first to compile the compiler.
    pause
    exit /b 1
)

echo.
echo Starting Java Compiler Playground...
echo Open http://127.0.0.1:8000 in your browser (or it will open automatically).
echo Press Ctrl+C to stop the server.
echo.

python "web\server.py"
if errorlevel 1 pause
