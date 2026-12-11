#pragma once
#ifndef AST_H
#define AST_H

#include <string>
#include <vector>
#include <memory>
#include <iostream>
#include <fstream>

// ─────────────────────────────────────────────────────────────────────────────
// ASTNode base
// ─────────────────────────────────────────────────────────────────────────────
struct ASTNode {
    int line = 0;
    virtual ~ASTNode() = default;
    virtual void print(std::ostream& out, int indent = 0) const = 0;
    virtual std::string nodeType() const = 0;

protected:
    static void pad(std::ostream& out, int indent) {
        for (int i = 0; i < indent; ++i) out << "  ";
    }
};
using ASTNodePtr = ASTNode*;

// ─────────────────────────────────────────────────────────────────────────────
// Type representation
// ─────────────────────────────────────────────────────────────────────────────
struct TypeNode {
    std::string name;   // int / float / boolean / char / String / void / ClassName
    int arrayDim = 0;   // > 0 for arrays
    bool isVoid()    const { return name == "void"; }
    std::string str()const {
        std::string s = name;
        for (int i=0;i<arrayDim;++i) s += "[]";
        return s;
    }
};

// ─────────────────────────────────────────────────────────────────────────────
// Expressions
// ─────────────────────────────────────────────────────────────────────────────
struct ExprNode : ASTNode {
    TypeNode resolvedType;   // filled in by semantic pass
};
using ExprPtr = ExprNode*;

struct IntLiteral : ExprNode {
    int value;
    IntLiteral(int v, int ln=0) : value(v) { line=ln; resolvedType={"int"}; }
    std::string nodeType() const override { return "IntLiteral"; }
    void print(std::ostream& out, int indent) const override {
        pad(out,indent); out << "IntLiteral(" << value << ")\n";
    }
};

struct FloatLiteral : ExprNode {
    float value;
    FloatLiteral(float v, int ln=0) : value(v) { line=ln; resolvedType={"float"}; }
    std::string nodeType() const override { return "FloatLiteral"; }
    void print(std::ostream& out, int indent) const override {
        pad(out,indent); out << "FloatLiteral(" << value << ")\n";
    }
};

struct BoolLiteral : ExprNode {
    bool value;
    BoolLiteral(bool v, int ln=0) : value(v) { line=ln; resolvedType={"boolean"}; }
    std::string nodeType() const override { return "BoolLiteral"; }
    void print(std::ostream& out, int indent) const override {
        pad(out,indent); out << "BoolLiteral(" << (value?"true":"false") << ")\n";
    }
};

struct CharLiteral : ExprNode {
    char value;
    CharLiteral(char v, int ln=0) : value(v) { line=ln; resolvedType={"char"}; }
    std::string nodeType() const override { return "CharLiteral"; }
    void print(std::ostream& out, int indent) const override {
        pad(out,indent); out << "CharLiteral('" << value << "')\n";
    }
};

struct StringLiteral : ExprNode {
    std::string value;
    StringLiteral(std::string v, int ln=0) : value(v) { line=ln; resolvedType={"String"}; }
    std::string nodeType() const override { return "StringLiteral"; }
    void print(std::ostream& out, int indent) const override {
        pad(out,indent); out << "StringLiteral(\"" << value << "\")\n";
    }
};

struct NullLiteral : ExprNode {
    NullLiteral(int ln=0) { line=ln; resolvedType={"null"}; }
    std::string nodeType() const override { return "NullLiteral"; }
    void print(std::ostream& out, int indent) const override {
        pad(out,indent); out << "NullLiteral\n";
    }
};

struct IdentExpr : ExprNode {
    std::string name;
    IdentExpr(std::string n, int ln=0) : name(n) { line=ln; }
    std::string nodeType() const override { return "Identifier"; }
    void print(std::ostream& out, int indent) const override {
        pad(out,indent); out << "Identifier(" << name << ")\n";
    }
};

struct BinaryExpr : ExprNode {
    std::string op;
    ExprPtr left, right;
    BinaryExpr(std::string o, ExprPtr l, ExprPtr r, int ln=0)
        : op(o), left(l), right(r) { line=ln; }
    ~BinaryExpr() { delete left; delete right; }
    std::string nodeType() const override { return "BinaryExpr"; }
    void print(std::ostream& out, int indent) const override {
        pad(out,indent); out << "BinaryExpr(" << op << ")\n";
        left->print(out, indent+1);
        right->print(out, indent+1);
    }
};

