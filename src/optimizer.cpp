#include "optimizer.h"
#include <sstream>
#include <iostream>
#include <iomanip>
#include <cmath>
#include <map>
#include <set>
#include <cctype>

// ─────────────────────────────────────────────────────────────────────────────
// Literal inspection helpers
// ─────────────────────────────────────────────────────────────────────────────
static bool isInt(const std::string& s, long long& val) {
    if (s.empty()) return false;
    size_t start = 0;
    if (s[0] == '-' || s[0] == '+') {
        if (s.size() == 1) return false;
        start = 1;
    }
    for (size_t i = start; i < s.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(s[i]))) return false;
    }
    try {
        val = std::stoll(s);
        return true;
    } catch (...) {
        return false;
    }
}

static bool isFloat(const std::string& s, double& val) {
    if (s.empty()) return false;
    std::string clean = s;
    if (clean.back() == 'f' || clean.back() == 'F') clean.pop_back();
    bool hasDot = false;
    size_t start = 0;
    if (clean[0] == '-' || clean[0] == '+') {
        if (clean.size() == 1) return false;
        start = 1;
    }
    for (size_t i = start; i < clean.size(); ++i) {
        if (clean[i] == '.') {
            if (hasDot) return false;
            hasDot = true;
        } else if (!std::isdigit(static_cast<unsigned char>(clean[i]))) {
            return false;
        }
    }
    if (!hasDot) return false;
    try {
        val = std::stod(clean);
        return true;
    } catch (...) {
        return false;
    }
}

static bool isBool(const std::string& s, bool& val) {
    if (s == "true" || s == "1")  { val = true;  return true; }
    if (s == "false" || s == "0") { val = false; return true; }
    return false;
}

static bool isString(const std::string& s, std::string& val) {
    if (s.size() >= 2 && s.front() == '"' && s.back() == '"') {
        val = s.substr(1, s.size() - 2);
        return true;
    }
    return false;
}

static bool isConstantValue(const std::string& s) {
    long long iv; double fv; bool bv; std::string sv;
    return isInt(s, iv) || isFloat(s, fv) || isBool(s, bv) || isString(s, sv);
}

// ─────────────────────────────────────────────────────────────────────────────
// IROptimizer Implementation
// ─────────────────────────────────────────────────────────────────────────────
void IROptimizer::logEvent(int pass, const std::string& category, const std::string& msg) {
    std::ostringstream ss;
    ss << "[Pass " << pass << "][" << category << "] " << msg;
    log_.push_back(ss.str());
}

IRProgram IROptimizer::optimize(const IRProgram& irProg) {
    stats_ = OptimizationStats();
    log_.clear();
    stats_.initialInstrCount = (int)irProg.instrs.size();

    std::vector<IRInstr> instrs = irProg.instrs;
    const int MAX_PASSES = 10;
    bool changed = true;
    int pass = 1;

    while (changed && pass <= MAX_PASSES) {
        changed = false;

        if (passConstantFoldingAndPropagation(instrs, pass)) changed = true;
        if (passCopyPropagation(instrs, pass))               changed = true;
        if (passCommonSubexpressionElimination(instrs, pass)) changed = true;
        if (passDeadBranchElimination(instrs, pass))         changed = true;
        if (passUnreachableCodeElimination(instrs, pass))    changed = true;
        if (passDeadStoreElimination(instrs, pass))          changed = true;

        if (changed) pass++;
    }

    stats_.totalPasses = pass;
    cleanLabelsAndNops(instrs);
    stats_.optimizedInstrCount = (int)instrs.size();

    IRProgram optProg;
    optProg.instrs  = instrs;
    optProg.classes = irProg.classes;   // declaration metadata is preserved
    return optProg;
}

