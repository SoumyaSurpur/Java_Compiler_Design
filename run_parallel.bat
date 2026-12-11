
@echo off
title Mini JVM - Multithreaded Execution

echo.
echo ============================================
echo    MINI JVM MULTITHREADED EXECUTION
echo ============================================
echo.

REM Move to the project directory
cd /d "%~dp0"

REM Check whether PowerShell script exists
if not exist "run_parallel.ps1" (
    echo ERROR: run_parallel.ps1 not found!
    pause
    exit /b 1
)

REM Check whether JavaCC compiler exists
if not exist "javacc.exe" (
    echo ERROR: javacc.exe not found!
    pause
    exit /b 1
)

echo Starting parallel execution...
echo.

REM Execute PowerShell parallel runner
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0run_parallel.ps1"

echo.
echo ============================================
echo    PARALLEL EXECUTION FINISHED
echo ============================================
echo.

pause
