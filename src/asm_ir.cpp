#include "asm_ir.h"

#include <fstream>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <cstdint>
#include <vector>
#include <algorithm>
#include <map>

namespace {

// ─────────────────────────────────────────────────────────────────────────────
// Small JSON helpers
// ─────────────────────────────────────────────────────────────────────────────
std::string indent(int n) { return std::string(n * 2, ' '); }

std::string typeStr(const TypeNode& t) {
    std::string s = t.name;
    if (s.empty()) s = "?";
    for (int i = 0; i < t.arrayDim; ++i) s += "[]";
    return s;
}

std::string escapeJson(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (unsigned char c : s) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b";  break;
            case '\f': out += "\\f";  break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:
                if (c < 0x20) {
                    std::ostringstream esc;
                    esc << "\\u" << std::hex << std::setw(4) << std::setfill('0')
                        << (int)c;
                    out += esc.str();
                } else {
                    out += (char)c;
                }
        }
    }
    return out;
}

std::string q(const std::string& s) { return "\"" + escapeJson(s) + "\""; }

std::string number(double v) {
    std::ostringstream ss;
    ss << std::setprecision(9) << v;
    std::string s = ss.str();
    if (s.find('.') == std::string::npos &&
        s.find('e') == std::string::npos &&
        s.find('E') == std::string::npos) {
        s += ".0";
    }
    return s;
}

std::string stringArray(const std::vector<std::string>& items) {
    std::string out = "[";
    for (size_t i = 0; i < items.size(); ++i) {
        if (i) out += ", ";
        out += q(items[i]);
    }
    out += "]";
    return out;
}

// ─────────────────────────────────────────────────────────────────────────────
// Constant folding support
// ─────────────────────────────────────────────────────────────────────────────
struct ConstValue {
    enum Kind { NONE, INT, FLOAT, BOOL, CHAR, STRING } kind = NONE;
    long long i = 0;
    double    f = 0.0;
    bool      b = false;
    std::string s;
};

bool evalConst(ExprNode* e, ConstValue& out);

bool evalStringConcat(ExprNode* e, ConstValue& out) {
    // Only fold when both operands are compile-time constants of a type whose
    // Java string form is unambiguous (skip float to avoid formatting drift).
    ConstValue l, r;
    if (!evalConst(static_cast<BinaryExpr*>(e)->left, l))  return false;
    if (!evalConst(static_cast<BinaryExpr*>(e)->right, r)) return false;

    auto toStr = [](const ConstValue& v, std::string& s) -> bool {
        switch (v.kind) {
            case ConstValue::STRING: s = v.s; return true;
            case ConstValue::INT:    s = std::to_string(v.i); return true;
            case ConstValue::BOOL:   s = v.b ? "true" : "false"; return true;
            case ConstValue::CHAR:   s = std::string(1, (char)v.i); return true;
            default: return false;
        }
    };

    std::string ls, rs;
    if (!toStr(l, ls) || !toStr(r, rs)) return false;
    out.kind = ConstValue::STRING;
    out.s = ls + rs;
    return true;
}