// ─────────────────────────────────────────────────────────────────────────────
// Pass 1: Constant Folding and Constant Propagation
// ─────────────────────────────────────────────────────────────────────────────
bool IROptimizer::passConstantFoldingAndPropagation(std::vector<IRInstr>& instrs, int pass) {
    bool changed = false;
    std::map<std::string, std::string> constMap; // var -> constant string

    for (size_t i = 0; i < instrs.size(); ++i) {
        auto& inst = instrs[i];
        if (inst.op == IROpcode::NOP) continue;

        // Reset local variables upon labels or jumps, but retain single-assignment temporaries (t0, t1..)
        if (inst.op == IROpcode::LABEL || inst.op == IROpcode::METHOD_BEGIN || inst.op == IROpcode::CLASS_BEGIN) {
            std::map<std::string, std::string> tempOnly;
            for (auto& kv : constMap) {
                if (!kv.first.empty() && kv.first[0] == 't') {
                    tempOnly[kv.first] = kv.second;
                }
            }
            constMap = tempOnly;
        }

        // 1. Constant Propagation into arg1 and arg2
        if (!inst.arg1.empty() && constMap.count(inst.arg1)) {
            std::string oldVal = inst.arg1;
            inst.arg1 = constMap[inst.arg1];
            stats_.constantPropagationCount++;
            logEvent(pass, "Constant Prop", "Substituted " + oldVal + " = " + inst.arg1 + " in instruction " + inst.result);
            changed = true;
        }
        if (!inst.arg2.empty() && constMap.count(inst.arg2)) {
            std::string oldVal = inst.arg2;
            inst.arg2 = constMap[inst.arg2];
            stats_.constantPropagationCount++;
            logEvent(pass, "Constant Prop", "Substituted " + oldVal + " = " + inst.arg2 + " in instruction " + inst.result);
            changed = true;
        }

        // 2. Constant Folding for Arithmetic & Logic Operations
        long long i1, i2;
        double f1, f2;
        bool b1, b2;
        std::string s1, s2;

        bool hasI1 = isInt(inst.arg1, i1);
        bool hasI2 = isInt(inst.arg2, i2);
        bool hasF1 = isFloat(inst.arg1, f1);
        bool hasF2 = isFloat(inst.arg2, f2);
        bool hasB1 = isBool(inst.arg1, b1);
        bool hasB2 = isBool(inst.arg2, b2);
        bool hasS1 = isString(inst.arg1, s1);
        bool hasS2 = isString(inst.arg2, s2);

        // Arithmetic Folding (Integer)
        if (hasI1 && hasI2) {
            long long resVal = 0;
            bool folded = false;
            switch (inst.op) {
                case IROpcode::ADD: resVal = i1 + i2; folded = true; break;
                case IROpcode::SUB: resVal = i1 - i2; folded = true; break;
                case IROpcode::MUL: resVal = i1 * i2; folded = true; break;
                case IROpcode::DIV: if (i2 != 0) { resVal = i1 / i2; folded = true; } break;
                case IROpcode::MOD: if (i2 != 0) { resVal = i1 % i2; folded = true; } break;
                case IROpcode::LT:  resVal = (i1 < i2) ? 1 : 0;  folded = true; break;
                case IROpcode::LE:  resVal = (i1 <= i2) ? 1 : 0; folded = true; break;
                case IROpcode::GT:  resVal = (i1 > i2) ? 1 : 0;  folded = true; break;
                case IROpcode::GE:  resVal = (i1 >= i2) ? 1 : 0; folded = true; break;
                case IROpcode::EQ:  resVal = (i1 == i2) ? 1 : 0; folded = true; break;
                case IROpcode::NE:  resVal = (i1 != i2) ? 1 : 0; folded = true; break;
                default: break;
            }
            if (folded) {
                std::string resStr = std::to_string(resVal);
                logEvent(pass, "Constant Fold", inst.result + " = " + inst.arg1 + " [op] " + inst.arg2 + "  -->  " + resStr);
                inst.op = IROpcode::ASSIGN;
                inst.arg1 = resStr;
                inst.arg2.clear();
                constMap[inst.result] = resStr;
                stats_.constantFoldingCount++;
                changed = true;
                continue;
            }
        }

        // Arithmetic Folding (Float)
        if ((hasF1 || hasI1) && (hasF2 || hasI2) && (hasF1 || hasF2)) {
            double v1 = hasF1 ? f1 : (double)i1;
            double v2 = hasF2 ? f2 : (double)i2;
            double resVal = 0.0;
            bool isBoolRes = false;
            long long boolRes = 0;
            bool folded = false;
            switch (inst.op) {
                case IROpcode::ADD: resVal = v1 + v2; folded = true; break;
                case IROpcode::SUB: resVal = v1 - v2; folded = true; break;
                case IROpcode::MUL: resVal = v1 * v2; folded = true; break;
                case IROpcode::DIV: if (v2 != 0.0) { resVal = v1 / v2; folded = true; } break;
                case IROpcode::LT:  boolRes = (v1 < v2) ? 1 : 0;  isBoolRes = true; folded = true; break;
                case IROpcode::LE:  boolRes = (v1 <= v2) ? 1 : 0; isBoolRes = true; folded = true; break;
                case IROpcode::GT:  boolRes = (v1 > v2) ? 1 : 0;  isBoolRes = true; folded = true; break;
                case IROpcode::GE:  boolRes = (v1 >= v2) ? 1 : 0; isBoolRes = true; folded = true; break;
                case IROpcode::EQ:  boolRes = (v1 == v2) ? 1 : 0; isBoolRes = true; folded = true; break;
                case IROpcode::NE:  boolRes = (v1 != v2) ? 1 : 0; isBoolRes = true; folded = true; break;
                default: break;
            }
            if (folded) {
                std::string resStr;
                if (isBoolRes) {
                    resStr = std::to_string(boolRes);
                } else {
                    std::ostringstream ss;
                    ss << resVal;
                    resStr = ss.str();
                    if (resStr.find('.') == std::string::npos) resStr += ".0";
                }
                logEvent(pass, "Constant Fold", inst.result + " = " + inst.arg1 + " [flt-op] " + inst.arg2 + "  -->  " + resStr);
                inst.op = IROpcode::ASSIGN;
                inst.arg1 = resStr;
                inst.arg2.clear();
                constMap[inst.result] = resStr;
                stats_.constantFoldingCount++;
                changed = true;
                continue;
            }
        }

        // Boolean Logic Folding
        if (hasB1 && hasB2) {
            long long resVal = 0;
            bool folded = false;
            switch (inst.op) {
                case IROpcode::AND: resVal = (b1 && b2) ? 1 : 0; folded = true; break;
                case IROpcode::OR:  resVal = (b1 || b2) ? 1 : 0; folded = true; break;
                case IROpcode::EQ:  resVal = (b1 == b2) ? 1 : 0; folded = true; break;
                case IROpcode::NE:  resVal = (b1 != b2) ? 1 : 0; folded = true; break;
                default: break;
            }
            if (folded) {
                std::string resStr = std::to_string(resVal);
                logEvent(pass, "Constant Fold", inst.result + " = " + inst.arg1 + " [bool-op] " + inst.arg2 + "  -->  " + resStr);
                inst.op = IROpcode::ASSIGN;
                inst.arg1 = resStr;
                inst.arg2.clear();
                constMap[inst.result] = resStr;
                stats_.constantFoldingCount++;
                changed = true;
                continue;
            }
        }

        // Unary Negation / Not
        if (inst.op == IROpcode::NEG && hasI1) {
            std::string resStr = std::to_string(-i1);
            logEvent(pass, "Constant Fold", inst.result + " = -(" + inst.arg1 + ")  -->  " + resStr);
            inst.op = IROpcode::ASSIGN;
            inst.arg1 = resStr;
            constMap[inst.result] = resStr;
            stats_.constantFoldingCount++;
            changed = true;
            continue;
        }
        if (inst.op == IROpcode::NOT && hasB1) {
            std::string resStr = b1 ? "0" : "1";
            logEvent(pass, "Constant Fold", inst.result + " = !(" + inst.arg1 + ")  -->  " + resStr);
            inst.op = IROpcode::ASSIGN;
            inst.arg1 = resStr;
            constMap[inst.result] = resStr;
            stats_.constantFoldingCount++;
            changed = true;
            continue;
        }

        // String Literal Concatenation
        if (inst.op == IROpcode::CONCAT && hasS1 && hasS2) {
            std::string resStr = "\"" + s1 + s2 + "\"";
            logEvent(pass, "Constant Fold", inst.result + " = concat(" + inst.arg1 + ", " + inst.arg2 + ")  -->  " + resStr);
            inst.op = IROpcode::ASSIGN;
            inst.arg1 = resStr;
            inst.arg2.clear();
            constMap[inst.result] = resStr;
            stats_.constantFoldingCount++;
            changed = true;
            continue;
        }

        // Record variable assignment of constant
        if (inst.op == IROpcode::ASSIGN || inst.op == IROpcode::COPY) {
            if (isConstantValue(inst.arg1)) {
                constMap[inst.result] = inst.arg1;
            } else {
                constMap.erase(inst.result);
            }
        }
    }
    return changed;
}

