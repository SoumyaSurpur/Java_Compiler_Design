#include "semantic.h"
#include <sstream>
#include <algorithm>
#include <set>

SemanticAnalyzer::SemanticAnalyzer() {}

void SemanticAnalyzer::error(int line, const std::string& msg) {
    errors_.push_back({line, msg});
}

bool SemanticAnalyzer::isNumeric(const TypeNode& t) {
    return t.name == "int" || t.name == "float" || t.name == "double" || t.name == "long";
}

bool SemanticAnalyzer::typesCompatible(const TypeNode& a, const TypeNode& b) {
    if (a.name == b.name && a.arrayDim == b.arrayDim) return true;
    // Widening: int -> float
    if (a.name == "float" && b.name == "int") return true;
    if (a.name == "int"   && b.name == "float") return true;
    // null compatible with any reference type
    if (b.name == "null") return true;
    if (a.name == "null") return true;
    // String + anything = String (concatenation)
    if (a.name == "String") return true;
    return false;
}

// ─────────────────────────────────────────────────────────────────────────────
bool SemanticAnalyzer::analyze(ProgramNode* prog) {
    collectDecls(prog);
    for (auto* cls : prog->classes) analyzeClass(cls);
    return !hasErrors();
}

// ─────────────────────────────────────────────────────────────────────────────
// First pass: register all class and method declarations
// ─────────────────────────────────────────────────────────────────────────────
void SemanticAnalyzer::collectDecls(ProgramNode* prog) {
    for (auto* cls : prog->classes) collectClass(cls);
}

