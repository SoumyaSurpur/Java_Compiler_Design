#pragma once
#ifndef IR_H
#define IR_H

#include <string>
#include <vector>
#include <map>
#include <ostream>

// ─────────────────────────────────────────────────────────────────────────────
// Three-Address Code Instruction Types
// ─────────────────────────────────────────────────────────────────────────────
enum class IROpcode {
    // Arithmetic
    ADD, SUB, MUL, DIV, MOD, NEG,
    // Relational
    LT, LE, GT, GE, EQ, NE,
    // Logical
    AND, OR, NOT,
    // Assignment
    ASSIGN, COPY,
    // Array
    ARR_LOAD, ARR_STORE, NEW_ARRAY,
    // Control flow
    LABEL, GOTO, IF_TRUE, IF_FALSE,
    // Call
    PARAM, CALL, RETURN, RETURN_VOID,
    // Objects
    NEW_OBJ, GET_FIELD, PUT_FIELD,
    // Cast
    CAST_INT, CAST_FLOAT,
    // I/O helpers (map to System.out)
    PRINT, PRINTLN,
    // Concat
    CONCAT,
    // No-op
    NOP,
    // Class/method boundaries
    CLASS_BEGIN, CLASS_END, METHOD_BEGIN, METHOD_END,
    FIELD_DECL
};

struct IRInstr {
    IROpcode    op;
    std::string result;   // destination / label name
    std::string arg1;
    std::string arg2;
    std::string extra;    // e.g. type descriptor, method name
    int         line = 0;

    // Type annotations added for the IR-driven ASM backend.  They survive
    // optimization because the optimizer copies whole IRInstr values.
    std::string resultType;
    std::string arg1Type;
    std::string arg2Type;
};

// ─────────────────────────────────────────────────────────────────────────────
// Declaration metadata carried with the IR (used by the ASM backend)
// ─────────────────────────────────────────────────────────────────────────────
struct IRParamInfo {
    std::string name;
    std::string type;
};

struct IRFieldInfo {
    std::string name;
    std::string type;
    std::string modifiers;
};

struct IRMethodInfo {
    std::string name;          // "<init>" for constructors
    std::string returnType;
    std::string modifiers;
    std::vector<IRParamInfo> params;
    std::map<std::string, std::string> varTypes;  // params, locals, temporaries
};

struct IRClassInfo {
    std::string name;
    std::string superName;
    std::string modifiers;
    std::vector<IRFieldInfo>  fields;
    std::vector<IRMethodInfo> methods;
};

// ─────────────────────────────────────────────────────────────────────────────
// IR Program
// ─────────────────────────────────────────────────────────────────────────────
class IRProgram {
public:
    std::vector<IRInstr> instrs;
    std::vector<IRClassInfo> classes;   // declaration metadata

    void emit(IRInstr i) { instrs.push_back(i); }
    void dump(std::ostream& out) const;

    // Helpers
    static std::string opcodeStr(IROpcode op);
};

// ─────────────────────────────────────────────────────────────────────────────
// IR Generator
// ─────────────────────────────────────────────────────────────────────────────
#include "ast.h"
#include "symtable.h"

class IRGenerator {
public:
    IRGenerator(SymbolTable& sym);

    IRProgram generate(ProgramNode* prog);

    // Backpatching statistics (Phase 4).
    int backpatchCount() const { return backpatchCount_; }
    int unresolvedJumpCount() const;

private:
    SymbolTable& sym_;
    IRProgram    prog_;
    int          tempCount_ = 0;
    int          labelCount_ = 0;
    std::string  currentClass_;
    int          currentClassIdx_  = -1;
    int          currentMethodIdx_ = -1;

    // ── Backpatching ─────────────────────────────────────────────────────
    // Instead of inventing a label name and trusting it, every branch is
    // emitted with an empty target and registered here.  When the target
    // label is finally emitted, patchJump() fills the real target in.
    struct JumpPatch {
        int         instrIndex;   // index into prog_.instrs
        std::string label;        // empty while still unresolved
    };
    std::vector<JumpPatch> unresolvedJumps_;
    int backpatchCount_ = 0;

    // Targets used to lower break/continue inside nested loops.
    struct LoopLabels {
        std::string breakLabel;
        std::string continueLabel;
        std::vector<int> breakJumps;
        std::vector<int> continueJumps;
    };
    std::vector<LoopLabels> loopStack_;

    std::string newTemp(const std::string& type = "");
    std::string newLabel();
    void recordVar(const std::string& name, const std::string& type);

    // Emit a jump whose destination is not known yet.  Returns a patch id.
    int  emitJump(IROpcode op, const std::string& arg1 = "",
                  const std::string& arg1Type = "");
    void patchJump(int jumpId, const std::string& label);
    void patchJumps(const std::vector<int>& jumpIds, const std::string& label);

    void genClass(ClassDecl* cls);
    void genMethod(MethodDecl* m, const std::string& className);
    void genBlock(Block* block);
    void genStmt(StmtNode* stmt);
    std::string genExpr(ExprNode* expr);
};

#endif // IR_H
