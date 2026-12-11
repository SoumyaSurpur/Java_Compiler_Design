%{
/*
 * parser.y - Bison LALR(1) grammar for the Java subset
 *
 * Implements the 53 Formal BNF Grammar Rules:
 *   1.  <program>
 *   2.  <class-declaration>
 *   3.  <class-modifiers>
 *   4.  <class-body>
 *   5.  <class-members>
 *   6.  <class-member>
 *   7.  <main-method>
 *   8.  <block>
 *   9.  <statement-list>
 *   10. <statement>
 *   11. <empty-statement>
 *   12. <variable-declaration>
 *   13. <variable-declaration-without-semicolon>
 *   14. <type>
 *   15. <assignment>
 *   16. <assignment-without-semicolon>
 *   17. <compound-assignment>
 *   18. <expression>
 *   19. <additive-expression>
 *   20. <multiplicative-expression>
 *   21. <unary-expression>
 *   22. <primary-expression>
 *   23. <factor>
 *   24. <term>
 *   25. <relational-expression>
 *   26. <equality-expression>
 *   27. <logical-and-expression>
 *   28. <logical-or-expression>
 *   29. <condition>
 *   30. <print-statement>
 *   31. <argument-list>
 *   32. <if-statement>
 *   33. <while-statement>
 *   34. <for-statement>
 *   35. <for-initializer>
 *   36. <optional-condition>
 *   37. <optional-update>
 *   38. <break-statement>
 *   39. <continue-statement>
 *   40. <return-statement>
 *   41. <method-declaration>
 *   42. <method-modifiers>
 *   43. <type-or-void>
 *   44. <parameter-list>
 *   45. <parameter>
 *   46. <method-call>
 *   47. <array-declaration>
 *   48. <array-access>
 *   49. INTEGER
 *   50. STRING_LITERAL
 *   51. BOOLEAN_LITERAL
 *   52. SINGLE_LINE_COMMENT
 *   53. MULTI_LINE_COMMENT
 */

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <iostream>

#include "ast.h"
#include "bnf.h"

// Forward declaration of lex function
extern int  yylex();
extern int  yylineno;
extern char* yytext;
void yyerror(const char* msg);

// The global program root set by the parser
extern ProgramNode* g_program;

// Global current-class pointer (used by memberDecl to collect members)
static ClassDecl* g_curClass = nullptr;

// Source line captured when a declaration's modifiers are reduced. It is used
// to attach a declaration line to fields, methods and constructors.
static int g_declLine = 0;

// Helper to build a TypeNode
static TypeNode makeType(const std::string& name, int dims = 0) {
    TypeNode t; t.name = name; t.arrayDim = dims; return t;
}

%}

/* %code requires is injected into parser.tab.h so AST types are available
   both in the generated header and wherever it is included (e.g. lex.yy.cpp) */
%code requires {
#include <string>
#include <vector>
#include "ast.h"
}

%define parse.error verbose
%expect 1

/* ─── Value types ─── */
%union {
    int    ival;
    float  fval;
    char   cval;
    char*  sval;

    ASTNode*        node;
    ExprNode*       expr;
    StmtNode*       stmt;
    Block*          block;
    ClassDecl*      classDecl;
    MethodDecl*     methodDecl;
    FieldDecl*      fieldDecl;
    TypeNode*       typeNode;
    ParamNode*      paramNode;

    std::vector<StmtNode*>*    stmtList;
    std::vector<ExprNode*>*    exprList;
    std::vector<ClassDecl*>*   classList;
    std::vector<MethodDecl*>*  methodList;
    std::vector<FieldDecl*>*   fieldList;
    std::vector<ParamNode>*    paramList;
    std::vector<std::string>*  strList;
}

/* ─── Terminals ─── */
%token <ival> INT_LIT TRUE_LIT FALSE_LIT
%token <ival> CLASS
%token <fval> FLOAT_LIT
%token <cval> CHAR_LIT
%token <sval> STRING_LIT IDENT

