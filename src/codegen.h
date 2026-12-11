#pragma once
#ifndef CODEGEN_H
#define CODEGEN_H

/*
 * codegen.h / codegen.cpp
 *
 * Walks the AST and emits JVM bytecode into ClassFileWriter.
 * Handles:
 *   - Static void main(String[])
 *   - Static helper methods
 *   - Instance classes with fields and constructors
 *   - Arithmetic, comparisons, logical ops
 *   - if/else, while, for
 *   - Arrays
 *   - String concatenation via StringBuilder
 *   - System.out.println / print
 *   - Recursion
 *   - Type casts
 *   - Basic inheritance
 */

#include "ast.h"
#include "symtable.h"
#include "classfile.h"
#include <string>
#include <vector>
#include <map>
#include <ostream>
#include <functional>
#include <fstream>

// ─────────────────────────────────────────────────────────────────────────────
// Local variable tracking per method
// ─────────────────────────────────────────────────────────────────────────────
struct LocalVar {
    std::string name;
    std::string type;   // JVM type: I, F, Z, C, Ljava/lang/String;, [I, etc.
    int slot;
};

class LocalEnv {
public:
    void enterScope() { scopes_.push_back({}); }
    void exitScope()  { if (!scopes_.empty()) scopes_.pop_back(); }

    void declare(const std::string& name, const std::string& type, int slot) {
        if (!scopes_.empty()) scopes_.back()[name] = {name, type, slot};
    }

    LocalVar* lookup(const std::string& name) {
        for (int i=(int)scopes_.size()-1; i>=0; --i) {
            auto it = scopes_[i].find(name);
            if (it != scopes_[i].end()) return &it->second;
        }
        return nullptr;
    }

    int allocSlot() { return nextSlot_++; }
    void resetSlots(int start = 0) { nextSlot_ = start; }
    int nextSlot() const { return nextSlot_; }

private:
    std::vector<std::map<std::string,LocalVar>> scopes_;
    int nextSlot_ = 0;
};

// ─────────────────────────────────────────────────────────────────────────────
// Code Generator
// ─────────────────────────────────────────────────────────────────────────────
class CodeGen {
public:
    CodeGen();

    // Generate all class files for a program. Writes .class files under outDir.
    // Returns list of written file paths.
    std::vector<std::string> generate(ProgramNode* prog, const std::string& outDir);

private:
    struct LoopLabels { int continueLabel, breakLabel; };
    std::vector<LoopLabels> loopStack_;

    // Per-method state
    ClassFileWriter* cfw_ = nullptr;
    std::vector<uint8_t>* code_ = nullptr;
    LocalEnv env_;
    int maxStack_  = 0;
    int stackDepth_ = 0;
    int labelCounter_ = 0;

    // Label patching
    struct PatchEntry { int codePos; };
    std::map<int, std::vector<PatchEntry>> labelPatches_;
    std::map<int, int> labelPositions_;

    std::string currentClass_;
    bool isStatic_ = true;

    // ── Emit helpers ──
    void emit1(uint8_t b);
    void emit2(uint16_t v);
    void emit4(uint32_t v);
    int  emitLabel();                      // reserve label, return id
    void bindLabel(int labelId);           // fix all patches to this label
    void emitGoto(int labelId);            // emit goto + placeholder
    void emitIfFalse(int labelId);         // pop bool, jump if false
    void emitIfTrue(int labelId);
    int  emitGotoPlaceholder();            // emit goto, return patch pos
    void patchGoto(int pos, int target);

    void pushStack(int n=1);
    void popStack(int n=1);

    // JVM type descriptor from AST TypeNode
    std::string jvmDesc(const TypeNode& t);
    std::string jvmDesc(const std::string& name);

    // ── Bytecode helpers ──
    void emitLoadInt(int val);
    void emitLoadFloat(float val);
    void emitLoad(const std::string& name, const TypeNode& type);
    void emitStore(const std::string& name, const TypeNode& type);
    void emitLoadSlot(int slot, const std::string& jvmType);
    void emitStoreSlot(int slot, const std::string& jvmType);
    void emitReturn(const TypeNode& retType);
    void emitStringBuilderConcat(ExprNode* expr);

    // ── Class generation ──
    void genClass(ClassDecl* cls, const std::string& outDir);

    // ── Method generation ──
    MethodInfo genMethod(MethodDecl* m, ClassDecl* cls);

    // ── Statement generation ──
    void genStmt(StmtNode* stmt, const TypeNode& retType);
    void genBlock(Block* block, const TypeNode& retType);

    // ── Expression generation (leaves value on stack) ──
    TypeNode genExpr(ExprNode* expr);
    TypeNode genBinaryExpr(BinaryExpr* e);
    TypeNode genMethodCall(MethodCallExpr* e);
    void emitCompare(const std::string& op, const TypeNode& lt, const TypeNode& rt);
    void emitPrintln(ExprNode* arg, bool newline);

    // ── Utilities ──
    bool isFloatType(const TypeNode& t);
    bool isRefType(const TypeNode& t);
    std::string methodDesc(MethodDecl* m);
    std::string fieldDesc(const TypeNode& t);
};

#endif // CODEGEN_H
