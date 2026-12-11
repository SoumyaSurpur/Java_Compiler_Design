#include "ir.h"
#include <sstream>
#include <algorithm>

// ─────────────────────────────────────────────────────────────────────────────
// Opcode to string
// ─────────────────────────────────────────────────────────────────────────────
std::string IRProgram::opcodeStr(IROpcode op) {
    switch(op) {
        case IROpcode::ADD:         return "ADD";
        case IROpcode::SUB:         return "SUB";
        case IROpcode::MUL:         return "MUL";
        case IROpcode::DIV:         return "DIV";
        case IROpcode::MOD:         return "MOD";
        case IROpcode::NEG:         return "NEG";
        case IROpcode::LT:          return "LT";
        case IROpcode::LE:          return "LE";
        case IROpcode::GT:          return "GT";
        case IROpcode::GE:          return "GE";
        case IROpcode::EQ:          return "EQ";
        case IROpcode::NE:          return "NE";
        case IROpcode::AND:         return "AND";
        case IROpcode::OR:          return "OR";
        case IROpcode::NOT:         return "NOT";
        case IROpcode::ASSIGN:      return "ASSIGN";
        case IROpcode::COPY:        return "COPY";
        case IROpcode::ARR_LOAD:    return "ARR_LOAD";
        case IROpcode::ARR_STORE:   return "ARR_STORE";
        case IROpcode::NEW_ARRAY:   return "NEW_ARRAY";
        case IROpcode::LABEL:       return "LABEL";
        case IROpcode::GOTO:        return "GOTO";
        case IROpcode::IF_TRUE:     return "IF_TRUE";
        case IROpcode::IF_FALSE:    return "IF_FALSE";
        case IROpcode::PARAM:       return "PARAM";
        case IROpcode::CALL:        return "CALL";
        case IROpcode::RETURN:      return "RETURN";
        case IROpcode::RETURN_VOID: return "RETURN_VOID";
        case IROpcode::NEW_OBJ:     return "NEW_OBJ";
        case IROpcode::GET_FIELD:   return "GET_FIELD";
        case IROpcode::PUT_FIELD:   return "PUT_FIELD";
        case IROpcode::CAST_INT:    return "CAST_INT";
        case IROpcode::CAST_FLOAT:  return "CAST_FLOAT";
        case IROpcode::PRINT:       return "PRINT";
        case IROpcode::PRINTLN:     return "PRINTLN";
        case IROpcode::CONCAT:      return "CONCAT";
        case IROpcode::NOP:         return "NOP";
        case IROpcode::CLASS_BEGIN: return "CLASS_BEGIN";
        case IROpcode::CLASS_END:   return "CLASS_END";
        case IROpcode::METHOD_BEGIN:return "METHOD_BEGIN";
        case IROpcode::METHOD_END:  return "METHOD_END";
        case IROpcode::FIELD_DECL:  return "FIELD_DECL";
    }
    return "???";
}

