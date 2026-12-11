#pragma once
#ifndef OPTIMIZER_H
#define OPTIMIZER_H

#include "ir.h"
#include <string>
#include <vector>
#include <ostream>

struct OptimizationStats {
    int initialInstrCount = 0;
    int optimizedInstrCount = 0;
    int constantFoldingCount = 0;
    int constantPropagationCount = 0;
    int copyPropagationCount = 0;
    int cseCount = 0;
    int deadBranchCount = 0;
    int unreachableCodeCount = 0;
    int deadStoreCount = 0;
    int unusedLabelCount = 0;
    int totalPasses = 0;

    int instructionsEliminated() const {
        return initialInstrCount - optimizedInstrCount;
    }

    double reductionPercentage() const {
        if (initialInstrCount == 0) return 0.0;
        double red = (double)(initialInstrCount - optimizedInstrCount) * 100.0 / initialInstrCount;
        return (red < 0.0) ? 0.0 : red;
    }
};

class IROptimizer {
public:
    IROptimizer() = default;

    // Run iterative Constant Folding, Propagation, CSE & Dead Code Elimination
    IRProgram optimize(const IRProgram& irProg);

    const OptimizationStats& stats() const { return stats_; }
    const std::vector<std::string>& log() const { return log_; }

    void dumpReport(std::ostream& out) const;

private:
    OptimizationStats stats_;
    std::vector<std::string> log_;

    void logEvent(int pass, const std::string& category, const std::string& msg);

    bool passConstantFoldingAndPropagation(std::vector<IRInstr>& instrs, int pass);
    bool passCopyPropagation(std::vector<IRInstr>& instrs, int pass);
    bool passCommonSubexpressionElimination(std::vector<IRInstr>& instrs, int pass);
    bool passDeadBranchElimination(std::vector<IRInstr>& instrs, int pass);
    bool passUnreachableCodeElimination(std::vector<IRInstr>& instrs, int pass);
    bool passDeadStoreElimination(std::vector<IRInstr>& instrs, int pass);
    void cleanLabelsAndNops(std::vector<IRInstr>& instrs);
};

#endif // OPTIMIZER_H
