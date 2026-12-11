#include "symtable.h"
#include <algorithm>
#include <iterator>
#include <sstream>

// ─────────────────────────────────────────────────────────────────────────────
// Small formatting helpers
// ─────────────────────────────────────────────────────────────────────────────
namespace {

std::string numOrDash(int value) {
    if (value <= 0) return "-";
    return std::to_string(value);
}

int kindOrder(SymKind kind) {
    switch (kind) {
        case SymKind::CLASS:  return 0;
        case SymKind::FIELD:  return 1;
        case SymKind::METHOD: return 2;
        case SymKind::PARAM:  return 3;
        case SymKind::VAR:    return 4;
    }
    return 5;
}

std::string signatureText(const Symbol& sym) {
    if (sym.kind != SymKind::METHOD) return sym.type.str();

    std::string out = sym.type.str() + " (";
    for (size_t i = 0; i < sym.paramTypes.size(); ++i) {
        if (i) out += ", ";
        out += sym.paramTypes[i].str();
    }
    out += ")";
    return out;
}

std::string detailsText(const Symbol& sym) {
    switch (sym.kind) {
        case SymKind::CLASS:
            return "class declaration";
        case SymKind::FIELD:
            return sym.isStatic ? "static field" : "instance field";
        case SymKind::METHOD: {
            if (sym.isAlias)
                return "unqualified alias for in-class calls";
            std::string out = sym.isStatic ? "static method" : "instance method";
            return out;
        }
        case SymKind::PARAM:
            if (sym.name == "this") return "implicit receiver";
            return "method parameter";
        case SymKind::VAR:
            return "local variable";
    }
    return "";
}

// ─────────────────────────────────────────────────────────────────────────────
// ASCII table
// ─────────────────────────────────────────────────────────────────────────────
struct SymbolRow {
    std::string kind;
    std::string name;
    std::string type;
    std::string slot;
    std::string line;
    std::string details;
};

void printTable(std::ostream& out, const std::vector<SymbolRow>& rows) {
    const char* headers[] = {"Kind", "Name", "Type / Signature",
                             "Slot", "Line", "Details"};

    size_t widths[6];
    for (int c = 0; c < 6; ++c) widths[c] = std::string(headers[c]).size();

    auto cellsOf = [](const SymbolRow& r) {
        return std::vector<std::string>{r.kind, r.name, r.type,
                                        r.slot, r.line, r.details};
    };

    for (const auto& row : rows) {
        auto cells = cellsOf(row);
        for (int c = 0; c < 6; ++c)
            widths[c] = std::max(widths[c], cells[c].size());
    }

    auto border = [&](const char* left, const char* mid, const char* right) {
        out << "  " << left;
        for (int c = 0; c < 6; ++c) {
            for (size_t i = 0; i < widths[c] + 2; ++i) out << '-';
            out << (c + 1 == 6 ? right : mid);
        }
        out << "\n";
    };

    auto printRow = [&](const std::vector<std::string>& cells) {
        out << "  |";
        for (int c = 0; c < 6; ++c) {
            out << ' ' << cells[c];
            for (size_t i = cells[c].size(); i < widths[c]; ++i) out << ' ';
            out << " |";
        }
        out << "\n";
    };

    border("+", "+", "+");
    printRow(std::vector<std::string>(std::begin(headers), std::end(headers)));
    border("+", "+", "+");
    for (const auto& row : rows) printRow(cellsOf(row));
    border("+", "+", "+");
}

std::vector<SymbolRow> buildRows(const SymbolTable::Scope& scope) {
    std::vector<const Symbol*> symbols;
    symbols.reserve(scope.size());
    for (const auto& entry : scope) symbols.push_back(&entry.second);

    std::sort(symbols.begin(), symbols.end(),
              [](const Symbol* a, const Symbol* b) {
                  if (kindOrder(a->kind) != kindOrder(b->kind))
                      return kindOrder(a->kind) < kindOrder(b->kind);
                  return a->name < b->name;
              });

    std::vector<SymbolRow> rows;
    rows.reserve(symbols.size());
    for (const Symbol* sym : symbols) {
        SymbolRow row;
        row.kind    = kindStr(sym->kind);
        row.name    = sym->name;
        row.type    = signatureText(*sym);
        row.slot    = (sym->kind == SymKind::VAR || sym->kind == SymKind::PARAM)
                          ? std::to_string(sym->localIndex)
                          : "-";
        row.line    = numOrDash(sym->line);
        row.details = detailsText(*sym);
        rows.push_back(std::move(row));
    }
    return rows;
}

void printScopeHeader(std::ostream& out,
                      int id,
                      int depth,
                      const std::string& label,
                      size_t symbolCount) {
    std::ostringstream title;
    title << "Scope[" << id << "] " << label;
    std::string text = title.str();
    if (text.size() < 48) text.append(48 - text.size(), ' ');
    out << "  " << text << " (depth " << depth
        << ", " << symbolCount
        << (symbolCount == 1 ? " symbol)" : " symbols)") << "\n";
}

struct Totals {
    int symbols = 0;
    int scopes  = 0;
    int classes = 0;
    int methods = 0;
    int fields  = 0;
    int params  = 0;
    int vars    = 0;
    int aliases = 0;

