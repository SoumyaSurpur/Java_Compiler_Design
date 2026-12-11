#pragma once
#ifndef SYMTABLE_H
#define SYMTABLE_H

#include <string>
#include <unordered_map>
#include <vector>
#include <iostream>
#include <ostream>
#include "ast.h"

// ─────────────────────────────────────────────────────────────────────────────
// Symbol kinds
// ─────────────────────────────────────────────────────────────────────────────
enum class SymKind { VAR, PARAM, FIELD, METHOD, CLASS };

inline std::string kindStr(SymKind k) {
    switch(k) {
        case SymKind::VAR:    return "VAR";
        case SymKind::PARAM:  return "PARAM";
        case SymKind::FIELD:  return "FIELD";
        case SymKind::METHOD: return "METHOD";
        case SymKind::CLASS:  return "CLASS";
    }
    return "?";
}

// ─────────────────────────────────────────────────────────────────────────────
// Symbol entry
// ─────────────────────────────────────────────────────────────────────────────
struct Symbol {
    std::string name;
    TypeNode    type;
    SymKind     kind;
    int         scope;        // scope depth at declaration
    int         localIndex;   // JVM local variable slot (for VAR/PARAM)
    bool        isStatic;
    int         line = 0;     // source line of declaration (0 = unknown)
    bool        isAlias = false; // unqualified duplicate of a qualified method

    // For methods: parameter types
    std::vector<TypeNode> paramTypes;
};

// ─────────────────────────────────────────────────────────────────────────────
// Scoped Symbol Table
// ─────────────────────────────────────────────────────────────────────────────
class SymbolTable {
public:
    using Scope = std::unordered_map<std::string, Symbol>;

    SymbolTable();

    void enterScope(const std::string& label = "block");
    void exitScope();

    // Returns false if already declared in current scope
    bool declare(const Symbol& sym);

    // Looks up from current to global scope
    Symbol* lookup(const std::string& name);

    // Looks up only in the current scope
    Symbol* lookupCurrent(const std::string& name);

    int currentDepth() const { return (int)scopes_.size() - 1; }

    // Dump only the scopes that are still open
    void dump(std::ostream& out) const;

    // Dump every scope seen during analysis (including closed method/block
    // scopes) so the symbol table is fully visible in the phase report.
    void dumpAll(std::ostream& out) const;

    // Allocate next local index (JVM slot)
    int allocLocal() { return nextLocal_++; }
    void resetLocals() { nextLocal_ = 0; }

private:
    struct ScopeSnapshot {
        int         id;
        int         depth;
        std::string label;
        Scope       symbols;
    };

    std::vector<Scope>         scopes_;
    std::vector<std::string>   labels_;
    std::vector<int>           scopeIds_;
    std::vector<ScopeSnapshot> history_;   // closed scopes, oldest first
    int nextScopeId_ = 0;
    int nextLocal_ = 0;
};

#endif // SYMTABLE_H