struct UnaryExpr : ExprNode {
    std::string op;
    ExprPtr operand;
    bool postfix;
    UnaryExpr(std::string o, ExprPtr e, bool post=false, int ln=0)
        : op(o), operand(e), postfix(post) { line=ln; }
    ~UnaryExpr() { delete operand; }
    std::string nodeType() const override { return "UnaryExpr"; }
    void print(std::ostream& out, int indent) const override {
        pad(out,indent); out << "UnaryExpr(" << (postfix?std::string("post-"):"pre-") << op << ")\n";
        operand->print(out, indent+1);
    }
};

struct AssignExpr : ExprNode {
    std::string op;   // = += -= *= /=
    ExprPtr target, value;
    AssignExpr(std::string o, ExprPtr t, ExprPtr v, int ln=0)
        : op(o), target(t), value(v) { line=ln; }
    ~AssignExpr() { delete target; delete value; }
    std::string nodeType() const override { return "AssignExpr"; }
    void print(std::ostream& out, int indent) const override {
        pad(out,indent); out << "AssignExpr(" << op << ")\n";
        target->print(out,indent+1);
        value->print(out,indent+1);
    }
};

struct CastExpr : ExprNode {
    TypeNode castTo;
    ExprPtr expr;
    CastExpr(TypeNode t, ExprPtr e, int ln=0) : castTo(t), expr(e) { line=ln; resolvedType=t; }
    ~CastExpr() { delete expr; }
    std::string nodeType() const override { return "CastExpr"; }
    void print(std::ostream& out, int indent) const override {
        pad(out,indent); out << "CastExpr(" << castTo.str() << ")\n";
        expr->print(out,indent+1);
    }
};

struct MethodCallExpr : ExprNode {
    ExprPtr object;          // nullptr for static / unqualified
    std::string methodName;
    std::vector<ExprPtr> args;
    MethodCallExpr(ExprPtr obj, std::string name, std::vector<ExprPtr> a, int ln=0)
        : object(obj), methodName(name), args(a) { line=ln; }
    ~MethodCallExpr() {
        delete object;
        for (auto* a : args) delete a;
    }
    std::string nodeType() const override { return "MethodCallExpr"; }
    void print(std::ostream& out, int indent) const override {
        pad(out,indent); out << "MethodCall(" << methodName << ")\n";
        if (object) { pad(out,indent+1); out << "object:\n"; object->print(out,indent+2); }
        for (auto* a : args) a->print(out,indent+1);
    }
};

struct ArrayAccessExpr : ExprNode {
    ExprPtr array;
    ExprPtr index;
    ArrayAccessExpr(ExprPtr arr, ExprPtr idx, int ln=0) : array(arr), index(idx) { line=ln; }
    ~ArrayAccessExpr() { delete array; delete index; }
    std::string nodeType() const override { return "ArrayAccessExpr"; }
    void print(std::ostream& out, int indent) const override {
        pad(out,indent); out << "ArrayAccess\n";
        array->print(out,indent+1);
        index->print(out,indent+1);
    }
};

struct NewObjectExpr : ExprNode {
    std::string className;
    std::vector<ExprPtr> args;
    NewObjectExpr(std::string cn, std::vector<ExprPtr> a, int ln=0)
        : className(cn), args(a) { line=ln; resolvedType={cn}; }
    ~NewObjectExpr() { for (auto* a : args) delete a; }
    std::string nodeType() const override { return "NewObjectExpr"; }
    void print(std::ostream& out, int indent) const override {
        pad(out,indent); out << "NewObject(" << className << ")\n";
        for (auto* a : args) a->print(out,indent+1);
    }
};

struct NewArrayExpr : ExprNode {
    TypeNode elemType;
    ExprPtr size;
    NewArrayExpr(TypeNode et, ExprPtr sz, int ln=0) : elemType(et), size(sz) { line=ln; }
    ~NewArrayExpr() { delete size; }
    std::string nodeType() const override { return "NewArrayExpr"; }
    void print(std::ostream& out, int indent) const override {
        pad(out,indent); out << "NewArray(" << elemType.str() << ")\n";
        size->print(out,indent+1);
    }
};

