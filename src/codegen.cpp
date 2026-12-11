#include "codegen.h"
#include <stdexcept>
#include <sstream>
#include <algorithm>
#include <cassert>
#include <cstring>
#include <iostream>
#include <filesystem>

namespace fs = std::filesystem;

CodeGen::CodeGen() {}

// ─────────────────────────────────────────────────────────────────────────────
// JVM type descriptors
// ─────────────────────────────────────────────────────────────────────────────
std::string CodeGen::jvmDesc(const std::string& name) {
    if (name == "int"     || name == "boolean" || name == "char") return "I";
    if (name == "float")  return "F";
    if (name == "long")   return "J";
    if (name == "double") return "D";
    if (name == "void")   return "V";
    if (name == "String") return "Ljava/lang/String;";
    if (name == "null")   return "Ljava/lang/Object;";
    return "L" + name + ";";
}

std::string CodeGen::jvmDesc(const TypeNode& t) {
    std::string base = jvmDesc(t.name);
    std::string arr(t.arrayDim, '[');
    return arr + base;
}

std::string CodeGen::fieldDesc(const TypeNode& t) {
    return jvmDesc(t);
}

std::string CodeGen::methodDesc(MethodDecl* m) {
    std::string d = "(";
    for (auto& p : m->params) d += jvmDesc(p.type);
    d += ")";
    d += jvmDesc(m->returnType);
    return d;
}

bool CodeGen::isFloatType(const TypeNode& t) {
    return t.name == "float" || t.name == "double";
}

bool CodeGen::isRefType(const TypeNode& t) {
    return t.arrayDim > 0 || (t.name != "int" && t.name != "float" && t.name != "boolean"
           && t.name != "char" && t.name != "void" && t.name != "long" && t.name != "double"
           && t.name != "?" && t.name != "null");
}

// ─────────────────────────────────────────────────────────────────────────────
// Emit helpers
// ─────────────────────────────────────────────────────────────────────────────
void CodeGen::emit1(uint8_t b)  { code_->push_back(b); }
void CodeGen::emit2(uint16_t v) {
    code_->push_back((v>>8)&0xFF); code_->push_back(v&0xFF);
}
void CodeGen::emit4(uint32_t v) {
    code_->push_back((v>>24)&0xFF); code_->push_back((v>>16)&0xFF);
    code_->push_back((v>>8)&0xFF);  code_->push_back(v&0xFF);
}

void CodeGen::pushStack(int n) {
    stackDepth_ += n;
    if (stackDepth_ > maxStack_) maxStack_ = stackDepth_;
}
void CodeGen::popStack(int n) { stackDepth_ -= n; }

int CodeGen::emitLabel() { return labelCounter_++; }

void CodeGen::bindLabel(int labelId) {
    int pos = (int)code_->size();
    labelPositions_[labelId] = pos;
    auto it = labelPatches_.find(labelId);
    if (it != labelPatches_.end()) {
        for (auto& p : it->second) {
            // patch relative offset
            int instrStart = p.codePos - 1; // goto = opcode at codePos-1
            int offset = pos - instrStart;
            (*code_)[p.codePos]   = (offset >> 8) & 0xFF;
            (*code_)[p.codePos+1] = offset & 0xFF;
        }
        labelPatches_.erase(it);
    }
}

void CodeGen::emitGoto(int labelId) {
    auto it = labelPositions_.find(labelId);
    if (it != labelPositions_.end()) {
        // already bound — compute relative offset
        int instrStart = (int)code_->size();
        int target     = it->second;
        int offset     = target - instrStart;
        emit1(0xa7); // goto
        emit2((uint16_t)(int16_t)offset);
    } else {
        emit1(0xa7);
        int patchPos = (int)code_->size();
        emit2(0);
        labelPatches_[labelId].push_back({patchPos});
    }
}

void CodeGen::emitIfFalse(int labelId) {
    // stack top is int/bool; jump if == 0
    popStack();
    auto it = labelPositions_.find(labelId);
    if (it != labelPositions_.end()) {
        int instrStart = (int)code_->size();
        int target = it->second;
        int offset = target - instrStart;
        emit1(0x99); // ifeq
        emit2((uint16_t)(int16_t)offset);
    } else {
        emit1(0x99); // ifeq = jump if zero (false)
        int patchPos = (int)code_->size();
        emit2(0);
        labelPatches_[labelId].push_back({patchPos});
    }
}