// ─────────────────────────────────────────────────────────────────────────────
// Pass 2: Copy Propagation
// ─────────────────────────────────────────────────────────────────────────────
bool IROptimizer::passCopyPropagation(std::vector<IRInstr>& instrs, int pass) {
    bool changed = false;
    std::map<std::string, std::string> copyMap; // var -> source var

    for (size_t i = 0; i < instrs.size(); ++i) {
        auto& inst = instrs[i];
        if (inst.op == IROpcode::NOP) continue;

        if (inst.op == IROpcode::LABEL || inst.op == IROpcode::METHOD_BEGIN || inst.op == IROpcode::CLASS_BEGIN) {
            copyMap.clear();
            continue;
        }

        // Substitute copy sources in arg1 and arg2
        if (!inst.arg1.empty() && copyMap.count(inst.arg1)) {
            std::string orig = inst.arg1;
            inst.arg1 = copyMap[inst.arg1];
            stats_.copyPropagationCount++;
            logEvent(pass, "Copy Prop", "Replaced " + orig + " with " + inst.arg1 + " in instruction " + inst.result);
            changed = true;
        }
        if (!inst.arg2.empty() && copyMap.count(inst.arg2)) {
            std::string orig = inst.arg2;
            inst.arg2 = copyMap[inst.arg2];
            stats_.copyPropagationCount++;
            logEvent(pass, "Copy Prop", "Replaced " + orig + " with " + inst.arg2 + " in instruction " + inst.result);
            changed = true;
        }

        // If result is re-assigned, invalidate any copy mappings involving result
        if (!inst.result.empty()) {
            copyMap.erase(inst.result);
            std::vector<std::string> toErase;
            for (auto& kv : copyMap) {
                if (kv.second == inst.result) toErase.push_back(kv.first);
            }
            for (auto& k : toErase) copyMap.erase(k);
        }

        // Record simple variable-to-variable copy
        if ((inst.op == IROpcode::ASSIGN || inst.op == IROpcode::COPY) && !inst.result.empty() && !inst.arg1.empty()) {
            if (!isConstantValue(inst.arg1) && inst.arg1.find('(') == std::string::npos) {
                copyMap[inst.result] = inst.arg1;
            }
        }
    }
    return changed;
}

