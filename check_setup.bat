@echo off
REM ---------------------------------------------------------------------------
REM check_setup.bat - diagnose a machine before running the compiler.
REM Prints the Java/Python versions and then runs the demo end to end.
REM ---------------------------------------------------------------------------
setlocal
cd /d "%~dp0"

echo ============================================================
echo   CS COMPILER - SETUP CHECK
echo ============================================================
echo.

echo [1] java  (needed to run the ASM backend)
where java 2>nul
java -version 2>&1
echo.

echo [2] javac (needed only to rebuild)
where javac 2>nul
javac -version 2>&1
echo.

echo [3] javap (needed for the bytecode disassembly)
where javap 2>nul
echo.

echo [4] python (needed for the website)
where python 2>nul
python --version 2>&1
echo.

echo [5] required files
if exist "javacc.exe"                        (echo     javacc.exe                 OK) else (echo     javacc.exe                 MISSING)
if exist "lib\asm.jar"                       (echo     lib\asm.jar                OK) else (echo     lib\asm.jar                MISSING)
if exist "tools\asm_backend\AsmBackend.class" (echo     tools\asm_backend          OK) else (echo     tools\asm_backend          MISSING)
if exist "web\server.py"                     (echo     web\server.py              OK) else (echo     web\server.py              MISSING)
echo.

echo [6] running demo\MicroDemo.java
echo ------------------------------------------------------------
javacc.exe demo\MicroDemo.java --brief
set RC=%ERRORLEVEL%
echo ------------------------------------------------------------
echo Demo exit code: %RC%   (0 = everything worked)
echo.

echo [7] generated files in output\MicroDemo
echo ------------------------------------------------------------
if exist "output\MicroDemo" (
    dir /b "output\MicroDemo"
) else (
    echo     output\MicroDemo was NOT created
)
echo.

echo ============================================================
echo   If phase 6 said "UnsupportedClassVersionError", install a
echo   newer JDK (17 or newer) and run this check again.
echo ============================================================
pause
