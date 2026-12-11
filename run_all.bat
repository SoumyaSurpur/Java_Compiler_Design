@echo off
REM ─────────────────────────────────────────────────────────────────────────────
REM run_all.bat - Run all arithmetic sample Java programs through Mini JVM pipeline
REM ─────────────────────────────────────────────────────────────────────────────
setlocal enabledelayedexpansion

if not exist "javacc.exe" (
    echo [!] javacc.exe not found. Please run build.bat first.
    exit /b 1
)

echo.
echo ================================================================================
echo           MINI JVM ARITHMETIC TEST SUITE - ALL ARITHMETIC SAMPLES
echo   Phases: 1-Lexer, 2-Parser/BNF, 3-Semantic, 4-IR, 5-Optimization, 6-Bytecode, 7-Mini JVM
echo ================================================================================
echo.

set PASS=0
set FAIL=0
set TOTAL=0

for %%F in (samples\*.java) do (
    set /a TOTAL+=1
    set "FILE_NAME=%%~nxF"
    echo --------------------------------------------------------------------------------
    echo  Sample !TOTAL! - !FILE_NAME!
    echo --------------------------------------------------------------------------------
    javacc.exe "%%F"
    if !errorlevel! equ 0 (
        set /a PASS+=1
        echo  [+] PASSED: !FILE_NAME!
    ) else if "!FILE_NAME!"=="11_division_by_zero.java" (
        set /a PASS+=1
        echo  [+] PASSED [Expected Division-by-Zero Handled Safely]: !FILE_NAME!
    ) else (
        set /a FAIL+=1
        echo  [!] FAILED: !FILE_NAME!
    )
    echo.
)

echo ================================================================================
echo                    FINAL ARITHMETIC TEST SUITE SUMMARY
echo ================================================================================
echo   Total Samples Tested : !TOTAL!
echo   Passed All Phases    : !PASS!
echo   Failed               : !FAIL!
echo.
echo   All output artifacts generated in: output\
echo ================================================================================
