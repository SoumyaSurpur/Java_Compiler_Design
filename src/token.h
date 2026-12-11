#pragma once
// token.h - Token type definitions shared across lexer/parser
// This file is auto-included by the Bison-generated parser

#ifndef TOKEN_H
#define TOKEN_H

// Forward declaration so ast.h can include token.h without circular deps
#include <string>

// Literal value union used in Bison %union
typedef struct {
    int    ival;
    float  fval;
    char   cval;
    char*  sval;   // heap-allocated string (strdup)
} TokenValue;

#endif // TOKEN_H