struct FieldAccessExpr : ExprNode {
    ExprPtr object;
    std::string field;
    FieldAccessExpr(ExprPtr obj, std::string f, int ln=0) : object(obj), field(f) { line=ln; }
    ~FieldAccessExpr() { delete object; }
    std::string nodeType() const override { return "FieldAccessExpr"; }
    void print(std::ostream& out, int indent) const override {
        pad(out,indent); out << "FieldAccess(" << field << ")\n";
        object->print(out,indent+1);
    }
};

struct TernaryExpr : ExprNode {
    ExprPtr cond, thenExpr, elseExpr;
    TernaryExpr(ExprPtr c, ExprPtr t, ExprPtr e, int ln=0) : cond(c), thenExpr(t), elseExpr(e) { line=ln; }
    ~TernaryExpr() { delete cond; delete thenExpr; delete elseExpr; }
    std::string nodeType() const override { return "TernaryExpr"; }
    void print(std::ostream& out, int indent) const override {
        pad(out,indent); out << "TernaryExpr\n";
        cond->print(out,indent+1);
        thenExpr->print(out,indent+1);
        elseExpr->print(out,indent+1);
    }
};

// ─────────────────────────────────────────────────────────────────────────────
// Statements
// ─────────────────────────────────────────────────────────────────────────────
struct StmtNode : ASTNode {};
using StmtPtr = StmtNode*;

struct Block : StmtNode {
    std::vector<StmtPtr> stmts;
    Block(std::vector<StmtPtr> s, int ln=0) : stmts(s) { line=ln; }
    ~Block() { for (auto* s : stmts) delete s; }
    std::string nodeType() const override { return "Block"; }
    void print(std::ostream& out, int indent) const override {
        pad(out,indent); out << "Block\n";
        for (auto* s : stmts) s->print(out,indent+1);
    }
};

struct VarDeclStmt : StmtNode {
    TypeNode type;
    std::string name;
    ExprPtr init;   // may be nullptr
    VarDeclStmt(TypeNode t, std::string n, ExprPtr i=nullptr, int ln=0)
        : type(t), name(n), init(i) { line=ln; }
    ~VarDeclStmt() { delete init; }
    std::string nodeType() const override { return "VarDeclStmt"; }
    void print(std::ostream& out, int indent) const override {
        pad(out,indent); out << "VarDecl(" << type.str() << " " << name << ")\n";
        if (init) init->print(out,indent+1);
    }
};

struct ExprStmt : StmtNode {
    ExprPtr expr;
    ExprStmt(ExprPtr e, int ln=0) : expr(e) { line=ln; }
    ~ExprStmt() { delete expr; }
    std::string nodeType() const override { return "ExprStmt"; }
    void print(std::ostream& out, int indent) const override {
        pad(out,indent); out << "ExprStmt\n";
        expr->print(out,indent+1);
    }
};

struct IfStmt : StmtNode {
    ExprPtr cond;
    StmtPtr thenBranch;
    StmtPtr elseBranch;   // may be nullptr
    IfStmt(ExprPtr c, StmtPtr t, StmtPtr e=nullptr, int ln=0)
        : cond(c), thenBranch(t), elseBranch(e) { line=ln; }
    ~IfStmt() { delete cond; delete thenBranch; delete elseBranch; }
    std::string nodeType() const override { return "IfStmt"; }
    void print(std::ostream& out, int indent) const override {
        pad(out,indent); out << "IfStmt\n";
        pad(out,indent+1); out << "cond:\n"; cond->print(out,indent+2);
        pad(out,indent+1); out << "then:\n"; thenBranch->print(out,indent+2);
        if (elseBranch) { pad(out,indent+1); out << "else:\n"; elseBranch->print(out,indent+2); }
    }
};

struct WhileStmt : StmtNode {
    ExprPtr cond;
    StmtPtr body;
    WhileStmt(ExprPtr c, StmtPtr b, int ln=0) : cond(c), body(b) { line=ln; }
    ~WhileStmt() { delete cond; delete body; }
    std::string nodeType() const override { return "WhileStmt"; }
    void print(std::ostream& out, int indent) const override {
        pad(out,indent); out << "WhileStmt\n";
        cond->print(out,indent+1);
        body->print(out,indent+1);
    }
};