// ─────────────────────────────────────────────────────────────────────────────
// Pass 3: Common Subexpression Elimination (CSE)
// ─────────────────────────────────────────────────────────────────────────────
bool IROptimizer::passCommonSubexpressionElimination(std::vector<IRInstr>& instrs, int pass) {
    bool changed = false;
    // Map expr key -> variable holding computed result
    std::map<std::string, std::string> availExprs;

    for (size_t i = 0; i < instrs.size(); ++i) {
        auto& inst = instrs[i];
        if (inst.op == IROpcode::NOP) continue;

        if (inst.op == IROpcode::LABEL || inst.op == IROpcode::METHOD_BEGIN || inst.op == IROpcode::CLASS_BEGIN) {
            availExprs.clear();
            continue;
        }

        // Only candidate binary expressions
        bool isBinOp = (inst.op == IROpcode::ADD || inst.op == IROpcode::SUB ||
                        inst.op == IROpcode::MUL || inst.op == IROpcode::DIV ||
                        inst.op == IROpcode::MOD || inst.op == IROpcode::LT  ||
                        inst.op == IROpcode::LE  || inst.op == IROpcode::GT  ||
                        inst.op == IROpcode::GE  || inst.op == IROpcode::EQ  ||
                        inst.op == IROpcode::NE  || inst.op == IROpcode::AND ||
                        inst.op == IROpcode::OR);

        if (isBinOp && !inst.arg1.empty() && !inst.arg2.empty() && !inst.result.empty()) {
            std::string key = IRProgram::opcodeStr(inst.op) + ":" + inst.arg1 + ":" + inst.arg2;
            if (availExprs.count(key)) {
                std::string origVar = availExprs[key];
                logEvent(pass, "CSE", "Eliminated common subexpression: " + inst.result + " reuses " + origVar);
                inst.op = IROpcode::ASSIGN;
                inst.arg1 = origVar;
                inst.arg2.clear();
                stats_.cseCount++;
                changed = true;
                continue;
            } else {
                availExprs[key] = inst.result;
            }
        }

        // If result is modified, invalidate any expressions depending on result
        if (!inst.result.empty()) {
            std::vector<std::string> toErase;
            for (auto& kv : availExprs) {
                if (kv.second == inst.result ||
                    kv.first.find(":" + inst.result + ":") != std::string::npos ||
                    kv.first.rfind(":" + inst.result) == kv.first.size() - inst.result.size() - 1) {
                    toErase.push_back(kv.first);
                }
            }
            for (auto& k : toErase) availExprs.erase(k);
        }
    }
    return changed;
}