/* Keywords */
%token ABSTRACT BOOLEAN BREAK CHAR CONTINUE
%token ELSE EXTENDS FINAL FLOAT_KW FOR IF INT_KW
%token NEW NULL_KW PRIVATE PROTECTED PUBLIC RETURN
%token STATIC STRING_KW SUPER THIS_KW VOID WHILE

/* Operators */
%token INC DEC
%token PLUS_ASSIGN MINUS_ASSIGN STAR_ASSIGN SLASH_ASSIGN MOD_ASSIGN
%token AND OR EQ NEQ LE GE
%token ARROW

/* ─── Non-terminal types ─── */
%type <classList>  classDecls
%type <classDecl>  classDecl classBody
%type <strList>    modifiers
%type <typeNode>   type primitiveType
%type <fieldDecl>  fieldDecl
%type <methodDecl> methodDecl constructorDecl
%type <paramList>  paramList paramListOpt
%type <paramNode>  param
%type <block>      block
%type <stmtList>   stmtList
%type <stmt>       stmt varDeclStmt exprStmt ifStmt whileStmt forStmt returnStmt forInit
%type <expr>       expr assignExpr ternaryExpr orExpr andExpr eqExpr relExpr
%type <expr>       addExpr mulExpr unaryExpr postfixExpr primaryExpr
%type <expr>       newExpr arrayCreationExpr
%type <exprList>   argList argListOpt

/* ─── Precedence & Associativity ─── */
%right '=' PLUS_ASSIGN MINUS_ASSIGN STAR_ASSIGN SLASH_ASSIGN MOD_ASSIGN
%right '?' ':'
%left  OR
%left  AND
%left  EQ NEQ
%left  '<' '>' LE GE
%left  '+' '-'
%left  '*' '/' '%'
%right UMINUS '!' '~'
%left  INC DEC '.' '['

/* Resolve dangling-else shift/reduce conflict by preferring shift (ELSE binds to nearest IF) */
%right THEN ELSE

%start program_root

%%

/* ═══════════════════════════════════════════════════════════════════════════
   Top-level
   ═════════════════════════════════════════════════════════════════════════ */
program_root
    : classDecls
      {
          recordBNFRule(1); // Rule 1: <program>
          g_program = new ProgramNode();
          g_program->classes = *$1;
          delete $1;
      }
    ;

classDecls
    : classDecls classDecl
      { $1->push_back($2); $$ = $1; }
    | classDecl
      { $$ = new std::vector<ClassDecl*>(); $$->push_back($1); }
    ;

/* ═══════════════════════════════════════════════════════════════════════════
   Class Declaration
   ═════════════════════════════════════════════════════════════════════════ */
classDecl
    : modifiers CLASS IDENT '{' classBody '}'
      {
          recordBNFRule(2); // Rule 2: <class-declaration>
          $5->modifiers = *$1; $5->name = $3;
          $5->line = $2;
          delete $1; free($3);
          $$ = $5;
      }
    | modifiers CLASS IDENT EXTENDS IDENT '{' classBody '}'
      {
          recordBNFRule(2); // Rule 2: <class-declaration>
          $7->modifiers = *$1; $7->name = $3; $7->superClass = $5;
          $7->line = $2;
          delete $1; free($3); free($5);
          $$ = $7;
      }
    ;

classBody
    : /* empty */
      { recordBNFRule(4); $$ = new ClassDecl(); g_curClass = $$; }
    | classBody classMembers
      { recordBNFRule(4); g_curClass = $1; $$ = $1; }
    ;

classMembers
    : methodDecl
      { recordBNFRule(5); recordBNFRule(6); g_curClass->methods.push_back($1); }
    | fieldDecl
      { recordBNFRule(5); recordBNFRule(6); g_curClass->fields.push_back($1); }
    | constructorDecl
      { recordBNFRule(5); recordBNFRule(6); g_curClass->methods.push_back($1); }
    ;

