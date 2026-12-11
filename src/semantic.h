#pragma once
#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"
#include "symtable.h"
#include <string>
#include <vector>
#include <ostream>

struct SemanticError {
    int         line;
    std::string message;
};

class SemanticAnalyzer {
public:
    SemanticAnalyzer();

    // Main entry: analyze a whole program. Returns false if errors found.
    bool analyze(ProgramNode* prog);

    // Dump errors and symbol table to stream
    void dump(std::ostream& out) const;

    bool hasErrors() const { return !errors_.empty(); }
    const std::vector<SemanticError>& errors() const { return errors_; }

    SymbolTable& symTable() { return sym_; }

private:
    SymbolTable sym_;
    std::vector<SemanticError> errors_;
    std::string currentClass_;
    std::string currentReturnType_;
    bool inLoop_ = false;

    void error(int line, const std::string& msg);

    // First pass: collect class/method/field declarations
    void collectDecls(ProgramNode* prog);
    void collectClass(ClassDecl* cls);

    // Analyze declarations
    void analyzeClass(ClassDecl* cls);
    void analyzeMethod(MethodDecl* m, const std::string& className);
    void analyzeBlock(Block* block);
    void analyzeStmt(StmtNode* stmt);
    TypeNode analyzeExpr(ExprNode* expr);

    bool isNumeric(const TypeNode& t);
    bool typesCompatible(const TypeNode& a, const TypeNode& b);
    std::string typeStr(const TypeNode& t) { return t.str(); }
};

#endif // SEMANTIC_H