bool evalConst(ExprNode* e, ConstValue& out) {
    if (!e) return false;

    if (auto* x = dynamic_cast<IntLiteral*>(e)) {
        out.kind = ConstValue::INT; out.i = x->value; return true;
    }
    if (auto* x = dynamic_cast<FloatLiteral*>(e)) {
        out.kind = ConstValue::FLOAT; out.f = x->value; return true;
    }
    if (auto* x = dynamic_cast<BoolLiteral*>(e)) {
        out.kind = ConstValue::BOOL; out.b = x->value; return true;
    }
    if (auto* x = dynamic_cast<CharLiteral*>(e)) {
        out.kind = ConstValue::CHAR; out.i = (unsigned char)x->value; return true;
    }
    if (auto* x = dynamic_cast<StringLiteral*>(e)) {
        out.kind = ConstValue::STRING; out.s = x->value; return true;
    }
    if (auto* x = dynamic_cast<BinaryExpr*>(e)) {
        if (x->op == "+" && x->resolvedType.name == "String") {
            return evalStringConcat(e, out);
        }

        ConstValue l, r;
        if (!evalConst(x->left, l) || !evalConst(x->right, r)) return false;

        auto numeric = [](const ConstValue& v) {
            return v.kind == ConstValue::INT || v.kind == ConstValue::FLOAT ||
                   v.kind == ConstValue::CHAR;
        };
        auto asDouble = [](const ConstValue& v) {
            if (v.kind == ConstValue::FLOAT) return v.f;
            return (double)v.i;
        };
        auto asLong = [](const ConstValue& v) {
            return (v.kind == ConstValue::FLOAT) ? (long long)v.f : v.i;
        };

        const std::string& op = x->op;

        if (op == "&&" || op == "||") {
            bool lb = (l.kind == ConstValue::BOOL) ? l.b : (l.kind == ConstValue::INT && l.i != 0);
            bool rb = (r.kind == ConstValue::BOOL) ? r.b : (r.kind == ConstValue::INT && r.i != 0);
            out.kind = ConstValue::BOOL;
            out.b = (op == "&&") ? (lb && rb) : (lb || rb);
            return true;
        }

        if (op == "==" || op == "!=") {
            bool equal = false;
            if (l.kind == ConstValue::STRING && r.kind == ConstValue::STRING) {
                equal = (l.s == r.s);
            } else if (numeric(l) && numeric(r)) {
                equal = (asDouble(l) == asDouble(r));
            } else if (l.kind == ConstValue::BOOL && r.kind == ConstValue::BOOL) {
                equal = (l.b == r.b);
            } else {
                return false;
            }
            out.kind = ConstValue::BOOL;
            out.b = (op == "==") ? equal : !equal;
            return true;
        }

        if (op == "<" || op == "<=" || op == ">" || op == ">=") {
            if (!numeric(l) || !numeric(r)) return false;
            double a = asDouble(l), b = asDouble(r);
            out.kind = ConstValue::BOOL;
            if (op == "<")  out.b = a <  b;
            if (op == "<=") out.b = a <= b;
            if (op == ">")  out.b = a >  b;
            if (op == ">=") out.b = a >= b;
            return true;
        }

        if (op == "+" || op == "-" || op == "*" || op == "/" || op == "%") {
            if (!numeric(l) || !numeric(r)) return false;
            bool floatResult = (x->resolvedType.name == "float" ||
                                l.kind == ConstValue::FLOAT ||
                                r.kind == ConstValue::FLOAT);
            if (floatResult) {
                double a = asDouble(l), b = asDouble(r);
                if ((op == "/" || op == "%") && b == 0.0) return false;
                out.kind = ConstValue::FLOAT;
                if (op == "+") out.f = a + b;
                else if (op == "-") out.f = a - b;
                else if (op == "*") out.f = a * b;
                else if (op == "/") out.f = a / b;
                else                out.f = std::fmod(a, b);
            } else {
                long long a = asLong(l), b = asLong(r);
                if ((op == "/" || op == "%") && b == 0) return false;
                out.kind = ConstValue::INT;
                if (op == "+") out.i = a + b;
                else if (op == "-") out.i = a - b;
                else if (op == "*") out.i = a * b;
                else if (op == "/") out.i = a / b;
                else                out.i = a % b;
            }
            return true;
        }
        return false;
    }

    if (auto* x = dynamic_cast<UnaryExpr*>(e)) {
        ConstValue v;
        if (!evalConst(x->operand, v)) return false;
        if (x->op == "+") { out = v; return true; }
        if (x->op == "-") {
            if (v.kind == ConstValue::INT || v.kind == ConstValue::CHAR) {
                out.kind = ConstValue::INT; out.i = -v.i; return true;
            }
            if (v.kind == ConstValue::FLOAT) {
                out.kind = ConstValue::FLOAT; out.f = -v.f; return true;
            }
            return false;
        }
        if (x->op == "!") {
            if (v.kind == ConstValue::BOOL) {
                out.kind = ConstValue::BOOL; out.b = !v.b; return true;
            }
            return false;
        }
        if (x->op == "~") {
            if (v.kind == ConstValue::INT || v.kind == ConstValue::CHAR) {
                out.kind = ConstValue::INT; out.i = ~v.i; return true;
            }
            return false;
        }
        return false;
    }

    if (auto* x = dynamic_cast<CastExpr*>(e)) {
        ConstValue v;
        if (!evalConst(x->expr, v)) return false;
        if (v.kind == ConstValue::FLOAT && x->castTo.name == "int") {
            out.kind = ConstValue::INT; out.i = (long long)v.f; return true;
        }
        if (v.kind == ConstValue::INT && x->castTo.name == "float") {
            out.kind = ConstValue::FLOAT; out.f = (double)v.i; return true;
        }
        if (x->castTo.name == "char" &&
            (v.kind == ConstValue::INT || v.kind == ConstValue::CHAR)) {
            out.kind = ConstValue::CHAR; out.i = v.i & 0xFFFF; return true;
        }
        if (x->castTo.name == "int" &&
            (v.kind == ConstValue::INT || v.kind == ConstValue::CHAR)) {
            out.kind = ConstValue::INT; out.i = v.i; return true;
        }
        if (x->castTo.name == "boolean" && v.kind == ConstValue::BOOL) {
            out = v; return true;
        }
        return false;
    }

    if (auto* x = dynamic_cast<TernaryExpr*>(e)) {
        ConstValue c;
        if (!evalConst(x->cond, c)) return false;
        if (c.kind != ConstValue::BOOL) return false;
        return evalConst(c.b ? x->thenExpr : x->elseExpr, out);
    }

    return false;
}