/* ─── Modifiers ─── */
modifiers
    : /* empty */            { g_declLine = yylineno; $$ = new std::vector<std::string>(); }
    | modifiers PUBLIC       { recordBNFRule(3); recordBNFRule(42); $1->push_back("public");    $$ = $1; }
    | modifiers PRIVATE      { recordBNFRule(3); recordBNFRule(42); $1->push_back("private");   $$ = $1; }
    | modifiers PROTECTED    { recordBNFRule(3); recordBNFRule(42); $1->push_back("protected"); $$ = $1; }
    | modifiers STATIC       { recordBNFRule(3); recordBNFRule(42); $1->push_back("static");    $$ = $1; }
    | modifiers FINAL        { recordBNFRule(3); recordBNFRule(42); $1->push_back("final");     $$ = $1; }
    | modifiers ABSTRACT     { recordBNFRule(3); recordBNFRule(42); $1->push_back("abstract");  $$ = $1; }
    ;

/* ═══════════════════════════════════════════════════════════════════════════
   Field Declaration
   ═════════════════════════════════════════════════════════════════════════ */
fieldDecl
    : modifiers type IDENT ';'
      {
          auto* f = new FieldDecl();
          f->modifiers = *$1; f->type = *$2; f->name = $3; f->line = g_declLine;
          delete $1; delete $2; free($3);
          $$ = f;
      }
    | modifiers type IDENT '=' expr ';'
      {
          auto* f = new FieldDecl();
          f->modifiers = *$1; f->type = *$2; f->name = $3; f->init = $5;
          f->line = g_declLine;
          delete $1; delete $2; free($3);
          $$ = f;
      }
    ;

/* ═══════════════════════════════════════════════════════════════════════════
   Method Declaration
   ═════════════════════════════════════════════════════════════════════════ */
methodDecl
    : modifiers VOID IDENT '(' paramListOpt ')' block
      {
          recordBNFRule(41); // Rule 41: <method-declaration>
          recordBNFRule(43); // Rule 43: <type-or-void>
          if ($3 && strcmp($3, "main") == 0) recordBNFRule(7); // Rule 7: <main-method>
          auto* m = new MethodDecl();
          m->modifiers = *$1; m->returnType = makeType("void"); m->name = $3;
          m->params = *$5; m->body = $7; m->line = g_declLine;
          delete $1; free($3); delete $5;
          $$ = m;
      }
    | modifiers VOID IDENT '(' paramListOpt ')' ';'
      {
          recordBNFRule(41); recordBNFRule(43);
          if ($3 && strcmp($3, "main") == 0) recordBNFRule(7);
          auto* m = new MethodDecl();
          m->modifiers = *$1; m->returnType = makeType("void"); m->name = $3;
          m->params = *$5; m->body = nullptr; m->line = g_declLine;
          delete $1; free($3); delete $5;
          $$ = m;
      }
    | modifiers type IDENT '(' paramListOpt ')' block
      {
          recordBNFRule(41); recordBNFRule(43);
          if ($3 && strcmp($3, "main") == 0) recordBNFRule(7);
          auto* m = new MethodDecl();
          m->modifiers = *$1; m->returnType = *$2; m->name = $3;
          m->params = *$5; m->body = $7; m->line = g_declLine;
          delete $1; delete $2; free($3); delete $5;
          $$ = m;
      }
    | modifiers type IDENT '(' paramListOpt ')' ';'
      {
          recordBNFRule(41); recordBNFRule(43);
          if ($3 && strcmp($3, "main") == 0) recordBNFRule(7);
          auto* m = new MethodDecl();
          m->modifiers = *$1; m->returnType = *$2; m->name = $3;
          m->params = *$5; m->body = nullptr; m->line = g_declLine;
          delete $1; delete $2; free($3); delete $5;
          $$ = m;
      }
    ;

