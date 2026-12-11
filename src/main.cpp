#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <filesystem>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <iomanip>

#include "ast.h"
#include "symtable.h"
#include "semantic.h"
#include "ir.h"
#include "codegen.h"
#include "bnf.h"
#include "optimizer.h"
#include "asm_ir.h"
#include "ast_viz.h"
#include "minijvm/mini_jvm.h"

namespace fs = std::filesystem;

// --- Globals set by lexer / parser -------------------------------------------
std::ofstream g_tokenStream;   // token dump stream (read by lexer.l)
ProgramNode*  g_program = nullptr;

// Bison/Flex entry points
extern int yyparse();
extern FILE* yyin;
extern int   yylineno;

// --- Utilities ---------------------------------------------------------------
static std::string baseName(const std::string& path) {
    size_t slash = path.find_last_of("/\\");
    std::string fn = (slash == std::string::npos) ? path : path.substr(slash + 1);
    size_t dot = fn.rfind('.');
    return (dot == std::string::npos) ? fn : fn.substr(0, dot);
}

static void printBanner(const std::string& stage) {
    std::cout << "\n";
    std::cout << "+==============================================================================+\n";
    std::cout << "|  " << stage;
    int pad = 76 - (int)stage.size();
    for (int i = 0; i < pad; ++i) std::cout << ' ';
    std::cout << "|\n";
    std::cout << "+==============================================================================+\n";
}

static void writeFile(const std::string& path, const std::string& content) {
    std::ofstream f(path);
    if (!f) { std::cerr << "  [!] Cannot write: " << path << "\n"; return; }
    f << content;
    std::cout << "  -> Written: " << path << "\n";
}

static int countLinesInFile(const std::string& path) {
    std::ifstream in(path);
    if (!in) return 0;
    int count = 0;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty()) count++;
    }
    return count;
}

// Echo a phase artifact to the console so every pipeline stage is visible
// during a run (the same content is still written to the output file).
static void printArtifact(const std::string& title, const std::string& path) {
    std::ifstream in(path);
    if (!in) {
        std::cout << "  [!] Cannot read phase artifact: " << path << "\n";
        return;
    }
    std::cout << "\n  -- " << title << " -------------------------------------\n";
    std::string line;
    while (std::getline(in, line)) {
        std::cout << line << "\n";
    }
    std::cout << "  -- end of " << title << " --\n";
}