struct ForStmt : StmtNode {
    StmtPtr init;       // VarDeclStmt or ExprStmt or nullptr
    ExprPtr cond;       // nullptr = infinite
    ExprPtr update;
    StmtPtr body;
    ForStmt(StmtPtr i, ExprPtr c, ExprPtr u, StmtPtr b, int ln=0)
        : init(i), cond(c), update(u), body(b) { line=ln; }
    ~ForStmt() { delete init; delete cond; delete update; delete body; }
    std::string nodeType() const override { return "ForStmt"; }
    void print(std::ostream& out, int indent) const override {
        pad(out,indent); out << "ForStmt\n";
        if (init)   { pad(out,indent+1); out << "init:\n";   init->print(out,indent+2); }
        if (cond)   { pad(out,indent+1); out << "cond:\n";   cond->print(out,indent+2); }
        if (update) { pad(out,indent+1); out << "update:\n"; update->print(out,indent+2); }
        body->print(out,indent+1);
    }
};

struct ReturnStmt : StmtNode {
    ExprPtr value;  // nullptr for void return
    ReturnStmt(ExprPtr v=nullptr, int ln=0) : value(v) { line=ln; }
    ~ReturnStmt() { delete value; }
    std::string nodeType() const override { return "ReturnStmt"; }
    void print(std::ostream& out, int indent) const override {
        pad(out,indent); out << "ReturnStmt\n";
        if (value) value->print(out,indent+1);
    }
};

struct BreakStmt : StmtNode {
    BreakStmt(int ln=0) { line=ln; }
    std::string nodeType() const override { return "BreakStmt"; }
    void print(std::ostream& out, int indent) const override {
        pad(out,indent); out << "BreakStmt\n";
    }
};

struct ContinueStmt : StmtNode {
    ContinueStmt(int ln=0) { line=ln; }
    std::string nodeType() const override { return "ContinueStmt"; }
    void print(std::ostream& out, int indent) const override {
        pad(out,indent); out << "ContinueStmt\n";
    }
};

// ─────────────────────────────────────────────────────────────────────────────
// Declarations
// ─────────────────────────────────────────────────────────────────────────────
struct ParamNode {
    TypeNode type;
    std::string name;
    int line = 0;
};

struct MethodDecl : ASTNode {
    std::vector<std::string> modifiers;
    TypeNode returnType;
    std::string name;
    std::vector<ParamNode> params;
    Block* body;    // nullptr for abstract
    int line = 0;
    MethodDecl() = default;
    ~MethodDecl() { delete body; }
    std::string nodeType() const override { return "MethodDecl"; }
    void print(std::ostream& out, int indent) const override {
        pad(out,indent); out << "MethodDecl(" << returnType.str() << " " << name << ")\n";
        for (auto& p : params) {
            pad(out,indent+1); out << "Param(" << p.type.str() << " " << p.name << ")\n";
        }
        if (body) body->print(out,indent+1);
    }
};

struct FieldDecl : ASTNode {
    std::vector<std::string> modifiers;
    TypeNode type;
    std::string name;
    ExprPtr init;
    FieldDecl() : init(nullptr) {}
    ~FieldDecl() { delete init; }
    std::string nodeType() const override { return "FieldDecl"; }
    void print(std::ostream& out, int indent) const override {
        pad(out,indent); out << "FieldDecl(" << type.str() << " " << name << ")\n";
        if (init) init->print(out,indent+1);
    }
};

struct ClassDecl : ASTNode {
    std::vector<std::string> modifiers;
    std::string name;
    std::string superClass;   // "" if none
    std::vector<FieldDecl*>  fields;
    std::vector<MethodDecl*> methods;
    ClassDecl() = default;
    ~ClassDecl() {
        for (auto* f : fields) delete f;
        for (auto* m : methods) delete m;
    }
    std::string nodeType() const override { return "ClassDecl"; }
    void print(std::ostream& out, int indent) const override {
        pad(out,indent); out << "ClassDecl(" << name;
        if (!superClass.empty()) out << " extends " << superClass;
        out << ")\n";
        for (auto* f : fields)  f->print(out,indent+1);
        for (auto* m : methods) m->print(out,indent+1);
    }
};

struct ProgramNode : ASTNode {
    std::vector<ClassDecl*> classes;
    ProgramNode() = default;
    ~ProgramNode() { for (auto* c : classes) delete c; }
    std::string nodeType() const override { return "Program"; }
    void print(std::ostream& out, int indent) const override {
        out << "=== AST: Program ===\n";
        for (auto* c : classes) c->print(out, indent);
    }
};

#endif // AST_H
