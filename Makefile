##############################################################################
# Makefile for CS COMPILER
# Toolchain: g++ (MSYS2 ucrt64) + flex/bison (MSYS2 usr/bin)
# Usage:
#   mingw32-make            - build the compiler
#   mingw32-make run SAMPLE=samples/01_hello_world.java
#   mingw32-make run_all    - run all 25 samples
#   mingw32-make clean
##############################################################################

CXX     = g++
FLEX    = tools/flex.exe
BISON   = tools/bison.exe
JAVA    = java

CXXFLAGS = -std=c++17 -Wall -Wno-unused-function \
            -Isrc -I. -D_WIN32_WINNT=0x0601

SRCS = src/parser.tab.cpp \
       src/lex.yy.cpp \
       src/ast.cpp \
       src/symtable.cpp \
       src/semantic.cpp \
       src/ir.cpp \
       src/bnf.cpp \
       src/optimizer.cpp \
       src/asm_ir.cpp \
       src/classfile.cpp \
       src/codegen.cpp \
       src/minijvm/mini_jvm.cpp \
       src/main.cpp

JAVA_BACKEND = tools/asm_backend/AsmBackend.class

TARGET = javacc.exe
MINI_JVM_TARGET = mini_jvm.exe
SAMPLE = samples/01_addition.java

.PHONY: all run run_all clean

all: $(TARGET) $(MINI_JVM_TARGET) $(JAVA_BACKEND)

$(MINI_JVM_TARGET): src/minijvm/mini_jvm.cpp src/minijvm/mini_jvm.h
	$(CXX) $(CXXFLAGS) -DMINI_JVM_STANDALONE src/minijvm/mini_jvm.cpp -o $(MINI_JVM_TARGET)

# ── Compile the Java + ASM bytecode backend ──────────────────────────────────
$(JAVA_BACKEND): src/java/AsmBackend.java lib/asm.jar
	-mkdir tools/asm_backend
	javac -encoding UTF-8 -cp "lib/asm.jar" -d tools/asm_backend src/java/AsmBackend.java

# ── Generate parser ──────────────────────────────────────────────────────────
src/parser.tab.cpp src/parser.tab.h: src/parser.y
	$(BISON) -d -o src/parser.tab.cpp src/parser.y

# ── Generate lexer ───────────────────────────────────────────────────────────
src/lex.yy.cpp: src/lexer.l src/parser.tab.h
	$(FLEX) -o src/lex.yy.cpp src/lexer.l

# ── Compile ──────────────────────────────────────────────────────────────────
$(TARGET): src/parser.tab.cpp src/lex.yy.cpp $(SRCS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET)

# ── Single run ───────────────────────────────────────────────────────────────
run: $(TARGET)
	./$(TARGET) $(SAMPLE)

# ── Run all samples ──────────────────────────────────────────────────────────
run_all: $(TARGET)
	cmd /c run_all.bat

# ── Clean ────────────────────────────────────────────────────────────────────
clean:
	-del /Q src\parser.tab.cpp src\parser.tab.h src\lex.yy.cpp 2>nul
	-del /Q $(TARGET) 2>nul
	-rmdir /S /Q tools\asm_backend 2>nul
	-rmdir /S /Q output 2>nul
