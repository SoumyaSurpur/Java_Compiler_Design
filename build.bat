@echo off
REM ─────────────────────────────────────────────────────────────────────────────
REM build.bat - Build CS COMPILER using g++ (MSYS2) + flex/bison (MSYS2)
REM ─────────────────────────────────────────────────────────────────────────────
setlocal

set FLEX=%~dp0tools\flex.exe
set BISON=%~dp0tools\bison.exe
set GPP=g++.exe

echo.
echo ============================================================
echo    CS COMPILER - Build Script
echo    Toolchain: g++ + flex + bison (MSYS2) + Java/ASM (JDK)
echo ============================================================
echo.

if not exist "%FLEX%"  ( echo [!] flex.exe not found at %FLEX%  & exit /b 1 )
if not exist "%BISON%" ( echo [!] bison.exe not found at %BISON% & exit /b 1 )
if not exist "lib\asm.jar" ( echo [!] lib\asm.jar not found & exit /b 1 )
where %GPP% >nul 2>nul
if errorlevel 1 (
    if not exist "%GPP%" ( echo [!] g++.exe not found & exit /b 1 )
)
where javac >nul 2>nul
if errorlevel 1 (
    echo [!] javac not found. Install a JDK version 8 or newer and add it to PATH.
    exit /b 1
)
where java >nul 2>nul
if errorlevel 1 (
    echo [!] java not found. Install a JRE/JDK and add it to PATH.
    exit /b 1
)

echo [+] Toolchain verified.

REM ── Step 2: Bison ────────────────────────────────────────────────────────────
echo.
echo [2/5] Bison: parser.y -> src\parser.tab.cpp + src\parser.tab.h
"%BISON%" -d -Wno-other --defines=src\parser.tab.h -o src\parser.tab.cpp src\parser.y
if errorlevel 1 ( echo [!] Bison failed. & exit /b 1 )
echo [+] Bison OK.

REM ── Step 3: Flex ─────────────────────────────────────────────────────────────
echo.
echo [3/5] Flex: lexer.l -> src\lex.yy.cpp
"%FLEX%" -o src\lex.yy.cpp src\lexer.l
if errorlevel 1 ( echo [!] Flex failed. & exit /b 1 )
echo [+] Flex OK.

REM ── Step 4: Compile C++ compiler & Mini JVM ─────────────────────────────
echo.
echo [4/5] Compiling C++ compiler and Mini JVM with g++ -std=c++17 ...

"%GPP%" -std=c++17 -Wno-unused-variable -Wno-unused-function -Wno-sign-compare -Isrc -I. -D_WIN32_WINNT=0x0601 src\parser.tab.cpp src\lex.yy.cpp src\ast.cpp src\ast_viz.cpp src\symtable.cpp src\semantic.cpp src\ir.cpp src\bnf.cpp src\optimizer.cpp src\asm_ir.cpp src\classfile.cpp src\codegen.cpp src\minijvm\mini_jvm.cpp src\main.cpp -o javacc.exe

if errorlevel 1 (
    echo.
    echo [!] C++ compilation FAILED.
    exit /b 1
)

REM Build standalone Mini JVM executable
"%GPP%" -std=c++17 -Wno-unused-variable -Wno-unused-function -Isrc -DMINI_JVM_STANDALONE src\minijvm\mini_jvm.cpp -o mini_jvm.exe
if errorlevel 1 (
    echo [!] mini_jvm.exe compilation FAILED.
    exit /b 1
)
echo [+] javacc.exe and mini_jvm.exe compiled OK.

REM ── Step 5: Compile Java + ASM bytecode backend ──────────────────────────────
echo.
echo [5/5] Compiling Java + ASM backend (src\java\AsmBackend.java) ...

if not exist "tools\asm_backend" mkdir "tools\asm_backend"
REM --release 11 keeps the backend runnable on older JDKs (17/21/25 all work).
javac --release 11 -encoding UTF-8 -cp "lib\asm.jar" -d "tools\asm_backend" "src\java\AsmBackend.java"
if errorlevel 1 (
    echo.
    echo [!] Java backend compilation FAILED.
    exit /b 1
)

echo.
echo [+] BUILD SUCCEEDED -- javacc.exe, mini_jvm.exe, and tools\asm_backend are ready!
echo.
echo     Usage:
echo       javacc.exe samples\01_addition.java
echo       mini_jvm.exe output\01_addition\Addition.class --trace
echo       run_all.bat
echo.