// ─────────────────────────────────────────────────────────────────────────────
// Pass 4: Dead Branch Elimination (Conditional Jump Simplification)
// ─────────────────────────────────────────────────────────────────────────────
bool IROptimizer::passDeadBranchElimination(std::vector<IRInstr>& instrs, int pass) {
    bool changed = false;
    for (size_t i = 0; i < instrs.size(); ++i) {
        auto& inst = instrs[i];
        if (inst.op == IROpcode::IF_TRUE) {
            bool b;
            if (isBool(inst.arg1, b)) {
                if (b) {
                    logEvent(pass, "Dead Branch", "Replaced 'if " + inst.arg1 + " goto " + inst.result + "' with unconditional 'goto " + inst.result + "'");
                    inst.op = IROpcode::GOTO;
                    inst.arg1.clear();
                } else {
                    logEvent(pass, "Dead Branch", "Eliminated always-false branch 'if " + inst.arg1 + " goto " + inst.result + "'");
                    inst.op = IROpcode::NOP;
                    inst.result.clear();
                    inst.arg1.clear();
                }
                stats_.deadBranchCount++;
                changed = true;
            }
        } else if (inst.op == IROpcode::IF_FALSE) {
            bool b;
            if (isBool(inst.arg1, b)) {
                if (!b) {
                    logEvent(pass, "Dead Branch", "Replaced 'iffalse " + inst.arg1 + " goto " + inst.result + "' with unconditional 'goto " + inst.result + "'");
                    inst.op = IROpcode::GOTO;
                    inst.arg1.clear();
                } else {
                    logEvent(pass, "Dead Branch", "Eliminated always-true fallthrough 'iffalse " + inst.arg1 + " goto " + inst.result + "'");
                    inst.op = IROpcode::NOP;
                    inst.result.clear();
                    inst.arg1.clear();
                }
                stats_.deadBranchCount++;
                changed = true;
            }
        }
    }
    return changed;
}

// ─────────────────────────────────────────────────────────────────────────────
// Pass 5: Unreachable Code Elimination
// ─────────────────────────────────────────────────────────────────────────────
bool IROptimizer::passUnreachableCodeElimination(std::vector<IRInstr>& instrs, int pass) {
    bool changed = false;
    bool unreachable = false;

    for (size_t i = 0; i < instrs.size(); ++i) {
        auto& inst = instrs[i];
        if (inst.op == IROpcode::NOP) continue;

        // Target label restores reachability
        if (inst.op == IROpcode::LABEL || inst.op == IROpcode::METHOD_BEGIN || inst.op == IROpcode::METHOD_END || inst.op == IROpcode::CLASS_END) {
            unreachable = false;
            continue;
        }

        if (unreachable) {
            logEvent(pass, "Unreachable Code", "Eliminated dead instruction following return/goto: " + IRProgram::opcodeStr(inst.op) + " " + inst.result);
            inst.op = IROpcode::NOP;
            inst.result.clear();
            inst.arg1.clear();
            inst.arg2.clear();
            stats_.unreachableCodeCount++;
            changed = true;
            continue;
        }

        if (inst.op == IROpcode::GOTO || inst.op == IROpcode::RETURN || inst.op == IROpcode::RETURN_VOID) {
            unreachable = true;
        }
    }
    return changed;
}