std::string literalJson(const ConstValue& v, const TypeNode& type) {
    std::string t = q(typeStr(type));
    switch (v.kind) {
        case ConstValue::INT:
            return "{\"k\": \"int\", \"v\": " + std::to_string(v.i) +
                   ", \"type\": " + t + "}";
        case ConstValue::FLOAT:
            return "{\"k\": \"float\", \"v\": " + number(v.f) +
                   ", \"type\": " + t + "}";
        case ConstValue::BOOL:
            return std::string("{\"k\": \"bool\", \"v\": ") +
                   (v.b ? "true" : "false") + ", \"type\": " + t + "}";
        case ConstValue::CHAR:
            return "{\"k\": \"char\", \"v\": " + std::to_string(v.i) +
                   ", \"type\": " + t + "}";
        case ConstValue::STRING:
            return "{\"k\": \"string\", \"v\": " + q(v.s) +
                   ", \"type\": " + t + "}";
        default:
            return "{\"k\": \"null\", \"type\": " + t + "}";
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Expression / statement serialization
// ─────────────────────────────────────────────────────────────────────────────
std::string exprJson(ExprNode* e, int ind);
std::string stmtJson(StmtNode* s, int ind);

std::string exprTypeJson(ExprNode* e) {
    return q(e ? typeStr(e->resolvedType) : std::string("?"));
}

std::string exprJson(ExprNode* e, int ind) {
    if (!e) return "null";

    ConstValue folded;
    if (evalConst(e, folded)) {
        return literalJson(folded, e->resolvedType);
    }

    const std::string pad = indent(ind);
    const std::string pad2 = indent(ind + 1);
    const std::string t = exprTypeJson(e);

    if (auto* x = dynamic_cast<IntLiteral*>(e)) {
        return "{\"k\": \"int\", \"v\": " + std::to_string(x->value) +
               ", \"type\": " + t + "}";
    }
    if (auto* x = dynamic_cast<FloatLiteral*>(e)) {
        return "{\"k\": \"float\", \"v\": " + number(x->value) +
               ", \"type\": " + t + "}";
    }
    if (auto* x = dynamic_cast<BoolLiteral*>(e)) {
        return std::string("{\"k\": \"bool\", \"v\": ") +
               (x->value ? "true" : "false") + ", \"type\": " + t + "}";
    }
    if (auto* x = dynamic_cast<CharLiteral*>(e)) {
        return "{\"k\": \"char\", \"v\": " +
               std::to_string((int)(unsigned char)x->value) +
               ", \"type\": " + t + "}";
    }
    if (auto* x = dynamic_cast<StringLiteral*>(e)) {
        return "{\"k\": \"string\", \"v\": " + q(x->value) +
               ", \"type\": " + t + "}";
    }
    if (dynamic_cast<NullLiteral*>(e)) {
        return "{\"k\": \"null\", \"type\": " + t + "}";
    }
    if (auto* x = dynamic_cast<IdentExpr*>(e)) {
        return "{\"k\": \"ident\", \"name\": " + q(x->name) +
               ", \"type\": " + t + "}";
    }
    if (auto* x = dynamic_cast<BinaryExpr*>(e)) {
        return "{\n" + pad2 + "\"k\": \"binary\",\n" +
               pad2 + "\"op\": " + q(x->op) + ",\n" +
               pad2 + "\"left\": " + exprJson(x->left, ind + 1) + ",\n" +
               pad2 + "\"right\": " + exprJson(x->right, ind + 1) + ",\n" +
               pad2 + "\"type\": " + t + "\n" + pad + "}";
    }
    if (auto* x = dynamic_cast<UnaryExpr*>(e)) {
        return "{\n" + pad2 + "\"k\": \"unary\",\n" +
               pad2 + "\"op\": " + q(x->op) + ",\n" +
               pad2 + "\"postfix\": " + (x->postfix ? "true" : "false") + ",\n" +
               pad2 + "\"operand\": " + exprJson(x->operand, ind + 1) + ",\n" +
               pad2 + "\"type\": " + t + "\n" + pad + "}";
    }
    if (auto* x = dynamic_cast<AssignExpr*>(e)) {
        return "{\n" + pad2 + "\"k\": \"assign\",\n" +
               pad2 + "\"op\": " + q(x->op) + ",\n" +
               pad2 + "\"target\": " + exprJson(x->target, ind + 1) + ",\n" +
               pad2 + "\"value\": " + exprJson(x->value, ind + 1) + ",\n" +
               pad2 + "\"type\": " + t + "\n" + pad + "}";
    }
    if (auto* x = dynamic_cast<CastExpr*>(e)) {
        return "{\n" + pad2 + "\"k\": \"cast\",\n" +
               pad2 + "\"to\": " + q(typeStr(x->castTo)) + ",\n" +
               pad2 + "\"expr\": " + exprJson(x->expr, ind + 1) + ",\n" +
               pad2 + "\"type\": " + t + "\n" + pad + "}";
    }
    if (auto* x = dynamic_cast<MethodCallExpr*>(e)) {
        std::string args = "[";
        for (size_t i = 0; i < x->args.size(); ++i) {
            if (i) args += ",\n" + pad2 + "  ";
            args += exprJson(x->args[i], ind + 2);
        }
        args += "]";
        return "{\n" + pad2 + "\"k\": \"call\",\n" +
               pad2 + "\"object\": " + (x->object ? exprJson(x->object, ind + 1) : "null") + ",\n" +
               pad2 + "\"name\": " + q(x->methodName) + ",\n" +
               pad2 + "\"args\": " + args + ",\n" +
               pad2 + "\"type\": " + t + "\n" + pad + "}";
    }
    if (auto* x = dynamic_cast<ArrayAccessExpr*>(e)) {
        return "{\n" + pad2 + "\"k\": \"arrayaccess\",\n" +
               pad2 + "\"array\": " + exprJson(x->array, ind + 1) + ",\n" +
               pad2 + "\"index\": " + exprJson(x->index, ind + 1) + ",\n" +
               pad2 + "\"type\": " + t + "\n" + pad + "}";
    }
    if (auto* x = dynamic_cast<NewObjectExpr*>(e)) {
        std::string args = "[";
        for (size_t i = 0; i < x->args.size(); ++i) {
            if (i) args += ",\n" + pad2 + "  ";
            args += exprJson(x->args[i], ind + 2);
        }
        args += "]";
        return "{\n" + pad2 + "\"k\": \"newobj\",\n" +
               pad2 + "\"class\": " + q(x->className) + ",\n" +
               pad2 + "\"args\": " + args + ",\n" +
               pad2 + "\"type\": " + t + "\n" + pad + "}";
    }
    if (auto* x = dynamic_cast<NewArrayExpr*>(e)) {
        return "{\n" + pad2 + "\"k\": \"newarray\",\n" +
               pad2 + "\"elem\": " + q(typeStr(x->elemType)) + ",\n" +
               pad2 + "\"size\": " + exprJson(x->size, ind + 1) + ",\n" +
               pad2 + "\"type\": " + t + "\n" + pad + "}";
    }
    if (auto* x = dynamic_cast<FieldAccessExpr*>(e)) {
        return "{\n" + pad2 + "\"k\": \"field\",\n" +
               pad2 + "\"object\": " + exprJson(x->object, ind + 1) + ",\n" +
               pad2 + "\"field\": " + q(x->field) + ",\n" +
               pad2 + "\"type\": " + t + "\n" + pad + "}";
    }
    if (auto* x = dynamic_cast<TernaryExpr*>(e)) {
        return "{\n" + pad2 + "\"k\": \"ternary\",\n" +
               pad2 + "\"cond\": " + exprJson(x->cond, ind + 1) + ",\n" +
               pad2 + "\"then\": " + exprJson(x->thenExpr, ind + 1) + ",\n" +
               pad2 + "\"else\": " + exprJson(x->elseExpr, ind + 1) + ",\n" +
               pad2 + "\"type\": " + t + "\n" + pad + "}";
    }

    return "{\"k\": \"null\", \"type\": " + t + "}";
}

bool stmtTerminates(StmtNode* s) {
    if (!s) return false;
    if (dynamic_cast<ReturnStmt*>(s))  return true;
    if (dynamic_cast<BreakStmt*>(s))   return true;
    if (dynamic_cast<ContinueStmt*>(s)) return true;
    if (auto* b = dynamic_cast<Block*>(s)) {
        if (b->stmts.empty()) return false;
        return stmtTerminates(b->stmts.back());
    }
    if (auto* i = dynamic_cast<IfStmt*>(s)) {
        return i->elseBranch && stmtTerminates(i->thenBranch) &&
               stmtTerminates(i->elseBranch);
    }
    return false;
}

std::string stmtJson(StmtNode* s, int ind) {
    const std::string pad = indent(ind);
    const std::string pad2 = indent(ind + 1);

    if (!s) return "{\"k\": \"empty\"}";

    if (auto* b = dynamic_cast<Block*>(s)) {
        std::string out = "{\n" + pad2 + "\"k\": \"block\",\n" +
                          pad2 + "\"stmts\": [";
        bool first = true;
        for (auto* child : b->stmts) {
            if (!child) continue;
            if (!first) out += ",";
            out += "\n" + indent(ind + 2) + stmtJson(child, ind + 2);
            first = false;
            if (stmtTerminates(child)) break;   // unreachable code removal
        }
        if (!first) out += "\n" + pad2;
        out += "]\n" + pad + "}";
        return out;
    }
    if (auto* x = dynamic_cast<VarDeclStmt*>(s)) {
        return "{\n" + pad2 + "\"k\": \"vardecl\",\n" +
               pad2 + "\"type\": " + q(typeStr(x->type)) + ",\n" +
               pad2 + "\"name\": " + q(x->name) + ",\n" +
               pad2 + "\"init\": " + exprJson(x->init, ind + 1) + ",\n" +
               pad2 + "\"line\": " + std::to_string(x->line) + "\n" + pad + "}";
    }
    if (auto* x = dynamic_cast<ExprStmt*>(s)) {
        return "{\n" + pad2 + "\"k\": \"expr\",\n" +
               pad2 + "\"expr\": " + exprJson(x->expr, ind + 1) + "\n" + pad + "}";
    }
    if (auto* x = dynamic_cast<IfStmt*>(s)) {
        ConstValue c;
        if (evalConst(x->cond, c) && c.kind == ConstValue::BOOL) {
            // Dead-branch elimination: keep only the live path.
            StmtNode* live = c.b ? x->thenBranch : x->elseBranch;
            return stmtJson(live, ind);
        }
        return "{\n" + pad2 + "\"k\": \"if\",\n" +
               pad2 + "\"cond\": " + exprJson(x->cond, ind + 1) + ",\n" +
               pad2 + "\"then\": " + stmtJson(x->thenBranch, ind + 1) + ",\n" +
               pad2 + "\"else\": " + (x->elseBranch ? stmtJson(x->elseBranch, ind + 1) : "null") +
               "\n" + pad + "}";
    }
    if (auto* x = dynamic_cast<WhileStmt*>(s)) {
        ConstValue c;
        if (evalConst(x->cond, c) && c.kind == ConstValue::BOOL && !c.b) {
            return "{\"k\": \"empty\"}";
        }
        return "{\n" + pad2 + "\"k\": \"while\",\n" +
               pad2 + "\"cond\": " + exprJson(x->cond, ind + 1) + ",\n" +
               pad2 + "\"body\": " + stmtJson(x->body, ind + 1) + "\n" + pad + "}";
    }
    if (auto* x = dynamic_cast<ForStmt*>(s)) {
        ConstValue c;
        if (x->cond && evalConst(x->cond, c) &&
            c.kind == ConstValue::BOOL && !c.b) {
            // The loop body never runs; preserve the initializer if present.
            if (x->init) return stmtJson(x->init, ind);
            return "{\"k\": \"empty\"}";
        }
        return "{\n" + pad2 + "\"k\": \"for\",\n" +
               pad2 + "\"init\": " + (x->init ? stmtJson(x->init, ind + 1) : "null") + ",\n" +
               pad2 + "\"cond\": " + exprJson(x->cond, ind + 1) + ",\n" +
               pad2 + "\"update\": " + exprJson(x->update, ind + 1) + ",\n" +
               pad2 + "\"body\": " + stmtJson(x->body, ind + 1) + "\n" + pad + "}";
    }
    if (auto* x = dynamic_cast<ReturnStmt*>(s)) {
        return "{\n" + pad2 + "\"k\": \"return\",\n" +
               pad2 + "\"value\": " + exprJson(x->value, ind + 1) + "\n" + pad + "}";
    }
    if (dynamic_cast<BreakStmt*>(s))    return "{\"k\": \"break\"}";
    if (dynamic_cast<ContinueStmt*>(s)) return "{\"k\": \"continue\"}";

    return "{\"k\": \"empty\"}";
}

std::string methodJson(MethodDecl* m, int ind) {
    const std::string pad = indent(ind);
    const std::string pad2 = indent(ind + 1);

    std::string params = "[";
    for (size_t i = 0; i < m->params.size(); ++i) {
        if (i) params += ", ";
        params += "{\"name\": " + q(m->params[i].name) +
                  ", \"type\": " + q(typeStr(m->params[i].type)) + "}";
    }
    params += "]";

    return "{\n" + pad2 + "\"name\": " + q(m->name) + ",\n" +
           pad2 + "\"returnType\": " + q(typeStr(m->returnType)) + ",\n" +
           pad2 + "\"params\": " + params + ",\n" +
           pad2 + "\"modifiers\": " + stringArray(m->modifiers) + ",\n" +
           pad2 + "\"line\": " + std::to_string(m->line) + ",\n" +
           pad2 + "\"body\": " +
           (m->body ? stmtJson(m->body, ind + 1) : std::string("null")) +
           "\n" + pad + "}";
}

std::string fieldJson(FieldDecl* f, int ind) {
    const std::string pad = indent(ind);
    const std::string pad2 = indent(ind + 1);
    return "{\n" + pad2 + "\"name\": " + q(f->name) + ",\n" +
           pad2 + "\"type\": " + q(typeStr(f->type)) + ",\n" +
           pad2 + "\"modifiers\": " + stringArray(f->modifiers) + ",\n" +
           pad2 + "\"line\": " + std::to_string(f->line) + ",\n" +
           pad2 + "\"init\": " + exprJson(f->init, ind + 1) + "\n" + pad + "}";
}

std::string classJson(ClassDecl* c, int ind) {
    const std::string pad = indent(ind);
    const std::string pad2 = indent(ind + 1);

    std::string fields = "[";
    for (size_t i = 0; i < c->fields.size(); ++i) {
        if (i) fields += ",";
        fields += "\n" + indent(ind + 2) + fieldJson(c->fields[i], ind + 2);
    }
    if (!c->fields.empty()) fields += "\n" + pad2;
    fields += "]";

    std::string methods = "[";
    for (size_t i = 0; i < c->methods.size(); ++i) {
        if (i) methods += ",";
        methods += "\n" + indent(ind + 2) + methodJson(c->methods[i], ind + 2);
    }
    if (!c->methods.empty()) methods += "\n" + pad2;
    methods += "]";

    return "{\n" + pad2 + "\"name\": " + q(c->name) + ",\n" +
           pad2 + "\"super\": " + q(c->superClass) + ",\n" +
           pad2 + "\"modifiers\": " + stringArray(c->modifiers) + ",\n" +
           pad2 + "\"fields\": " + fields + ",\n" +
           pad2 + "\"methods\": " + methods + "\n" + pad + "}";
}

} // namespace

// ─────────────────────────────────────────────────────────────────────────────
// Public entry point
// ─────────────────────────────────────────────────────────────────────────────
bool writeTypedIR(ProgramNode* program,
                  const std::string& path,
                  std::string& error) {
    if (!program) {
        error = "no program AST";
        return false;
    }

    std::ostringstream out;
    out << "{\n";
    out << "  \"format\": \"javacc-typed-ir\",\n";
    out << "  \"version\": 1,\n";
    out << "  \"classes\": [";
    for (size_t i = 0; i < program->classes.size(); ++i) {
        if (i) out << ",";
        out << "\n" << indent(2) << classJson(program->classes[i], 2);
    }
    if (!program->classes.empty()) out << "\n  ";
    out << "]\n";
    out << "}\n";

    std::ofstream f(path, std::ios::binary);
    if (!f) {
        error = "cannot open " + path;
        return false;
    }
    f << out.str();
    if (!f) {
        error = "write failed for " + path;
        return false;
    }
    return true;
}

// ─────────────────────────────────────────────────────────────────────────────
// Optimized-IR JSON export (input for the IR-driven ASM backend)
// ─────────────────────────────────────────────────────────────────────────────
namespace {

std::string modifiersJson(const std::string& mods) {
    std::ostringstream out;
    out << "[";
    std::istringstream in(mods);
    std::string mod;
    bool first = true;
    while (in >> mod) {
        if (!first) out << ", ";
        out << q(mod);
        first = false;
    }
    out << "]";
    return out.str();
}

std::string instrJson(const IRInstr& i, int ind) {
    std::ostringstream out;
    out << indent(ind) << "{";
    out << "\"op\": " << q(IRProgram::opcodeStr(i.op));
    out << ", \"result\": " << q(i.result);
    out << ", \"arg1\": " << q(i.arg1);
    out << ", \"arg2\": " << q(i.arg2);
    out << ", \"resultType\": " << q(i.resultType);
    out << ", \"arg1Type\": " << q(i.arg1Type);
    out << ", \"arg2Type\": " << q(i.arg2Type);
    out << ", \"line\": " << i.line;
    out << "}";
    return out.str();
}

} // namespace

bool writeOptimizedIRJson(const IRProgram& ir,
                          const std::string& path,
                          std::string& error) {
    // Group instruction streams by "Class#method" using the method boundaries.
    std::map<std::string, std::vector<const IRInstr*>> codeByMethod;
    std::string currentClass;
    std::string currentMethod;
    std::string currentKey;

    for (const IRInstr& i : ir.instrs) {
        switch (i.op) {
            case IROpcode::CLASS_BEGIN:
                currentClass = i.result;
                break;
            case IROpcode::CLASS_END:
                currentClass.clear();
                break;
            case IROpcode::METHOD_BEGIN: {
                // result is "Class.method"
                std::string full = i.result;
                std::string::size_type dot = full.find_last_of('.');
                currentMethod = (dot == std::string::npos) ? full : full.substr(dot + 1);
                currentKey = currentClass + "#" + currentMethod;
                break;
            }
            case IROpcode::METHOD_END:
                currentKey.clear();
                currentMethod.clear();
                break;
            case IROpcode::FIELD_DECL:
                break;
            default:
                if (!currentKey.empty()) {
                    codeByMethod[currentKey].push_back(&i);
                }
                break;
        }
    }

    std::ostringstream out;
    out << "{\n";
    out << "  \"format\": \"javacc-optimized-ir\",\n";
    out << "  \"version\": 2,\n";
    out << "  \"classes\": [";

    for (size_t c = 0; c < ir.classes.size(); ++c) {
        const IRClassInfo& cls = ir.classes[c];
        if (c) out << ",";
        out << "\n    {\n";
        out << "      \"name\": " << q(cls.name) << ",\n";
        out << "      \"super\": " << q(cls.superName) << ",\n";
        out << "      \"modifiers\": " << modifiersJson(cls.modifiers) << ",\n";

        out << "      \"fields\": [";
        for (size_t f = 0; f < cls.fields.size(); ++f) {
            const IRFieldInfo& fld = cls.fields[f];
            if (f) out << ", ";
            out << "{\"name\": " << q(fld.name)
                << ", \"type\": " << q(fld.type)
                << ", \"modifiers\": " << modifiersJson(fld.modifiers) << "}";
        }
        out << "],\n";

        out << "      \"methods\": [";
        for (size_t m = 0; m < cls.methods.size(); ++m) {
            const IRMethodInfo& meth = cls.methods[m];
            if (m) out << ",";
            out << "\n        {\n";
            out << "          \"name\": " << q(meth.name) << ",\n";
            out << "          \"returnType\": " << q(meth.returnType) << ",\n";
            out << "          \"modifiers\": " << modifiersJson(meth.modifiers) << ",\n";

            out << "          \"params\": [";
            for (size_t p = 0; p < meth.params.size(); ++p) {
                if (p) out << ", ";
                out << "{\"name\": " << q(meth.params[p].name)
                    << ", \"type\": " << q(meth.params[p].type) << "}";
            }
            out << "],\n";

            out << "          \"varTypes\": {";
            bool firstVar = true;
            for (const auto& kv : meth.varTypes) {
                if (!firstVar) out << ", ";
                out << q(kv.first) << ": " << q(kv.second);
                firstVar = false;
            }
            out << "},\n";

            std::string key = cls.name + "#" + meth.name;
            auto it = codeByMethod.find(key);
            out << "          \"code\": [";
            if (it != codeByMethod.end() && !it->second.empty()) {
                out << "\n";
                for (size_t k = 0; k < it->second.size(); ++k) {
                    if (k) out << ",\n";
                    out << instrJson(*it->second[k], 6);
                }
                out << "\n          ";
            }
            out << "]\n";
            out << "        }";
        }
        if (!cls.methods.empty()) out << "\n      ";
        out << "]\n";
        out << "    }";
    }
    if (!ir.classes.empty()) out << "\n  ";
    out << "]\n";
    out << "}\n";

    std::ofstream f(path, std::ios::binary);
    if (!f) {
        error = "cannot open " + path;
        return false;
    }
    f << out.str();
    if (!f) {
        error = "write failed for " + path;
        return false;
    }
    return true;
}