    void add(const SymbolTable::Scope& scope) {
        ++scopes;
        for (const auto& entry : scope) {
            const Symbol& sym = entry.second;
            ++symbols;
            switch (sym.kind) {
                case SymKind::CLASS:  ++classes; break;
                case SymKind::METHOD: ++methods; break;
                case SymKind::FIELD:  ++fields;  break;
                case SymKind::PARAM:  ++params;  break;
                case SymKind::VAR:    ++vars;    break;
            }
            if (sym.isAlias) ++aliases;
        }
    }
};

void printTotals(std::ostream& out, const Totals& t) {
    out << "  Totals: " << t.symbols << " symbol"
        << (t.symbols == 1 ? "" : "s") << " in " << t.scopes << " scope"
        << (t.scopes == 1 ? "" : "s") << "\n";
    out << "          classes " << t.classes
        << " | methods " << t.methods
        << " | fields " << t.fields
        << " | params " << t.params
        << " | vars " << t.vars << "\n";
    if (t.aliases > 0) {
        out << "          (" << t.aliases
            << " unqualified method alias"
            << (t.aliases == 1 ? "" : "es")
            << "; they point at the same method declaration)\n";
    }
}

} // namespace

// ─────────────────────────────────────────────────────────────────────────────
// SymbolTable
// ─────────────────────────────────────────────────────────────────────────────
SymbolTable::SymbolTable() {
    scopes_.push_back(Scope{});   // global scope
    labels_.push_back("global");
    scopeIds_.push_back(nextScopeId_++);
}

void SymbolTable::enterScope(const std::string& label) {
    scopes_.push_back(Scope{});
    labels_.push_back(label);
    scopeIds_.push_back(nextScopeId_++);
}

void SymbolTable::exitScope() {
    if (scopes_.size() <= 1)
        return;   // never pop the global scope

    // Preserve a snapshot so closed method/block scopes remain visible in the
    // semantic report (declarations are otherwise lost when the scope pops).
    history_.push_back({scopeIds_.back(),
                        (int)scopes_.size() - 1,
                        labels_.back(),
                        scopes_.back()});

    scopes_.pop_back();
    labels_.pop_back();
    scopeIds_.pop_back();
}

bool SymbolTable::declare(const Symbol& sym) {
    auto& cur = scopes_.back();
    if (cur.count(sym.name)) return false;
    cur[sym.name] = sym;
    return true;
}

Symbol* SymbolTable::lookup(const std::string& name) {
    for (int i = (int)scopes_.size()-1; i >= 0; --i) {
        auto it = scopes_[i].find(name);
        if (it != scopes_[i].end()) return &it->second;
    }
    return nullptr;
}

Symbol* SymbolTable::lookupCurrent(const std::string& name) {
    auto it = scopes_.back().find(name);
    if (it != scopes_.back().end()) return &it->second;
    return nullptr;
}

void SymbolTable::dump(std::ostream& out) const {
    out << "=== Symbol Table (open scopes) ===\n\n";

    Totals totals;
    bool printed = false;
    for (size_t i = 0; i < scopes_.size(); ++i) {
        if (scopes_[i].empty()) continue;
        if (printed) out << "\n";
        printScopeHeader(out, scopeIds_[i], (int)i, labels_[i], scopes_[i].size());
        printTable(out, buildRows(scopes_[i]));
        totals.add(scopes_[i]);
        printed = true;
    }
    if (!printed) {
        out << "  (no symbols declared)\n";
    } else {
        out << "\n";
        printTotals(out, totals);
    }
}

void SymbolTable::dumpAll(std::ostream& out) const {
    // Closed scopes plus the scopes that are still open (currently the global
    // scope), ordered by the sequence in which they were created.
    std::vector<ScopeSnapshot> all = history_;
    for (size_t i = 0; i < scopes_.size(); ++i) {
        all.push_back({scopeIds_[i], (int)i, labels_[i], scopes_[i]});
    }
    std::sort(all.begin(), all.end(),
              [](const ScopeSnapshot& a, const ScopeSnapshot& b) {
                  return a.id < b.id;
              });

    out << "=== Symbol Table ===\n\n";

    Totals totals;
    bool printed = false;
    for (const auto& snap : all) {
        if (snap.symbols.empty()) continue;
        if (printed) out << "\n";
        printScopeHeader(out, snap.id, snap.depth, snap.label, snap.symbols.size());
        printTable(out, buildRows(snap.symbols));
        totals.add(snap.symbols);
        printed = true;
    }
    if (!printed) {
        out << "  (no symbols declared)\n";
    } else {
        out << "\n";
        printTotals(out, totals);
    }
}