// ─────────────────────────────────────────────────────────────────────────────
// Pass 6: Dead Store / Dead Temporary Assignment Elimination
// ─────────────────────────────────────────────────────────────────────────────
bool IROptimizer::passDeadStoreElimination(std::vector<IRInstr>& instrs, int pass) {
    bool changed = false;
    // Count uses of every variable
    std::map<std::string, int> useCount;

    for (const auto& inst : instrs) {
        if (inst.op == IROpcode::NOP) continue;
        if (!inst.arg1.empty()) useCount[inst.arg1]++;
        if (!inst.arg2.empty()) useCount[inst.arg2]++;
        // ARR_STORE uses result as value: arr[idx] = result
        if (inst.op == IROpcode::ARR_STORE && !inst.result.empty()) {
            useCount[inst.result]++;
        }
    }

    for (size_t i = 0; i < instrs.size(); ++i) {
        auto& inst = instrs[i];
        if (inst.op == IROpcode::NOP) continue;

        // Check if destination is a temporary 'tX' that is never used
        if (!inst.result.empty() && inst.result[0] == 't') {
            if (useCount[inst.result] == 0) {
                // Must not have side effects like CALL, PRINT, ARR_STORE, PUT_FIELD
                if (inst.op != IROpcode::CALL &&
                    inst.op != IROpcode::PRINT &&
                    inst.op != IROpcode::PRINTLN &&
                    inst.op != IROpcode::PUT_FIELD &&
                    inst.op != IROpcode::ARR_STORE) {
                    logEvent(pass, "Dead Store", "Eliminated unused temporary assignment: " + inst.result + " = " + inst.arg1);
                    inst.op = IROpcode::NOP;
                    inst.result.clear();
                    inst.arg1.clear();
                    inst.arg2.clear();
                    stats_.deadStoreCount++;
                    changed = true;
                }
            }
        }
    }
    return changed;
}

// ─────────────────────────────────────────────────────────────────────────────
// Label Cleaning and Compaction
// ─────────────────────────────────────────────────────────────────────────────
void IROptimizer::cleanLabelsAndNops(std::vector<IRInstr>& instrs) {
    std::set<std::string> referencedLabels;
    for (const auto& inst : instrs) {
        if (inst.op == IROpcode::GOTO || inst.op == IROpcode::IF_TRUE || inst.op == IROpcode::IF_FALSE) {
            referencedLabels.insert(inst.result);
        }
    }

    std::vector<IRInstr> compacted;
    for (const auto& inst : instrs) {
        if (inst.op == IROpcode::NOP) continue;
        if (inst.op == IROpcode::LABEL) {
            // Keep label only if it is actually jumped to
            if (referencedLabels.count(inst.result) == 0) {
                stats_.unusedLabelCount++;
                continue;
            }
        }
        compacted.push_back(inst);
    }
    instrs = compacted;
}

// ─────────────────────────────────────────────────────────────────────────────
// Dump Detailed Optimization Report
// ─────────────────────────────────────────────────────────────────────────────
void IROptimizer::dumpReport(std::ostream& out) const {
    out << "================================================================================\n";
    out << "                 PHASE 5: IR OPTIMIZATION REPORT                                \n";
    out << "      Techniques: Constant Folding, Constant Propagation, Copy Propagation,     \n";
    out << "                  Common Subexpression Elimination & Dead Code Elimination      \n";
    out << "================================================================================\n\n";

    out << "1. SUMMARY METRICS:\n";
    out << "--------------------------------------------------------------------------------\n";
    out << "  Initial IR Instructions     : " << stats_.initialInstrCount << "\n";
    out << "  Optimized IR Instructions   : " << stats_.optimizedInstrCount << "\n";
    out << "  Instructions Eliminated     : " << stats_.instructionsEliminated() << "\n";
    out << "  Code Size Reduction         : " << std::fixed << std::setprecision(1)
        << stats_.reductionPercentage() << "%\n";
    out << "  Total Optimization Passes   : " << stats_.totalPasses << "\n\n";

    out << "2. TRANSFORMATION BREAKDOWN:\n";
    out << "--------------------------------------------------------------------------------\n";
    out << "  Constant Folding Operations : " << stats_.constantFoldingCount << "\n";
    out << "  Constant Value Propagations : " << stats_.constantPropagationCount << "\n";
    out << "  Copy Propagations           : " << stats_.copyPropagationCount << "\n";
    out << "  Common Subexpressions Elim  : " << stats_.cseCount << "\n";
    out << "  Dead Branches Eliminated    : " << stats_.deadBranchCount << "\n";
    out << "  Unreachable Code Eliminated : " << stats_.unreachableCodeCount << "\n";
    out << "  Dead Store Temporaries Freed: " << stats_.deadStoreCount << "\n";
    out << "  Unreferenced Labels Pruned  : " << stats_.unusedLabelCount << "\n\n";

    out << "3. DETAILED TRANSFORMATION LOG:\n";
    out << "--------------------------------------------------------------------------------\n";
    if (log_.empty()) {
        out << "  (IR code was already optimal - no redundant computations detected)\n";
    } else {
        for (const auto& entry : log_) {
            out << "  " << entry << "\n";
        }
    }
    out << "\n================================================================================\n";
}
