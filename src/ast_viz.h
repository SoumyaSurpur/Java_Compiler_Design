#pragma once
#ifndef AST_VIZ_H
#define AST_VIZ_H

#include "ast.h"
#include <ostream>
#include <string>

// Render the AST as an easy-to-read ASCII tree (safe for PowerShell 5.1).
void renderAstTree(const ProgramNode* program, std::ostream& out);

// Render the AST as a standalone SVG image that can be opened in any browser
// and projected during a presentation.
bool writeAstSvg(const ProgramNode* program,
                 const std::string& sourceName,
                 const std::string& path,
                 std::string& error);

#endif // AST_VIZ_H