void IRProgram::dump(std::ostream& out) const {
    out << "=== Intermediate Representation (Three-Address Code) ===\n";
    for (auto& i : instrs) {
        if (i.op == IROpcode::LABEL) {
            out << i.result << ":\n";
        } else if (i.op == IROpcode::CLASS_BEGIN) {
            out << "\n.class " << i.result << "\n";
        } else if (i.op == IROpcode::CLASS_END) {
            out << ".end class\n";
        } else if (i.op == IROpcode::METHOD_BEGIN) {
            out << "\n  .method " << i.result << " : " << i.extra << "\n";
        } else if (i.op == IROpcode::METHOD_END) {
            out << "  .end method\n";
        } else if (i.op == IROpcode::FIELD_DECL) {
            out << "  .field " << i.arg1 << " " << i.result << "\n";
        } else {
            out << "    ";
            // Format based on op
            switch (i.op) {
                case IROpcode::ASSIGN:
                case IROpcode::COPY:
                    out << i.result << " = " << i.arg1; break;
                case IROpcode::ADD: out << i.result << " = " << i.arg1 << " + " << i.arg2; break;
                case IROpcode::SUB: out << i.result << " = " << i.arg1 << " - " << i.arg2; break;
                case IROpcode::MUL: out << i.result << " = " << i.arg1 << " * " << i.arg2; break;
                case IROpcode::DIV: out << i.result << " = " << i.arg1 << " / " << i.arg2; break;
                case IROpcode::MOD: out << i.result << " = " << i.arg1 << " % " << i.arg2; break;
                case IROpcode::NEG: out << i.result << " = -" << i.arg1; break;
                case IROpcode::LT:  out << i.result << " = " << i.arg1 << " < "  << i.arg2; break;
                case IROpcode::LE:  out << i.result << " = " << i.arg1 << " <= " << i.arg2; break;
                case IROpcode::GT:  out << i.result << " = " << i.arg1 << " > "  << i.arg2; break;
                case IROpcode::GE:  out << i.result << " = " << i.arg1 << " >= " << i.arg2; break;
                case IROpcode::EQ:  out << i.result << " = " << i.arg1 << " == " << i.arg2; break;
                case IROpcode::NE:  out << i.result << " = " << i.arg1 << " != " << i.arg2; break;
                case IROpcode::AND: out << i.result << " = " << i.arg1 << " && " << i.arg2; break;
                case IROpcode::OR:  out << i.result << " = " << i.arg1 << " || " << i.arg2; break;
                case IROpcode::NOT: out << i.result << " = !" << i.arg1; break;
                case IROpcode::GOTO:     out << "goto " << i.result; break;
                case IROpcode::IF_TRUE:  out << "if " << i.arg1 << " goto " << i.result; break;
                case IROpcode::IF_FALSE: out << "iffalse " << i.arg1 << " goto " << i.result; break;
                case IROpcode::PARAM:    out << "param " << i.arg1; break;
                case IROpcode::CALL:     out << i.result << " = call " << i.arg1 << ", " << i.arg2; break;
                case IROpcode::RETURN:   out << "return " << i.arg1; break;
                case IROpcode::RETURN_VOID: out << "return"; break;
                case IROpcode::ARR_LOAD:  out << i.result << " = " << i.arg1 << "[" << i.arg2 << "]"; break;
                case IROpcode::ARR_STORE: out << i.arg1 << "[" << i.arg2 << "] = " << i.result; break;
                case IROpcode::NEW_ARRAY: out << i.result << " = newarray " << i.arg1 << "[" << i.arg2 << "]"; break;
                case IROpcode::NEW_OBJ:   out << i.result << " = newobj " << i.arg1; break;
                case IROpcode::GET_FIELD: out << i.result << " = " << i.arg1 << "." << i.arg2; break;
                case IROpcode::PUT_FIELD: out << i.arg1 << "." << i.arg2 << " = " << i.result; break;
                case IROpcode::CAST_INT:  out << i.result << " = (int)" << i.arg1; break;
                case IROpcode::CAST_FLOAT:out << i.result << " = (float)" << i.arg1; break;
                case IROpcode::PRINT:     out << "print " << i.arg1; break;
                case IROpcode::PRINTLN:   out << "println " << i.arg1; break;
                case IROpcode::CONCAT:    out << i.result << " = " << i.arg1 << " + " << i.arg2 << "  [concat]"; break;
                default:                  out << opcodeStr(i.op) << " " << i.result << " " << i.arg1 << " " << i.arg2;
            }
            out << "\n";
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// IR Generator
// ─────────────────────────────────────────────────────────────────────────────
IRGenerator::IRGenerator(SymbolTable& sym) : sym_(sym) {}

std::string IRGenerator::newTemp(const std::string& type) {
    std::string name = "t" + std::to_string(tempCount_++);
    if (!type.empty()) recordVar(name, type);
    return name;
}

std::string IRGenerator::newLabel() {
    return "L" + std::to_string(labelCount_++);
}

void IRGenerator::recordVar(const std::string& name, const std::string& type) {
    if (name.empty() || type.empty()) return;
    if (currentClassIdx_ < 0 || currentMethodIdx_ < 0) return;
    prog_.classes[currentClassIdx_]
         .methods[currentMethodIdx_]
         .varTypes[name] = type;
}

// ── Backpatching helpers ─────────────────────────────────────────────────
// A jump is emitted with no destination.  The instruction index is stored in
// the unresolved-jump list; patchJump() writes the label once it is known.
int IRGenerator::emitJump(IROpcode op, const std::string& arg1,
                          const std::string& arg1Type) {
    IRInstr i;
    i.op       = op;
    i.arg1     = arg1;
    i.arg1Type = arg1Type;
    // result stays empty until backpatched
    prog_.emit(i);

    JumpPatch patch;
    patch.instrIndex = (int)prog_.instrs.size() - 1;
    unresolvedJumps_.push_back(patch);
    return (int)unresolvedJumps_.size() - 1;
}

void IRGenerator::patchJump(int jumpId, const std::string& label) {
    if (jumpId < 0 || jumpId >= (int)unresolvedJumps_.size()) return;
    JumpPatch& patch = unresolvedJumps_[jumpId];
    if (!patch.label.empty()) return;          // already resolved

    prog_.instrs[patch.instrIndex].result = label;
    patch.label = label;
    ++backpatchCount_;
}

void IRGenerator::patchJumps(const std::vector<int>& jumpIds,
                             const std::string& label) {
    for (int id : jumpIds) patchJump(id, label);
}

int IRGenerator::unresolvedJumpCount() const {
    int n = 0;
    for (const auto& patch : unresolvedJumps_) {
        if (patch.label.empty()) ++n;
    }
    return n;
}

IRProgram IRGenerator::generate(ProgramNode* prog) {
    for (auto* cls : prog->classes) genClass(cls);
    return prog_;
}

void IRGenerator::genClass(ClassDecl* cls) {
    currentClass_ = cls->name;

    IRClassInfo ci;
    ci.name      = cls->name;
    ci.superName = cls->superClass;
    for (const auto& m : cls->modifiers) {
        if (!ci.modifiers.empty()) ci.modifiers += " ";
        ci.modifiers += m;
    }
    prog_.classes.push_back(ci);
    currentClassIdx_ = (int)prog_.classes.size() - 1;

    prog_.emit({IROpcode::CLASS_BEGIN, cls->name});

    for (auto* f : cls->fields) {
        IRFieldInfo fi;
        fi.name = f->name;
        fi.type = f->type.str();
        for (const auto& m : f->modifiers) {
            if (!fi.modifiers.empty()) fi.modifiers += " ";
            fi.modifiers += m;
        }
        prog_.classes[currentClassIdx_].fields.push_back(fi);
        prog_.emit({IROpcode::FIELD_DECL, f->name, f->type.str()});
    }

    for (auto* m : cls->methods) genMethod(m, cls->name);
    prog_.emit({IROpcode::CLASS_END, cls->name});
}

void IRGenerator::genMethod(MethodDecl* m, const std::string& className) {
    loopStack_.clear();

    IRMethodInfo mi;
    mi.name       = m->name;
    mi.returnType = m->returnType.str();
    for (const auto& mod : m->modifiers) {
        if (!mi.modifiers.empty()) mi.modifiers += " ";
        mi.modifiers += mod;
    }
    for (const auto& p : m->params) {
        IRParamInfo pi;
        pi.name = p.name;
        pi.type = p.type.str();
        mi.params.push_back(pi);
        mi.varTypes[p.name] = p.type.str();
    }
    prog_.classes[currentClassIdx_].methods.push_back(mi);
    currentMethodIdx_ = (int)prog_.classes[currentClassIdx_].methods.size() - 1;

    // Build method signature descriptor for display
    std::string sig = "(";
    for (int i=0;i<(int)m->params.size();++i) {
        if (i) sig += ", ";
        sig += m->params[i].type.str() + " " + m->params[i].name;
    }
    sig += ") -> " + m->returnType.str();
    prog_.emit({IROpcode::METHOD_BEGIN, className + "." + m->name, "", "", sig});

    if (m->body) genBlock(m->body);

    // Ensure a terminal void return only for void methods.  Non-void methods
    // are expected to end with an explicit RETURN; the backend adds a safe
    // default return for malformed paths.
    if (m->returnType.str() == "void") {
        prog_.emit({IROpcode::RETURN_VOID, ""});
    }
    prog_.emit({IROpcode::METHOD_END, className + "." + m->name});

    currentMethodIdx_ = -1;
}

void IRGenerator::genBlock(Block* block) {
    for (auto* s : block->stmts) genStmt(s);
}

void IRGenerator::genStmt(StmtNode* stmt) {
    if (!stmt) return;

    if (auto* s = dynamic_cast<VarDeclStmt*>(stmt)) {
        recordVar(s->name, s->type.str());
        if (s->init) {
            std::string v = genExpr(s->init);
            prog_.emit({IROpcode::ASSIGN, s->name, v});
            prog_.instrs.back().resultType = s->type.str();
            prog_.instrs.back().arg1Type   = s->init->resolvedType.str();
        } else {
            // Default initialization
            std::string defVal = "0";
            if (s->type.name == "float") defVal = "0.0";
            else if (s->type.name == "boolean") defVal = "false";
            else if (s->type.name == "String") defVal = "\"\"";
            prog_.emit({IROpcode::ASSIGN, s->name, defVal});
            prog_.instrs.back().resultType = s->type.str();
            prog_.instrs.back().arg1Type   = s->type.str();
        }
    } else if (auto* s = dynamic_cast<ExprStmt*>(stmt)) {
        if (s->expr) genExpr(s->expr);
    } else if (auto* s = dynamic_cast<IfStmt*>(stmt)) {
        std::string cond = genExpr(s->cond);
        std::string elseLabel = newLabel();
        std::string endLabel  = newLabel();

        // Destination is not known yet: register it for backpatching.
        int toElse = emitJump(IROpcode::IF_FALSE, cond, s->cond->resolvedType.str());

        genStmt(s->thenBranch);
        int toEnd = -1;
        if (s->elseBranch) {
            toEnd = emitJump(IROpcode::GOTO);
        }

        prog_.emit({IROpcode::LABEL, elseLabel});
        patchJump(toElse, elseLabel);

        if (s->elseBranch) {
            genStmt(s->elseBranch);
            prog_.emit({IROpcode::LABEL, endLabel});
            patchJump(toEnd, endLabel);
        }
    } else if (auto* s = dynamic_cast<WhileStmt*>(stmt)) {
        std::string startLabel = newLabel();
        std::string endLabel   = newLabel();
        prog_.emit({IROpcode::LABEL, startLabel});
        std::string cond = genExpr(s->cond);
        int toEnd = emitJump(IROpcode::IF_FALSE, cond, s->cond->resolvedType.str());

        LoopLabels loop;
        loop.breakLabel    = endLabel;
        loop.continueLabel = startLabel;
        loopStack_.push_back(loop);

        genStmt(s->body);

        LoopLabels done = loopStack_.back();
        loopStack_.pop_back();

        prog_.emit({IROpcode::GOTO, startLabel});
        prog_.emit({IROpcode::LABEL, endLabel});
        patchJump(toEnd, endLabel);
        patchJumps(done.breakJumps, endLabel);
        patchJumps(done.continueJumps, startLabel);
    } else if (auto* s = dynamic_cast<ForStmt*>(stmt)) {
        std::string startLabel  = newLabel();
        std::string updateLabel = newLabel();
        std::string endLabel    = newLabel();
        if (s->init) genStmt(s->init);
        prog_.emit({IROpcode::LABEL, startLabel});
        int toEnd = -1;
        if (s->cond) {
            std::string cond = genExpr(s->cond);
            toEnd = emitJump(IROpcode::IF_FALSE, cond, s->cond->resolvedType.str());
        }

        LoopLabels loop;
        loop.breakLabel    = endLabel;
        loop.continueLabel = updateLabel;
        loopStack_.push_back(loop);

        genStmt(s->body);

        LoopLabels done = loopStack_.back();
        loopStack_.pop_back();

        prog_.emit({IROpcode::LABEL, updateLabel});
        patchJumps(done.continueJumps, updateLabel);
        if (s->update) genExpr(s->update);
        prog_.emit({IROpcode::GOTO, startLabel});
        prog_.emit({IROpcode::LABEL, endLabel});
        if (toEnd >= 0) patchJump(toEnd, endLabel);
        patchJumps(done.breakJumps, endLabel);
    } else if (auto* s = dynamic_cast<ReturnStmt*>(stmt)) {
        if (s->value) {
            std::string v = genExpr(s->value);
            prog_.emit({IROpcode::RETURN, "", v});
            prog_.instrs.back().arg1Type = s->value->resolvedType.str();
        } else {
            prog_.emit({IROpcode::RETURN_VOID});
        }
    } else if (auto* s = dynamic_cast<Block*>(stmt)) {
        genBlock(s);
    } else if (dynamic_cast<BreakStmt*>(stmt)) {
        if (!loopStack_.empty()) {
            int id = emitJump(IROpcode::GOTO);
            loopStack_.back().breakJumps.push_back(id);
        }
    } else if (dynamic_cast<ContinueStmt*>(stmt)) {
        if (!loopStack_.empty()) {
            int id = emitJump(IROpcode::GOTO);
            loopStack_.back().continueJumps.push_back(id);
        }
    }
}

std::string IRGenerator::genExpr(ExprNode* expr) {
    if (!expr) return "";

    if (auto* e = dynamic_cast<IntLiteral*>(expr)) {
        return std::to_string(e->value);
    } else if (auto* e = dynamic_cast<FloatLiteral*>(expr)) {
        std::ostringstream ss; ss << e->value; return ss.str();
    } else if (auto* e = dynamic_cast<BoolLiteral*>(expr)) {
        return e->value ? "true" : "false";
    } else if (auto* e = dynamic_cast<CharLiteral*>(expr)) {
        return std::string("'") + e->value + "'";
    } else if (auto* e = dynamic_cast<StringLiteral*>(expr)) {
        return "\"" + e->value + "\"";
    } else if (dynamic_cast<NullLiteral*>(expr)) {
        return "null";
    } else if (auto* e = dynamic_cast<IdentExpr*>(expr)) {
        return e->name;
    } else if (auto* e = dynamic_cast<BinaryExpr*>(expr)) {
        std::string l = genExpr(e->left);
        std::string r = genExpr(e->right);
        std::string resultType = e->resolvedType.name.empty()
                               ? "int" : e->resolvedType.str();
        std::string t = newTemp(resultType);

        IROpcode op;
        bool isConcat = (e->op == "+" && (
            e->left->resolvedType.name == "String" ||
            e->right->resolvedType.name == "String"));

        if (isConcat) {
            prog_.emit({IROpcode::CONCAT, t, l, r});
            prog_.instrs.back().resultType = "String";
            prog_.instrs.back().arg1Type   = e->left->resolvedType.str();
            prog_.instrs.back().arg2Type   = e->right->resolvedType.str();
            return t;
        }

        if      (e->op == "+") op = IROpcode::ADD;
        else if (e->op == "-") op = IROpcode::SUB;
        else if (e->op == "*") op = IROpcode::MUL;
        else if (e->op == "/") op = IROpcode::DIV;
        else if (e->op == "%") op = IROpcode::MOD;
        else if (e->op == "<") op = IROpcode::LT;
        else if (e->op == "<=") op = IROpcode::LE;
        else if (e->op == ">") op = IROpcode::GT;
        else if (e->op == ">=") op = IROpcode::GE;
        else if (e->op == "==") op = IROpcode::EQ;
        else if (e->op == "!=") op = IROpcode::NE;
        else if (e->op == "&&") op = IROpcode::AND;
        else if (e->op == "||") op = IROpcode::OR;
        else op = IROpcode::ADD;

        prog_.emit({op, t, l, r});
        prog_.instrs.back().resultType = resultType;
        prog_.instrs.back().arg1Type   = e->left->resolvedType.str();
        prog_.instrs.back().arg2Type   = e->right->resolvedType.str();
        return t;
    } else if (auto* e = dynamic_cast<UnaryExpr*>(expr)) {
        std::string operand = genExpr(e->operand);
        std::string operandType = e->operand->resolvedType.str();
        std::string resultType  = e->resolvedType.name.empty()
                                ? operandType : e->resolvedType.str();
        std::string t = newTemp(resultType);
        if (e->op == "-")  {
            prog_.emit({IROpcode::NEG, t, operand});
            prog_.instrs.back().resultType = resultType;
            prog_.instrs.back().arg1Type   = operandType;
        } else if (e->op == "!") {
            prog_.emit({IROpcode::NOT, t, operand});
            prog_.instrs.back().resultType = "boolean";
            prog_.instrs.back().arg1Type   = operandType;
        } else if (e->op == "++") {
            std::string one = "1";
            prog_.emit({IROpcode::ADD, t, operand, one});
            prog_.instrs.back().resultType = resultType;
            prog_.instrs.back().arg1Type   = operandType;
            prog_.instrs.back().arg2Type   = "int";
            prog_.emit({IROpcode::ASSIGN, operand, t});
            prog_.instrs.back().resultType = operandType;
            prog_.instrs.back().arg1Type   = resultType;
            return e->postfix ? operand : t;
        } else if (e->op == "--") {
            std::string one = "1";
            prog_.emit({IROpcode::SUB, t, operand, one});
            prog_.instrs.back().resultType = resultType;
            prog_.instrs.back().arg1Type   = operandType;
            prog_.instrs.back().arg2Type   = "int";
            prog_.emit({IROpcode::ASSIGN, operand, t});
            prog_.instrs.back().resultType = operandType;
            prog_.instrs.back().arg1Type   = resultType;
            return e->postfix ? operand : t;
        }
        return t;
    } else if (auto* e = dynamic_cast<AssignExpr*>(expr)) {
        std::string val = genExpr(e->value);
        std::string tgt = genExpr(e->target);
        std::string targetType = e->target->resolvedType.name.empty()
                               ? e->value->resolvedType.str()
                               : e->target->resolvedType.str();
        // Compound assignment
        if (e->op != "=") {
            std::string t = newTemp(targetType);
            IROpcode bop;
            if (e->op == "+=") bop = IROpcode::ADD;
            else if (e->op == "-=") bop = IROpcode::SUB;
            else if (e->op == "*=") bop = IROpcode::MUL;
            else bop = IROpcode::DIV;
            prog_.emit({bop, t, tgt, val});
            prog_.instrs.back().resultType = targetType;
            prog_.instrs.back().arg1Type   = targetType;
            prog_.instrs.back().arg2Type   = e->value->resolvedType.str();
            val = t;
        }
        // Check if target is array access
        if (auto* aa = dynamic_cast<ArrayAccessExpr*>(e->target)) {
            std::string arr = genExpr(aa->array);
            std::string idx = genExpr(aa->index);
            prog_.emit({IROpcode::ARR_STORE, val, arr, idx});
            prog_.instrs.back().resultType = e->value->resolvedType.str();
            prog_.instrs.back().arg1Type   = aa->array->resolvedType.str();
            prog_.instrs.back().arg2Type   = "int";
        } else if (auto* fa = dynamic_cast<FieldAccessExpr*>(e->target)) {
            std::string obj = genExpr(fa->object);
            prog_.emit({IROpcode::PUT_FIELD, val, obj, fa->field});
            prog_.instrs.back().resultType = e->value->resolvedType.str();
            prog_.instrs.back().arg1Type   = fa->object->resolvedType.str();
            prog_.instrs.back().arg2Type   = targetType;
        } else {
            prog_.emit({IROpcode::ASSIGN, tgt, val});
            prog_.instrs.back().resultType = targetType;
            prog_.instrs.back().arg1Type   = e->value->resolvedType.str();
        }
        return val;
    } else if (auto* e = dynamic_cast<CastExpr*>(expr)) {
        std::string v = genExpr(e->expr);
        std::string castType = e->castTo.str();
        std::string t = newTemp(castType);
        if (e->castTo.name == "float") {
            prog_.emit({IROpcode::CAST_FLOAT, t, v});
        } else {
            // int, char and boolean are all represented as JVM ints
            prog_.emit({IROpcode::CAST_INT, t, v});
        }
        prog_.instrs.back().resultType = castType;
        prog_.instrs.back().arg1Type   = e->expr->resolvedType.str();
        return t;
    } else if (auto* e = dynamic_cast<MethodCallExpr*>(expr)) {
        // System.out.println / System.out.print map directly to PRINT ops.
        if (e->methodName == "println" || e->methodName == "print") {
            std::string arg = e->args.empty() ? "\"\"" : genExpr(e->args[0]);
            IROpcode op = (e->methodName == "println") ? IROpcode::PRINTLN : IROpcode::PRINT;
            prog_.emit({op, "", arg});
            prog_.instrs.back().arg1Type = e->args.empty()
                    ? "String" : e->args[0]->resolvedType.str();
            return "";
        }

        std::string objStr;
        if (e->object) objStr = genExpr(e->object);

        // General method call
        for (auto* a : e->args) {
            std::string av = genExpr(a);
            prog_.emit({IROpcode::PARAM, "", av});
            prog_.instrs.back().arg1Type = a->resolvedType.str();
        }
        std::string resultType = e->resolvedType.name.empty()
                               ? "void" : e->resolvedType.str();
        std::string t = (resultType == "void") ? "" : newTemp(resultType);
        std::string target = e->object ? (objStr + "." + e->methodName) : e->methodName;
        prog_.emit({IROpcode::CALL, t, target, std::to_string(e->args.size())});
        prog_.instrs.back().resultType = resultType;
        prog_.instrs.back().arg1Type   = e->object ? e->object->resolvedType.str() : "";
        return t;
    } else if (auto* e = dynamic_cast<ArrayAccessExpr*>(expr)) {
        std::string arr = genExpr(e->array);
        std::string idx = genExpr(e->index);
        std::string resultType = e->resolvedType.name.empty()
                               ? "int" : e->resolvedType.str();
        std::string t   = newTemp(resultType);
        prog_.emit({IROpcode::ARR_LOAD, t, arr, idx});
        prog_.instrs.back().resultType = resultType;
        prog_.instrs.back().arg1Type   = e->array->resolvedType.str();
        prog_.instrs.back().arg2Type   = "int";
        return t;
    } else if (auto* e = dynamic_cast<NewObjectExpr*>(expr)) {
        std::string t = newTemp(e->className);
        prog_.emit({IROpcode::NEW_OBJ, t, e->className});
        prog_.instrs.back().resultType = e->className;
        for (auto* a : e->args) {
            std::string av = genExpr(a);
            prog_.emit({IROpcode::PARAM, "", av});
            prog_.instrs.back().arg1Type = a->resolvedType.str();
        }
        prog_.emit({IROpcode::CALL, "", e->className + ".<init>", std::to_string(e->args.size())});
        prog_.instrs.back().resultType = "void";
        prog_.instrs.back().arg1Type   = e->className;
        return t;
    } else if (auto* e = dynamic_cast<NewArrayExpr*>(expr)) {
        std::string sz = genExpr(e->size);
        std::string arrayType = e->elemType.str() + "[]";
        std::string t  = newTemp(arrayType);
        prog_.emit({IROpcode::NEW_ARRAY, t, e->elemType.str(), sz});
        prog_.instrs.back().resultType = arrayType;
        prog_.instrs.back().arg2Type   = "int";
        return t;
    } else if (auto* e = dynamic_cast<FieldAccessExpr*>(expr)) {
        std::string obj = genExpr(e->object);
        std::string resultType = e->resolvedType.name.empty()
                               ? "int" : e->resolvedType.str();
        std::string t = newTemp(resultType);
        prog_.emit({IROpcode::GET_FIELD, t, obj, e->field});
        prog_.instrs.back().resultType = resultType;
        prog_.instrs.back().arg1Type   = e->object->resolvedType.str();
        return t;
    } else if (auto* e = dynamic_cast<TernaryExpr*>(expr)) {
        std::string cond = genExpr(e->cond);
        std::string elseLabel = newLabel();
        std::string endLabel  = newLabel();
        std::string resultType = e->resolvedType.name.empty()
                               ? e->thenExpr->resolvedType.str()
                               : e->resolvedType.str();
        std::string t = newTemp(resultType);
        int toElse = emitJump(IROpcode::IF_FALSE, cond, e->cond->resolvedType.str());
        std::string tv = genExpr(e->thenExpr);
        prog_.emit({IROpcode::ASSIGN, t, tv});
        prog_.instrs.back().resultType = resultType;
        prog_.instrs.back().arg1Type   = e->thenExpr->resolvedType.str();
        int toEnd = emitJump(IROpcode::GOTO);
        prog_.emit({IROpcode::LABEL, elseLabel});
        patchJump(toElse, elseLabel);
        std::string ev = genExpr(e->elseExpr);
        prog_.emit({IROpcode::ASSIGN, t, ev});
        prog_.instrs.back().resultType = resultType;
        prog_.instrs.back().arg1Type   = e->elseExpr->resolvedType.str();
        prog_.emit({IROpcode::LABEL, endLabel});
        patchJump(toEnd, endLabel);
        return t;
    }
    return "?";
}