// --- Main --------------------------------------------------------------------
int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: javacc <source.java> [options]\n";
        std::cerr << "Options:\n";
        std::cerr << "  --phase <1..7>   Show output for a specific phase only\n";
        std::cerr << "  --tokens         Show Phase 1 (Lexical) output\n";
        std::cerr << "  --bnf            Show Phase 2 (BNF Grammar & AST) output\n";
        std::cerr << "  --sem            Show Phase 3 (Semantic Analysis) output\n";
        std::cerr << "  --ir             Show Phase 4 (Intermediate Code TAC) output\n";
        std::cerr << "  --opt            Show Phase 5 (IR Optimization: CF & DCE) output\n";
        std::cerr << "  --bytecode       Show Phase 6 (JVM Bytecode) output\n";
        std::cerr << "  --run            Show Phase 7 (Mini JVM Execution) output\n";
        std::cerr << "  --combined       Show only final combined pipeline report\n";
        std::cerr << "  --show           Print full phase artifacts (tokens, AST, TAC, bytecode, trace)\n";
        std::cerr << "  --brief          Print phase summaries only (no artifact dumps)\n";
        std::cerr << "  --no-run         Do not execute Mini JVM after bytecode generation\n";
        return 1;
    }

    std::string srcFile = argv[1];
    bool doRun = true;
    bool showDetails = true;   // phase artifacts visible on the console by default
    int targetPhase = 0; // 0 = all phases
    bool combinedOnly = false;

    for (int i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--no-run") doRun = false;
        else if (arg == "--combined") combinedOnly = true;
        else if (arg == "--show" || arg == "--verbose") showDetails = true;
        else if (arg == "--brief" || arg == "--quiet") showDetails = false;
        else if (arg == "--tokens") targetPhase = 1;
        else if (arg == "--bnf" || arg == "--ast") targetPhase = 2;
        else if (arg == "--sem") targetPhase = 3;
        else if (arg == "--ir") targetPhase = 4;
        else if (arg == "--opt") targetPhase = 5;
        else if (arg == "--bytecode") targetPhase = 6;
        else if (arg == "--run") targetPhase = 7;
        else if (arg == "--phase" && i + 1 < argc) {
            targetPhase = std::atoi(argv[++i]);
        }
    }

    // Create output directory: output/<basename>/
    std::string base   = baseName(srcFile);
    std::string outDir = "output/" + base;
    fs::create_directories(outDir);

    auto showPhase = [&](int p) {
        if (combinedOnly) return false;
        return (targetPhase == 0 || targetPhase == p);
    };

    if (targetPhase == 0 && !combinedOnly) {
        std::cout << "\n";
        std::cout << "+==============================================================================+\n";
        std::cout << "|                         JAVA COMPILER PIPELINE                               |\n";
        std::cout << "|  Source: " << srcFile;
        int sp = 67 - (int)srcFile.size();
        for (int i = 0; i < sp; ++i) std::cout << ' ';
        std::cout << "|\n";
        std::cout << "+==============================================================================+\n";
    }

    // ======================================================================
    // PHASE 1: Lexical Analysis (Flex Lexer)
    // ======================================================================
    if (showPhase(1)) {
        printBanner("PHASE 1: Lexical Analysis (Flex Lexer)");
    }

    std::string tokenFile = outDir + "/" + base + ".tokens";
    g_tokenStream.open(tokenFile);
    if (!g_tokenStream.is_open()) {
        std::cerr << "  [!] Cannot open token file for writing: " << tokenFile << "\n";
        return 1;
    }
    g_tokenStream << "=== Token Stream for: " << srcFile << " ===\n";

    yyin = fopen(srcFile.c_str(), "r");
    if (!yyin) {
        std::cerr << "  [!] Cannot open source file: " << srcFile << "\n";
        return 1;
    }

    // ======================================================================
    // PHASE 2: Syntax Analysis (Bison Parser with 53 BNF Rules)
    // ======================================================================
    yylineno = 1;
    g_appliedBNFRules.clear();
    int parseResult = yyparse();
    fclose(yyin);
    g_tokenStream.close();

    int totalTokens = countLinesInFile(tokenFile) - 1; // minus header
    if (totalTokens < 0) totalTokens = 0;

    if (showPhase(1)) {
        std::cout << "  [OK] Token Stream scanned successfully.\n";
        std::cout << "  -> Total Tokens Identified : " << totalTokens << "\n";
        std::cout << "  -> Token Output File       : " << tokenFile << "\n";
        if (showDetails) {
            printArtifact("PHASE 1 OUTPUT: TOKEN STREAM", tokenFile);
        }
    }

    if (parseResult != 0 || !g_program) {
        std::cerr << "  [!] Parse failed. Aborting pipeline.\n";
        return 1;
    }

    if (showPhase(2)) {
        printBanner("PHASE 2: Syntax Analysis (Bison Parser & 53 BNF Grammar Rules)");
    }

    // Write BNF Grammar report
    std::string bnfFile = outDir + "/" + base + ".bnf";
    {
        std::ostringstream bnfOut;
        dumpBNFReport(bnfOut, srcFile);
        writeFile(bnfFile, bnfOut.str());
    }

    // Dump AST as an easy-to-read tree plus a graphical SVG for presentations
    std::string astFile    = outDir + "/" + base + ".ast";
    std::string astSvgFile = outDir + "/" + base + ".ast.svg";
    {
        std::ostringstream ss;
        renderAstTree(g_program, ss);
        writeFile(astFile, ss.str());
    }
    {
        std::string svgError;
        if (writeAstSvg(g_program, base + ".java", astSvgFile, svgError))
            std::cout << "  -> Written: " << astSvgFile << "\n";
        else
            std::cerr << "  [!] Cannot write AST image: " << svgError << "\n";
    }

    if (showPhase(2)) {
        std::cout << "  [OK] Bison Syntax Analysis completed successfully.\n";
        std::cout << "  -> Classes Parsed          : " << g_program->classes.size() << "\n";
        std::cout << "  -> AST Tree File           : " << astFile << "\n";
        std::cout << "  -> AST Tree Image (SVG)    : " << astSvgFile << "\n";
        std::cout << "  -> BNF Grammar Report      : " << bnfFile << "\n";
        printBNFSummary(std::cout);
        if (showDetails) {
            printArtifact("PHASE 2 OUTPUT: BNF GRAMMAR CONFORMANCE", bnfFile);
            printArtifact("PHASE 2 OUTPUT: ABSTRACT SYNTAX TREE", astFile);
        }
    }

    // ======================================================================
    // PHASE 3: Semantic Analysis (Symbol Table & Type Checker)
    // ======================================================================
    if (showPhase(3)) {
        printBanner("PHASE 3: Semantic Analysis (Symbol Table & Type Checking)");
    }

    SemanticAnalyzer sem;
    bool semOk = sem.analyze(g_program);
    std::string semFile = outDir + "/" + base + ".sem";

    {
        std::ostringstream ss;
        sem.dump(ss);
        writeFile(semFile, ss.str());
    }

    if (showPhase(3)) {
        std::cout << (semOk ? "  [OK] No semantic errors. Type checking passed.\n"
                            : "  [FAIL] Semantic errors found (see .sem file).\n");
        std::cout << "  -> Symbol Table & Semantics: " << semFile << "\n";
        if (showDetails) {
            printArtifact("PHASE 3 OUTPUT: SYMBOL TABLE & TYPE CHECKING", semFile);
        }
    }

    if (!semOk) {
        for (auto& e : sem.errors())
            std::cerr << "    [Line " << e.line << "] " << e.message << "\n";
        std::cerr << "  [!] Semantic analysis failed. Aborting pipeline.\n";
        std::cerr << "      Fix the errors above and run again.\n";
        return 1;
    }

    // ======================================================================
    // PHASE 4: Intermediate Code Generation (Three-Address Code)
    // ======================================================================
    if (showPhase(4)) {
        printBanner("PHASE 4: IR Code Generation (Three-Address Code)");
    }

    IRGenerator irGen(sem.symTable());
    IRProgram   irProg = irGen.generate(g_program);
    std::string irFile = outDir + "/" + base + ".ir";

    {
        std::ostringstream ss;
        irProg.dump(ss);
        writeFile(irFile, ss.str());
    }

    if (showPhase(4)) {
        std::cout << "  [OK] Three-Address Code (TAC) generated successfully.\n";
        std::cout << "  -> Initial IR Instructions : " << irProg.instrs.size() << "\n";
        std::cout << "  -> Jumps Backpatched       : " << irGen.backpatchCount() << "\n";
        std::cout << "  -> Unresolved Jumps Left   : " << irGen.unresolvedJumpCount() << "\n";
        std::cout << "  -> IR Output File          : " << irFile << "\n";
        if (showDetails) {
            printArtifact("PHASE 4 OUTPUT: THREE-ADDRESS CODE (TAC)", irFile);
        }
    }

    // ======================================================================
    // PHASE 5: IR Code Optimization (Constant Folding & Dead Code Elimination)
    // ======================================================================
    if (showPhase(5)) {
        printBanner("PHASE 5: IR Code Optimization (Constant Folding & Dead Code Elimination)");
    }

    IROptimizer optimizer;
    IRProgram   optProg = optimizer.optimize(irProg);
    std::string optIrFile = outDir + "/" + base + ".opt.ir";
    std::string optReportFile = outDir + "/" + base + ".opt_report.txt";

    {
        std::ostringstream ss;
        optProg.dump(ss);
        writeFile(optIrFile, ss.str());
    }
    {
        std::ostringstream ss;
        optimizer.dumpReport(ss);
        writeFile(optReportFile, ss.str());
    }

    if (showPhase(5)) {
        const auto& st = optimizer.stats();
        std::cout << "  [OK] Optimization Engine executed: " << st.totalPasses << " passes.\n";
        std::cout << "  -> Initial Instructions    : " << st.initialInstrCount << "\n";
        std::cout << "  -> Optimized Instructions  : " << st.optimizedInstrCount << "\n";
        std::cout << "  -> Instructions Eliminated : " << st.instructionsEliminated() << " ("
                  << std::fixed << std::setprecision(1) << st.reductionPercentage() << "% reduction)\n";
        std::cout << "  -> Constant Foldings       : " << st.constantFoldingCount << "\n";
        std::cout << "  -> Constant Propagations   : " << st.constantPropagationCount << "\n";
        std::cout << "  -> Dead Branches Eliminated: " << st.deadBranchCount << "\n";
        std::cout << "  -> Unreachable Code Elim   : " << st.unreachableCodeCount << "\n";
        std::cout << "  -> Dead Stores Eliminated  : " << st.deadStoreCount << "\n";
        std::cout << "  -> Optimized IR File       : " << optIrFile << "\n";
        std::cout << "  -> Optimization Report     : " << optReportFile << "\n";
        if (showDetails) {
            printArtifact("PHASE 5 OUTPUT: OPTIMIZED TAC", optIrFile);
            printArtifact("PHASE 5 OUTPUT: OPTIMIZATION REPORT", optReportFile);
        }
    }

    // ======================================================================
    // PHASE 6: Bytecode Generation (JVM .class File & Disassembly)
    // ======================================================================
    if (showPhase(6)) {
        printBanner("PHASE 6: Bytecode Generation (JVM Class & Disassembly)");
    }

    // The front end exports the optimized IR itself (not the AST).  The Java +
    // ASM backend walks these IR operations and emits JVM instructions.
    std::string tirFile = outDir + "/" + base + ".opt.tir";
    std::string tirError;
    if (!writeOptimizedIRJson(optProg, tirFile, tirError)) {
        std::cerr << "  [!] Optimized IR export failed: " << tirError << "\n";
        return 1;
    }

    if (showPhase(6)) {
        std::cout << "  -> Optimized IR (ASM Input): " << tirFile << "\n";
        std::cout << "  -> Backend                 : Java + ASM (lib/asm.jar)\n";
    }

    std::string asmCmd = "java -cp \"tools/asm_backend;lib/asm.jar\" AsmBackend \"" +
                         tirFile + "\" \"" + outDir + "\"";
    int asmRc = system(asmCmd.c_str());
    if (asmRc != 0) {
        std::cerr << "  [!] ASM bytecode generation failed.\n";
        std::cerr << "      The Java backend could not run. Check that a JDK is installed\n";
        std::cerr << "      and that 'java' and 'javac' are on PATH:  java -version\n";
        std::cerr << "      If the message above says 'UnsupportedClassVersionError',\n";
        std::cerr << "      the JDK is older than tools\\asm_backend; install JDK 17 or newer.\n";
        return 1;
    }

    std::vector<std::string> classFiles;
    for (auto* cls : g_program->classes) {
        std::string cf = outDir + "/" + cls->name + ".class";
        if (fs::exists(cf)) {
            classFiles.push_back(cf);
        }
    }

    for (auto& cf : classFiles) {
        if (showPhase(6)) {
            std::cout << "  -> JVM Class File Written  : " << cf << "\n";
        }
        std::string stem = cf.substr(0, cf.size() - 6);
        std::string bytecodeCmd = "javap -c -p \"" + cf + "\" > \"" +
                                  stem + ".bytecode\" 2>&1";
        system(bytecodeCmd.c_str());
        std::string javapCmd = "javap -c -verbose -p \"" + cf + "\" > \"" +
                               stem + ".javap\" 2>&1";
        system(javapCmd.c_str());

        if (showPhase(6) && showDetails) {
            printArtifact("PHASE 6 OUTPUT: JVM BYTECODE (" +
                          fs::path(cf).stem().string() + ")", stem + ".bytecode");
        }
    }

    // ======================================================================
    // PHASE 7: Program Execution (JVM Runtime)
    // ======================================================================
    std::string runOutput;
    std::string mainClass;
    for (auto* cls : g_program->classes) {
        for (auto* m : cls->methods) {
            if (m->name == "main") { mainClass = cls->name; break; }
        }
        if (!mainClass.empty()) break;
    }

    std::string execOutputFile = outDir + "/" + base + ".output";
    int runRc = 0;

    if (doRun && !mainClass.empty()) {
        std::string classFile = outDir + "/" + mainClass + ".class";
        if (showPhase(7)) {
            printBanner("PHASE 7: Execution (Our Mini JVM Runtime)");
            std::cout << "  Bytecode Target : " << classFile << "\n";
            std::cout << "  Execution Engine: Mini JVM (Arithmetic Stack-based Interpreter)\n";
            std::cout << "  -------------------------------------------------------------\n";
        }

        minijvm::MiniJVM vm;
        if (!vm.loadClass(classFile)) {
            std::cerr << "  [!] Mini JVM failed to load bytecode class: " << classFile << "\n";
            runRc = 1;
        } else {
            bool ok = vm.execute("main", showDetails);
            runOutput = vm.getProgramOutput();
            writeFile(execOutputFile, runOutput);
            runRc = ok ? 0 : 1;

            if (showPhase(7)) {
                if (showDetails) {
                    std::cout << vm.getExecutionLog();
                    std::cout << "\n  -- MINI JVM RUNTIME STDOUT OUTPUT ---------------------------\n";
                }
                std::cout << runOutput;
                std::cout << "  -------------------------------------------------------------\n";
                if (runRc != 0) {
                    std::cout << "  [!] Mini JVM runtime exception / execution failure.\n";
                } else {
                    std::cout << "  [+] Mini JVM execution SUCCEEDED.\n";
                }
                std::cout << "  -> Program Execution Output: " << execOutputFile << "\n";
            }
        }
    }

    // ======================================================================
    // COMBINED COMPILATION PIPELINE REPORT
    // ======================================================================
    const auto& st = optimizer.stats();
    std::ostringstream combinedReport;

    combinedReport << "================================================================================\n";
    combinedReport << "                COMBINED COMPILATION PIPELINE REPORT                            \n";
    combinedReport << "  Source File : " << srcFile << "\n";
    combinedReport << "  Main Class  : " << (mainClass.empty() ? "(none)" : mainClass) << "\n";
    combinedReport << "================================================================================\n\n";

    combinedReport << "PHASE-WISE RESULTS SUMMARY:\n";
    combinedReport << "--------------------------------------------------------------------------------\n";
    combinedReport << "  [Phase 1: Lexical Analysis]     Tokens Count   : " << totalTokens << " (SUCCESS)\n";
    combinedReport << "  [Phase 2: Syntax & BNF Parser]  BNF Rules Used : " << g_appliedBNFRules.size() << " / 53 (CONFORMANT)\n";
    combinedReport << "  [Phase 3: Semantic Analysis]    Type Check     : " << (semOk ? "PASSED (0 Errors)" : "WARNINGS") << "\n";
    combinedReport << "  [Phase 4: IR Generation]        Initial TAC    : " << irProg.instrs.size() << " instructions\n";
    combinedReport << "  [Phase 5: IR Optimization]      Optimized TAC  : " << st.optimizedInstrCount << " instructions\n";
    combinedReport << "                                  Optimization   : Constant Folding (" << st.constantFoldingCount << "), "
                   << "Dead Code Eliminated (" << (st.deadBranchCount + st.unreachableCodeCount + st.deadStoreCount) << ")\n";
    combinedReport << "                                  Size Reduction : " << std::fixed << std::setprecision(1) << st.reductionPercentage() << "%\n";
    combinedReport << "  [Phase 6: Bytecode Generation]  Classes Built  : " << classFiles.size() << " (.class + .bytecode + .javap) via Java + ASM\n";
    combinedReport << "  [Phase 7: Program Execution]    Mini JVM Status: " << (!doRun ? "SKIPPED (--no-run)" : (mainClass.empty() ? "SKIPPED (no main)" : (runRc == 0 ? "SUCCESS" : "FAILED (runtime error)"))) << "\n\n";

    if (doRun && !runOutput.empty()) {
        combinedReport << "RUNTIME EXECUTION OUTPUT:\n";
        combinedReport << "--------------------------------------------------------------------------------\n";
        combinedReport << runOutput;
        combinedReport << "--------------------------------------------------------------------------------\n\n";
    }

    combinedReport << "GENERATED ARTIFACTS IN " << outDir << "/:\n";
    combinedReport << "--------------------------------------------------------------------------------\n";
    combinedReport << "  - Tokens Stream       : " << base << ".tokens\n";
    combinedReport << "  - AST Tree (ASCII)    : " << base << ".ast\n";
    combinedReport << "  - AST Tree (SVG image): " << base << ".ast.svg\n";
    combinedReport << "  - 53 BNF Conformance  : " << base << ".bnf\n";
    combinedReport << "  - Semantic Symbol Tbl : " << base << ".sem\n";
    combinedReport << "  - Three-Address Code  : " << base << ".ir\n";
    combinedReport << "  - Optimized TAC IR    : " << base << ".opt.ir\n";
    combinedReport << "  - Optimized IR for ASM: " << base << ".opt.tir\n";
    combinedReport << "  - Optimization Report : " << base << ".opt_report.txt\n";
    for (auto& cf : classFiles) {
        std::string bn = fs::path(cf).stem().string();
        combinedReport << "  - JVM Binary Class    : " << bn << ".class\n";
        combinedReport << "  - Bytecode Disassembly: " << bn << ".bytecode\n";
        combinedReport << "  - Javap Output        : " << bn << ".javap\n";
    }
    combinedReport << "  - Runtime Output      : " << base << ".output\n";
    combinedReport << "  - Combined Report     : " << base << ".combined.txt\n";
    combinedReport << "================================================================================\n";

    std::string combinedStr = combinedReport.str();
    std::string combinedFile = outDir + "/" + base + ".combined.txt";
    writeFile(combinedFile, combinedStr);

    if (targetPhase == 0 || combinedOnly) {
        std::cout << "\n" << combinedStr << "\n";
    }

    delete g_program;
    return (doRun && runRc != 0) ? 1 : 0;
}
