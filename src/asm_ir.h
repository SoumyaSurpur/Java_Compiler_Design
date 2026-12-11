#pragma once
#ifndef ASM_IR_H
#define ASM_IR_H

/*
 * asm_ir.h / asm_ir.cpp
 *
 * Phase 6 bridge between the C++ front end and the Java + ASM back end.
 *
 * The front end has already produced:
 *   Phase 4  <name>.ir        human-readable TAC
 *   Phase 5  <name>.opt.ir    optimized TAC (constant folding + DCE)
 *
 * For bytecode generation we export the same optimized program as a typed,
 * machine-readable IR (JSON).  The Java back end (src/java/AsmBackend.java)
 * reads this file and emits JVM class files with the ASM library.
 *
 * Optimizations applied while exporting:
 *   - constant folding of literal expressions
 *   - dead-branch removal for constant conditions
 *   - unreachable statement removal after return/break/continue
 */

#include "ast.h"
#include "ir.h"
#include <string>

// Serialize the annotated AST as typed IR (JSON) for the ASM back end.
// Returns false and fills `error` when the output file cannot be written.
bool writeTypedIR(ProgramNode* program,
                  const std::string& path,
                  std::string& error);

// Serialize the OPTIMIZED three-address IR (not the AST) as a typed JSON
// stream.  This is the input consumed by the IR-driven ASM backend.
bool writeOptimizedIRJson(const IRProgram& ir,
                          const std::string& path,
                          std::string& error);

#endif // ASM_IR_H