/* Constructor */
constructorDecl
    : modifiers IDENT '(' paramListOpt ')' block
      {
          recordBNFRule(6);
          auto* m = new MethodDecl();
          m->modifiers = *$1;
          m->returnType = makeType("void");
          m->name = "<init>";
          m->params = *$4; m->body = $6; m->line = g_declLine;
          delete $1; free($2); delete $4;
          $$ = m;
      }
    ;

/* ─── Parameters ─── */
paramListOpt
    : /* empty */ { $$ = new std::vector<ParamNode>(); }
    | paramList   { $$ = $1; }
    ;

paramList
    : param
      { recordBNFRule(44); $$ = new std::vector<ParamNode>(); $$->push_back(*$1); delete $1; }
    | paramList ',' param
      { recordBNFRule(44); $1->push_back(*$3); delete $3; $$ = $1; }
    ;

param
    : type IDENT
      {
          recordBNFRule(45);
          auto* p = new ParamNode(); p->type = *$1; p->name = $2;
          p->line = yylineno;
          delete $1; free($2); $$ = p;
      }
    ;

/* ═══════════════════════════════════════════════════════════════════════════
   Types
   ═════════════════════════════════════════════════════════════════════════ */
type
    : primitiveType             { recordBNFRule(14); $$ = $1; }
    | primitiveType '[' ']'
      { recordBNFRule(14); $1->arrayDim++; $$ = $1; }
    | IDENT
      { recordBNFRule(14); $$ = new TypeNode(); $$->name = $1; free($1); }
    ;

primitiveType
    : INT_KW    { recordBNFRule(14); recordBNFRule(43); $$ = new TypeNode(); $$->name = "int"; }
    | FLOAT_KW  { recordBNFRule(14); recordBNFRule(43); $$ = new TypeNode(); $$->name = "float"; }
    | BOOLEAN   { recordBNFRule(14); recordBNFRule(43); $$ = new TypeNode(); $$->name = "boolean"; }
    | CHAR      { recordBNFRule(14); recordBNFRule(43); $$ = new TypeNode(); $$->name = "char"; }
    | STRING_KW { recordBNFRule(14); recordBNFRule(43); $$ = new TypeNode(); $$->name = "String"; }
    ;

/* ═══════════════════════════════════════════════════════════════════════════
   Statements
   ═════════════════════════════════════════════════════════════════════════ */
block
    : '{' stmtList '}'
      { recordBNFRule(8); $$ = new Block(*$2, yylineno); delete $2; }
    | '{' '}'
      { recordBNFRule(8); $$ = new Block({}, yylineno); }
    ;

stmtList
    : stmt
      { recordBNFRule(9); $$ = new std::vector<StmtNode*>(); if ($1) $$->push_back($1); }
    | stmtList stmt
      { recordBNFRule(9); if ($2) $1->push_back($2); $$ = $1; }
    ;

stmt
    : varDeclStmt  { recordBNFRule(10); $$ = $1; }
    | exprStmt     { recordBNFRule(10); $$ = $1; }
    | ifStmt       { recordBNFRule(10); $$ = $1; }
    | whileStmt    { recordBNFRule(10); $$ = $1; }
    | forStmt      { recordBNFRule(10); $$ = $1; }
    | returnStmt   { recordBNFRule(10); $$ = $1; }
    | BREAK ';'    { recordBNFRule(10); recordBNFRule(38); $$ = new BreakStmt(yylineno); }
    | CONTINUE ';' { recordBNFRule(10); recordBNFRule(39); $$ = new ContinueStmt(yylineno); }
    | block        { recordBNFRule(10); $$ = $1; }
    | ';'          { recordBNFRule(10); recordBNFRule(11); $$ = nullptr; }
    ;