void SemanticAnalyzer::collectClass(ClassDecl* cls) {
    Symbol classSym;
    classSym.name     = cls->name;
    classSym.type     = {cls->name};
    classSym.kind     = SymKind::CLASS;
    classSym.scope    = sym_.currentDepth();
    classSym.isStatic = false;
    classSym.line     = cls->line;
    sym_.declare(classSym);

    // Register methods at global scope
    for (auto* m : cls->methods) {
        Symbol msym;
        msym.name     = cls->name + "." + m->name;
        msym.type     = m->returnType;
        msym.kind     = SymKind::METHOD;
        msym.scope    = sym_.currentDepth();
        msym.isStatic = (std::find(m->modifiers.begin(), m->modifiers.end(), "static") != m->modifiers.end());
        msym.line     = m->line;
        for (auto& p : m->params) msym.paramTypes.push_back(p.type);
        sym_.declare(msym);

        // Also register unqualified (for within-class calls)
        Symbol msym2 = msym;
        msym2.name    = m->name;
        msym2.isAlias = true;
        sym_.declare(msym2);
    }

    // Register fields with qualified name (ClassName.fieldName) for member access
    for (auto* f : cls->fields) {
        Symbol fsym;
        fsym.name     = cls->name + "." + f->name;
        fsym.type     = f->type;
        fsym.kind     = SymKind::FIELD;
        fsym.scope    = sym_.currentDepth();
        fsym.isStatic = (std::find(f->modifiers.begin(), f->modifiers.end(), "static") != f->modifiers.end());
        fsym.line     = f->line;
        sym_.declare(fsym);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Second pass: full analysis
// ─────────────────────────────────────────────────────────────────────────────
void SemanticAnalyzer::analyzeClass(ClassDecl* cls) {
    currentClass_ = cls->name;
    sym_.enterScope("class " + cls->name);

    // Register fields in class scope
    for (auto* f : cls->fields) {
        Symbol fsym;
        fsym.name     = f->name;
        fsym.type     = f->type;
        fsym.kind     = SymKind::FIELD;
        fsym.scope    = sym_.currentDepth();
        fsym.isStatic = (std::find(f->modifiers.begin(), f->modifiers.end(), "static") != f->modifiers.end());
        fsym.line     = f->line;
        if (!sym_.declare(fsym))
            error(f->line, "Field '" + f->name + "' already declared in class " + cls->name);
        if (f->init) analyzeExpr(f->init);
    }

    for (auto* m : cls->methods) analyzeMethod(m, cls->name);
    sym_.exitScope();
}

void SemanticAnalyzer::analyzeMethod(MethodDecl* m, const std::string& className) {
    currentReturnType_ = m->returnType.str();
    sym_.enterScope("method " + className + "." + m->name);
    sym_.resetLocals();

    // Register 'this' if not static
    bool isStatic = std::find(m->modifiers.begin(), m->modifiers.end(), "static") != m->modifiers.end();
    if (!isStatic) {
        Symbol thisSym;
        thisSym.name       = "this";
        thisSym.type       = {className};
        thisSym.kind       = SymKind::PARAM;
        thisSym.scope      = sym_.currentDepth();
        thisSym.localIndex = sym_.allocLocal();
        thisSym.line       = m->line;
        sym_.declare(thisSym);
    }

    for (auto& p : m->params) {
        Symbol psym;
        psym.name       = p.name;
        psym.type       = p.type;
        psym.kind       = SymKind::PARAM;
        psym.scope      = sym_.currentDepth();
        psym.localIndex = sym_.allocLocal();
        psym.line       = p.line;
        if (!sym_.declare(psym))
            error(m->line, "Duplicate parameter '" + p.name + "' in method " + m->name);
    }

    if (m->body) analyzeBlock(m->body);
    sym_.exitScope();
}

void SemanticAnalyzer::analyzeBlock(Block* block) {
    sym_.enterScope("block");
    for (auto* stmt : block->stmts) analyzeStmt(stmt);
    sym_.exitScope();
}

void SemanticAnalyzer::analyzeStmt(StmtNode* stmt) {
    if (!stmt) return;

    if (auto* s = dynamic_cast<VarDeclStmt*>(stmt)) {
        Symbol vsym;
        vsym.name       = s->name;
        vsym.type       = s->type;
        vsym.kind       = SymKind::VAR;
        vsym.scope      = sym_.currentDepth();
        vsym.localIndex = sym_.allocLocal();
        vsym.line       = s->line;
        if (!sym_.declare(vsym))
            error(s->line, "Variable '" + s->name + "' already declared in this scope");
        if (s->init) {
            TypeNode initType = analyzeExpr(s->init);
            if (!typesCompatible(s->type, initType))
                error(s->line, "Type mismatch in declaration of '" + s->name + "': expected " + s->type.str() + " got " + initType.str());
        }
    } else if (auto* s = dynamic_cast<ExprStmt*>(stmt)) {
        if (s->expr) analyzeExpr(s->expr);
    } else if (auto* s = dynamic_cast<IfStmt*>(stmt)) {
        TypeNode ct = analyzeExpr(s->cond);
        if (ct.name != "boolean" && ct.name != "int" && ct.name != "?" && ct.name != "null")
            error(s->line, "Condition must be boolean, got " + ct.str());
        analyzeStmt(s->thenBranch);
        if (s->elseBranch) analyzeStmt(s->elseBranch);
    } else if (auto* s = dynamic_cast<WhileStmt*>(stmt)) {
        analyzeExpr(s->cond);
        bool old = inLoop_; inLoop_ = true;
        analyzeStmt(s->body);
        inLoop_ = old;
    } else if (auto* s = dynamic_cast<ForStmt*>(stmt)) {
        sym_.enterScope("for-loop");
        if (s->init) analyzeStmt(s->init);
        if (s->cond) analyzeExpr(s->cond);
        if (s->update) analyzeExpr(s->update);
        bool old = inLoop_; inLoop_ = true;
        analyzeStmt(s->body);
        inLoop_ = old;
        sym_.exitScope();
    } else if (auto* s = dynamic_cast<ReturnStmt*>(stmt)) {
        if (s->value) analyzeExpr(s->value);
    } else if (auto* s = dynamic_cast<Block*>(stmt)) {
        analyzeBlock(s);
    } else if (dynamic_cast<BreakStmt*>(stmt)) {
        if (!inLoop_) error(stmt->line, "'break' used outside of loop");
    } else if (dynamic_cast<ContinueStmt*>(stmt)) {
        if (!inLoop_) error(stmt->line, "'continue' used outside of loop");
    }
}

TypeNode SemanticAnalyzer::analyzeExpr(ExprNode* expr) {
    if (!expr) return {"?"};

    if (dynamic_cast<IntLiteral*>(expr)) {
        expr->resolvedType = {"int"}; return {"int"};
    } else if (dynamic_cast<FloatLiteral*>(expr)) {
        expr->resolvedType = {"float"}; return {"float"};
    } else if (dynamic_cast<BoolLiteral*>(expr)) {
        expr->resolvedType = {"boolean"}; return {"boolean"};
    } else if (dynamic_cast<CharLiteral*>(expr)) {
        expr->resolvedType = {"char"}; return {"char"};
    } else if (dynamic_cast<StringLiteral*>(expr)) {
        expr->resolvedType = {"String"}; return {"String"};
    } else if (dynamic_cast<NullLiteral*>(expr)) {
        expr->resolvedType = {"null"}; return {"null"};
    } else if (auto* e = dynamic_cast<IdentExpr*>(expr)) {
        if (e->name == "System") {
            expr->resolvedType = {"System"};
            return {"System"};
        }
        Symbol* sym = sym_.lookup(e->name);
        if (!sym) {
            error(e->line, "Undeclared identifier '" + e->name + "'");
            expr->resolvedType = {"?"}; return {"?"};
        }
        expr->resolvedType = sym->type;
        return sym->type;
    } else if (auto* e = dynamic_cast<BinaryExpr*>(expr)) {
        TypeNode lt = analyzeExpr(e->left);
        TypeNode rt = analyzeExpr(e->right);
        // String concat
        if (e->op == "+" && (lt.name == "String" || rt.name == "String")) {
            expr->resolvedType = {"String"}; return {"String"};
        }
        // Relational/equality → boolean
        static std::set<std::string> relOps = {"<","<=",">",">=","==","!="};
        if (relOps.count(e->op)) { expr->resolvedType = {"boolean"}; return {"boolean"}; }
        // Logical → boolean
        if (e->op == "&&" || e->op == "||") { expr->resolvedType = {"boolean"}; return {"boolean"}; }
        // Numeric arithmetic
        if (lt.name == "float" || rt.name == "float") {
            expr->resolvedType = {"float"}; return {"float"};
        }
        expr->resolvedType = {"int"}; return {"int"};
    } else if (auto* e = dynamic_cast<UnaryExpr*>(expr)) {
        TypeNode t = analyzeExpr(e->operand);
        if (e->op == "!") { expr->resolvedType = {"boolean"}; return {"boolean"}; }
        expr->resolvedType = t; return t;
    } else if (auto* e = dynamic_cast<AssignExpr*>(expr)) {
        TypeNode tt = analyzeExpr(e->target);
        TypeNode vt = analyzeExpr(e->value);
        if (!typesCompatible(tt, vt))
            error(e->line, "Type mismatch in assignment: " + tt.str() + " = " + vt.str());
        expr->resolvedType = tt; return tt;
    } else if (auto* e = dynamic_cast<CastExpr*>(expr)) {
        analyzeExpr(e->expr);
        expr->resolvedType = e->castTo;
        return e->castTo;
    } else if (auto* e = dynamic_cast<MethodCallExpr*>(expr)) {
        if (e->object) analyzeExpr(e->object);
        for (auto* a : e->args) analyzeExpr(a);
        // Try to find return type
        Symbol* sym = sym_.lookup(e->methodName);
        if (sym && sym->kind == SymKind::METHOD) {
            expr->resolvedType = sym->type; return sym->type;
        }
        // Built-ins
        if (e->methodName == "println" || e->methodName == "print") {
            expr->resolvedType = {"void"}; return {"void"};
        }
        // length (arrays/strings)
        if (e->methodName == "length") { expr->resolvedType = {"int"}; return {"int"}; }
        expr->resolvedType = {"?"}; return {"?"};
    } else if (auto* e = dynamic_cast<ArrayAccessExpr*>(expr)) {
        TypeNode arrType = analyzeExpr(e->array);
        analyzeExpr(e->index);
        TypeNode elem = arrType;
        if (elem.arrayDim > 0) elem.arrayDim--;
        expr->resolvedType = elem; return elem;
    } else if (auto* e = dynamic_cast<NewObjectExpr*>(expr)) {
        for (auto* a : e->args) analyzeExpr(a);
        expr->resolvedType = {e->className}; return {e->className};
    } else if (auto* e = dynamic_cast<NewArrayExpr*>(expr)) {
        analyzeExpr(e->size);
        TypeNode t = e->elemType; t.arrayDim++;
        expr->resolvedType = t; return t;
    } else if (auto* e = dynamic_cast<FieldAccessExpr*>(expr)) {
        TypeNode ot = analyzeExpr(e->object);
        if (ot.name == "System" && e->field == "out") { expr->resolvedType = {"PrintStream"}; return {"PrintStream"}; }
        // length is special
        if (e->field == "length") { expr->resolvedType = {"int"}; return {"int"}; }
        // Try to find field in class
        std::string qualName = ot.name + "." + e->field;
        Symbol* sym = sym_.lookup(qualName);
        if (sym) { expr->resolvedType = sym->type; return sym->type; }
        expr->resolvedType = {"?"}; return {"?"};
    } else if (auto* e = dynamic_cast<TernaryExpr*>(expr)) {
        analyzeExpr(e->cond);
        TypeNode tt = analyzeExpr(e->thenExpr);
        analyzeExpr(e->elseExpr);
        expr->resolvedType = tt; return tt;
    }
    return {"?"};
}

void SemanticAnalyzer::dump(std::ostream& out) const {
    out << "=== Semantic Analysis Report ===\n";
    if (errors_.empty()) {
        out << "  No errors found.\n";
    } else {
        for (auto& e : errors_)
            out << "  [Line " << e.line << "] ERROR: " << e.message << "\n";
    }
    out << "\n";
    sym_.dumpAll(out);
}