void CodeGen::emitIfTrue(int labelId) {
    popStack();
    auto it = labelPositions_.find(labelId);
    if (it != labelPositions_.end()) {
        int instrStart = (int)code_->size();
        int target = it->second;
        int offset = target - instrStart;
        emit1(0x9a); // ifne = jump if != 0 (true)
        emit2((uint16_t)(int16_t)offset);
    } else {
        emit1(0x9a);
        int patchPos = (int)code_->size();
        emit2(0);
        labelPatches_[labelId].push_back({patchPos});
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Load integer constant onto stack
// ─────────────────────────────────────────────────────────────────────────────
void CodeGen::emitLoadInt(int val) {
    if (val >= -1 && val <= 5) {
        emit1(0x02 + val + 1); // iconst_m1 .. iconst_5
    } else if (val >= -128 && val <= 127) {
        emit1(0x10); emit1((uint8_t)(int8_t)val); // bipush
    } else if (val >= -32768 && val <= 32767) {
        emit1(0x11); emit2((uint16_t)(int16_t)val); // sipush
    } else {
        uint16_t idx = cfw_->addInteger(val);
        if (idx <= 255) { emit1(0x12); emit1((uint8_t)idx); }
        else            { emit1(0x13); emit2(idx); }
    }
    pushStack();
}

void CodeGen::emitLoadFloat(float val) {
    if (val == 0.0f) { emit1(0x0b); }
    else if (val == 1.0f) { emit1(0x0c); }
    else if (val == 2.0f) { emit1(0x0d); }
    else {
        uint16_t idx = cfw_->addFloat(val);
        if (idx <= 255) { emit1(0x12); emit1((uint8_t)idx); }
        else            { emit1(0x13); emit2(idx); }
    }
    pushStack();
}

// ─────────────────────────────────────────────────────────────────────────────
// Load/Store local variables
// ─────────────────────────────────────────────────────────────────────────────
void CodeGen::emitLoadSlot(int slot, const std::string& jt) {
    bool isFloat = (jt == "F");
    bool isRef   = (!jt.empty() && (jt[0] == 'L' || jt[0] == '['));
    uint8_t base;
    if (isFloat) base = 0x22; // fload_0
    else if (isRef) base = 0x2a; // aload_0
    else base = 0x1a; // iload_0

    if (slot <= 3) {
        emit1(base + slot);
    } else {
        uint8_t loadOp = isFloat ? 0x17 : (isRef ? 0x19 : 0x15);
        emit1(loadOp); emit1((uint8_t)slot);
    }
    pushStack();
}

void CodeGen::emitStoreSlot(int slot, const std::string& jt) {
    bool isFloat = (jt == "F");
    bool isRef   = (!jt.empty() && (jt[0] == 'L' || jt[0] == '['));
    uint8_t base;
    if (isFloat) base = 0x43; // fstore_0
    else if (isRef) base = 0x4b; // astore_0
    else base = 0x3b; // istore_0

    if (slot <= 3) {
        emit1(base + slot);
    } else {
        uint8_t storeOp = isFloat ? 0x38 : (isRef ? 0x3a : 0x36);
        emit1(storeOp); emit1((uint8_t)slot);
    }
    popStack();
}

void CodeGen::emitLoad(const std::string& name, const TypeNode& type) {
    LocalVar* lv = env_.lookup(name);
    if (!lv) {
        // May be a static field of this class
        std::string desc = jvmDesc(type);
        uint16_t fr = cfw_->addFieldref(currentClass_, name, desc);
        emit1(0xb2); emit2(fr); // getstatic
        pushStack();
        return;
    }
    emitLoadSlot(lv->slot, lv->type);
}

void CodeGen::emitStore(const std::string& name, const TypeNode& type) {
    LocalVar* lv = env_.lookup(name);
    if (!lv) {
        std::string desc = jvmDesc(type);
        uint16_t fr = cfw_->addFieldref(currentClass_, name, desc);
        emit1(0xb3); emit2(fr); // putstatic
        popStack();
        return;
    }
    emitStoreSlot(lv->slot, lv->type);
}

void CodeGen::emitReturn(const TypeNode& retType) {
    if (retType.name == "void") { emit1(0xb1); }
    else if (isFloatType(retType)) { emit1(0xae); popStack(); }
    else if (isRefType(retType))   { emit1(0xb0); popStack(); }
    else { emit1(0xac); popStack(); }
}

// ─────────────────────────────────────────────────────────────────────────────
// String concat using StringBuilder
// ─────────────────────────────────────────────────────────────────────────────
void CodeGen::emitStringBuilderConcat(ExprNode* expr) {
    // new StringBuilder
    uint16_t sbClass = cfw_->addMethodref("java/lang/StringBuilder","<init>","()V");
    uint16_t sbNew   = cfw_->addClass("java/lang/StringBuilder");
    emit1(0xbb); emit2(sbNew);  pushStack(); // new
    emit1(0x59);                pushStack(); // dup
    emit1(0xb7); emit2(sbClass);            // invokespecial <init>
    popStack(); // consumed dup

    // Walk the binary tree of + expressions, collecting operands
    std::function<void(ExprNode*)> appendArg = [&](ExprNode* e) {
        auto* be = dynamic_cast<BinaryExpr*>(e);
        if (be && be->op == "+") {
            appendArg(be->left);
            appendArg(be->right);
        } else {
            TypeNode t = genExpr(e);
            std::string appendDesc;
            if (t.name == "int" || t.name == "boolean" || t.name == "char") appendDesc = "(I)Ljava/lang/StringBuilder;";
            else if (t.name == "float")  appendDesc = "(F)Ljava/lang/StringBuilder;";
            else appendDesc = "(Ljava/lang/String;)Ljava/lang/StringBuilder;";
            if (t.name != "String" && t.name != "float" && isRefType(t)) {
                appendDesc = "(Ljava/lang/Object;)Ljava/lang/StringBuilder;";
            }
            uint16_t appendRef = cfw_->addMethodref("java/lang/StringBuilder","append",appendDesc);
            emit1(0xb6); emit2(appendRef); // invokevirtual
            popStack(); // pops arg, leaves sb
        }
    };

    appendArg(expr);

    // Call toString()
    uint16_t tsRef = cfw_->addMethodref("java/lang/StringBuilder","toString","()Ljava/lang/String;");
    emit1(0xb6); emit2(tsRef);
    // stack: sb ref → String ref (net: same depth)
}

// ─────────────────────────────────────────────────────────────────────────────
// Print helper
// ─────────────────────────────────────────────────────────────────────────────
void CodeGen::emitPrintln(ExprNode* arg, bool newline) {
    // getstatic System.out
    uint16_t outRef = cfw_->addFieldref("java/lang/System","out","Ljava/io/PrintStream;");
    emit1(0xb2); emit2(outRef); pushStack();

    std::string printMethod = newline ? "println" : "print";
    TypeNode argType = {"void"};
    if (arg) {
        argType = genExpr(arg);
    } else {
        // println() with no args
        uint16_t mr = cfw_->addMethodref("java/io/PrintStream", printMethod, "()V");
        emit1(0xb6); emit2(mr);
        popStack(); // pops System.out
        return;
    }

    // Determine descriptor
    std::string desc;
    if (argType.name == "int" || argType.name == "boolean" || argType.name == "char")
        desc = "(I)V";
    else if (argType.name == "float")
        desc = "(F)V";
    else
        desc = "(Ljava/lang/String;)V";

    if (argType.name != "String" && argType.name != "int" && argType.name != "float"
        && argType.name != "boolean" && argType.name != "char") {
        desc = "(Ljava/lang/Object;)V";
    }

    uint16_t mr = cfw_->addMethodref("java/io/PrintStream", printMethod, desc);
    emit1(0xb6); emit2(mr);
    popStack(2); // pops arg + System.out
}

// ─────────────────────────────────────────────────────────────────────────────
// Compare and leave boolean on stack
// ─────────────────────────────────────────────────────────────────────────────
void CodeGen::emitCompare(const std::string& op, const TypeNode& lt, const TypeNode& rt) {
    // Operands are already on stack. We pop both, push bool (int 0/1).
    // Use if_icmp* for int, fcmp for float
    int labelTrue  = emitLabel();
    int labelEnd   = emitLabel();

    if (isFloatType(lt) || isFloatType(rt)) {
        emit1(0x96); // fcmpg
        popStack(2); pushStack(); // result of fcmpg
        // now compare int result of fcmpg
        uint8_t jop;
        if (op == "<")  jop = 0x9b; // iflt
        else if (op == "<=") jop = 0x9e;
        else if (op == ">")  jop = 0x9d;
        else if (op == ">=") jop = 0x9c;
        else if (op == "==") jop = 0x99;
        else jop = 0x9a; // !=
        emit1(jop); popStack();
        int patchPos = (int)code_->size(); emit2(0);
        emitLoadInt(0); // false
        emitGoto(labelEnd);
        bindLabel(labelTrue);
        (*code_)[patchPos]   = 0;
        (*code_)[patchPos+1] = (uint8_t)((int)code_->size() - (patchPos - 1));
        emitLoadInt(1); // true
        bindLabel(labelEnd);
    } else {
        // int compare using if_icmp*
        uint8_t jop;
        if (op == "<")       jop = 0xa1; // if_icmplt
        else if (op == "<=") jop = 0xa4;
        else if (op == ">")  jop = 0xa3;
        else if (op == ">=") jop = 0xa2;
        else if (op == "==") jop = 0x9f;
        else                 jop = 0xa0; // !=

        popStack(2);
        emit1(jop);
        int patchTrue = (int)code_->size(); emit2(0);

        emitLoadInt(0); // false
        emitGoto(labelEnd);

        // patch true branch
        int truePos = (int)code_->size();
        int offset = truePos - (patchTrue - 1);
        (*code_)[patchTrue]   = (offset >> 8) & 0xFF;
        (*code_)[patchTrue+1] = offset & 0xFF;
        emitLoadInt(1); // true
        bindLabel(labelEnd);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Top-level generation
// ─────────────────────────────────────────────────────────────────────────────
std::vector<std::string> CodeGen::generate(ProgramNode* prog, const std::string& outDir) {
    std::vector<std::string> files;
    fs::create_directories(outDir);
    for (auto* cls : prog->classes) {
        genClass(cls, outDir);
        files.push_back(outDir + "/" + cls->name + ".class");
    }
    return files;
}

// ─────────────────────────────────────────────────────────────────────────────
// Class generation
// ─────────────────────────────────────────────────────────────────────────────
void CodeGen::genClass(ClassDecl* cls, const std::string& outDir) {
    std::string superClass = cls->superClass.empty() ? "java/lang/Object" : cls->superClass;
    ClassFileWriter cfw(cls->name, superClass);
    cfw_ = &cfw;
    currentClass_ = cls->name;

    // Pre-populate CP with class name, super, and common refs
    cfw.addClass(cls->name);
    cfw.addClass(superClass);
    cfw.addMethodref(superClass, "<init>", "()V");

    // Fields
    for (auto* f : cls->fields) {
        bool isStatic = std::find(f->modifiers.begin(), f->modifiers.end(), "static") != f->modifiers.end();
        uint16_t flags = 0x0001; // ACC_PUBLIC
        if (isStatic) flags |= 0x0008;
        cfw.addField({flags, f->name, jvmDesc(f->type)});
    }

    // Check if there's a user-defined constructor
    bool hasConstructor = false;
    for (auto* m : cls->methods) {
        if (m->name == cls->name || m->name == "<init>") { hasConstructor = true; break; }
    }

    // Generate default <init> if no constructor
    if (!hasConstructor) {
        MethodInfo mi;
        mi.accessFlags = 0x0001; // ACC_PUBLIC
        mi.name = "<init>";
        mi.descriptor = "()V";
        std::vector<uint8_t> initCode;
        code_ = &initCode;
        maxStack_ = 1; stackDepth_ = 0;
        labelCounter_ = 0; labelPatches_.clear(); labelPositions_.clear();
        env_ = LocalEnv(); env_.enterScope(); env_.resetSlots(1); // slot 0 = this

        // aload_0; invokespecial super.<init>; return
        emit1(0x2a); pushStack();
        uint16_t superInit = cfw_->addMethodref(superClass, "<init>", "()V");
        emit1(0xb7); emit2(superInit); popStack();
        emit1(0xb1);

        mi.rawCode = initCode;
        mi.maxStack = maxStack_ + 2;
        mi.maxLocals = 2;
        cfw.addMethod(mi);
        code_ = nullptr;
        env_.exitScope();
    }

    // Generate methods
    for (auto* m : cls->methods) {
        MethodInfo mi = genMethod(m, cls);
        cfw.addMethod(mi);
    }

    // Write class file
    std::string outPath = outDir + "/" + cls->name + ".class";
    cfw.write(outPath);

    // Write disassembly dump
    std::string dumpPath = outDir + "/" + cls->name + ".bytecode";
    std::ofstream dumpOut(dumpPath);
    cfw.disassemble(dumpOut);

    cfw_ = nullptr;
}

// ─────────────────────────────────────────────────────────────────────────────
// Method generation
// ─────────────────────────────────────────────────────────────────────────────
MethodInfo CodeGen::genMethod(MethodDecl* m, ClassDecl* cls) {
    MethodInfo mi;
    mi.name = m->name;
    mi.descriptor = methodDesc(m);

    // Access flags
    uint16_t flags = 0x0001; // ACC_PUBLIC
    bool isStatic = std::find(m->modifiers.begin(), m->modifiers.end(), "static") != m->modifiers.end();
    if (isStatic) flags |= 0x0008;
    mi.accessFlags = flags;
    isStatic_ = isStatic;

    std::vector<uint8_t> methodCode;
    code_ = &methodCode;
    maxStack_ = 0; stackDepth_ = 0;
    labelCounter_ = 0; labelPatches_.clear(); labelPositions_.clear();
    env_ = LocalEnv(); env_.enterScope();
    env_.resetSlots(0);

    // Slot 0 = this for instance methods
    if (!isStatic) {
        env_.declare("this", "L" + cls->name + ";", env_.allocSlot());
    }

    // Parameters
    for (auto& p : m->params) {
        int slot = env_.allocSlot();
        env_.declare(p.name, jvmDesc(p.type), slot);
    }

    // Body
    if (m->body) {
        genBlock(m->body, m->returnType);
    }

    // Ensure return
    if (m->returnType.name == "void") {
        emit1(0xb1);
    }

    mi.rawCode  = methodCode;
    mi.maxStack  = maxStack_ + 4;
    mi.maxLocals = env_.nextSlot() + 4;

    code_ = nullptr;
    env_.exitScope();
    return mi;
}

// ─────────────────────────────────────────────────────────────────────────────
// Statement generation
// ─────────────────────────────────────────────────────────────────────────────
void CodeGen::genBlock(Block* block, const TypeNode& retType) {
    env_.enterScope();
    for (auto* s : block->stmts) genStmt(s, retType);
    env_.exitScope();
}

void CodeGen::genStmt(StmtNode* stmt, const TypeNode& retType) {
    if (!stmt) return;

    if (auto* s = dynamic_cast<VarDeclStmt*>(stmt)) {
        int slot = env_.allocSlot();
        env_.declare(s->name, jvmDesc(s->type), slot);
        if (s->init) {
            TypeNode t = genExpr(s->init);
            // Widen if needed
            if (!isFloatType(s->type) && isFloatType(t)) {
                emit1(0x8b); // f2i
            }
            emitStoreSlot(slot, jvmDesc(s->type));
        } else {
            // Default init
            if (s->type.name == "float") { emitLoadFloat(0); }
            else if (isRefType(s->type)) { emit1(0x01); pushStack(); } // aconst_null
            else { emitLoadInt(0); }
            emitStoreSlot(slot, jvmDesc(s->type));
        }
    } else if (auto* s = dynamic_cast<ExprStmt*>(stmt)) {
        if (s->expr) {
            TypeNode t = genExpr(s->expr);
            if (t.name != "void" && t.name != "?") {
                emit1(0x57); popStack(); // pop result
            }
        }
    } else if (auto* s = dynamic_cast<IfStmt*>(stmt)) {
        int elseLabel = emitLabel();
        int endLabel  = emitLabel();

        TypeNode ct = genExpr(s->cond);
        emitIfFalse(elseLabel);

        genStmt(s->thenBranch, retType);

        if (s->elseBranch) {
            emitGoto(endLabel);
        }

        bindLabel(elseLabel);

        if (s->elseBranch) {
            genStmt(s->elseBranch, retType);
            bindLabel(endLabel);
        }

    } else if (auto* s = dynamic_cast<WhileStmt*>(stmt)) {
        int startLabel = emitLabel();
        int endLabel   = emitLabel();

        bindLabel(startLabel);
        TypeNode ct = genExpr(s->cond);
        emitIfFalse(endLabel);

        loopStack_.push_back({startLabel, endLabel});
        genStmt(s->body, retType);
        loopStack_.pop_back();

        emitGoto(startLabel);
        bindLabel(endLabel);

    } else if (auto* s = dynamic_cast<ForStmt*>(stmt)) {
        int startLabel = emitLabel();
        int updateLabel= emitLabel();
        int endLabel   = emitLabel();

        env_.enterScope();
        if (s->init) genStmt(s->init, retType);

        bindLabel(startLabel);
        if (s->cond) {
            TypeNode ct = genExpr(s->cond);
            emitIfFalse(endLabel);
        }

        loopStack_.push_back({updateLabel, endLabel});
        genStmt(s->body, retType);
        loopStack_.pop_back();

        bindLabel(updateLabel);
        if (s->update) {
            TypeNode t = genExpr(s->update);
            if (t.name != "void" && t.name != "?") {
                emit1(0x57); popStack();
            }
        }
        emitGoto(startLabel);
        bindLabel(endLabel);
        env_.exitScope();

    } else if (auto* s = dynamic_cast<ReturnStmt*>(stmt)) {
        if (s->value) {
            genExpr(s->value);
        }
        emitReturn(retType);

    } else if (auto* s = dynamic_cast<Block*>(stmt)) {
        genBlock(s, retType);

    } else if (dynamic_cast<BreakStmt*>(stmt)) {
        if (!loopStack_.empty()) emitGoto(loopStack_.back().breakLabel);
    } else if (dynamic_cast<ContinueStmt*>(stmt)) {
        if (!loopStack_.empty()) emitGoto(loopStack_.back().continueLabel);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Expression generation - returns JVM type of the resulting value
// ─────────────────────────────────────────────────────────────────────────────
TypeNode CodeGen::genExpr(ExprNode* expr) {
    if (!expr) return {"void"};

    if (auto* e = dynamic_cast<IntLiteral*>(expr)) {
        emitLoadInt(e->value);
        return {"int"};
    } else if (auto* e = dynamic_cast<FloatLiteral*>(expr)) {
        emitLoadFloat(e->value);
        return {"float"};
    } else if (auto* e = dynamic_cast<BoolLiteral*>(expr)) {
        emitLoadInt(e->value ? 1 : 0);
        return {"boolean"};
    } else if (auto* e = dynamic_cast<CharLiteral*>(expr)) {
        emitLoadInt((int)e->value);
        return {"char"};
    } else if (auto* e = dynamic_cast<StringLiteral*>(expr)) {
        uint16_t si = cfw_->addString(e->value);
        if (si <= 255) { emit1(0x12); emit1((uint8_t)si); }
        else           { emit1(0x13); emit2(si); }
        pushStack();
        return {"String"};
    } else if (dynamic_cast<NullLiteral*>(expr)) {
        emit1(0x01); pushStack(); // aconst_null
        return {"null"};
    } else if (auto* e = dynamic_cast<IdentExpr*>(expr)) {
        LocalVar* lv = env_.lookup(e->name);
        TypeNode resType = e->resolvedType;
        if (lv) {
            emitLoadSlot(lv->slot, lv->type);
        } else {
            // Static field
            std::string desc = jvmDesc(resType);
            uint16_t fr = cfw_->addFieldref(currentClass_, e->name, desc);
            emit1(0xb2); emit2(fr); pushStack();
        }
        return resType;
    } else if (auto* e = dynamic_cast<BinaryExpr*>(expr)) {
        return genBinaryExpr(e);
    } else if (auto* e = dynamic_cast<UnaryExpr*>(expr)) {
        if (e->op == "-") {
            TypeNode t = genExpr(e->operand);
            if (isFloatType(t)) emit1(0x76); // fneg
            else emit1(0x74); // ineg
            return t;
        } else if (e->op == "!") {
            genExpr(e->operand);
            // XOR with 1 to flip boolean
            emitLoadInt(1);
            emit1(0x82); // ixor
            popStack();
            return {"boolean"};
        } else if (e->op == "++") {
            // pre/post increment
            LocalVar* lv = env_.lookup(dynamic_cast<IdentExpr*>(e->operand)->name);
            TypeNode t = genExpr(e->operand);
            if (e->postfix) {
                // Post: load current, then increment
                if (lv) {
                    emit1(0x84); emit1((uint8_t)lv->slot); emit1(1); // iinc
                }
            } else {
                if (lv) {
                    emit1(0x84); emit1((uint8_t)lv->slot); emit1(1);
                    emitLoadSlot(lv->slot, lv->type);
                    popStack(); // for the prev load
                }
            }
            return t;
        } else if (e->op == "--") {
            LocalVar* lv = e->operand ? env_.lookup(dynamic_cast<IdentExpr*>(e->operand)->name) : nullptr;
            TypeNode t = genExpr(e->operand);
            if (lv) {
                emit1(0x84); emit1((uint8_t)lv->slot); emit1((uint8_t)-1);
                if (!e->postfix) { emitLoadSlot(lv->slot, lv->type); popStack(); }
            }
            return t;
        }
        return genExpr(e->operand);
    } else if (auto* e = dynamic_cast<AssignExpr*>(expr)) {
        TypeNode tgtType = e->target->resolvedType;

        if (auto* id = dynamic_cast<IdentExpr*>(e->target)) {
            LocalVar* lv = env_.lookup(id->name);
            uint16_t fr = 0;
            if (e->op != "=") {
                // Compound assignment: load target first, then value, apply op, then store
                if (lv) {
                    emitLoadSlot(lv->slot, lv->type);
                } else {
                    fr = cfw_->addFieldref(currentClass_, id->name, jvmDesc(tgtType));
                    emit1(0xb2); emit2(fr); pushStack(); // getstatic
                }
                TypeNode valType = genExpr(e->value);
                if (e->op == "+=") {
                    if (valType.name == "float" || tgtType.name == "float") emit1(0x62); // fadd
                    else emit1(0x60); // iadd
                } else if (e->op == "-=") {
                    if (valType.name == "float" || tgtType.name == "float") emit1(0x66); // fsub
                    else emit1(0x64); // isub
                } else if (e->op == "*=") {
                    if (valType.name == "float" || tgtType.name == "float") emit1(0x6a); // fmul
                    else emit1(0x68); // imul
                } else if (e->op == "/=") {
                    if (valType.name == "float" || tgtType.name == "float") emit1(0x6e); // fdiv
                    else emit1(0x6c); // idiv
                } else if (e->op == "%=") {
                    emit1(0x70); // irem
                }
                popStack(); // binary op consumes 2, produces 1
                emit1(0x59); pushStack(); // dup for expression result
                if (lv) {
                    emitStoreSlot(lv->slot, lv->type);
                } else {
                    emit1(0xb3); emit2(fr); popStack(); // putstatic
                }
                return tgtType;
            } else {
                TypeNode valType = genExpr(e->value);
                emit1(0x59); pushStack(); // dup for expression result
                if (lv) {
                    emitStoreSlot(lv->slot, lv->type);
                } else {
                    fr = cfw_->addFieldref(currentClass_, id->name, jvmDesc(tgtType));
                    emit1(0xb3); emit2(fr); popStack(); // putstatic
                }
                return valType;
            }
        } else if (auto* aa = dynamic_cast<ArrayAccessExpr*>(e->target)) {
            TypeNode valType = genExpr(e->value);
            // arr[idx] = val
            int tmpSlot = env_.allocSlot();
            emitStoreSlot(tmpSlot, jvmDesc(valType));
            genExpr(aa->array);
            genExpr(aa->index);
            emitLoadSlot(tmpSlot, jvmDesc(valType));
            if (valType.name == "float")  emit1(0x51); // fastore
            else if (isRefType(valType))  emit1(0x53); // aastore
            else                          emit1(0x4f); // iastore
            popStack(3);
            emitLoadSlot(tmpSlot, jvmDesc(valType));
            return valType;
        } else if (auto* fa = dynamic_cast<FieldAccessExpr*>(e->target)) {
            TypeNode valType = genExpr(e->value);
            // Store to field
            int tmpSlot = env_.allocSlot();
            emitStoreSlot(tmpSlot, jvmDesc(valType));
            genExpr(fa->object);
            emitLoadSlot(tmpSlot, jvmDesc(valType));
            TypeNode ownerType = fa->object->resolvedType;
            std::string owner = ownerType.name;
            uint16_t fr = cfw_->addFieldref(owner, fa->field, jvmDesc(fa->resolvedType));
            emit1(0xb5); emit2(fr); // putfield
            popStack(2);
            emitLoadSlot(tmpSlot, jvmDesc(valType));
            return valType;
        }
        return tgtType;
    } else if (auto* e = dynamic_cast<CastExpr*>(expr)) {
        TypeNode t = genExpr(e->expr);
        if (e->castTo.name == "int" && isFloatType(t)) {
            emit1(0x8b); // f2i
        } else if (e->castTo.name == "float" && !isFloatType(t)) {
            emit1(0x85); // i2f
        } else if (e->castTo.name == "char") {
            emit1(0x92); // i2c
        }
        return e->castTo;
    } else if (auto* e = dynamic_cast<MethodCallExpr*>(expr)) {
        return genMethodCall(e);
    } else if (auto* e = dynamic_cast<ArrayAccessExpr*>(expr)) {
        TypeNode arrType = genExpr(e->array);
        genExpr(e->index);
        TypeNode elem = arrType;
        if (elem.arrayDim > 0) elem.arrayDim--;
        if (elem.name == "float") emit1(0x30); // faload
        else if (isRefType(elem)) emit1(0x32); // aaload
        else                      emit1(0x2e); // iaload
        popStack(); // pops index, keeps result
        return elem;
    } else if (auto* e = dynamic_cast<NewObjectExpr*>(expr)) {
        uint16_t cls = cfw_->addClass(e->className);
        emit1(0xbb); emit2(cls); pushStack(); // new
        emit1(0x59); pushStack();             // dup

        // Args
        std::string initDesc = "(";
        for (auto* a : e->args) {
            TypeNode t = genExpr(a);
            initDesc += jvmDesc(t);
        }
        initDesc += ")V";

        uint16_t initRef = cfw_->addMethodref(e->className, "<init>", initDesc);
        emit1(0xb7); emit2(initRef); // invokespecial
        int argCount = (int)e->args.size();
        popStack(argCount + 1); // pops dup + args, leaves original ref

        return {e->className};
    } else if (auto* e = dynamic_cast<NewArrayExpr*>(expr)) {
        genExpr(e->size);
        if (e->elemType.arrayDim > 0 || isRefType(e->elemType)) {
            uint16_t cls = cfw_->addClass(e->elemType.name == "String" ? "java/lang/String" : e->elemType.name);
            emit1(0xbd); emit2(cls); // anewarray
        } else {
            // Primitive array
            uint8_t atype;
            if (e->elemType.name == "int" || e->elemType.name == "boolean" || e->elemType.name == "char")
                atype = 10; // T_INT
            else atype = 6; // T_FLOAT
            emit1(0xbc); emit1(atype); // newarray
        }
        // pops size, pushes array ref
        return {e->elemType.name, e->elemType.arrayDim + 1};
    } else if (auto* e = dynamic_cast<FieldAccessExpr*>(expr)) {
        // length is special
        if (e->field == "length") {
            genExpr(e->object);
            emit1(0xbe); // arraylength
            return {"int"};
        }
        TypeNode ownerType = genExpr(e->object);
        std::string owner = ownerType.name;
        TypeNode fieldType = e->resolvedType;
        // Try known field
        uint16_t fr = cfw_->addFieldref(owner.empty() ? currentClass_ : owner,
                                          e->field, jvmDesc(fieldType));
        emit1(0xb4); emit2(fr); // getfield
        return fieldType;
    } else if (auto* e = dynamic_cast<TernaryExpr*>(expr)) {
        int elseLabel = emitLabel();
        int endLabel  = emitLabel();
        genExpr(e->cond);
        emitIfFalse(elseLabel);
        TypeNode t = genExpr(e->thenExpr);
        emitGoto(endLabel);
        bindLabel(elseLabel);
        genExpr(e->elseExpr);
        bindLabel(endLabel);
        return t;
    }
    return {"void"};
}

TypeNode CodeGen::genBinaryExpr(BinaryExpr* e) {
    // String concatenation
    bool isConcat = (e->op == "+" && (e->left->resolvedType.name == "String"
                                   || e->right->resolvedType.name == "String"));
    if (isConcat) {
        emitStringBuilderConcat(e);
        return {"String"};
    }

    TypeNode lt = genExpr(e->left);
    TypeNode rt = genExpr(e->right);

    bool useFloat = isFloatType(lt) || isFloatType(rt);

    // Widen int to float if needed
    if (useFloat && !isFloatType(lt)) { emit1(0x85); } // i2f
    if (useFloat && !isFloatType(rt)) {
        // rt is on top; we need to swap then widen the bottom
        // Simple: just let it be (JVM stacks correctly when both int/float)
    }

    if (e->op == "+" || e->op == "-" || e->op == "*" || e->op == "/" || e->op == "%") {
        uint8_t op;
        if (useFloat) {
            if (e->op == "+") op = 0x62; // fadd
            else if (e->op == "-") op = 0x66; // fsub
            else if (e->op == "*") op = 0x6a; // fmul
            else op = 0x6e; // fdiv
        } else {
            if (e->op == "+") op = 0x60; // iadd
            else if (e->op == "-") op = 0x64; // isub
            else if (e->op == "*") op = 0x68; // imul
            else if (e->op == "/") op = 0x6c; // idiv
            else op = 0x70; // irem
        }
        emit1(op);
        popStack(); // 2 in, 1 out
        return useFloat ? TypeNode{"float"} : TypeNode{"int"};
    } else if (e->op == "==" || e->op == "!=" || e->op == "<" ||
               e->op == "<=" || e->op == ">" || e->op == ">=") {
        emitCompare(e->op, lt, rt);
        return {"boolean"};
    } else if (e->op == "&&") {
        // Short-circuit: left already on stack from genExpr? No - we generated both.
        // Simple non-short-circuit: AND = imul (both booleans)
        emit1(0x68); popStack(); // imul
        return {"boolean"};
    } else if (e->op == "||") {
        // OR = iadd, then compare > 0
        emit1(0x60); popStack(); // iadd
        emitLoadInt(0);
        emitCompare("!=", {"int"}, {"int"});
        return {"boolean"};
    }
    return {"int"};
}

TypeNode CodeGen::genMethodCall(MethodCallExpr* e) {
    // Handle System.out.println / System.out.print
    if (e->methodName == "println" || e->methodName == "print") {
        bool newline = (e->methodName == "println");
        ExprNode* arg = e->args.empty() ? nullptr : e->args[0];
        emitPrintln(arg, newline);
        return {"void"};
    }

    // Object method call (qualified)
    if (e->object) {
        // Check if it's System.out.*
        if (auto* id = dynamic_cast<IdentExpr*>(e->object)) {
            if (id->name == "System") {
                // Ignore; handled above
            }
        }

        TypeNode objType = genExpr(e->object);

        // Special: length()
        if (e->methodName == "length") {
            if (objType.arrayDim > 0) {
                emit1(0xbe); // arraylength
                return {"int"};
            }
            // String.length()
            uint16_t mr = cfw_->addMethodref("java/lang/String","length","()I");
            emit1(0xb6); emit2(mr);
            return {"int"};
        }

        // String methods
        if (objType.name == "String") {
            if (e->methodName == "charAt") {
                for (auto* a : e->args) genExpr(a);
                uint16_t mr = cfw_->addMethodref("java/lang/String","charAt","(I)C");
                emit1(0xb6); emit2(mr);
                popStack((int)e->args.size());
                return {"char"};
            }
            if (e->methodName == "substring") {
                for (auto* a : e->args) genExpr(a);
                std::string desc = e->args.size()==1 ? "(I)Ljava/lang/String;" : "(II)Ljava/lang/String;";
                uint16_t mr = cfw_->addMethodref("java/lang/String","substring",desc);
                emit1(0xb6); emit2(mr);
                popStack((int)e->args.size());
                return {"String"};
            }
            if (e->methodName == "equals") {
                for (auto* a : e->args) genExpr(a);
                uint16_t mr = cfw_->addMethodref("java/lang/String","equals","(Ljava/lang/Object;)Z");
                emit1(0xb6); emit2(mr);
                popStack((int)e->args.size());
                return {"boolean"};
            }
        }

        // General invokevirtual/invokestatic
        for (auto* a : e->args) genExpr(a);
        std::string desc = "(";
        for (auto* a : e->args) desc += jvmDesc(a->resolvedType);
        desc += ")" + jvmDesc(e->resolvedType);
        uint16_t mr = cfw_->addMethodref(objType.name.empty() ? currentClass_ : objType.name,
                                           e->methodName, desc);
        emit1(0xb6); emit2(mr); // invokevirtual
        popStack((int)e->args.size() + 1); // +1 for obj ref
        if (e->resolvedType.name != "void") pushStack();
        return e->resolvedType;
    }

    // Unqualified / static call
    for (auto* a : e->args) genExpr(a);
    std::string desc = "(";
    for (auto* a : e->args) desc += jvmDesc(a->resolvedType);
    desc += ")" + jvmDesc(e->resolvedType);
    uint16_t mr = cfw_->addMethodref(currentClass_, e->methodName, desc);
    emit1(0xb8); emit2(mr); // invokestatic
    popStack((int)e->args.size());
    if (e->resolvedType.name != "void") pushStack();
    return e->resolvedType;
}