/* Variable Declaration */
varDeclStmt
    : type IDENT ';'
      { recordBNFRule(12); recordBNFRule(13); $$ = new VarDeclStmt(*$1, $2, nullptr, yylineno); delete $1; free($2); }
    | type IDENT '=' expr ';'
      { recordBNFRule(12); recordBNFRule(13); $$ = new VarDeclStmt(*$1, $2, $4, yylineno); delete $1; free($2); }
    ;

/* Expression Statement */
exprStmt
    : expr ';' { recordBNFRule(10); $$ = new ExprStmt($1, yylineno); }
    ;

/* If Statement — %prec THEN resolves dangling-else */
ifStmt
    : IF '(' expr ')' stmt %prec THEN    { recordBNFRule(29); recordBNFRule(32); $$ = new IfStmt($3, $5, nullptr, yylineno); }
    | IF '(' expr ')' stmt ELSE stmt     { recordBNFRule(29); recordBNFRule(32); $$ = new IfStmt($3, $5, $7, yylineno); }
    ;

/* While Statement */
whileStmt
    : WHILE '(' expr ')' stmt { recordBNFRule(29); recordBNFRule(33); $$ = new WhileStmt($3, $5, yylineno); }
    ;

/* For Statement */
forStmt
    : FOR '(' forInit expr ';' expr ')' stmt
      { recordBNFRule(34); recordBNFRule(36); recordBNFRule(37); $$ = new ForStmt($3, $4, $6, $8, yylineno); }
    | FOR '(' forInit ';' expr ')' stmt
      { recordBNFRule(34); recordBNFRule(37); $$ = new ForStmt($3, nullptr, $5, $7, yylineno); }
    | FOR '(' forInit expr ';' ')' stmt
      { recordBNFRule(34); recordBNFRule(36); $$ = new ForStmt($3, $4, nullptr, $7, yylineno); }
    | FOR '(' forInit ';' ')' stmt
      { recordBNFRule(34); $$ = new ForStmt($3, nullptr, nullptr, $6, yylineno); }
    ;

forInit
    : type IDENT '=' expr ';'
      { recordBNFRule(35); $$ = new VarDeclStmt(*$1, $2, $4, yylineno); delete $1; free($2); }
    | expr ';'
      { recordBNFRule(35); $$ = new ExprStmt($1, yylineno); }
    | ';'
      { $$ = nullptr; }
    ;

/* Return Statement */
returnStmt
    : RETURN expr ';' { recordBNFRule(40); $$ = new ReturnStmt($2, yylineno); }
    | RETURN ';'      { recordBNFRule(40); $$ = new ReturnStmt(nullptr, yylineno); }
    ;

/* ═══════════════════════════════════════════════════════════════════════════
   Expressions
   ═════════════════════════════════════════════════════════════════════════ */
expr
    : assignExpr { recordBNFRule(18); $$ = $1; }
    ;

assignExpr
    : ternaryExpr { $$ = $1; }
    | unaryExpr '='           expr { recordBNFRule(15); recordBNFRule(16); $$ = new AssignExpr("=",  $1, $3, yylineno); }
    | unaryExpr PLUS_ASSIGN   expr { recordBNFRule(17); $$ = new AssignExpr("+=", $1, $3, yylineno); }
    | unaryExpr MINUS_ASSIGN  expr { recordBNFRule(17); $$ = new AssignExpr("-=", $1, $3, yylineno); }
    | unaryExpr STAR_ASSIGN   expr { recordBNFRule(17); $$ = new AssignExpr("*=", $1, $3, yylineno); }
    | unaryExpr SLASH_ASSIGN  expr { recordBNFRule(17); $$ = new AssignExpr("/=", $1, $3, yylineno); }
    | unaryExpr MOD_ASSIGN    expr { recordBNFRule(17); $$ = new AssignExpr("%=", $1, $3, yylineno); }
    ;

ternaryExpr
    : orExpr { $$ = $1; }
    | orExpr '?' expr ':' expr { recordBNFRule(29); $$ = new TernaryExpr($1, $3, $5, yylineno); }
    ;

