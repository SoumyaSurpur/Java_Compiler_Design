#pragma once
#ifndef BNF_H
#define BNF_H

#include <string>
#include <vector>
#include <set>
#include <ostream>
#include <iomanip>

struct BNFRuleInfo {
    int id;
    std::string name;
    std::string expansion;
    std::string description;
};

// Global set of BNF rules applied in current parse
extern std::set<int> g_appliedBNFRules;

void recordBNFRule(int id);
const std::vector<BNFRuleInfo>& getAllBNFRules();
void dumpBNFReport(std::ostream& out, const std::string& sourceName = "");
void printBNFSummary(std::ostream& out);

#endif // BNF_H