orExpr
    : andExpr { $$ = $1; }
    | orExpr OR andExpr { recordBNFRule(28); $$ = new BinaryExpr("||", $1, $3, yylineno); }
    ;

andExpr
    : eqExpr { $$ = $1; }
    | andExpr AND eqExpr { recordBNFRule(27); $$ = new BinaryExpr("&&", $1, $3, yylineno); }
    ;

eqExpr
    : relExpr { $$ = $1; }
    | eqExpr EQ  relExpr { recordBNFRule(26); $$ = new BinaryExpr("==", $1, $3, yylineno); }
    | eqExpr NEQ relExpr { recordBNFRule(26); $$ = new BinaryExpr("!=", $1, $3, yylineno); }
    ;

relExpr
    : addExpr { $$ = $1; }
    | relExpr '<'  addExpr { recordBNFRule(25); $$ = new BinaryExpr("<",  $1, $3, yylineno); }
    | relExpr '>'  addExpr { recordBNFRule(25); $$ = new BinaryExpr(">",  $1, $3, yylineno); }
    | relExpr LE   addExpr { recordBNFRule(25); $$ = new BinaryExpr("<=", $1, $3, yylineno); }
    | relExpr GE   addExpr { recordBNFRule(25); $$ = new BinaryExpr(">=", $1, $3, yylineno); }
    ;

addExpr
    : mulExpr { $$ = $1; }
    | addExpr '+' mulExpr { recordBNFRule(19); $$ = new BinaryExpr("+", $1, $3, yylineno); }
    | addExpr '-' mulExpr { recordBNFRule(19); $$ = new BinaryExpr("-", $1, $3, yylineno); }
    ;

mulExpr
    : unaryExpr { $$ = $1; }
    | mulExpr '*' unaryExpr { recordBNFRule(20); recordBNFRule(24); $$ = new BinaryExpr("*", $1, $3, yylineno); }
    | mulExpr '/' unaryExpr { recordBNFRule(20); recordBNFRule(24); $$ = new BinaryExpr("/", $1, $3, yylineno); }
    | mulExpr '%' unaryExpr { recordBNFRule(20); recordBNFRule(24); $$ = new BinaryExpr("%", $1, $3, yylineno); }
    ;

unaryExpr
    : postfixExpr                    { $$ = $1; }
    | '-' unaryExpr %prec UMINUS     { recordBNFRule(21); $$ = new UnaryExpr("-",  $2, false, yylineno); }
    | '!' unaryExpr                  { recordBNFRule(21); $$ = new UnaryExpr("!",  $2, false, yylineno); }
    | '~' unaryExpr                  { recordBNFRule(21); $$ = new UnaryExpr("~",  $2, false, yylineno); }
    | INC unaryExpr                  { recordBNFRule(21); $$ = new UnaryExpr("++", $2, false, yylineno); }
    | DEC unaryExpr                  { recordBNFRule(21); $$ = new UnaryExpr("--", $2, false, yylineno); }
    | '(' INT_KW ')' unaryExpr       { recordBNFRule(21); $$ = new CastExpr(makeType("int"),   $4, yylineno); }
    | '(' FLOAT_KW ')' unaryExpr     { recordBNFRule(21); $$ = new CastExpr(makeType("float"), $4, yylineno); }
    | '(' CHAR ')' unaryExpr         { recordBNFRule(21); $$ = new CastExpr(makeType("char"),  $4, yylineno); }
    | '(' IDENT ')' unaryExpr        { recordBNFRule(21); $$ = new CastExpr(makeType($2),      $4, yylineno); free($2); }
    ;

postfixExpr
    : primaryExpr              { recordBNFRule(23); $$ = $1; }
    | postfixExpr INC          { recordBNFRule(23); $$ = new UnaryExpr("++", $1, true,  yylineno); }
    | postfixExpr DEC          { recordBNFRule(23); $$ = new UnaryExpr("--", $1, true,  yylineno); }
    | postfixExpr '.' IDENT
      { $$ = new FieldAccessExpr($1, $3, yylineno); free($3); }
    | postfixExpr '.' IDENT '(' argListOpt ')'
      {
          recordBNFRule(46);
          if ($3 && (strcmp($3, "println") == 0 || strcmp($3, "print") == 0)) recordBNFRule(30);
          $$ = new MethodCallExpr($1, $3, *$5, yylineno); free($3); delete $5;
      }
    | postfixExpr '[' expr ']'
      { recordBNFRule(48); $$ = new ArrayAccessExpr($1, $3, yylineno); }
    ;

primaryExpr
    : INT_LIT               { recordBNFRule(22); $$ = new IntLiteral($1, yylineno); }
    | FLOAT_LIT             { recordBNFRule(22); $$ = new FloatLiteral($1, yylineno); }
    | TRUE_LIT              { recordBNFRule(22); $$ = new BoolLiteral(true,  yylineno); }
    | FALSE_LIT             { recordBNFRule(22); $$ = new BoolLiteral(false, yylineno); }
    | CHAR_LIT              { recordBNFRule(22); $$ = new CharLiteral($1, yylineno); }
    | STRING_LIT            { recordBNFRule(22); $$ = new StringLiteral($1, yylineno); free($1); }
    | NULL_KW               { recordBNFRule(22); $$ = new NullLiteral(yylineno); }
    | THIS_KW               { recordBNFRule(22); $$ = new IdentExpr("this", yylineno); }
    | SUPER                 { recordBNFRule(22); $$ = new IdentExpr("super", yylineno); }
    | IDENT                 { recordBNFRule(22); $$ = new IdentExpr($1, yylineno); free($1); }
    | '(' expr ')'          { $$ = $2; }
    | newExpr               { recordBNFRule(22); $$ = $1; }
    | arrayCreationExpr     { recordBNFRule(22); $$ = $1; }
    | IDENT '(' argListOpt ')'
      { recordBNFRule(22); recordBNFRule(46); $$ = new MethodCallExpr(nullptr, $1, *$3, yylineno); free($1); delete $3; }
    ;

newExpr
    : NEW IDENT '(' argListOpt ')'
      { $$ = new NewObjectExpr($2, *$4, yylineno); free($2); delete $4; }
    ;

arrayCreationExpr
    : NEW INT_KW    '[' expr ']' { recordBNFRule(47); $$ = new NewArrayExpr(makeType("int"),     $4, yylineno); }
    | NEW FLOAT_KW  '[' expr ']' { recordBNFRule(47); $$ = new NewArrayExpr(makeType("float"),   $4, yylineno); }
    | NEW BOOLEAN   '[' expr ']' { recordBNFRule(47); $$ = new NewArrayExpr(makeType("boolean"), $4, yylineno); }
    | NEW CHAR      '[' expr ']' { recordBNFRule(47); $$ = new NewArrayExpr(makeType("char"),    $4, yylineno); }
    | NEW STRING_KW '[' expr ']' { recordBNFRule(47); $$ = new NewArrayExpr(makeType("String"),  $4, yylineno); }
    | NEW IDENT     '[' expr ']' { recordBNFRule(47); $$ = new NewArrayExpr(makeType($2),        $4, yylineno); free($2); }
    ;

argListOpt
    : /* empty */ { $$ = new std::vector<ExprNode*>(); }
    | argList     { $$ = $1; }
    ;

argList
    : expr
      { recordBNFRule(31); $$ = new std::vector<ExprNode*>(); $$->push_back($1); }
    | argList ',' expr
      { recordBNFRule(31); $1->push_back($3); $$ = $1; }
    ;

%%

void yyerror(const char* msg) {
    fprintf(stderr, "Parse error at line %d: %s (near '%s')\n",
            yylineno, msg, yytext ? yytext : "");
}
