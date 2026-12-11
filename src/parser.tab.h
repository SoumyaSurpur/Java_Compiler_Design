/* A Bison parser, made by GNU Bison 3.8.2.  */

/* Bison interface for Yacc-like parsers in C

   Copyright (C) 1984, 1989-1990, 2000-2015, 2018-2021 Free Software Foundation,
   Inc.

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <https://www.gnu.org/licenses/>.  */

/* As a special exception, you may create a larger work that contains
   part or all of the Bison parser skeleton and distribute that work
   under terms of your choice, so long as that work isn't itself a
   parser generator using the skeleton or a modified version thereof
   as a parser skeleton.  Alternatively, if you modify or redistribute
   the parser skeleton itself, you may (at your option) remove this
   special exception, which will cause the skeleton and the resulting
   Bison output files to be licensed under the GNU General Public
   License without this special exception.

   This special exception was added by the Free Software Foundation in
   version 2.2 of Bison.  */

/* DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
   especially those whose name start with YY_ or yy_.  They are
   private implementation details that can be changed or removed.  */

#ifndef YY_YY_SRC_PARSER_TAB_H_INCLUDED
# define YY_YY_SRC_PARSER_TAB_H_INCLUDED
/* Debug traces.  */
#ifndef YYDEBUG
# define YYDEBUG 0
#endif
#if YYDEBUG
extern int yydebug;
#endif
/* "%code requires" blocks.  */
#line 96 "src\\parser.y"

#include <string>
#include <vector>
#include "ast.h"

#line 55 "src\\parser.tab.h"

/* Token kinds.  */
#ifndef YYTOKENTYPE
# define YYTOKENTYPE
  enum yytokentype
  {
    YYEMPTY = -2,
    YYEOF = 0,                     /* "end of file"  */
    YYerror = 256,                 /* error  */
    YYUNDEF = 257,                 /* "invalid token"  */
    INT_LIT = 258,                 /* INT_LIT  */
    TRUE_LIT = 259,                /* TRUE_LIT  */
    FALSE_LIT = 260,               /* FALSE_LIT  */
    CLASS = 261,                   /* CLASS  */
    FLOAT_LIT = 262,               /* FLOAT_LIT  */
    CHAR_LIT = 263,                /* CHAR_LIT  */
    STRING_LIT = 264,              /* STRING_LIT  */
    IDENT = 265,                   /* IDENT  */
    ABSTRACT = 266,                /* ABSTRACT  */
    BOOLEAN = 267,                 /* BOOLEAN  */
    BREAK = 268,                   /* BREAK  */
    CHAR = 269,                    /* CHAR  */
    CONTINUE = 270,                /* CONTINUE  */
    ELSE = 271,                    /* ELSE  */
    EXTENDS = 272,                 /* EXTENDS  */
    FINAL = 273,                   /* FINAL  */
    FLOAT_KW = 274,                /* FLOAT_KW  */
    FOR = 275,                     /* FOR  */
    IF = 276,                      /* IF  */
    INT_KW = 277,                  /* INT_KW  */
    NEW = 278,                     /* NEW  */
    NULL_KW = 279,                 /* NULL_KW  */
    PRIVATE = 280,                 /* PRIVATE  */
    PROTECTED = 281,               /* PROTECTED  */
    PUBLIC = 282,                  /* PUBLIC  */
    RETURN = 283,                  /* RETURN  */
    STATIC = 284,                  /* STATIC  */
    STRING_KW = 285,               /* STRING_KW  */
    SUPER = 286,                   /* SUPER  */
    THIS_KW = 287,                 /* THIS_KW  */
    VOID = 288,                    /* VOID  */
    WHILE = 289,                   /* WHILE  */
    INC = 290,                     /* INC  */
    DEC = 291,                     /* DEC  */
    PLUS_ASSIGN = 292,             /* PLUS_ASSIGN  */
    MINUS_ASSIGN = 293,            /* MINUS_ASSIGN  */
    STAR_ASSIGN = 294,             /* STAR_ASSIGN  */
    SLASH_ASSIGN = 295,            /* SLASH_ASSIGN  */
    MOD_ASSIGN = 296,              /* MOD_ASSIGN  */
    AND = 297,                     /* AND  */
    OR = 298,                      /* OR  */
    EQ = 299,                      /* EQ  */
    NEQ = 300,                     /* NEQ  */
    LE = 301,                      /* LE  */
    GE = 302,                      /* GE  */
    ARROW = 303,                   /* ARROW  */
    UMINUS = 304,                  /* UMINUS  */
    THEN = 305                     /* THEN  */
  };
  typedef enum yytokentype yytoken_kind_t;
#endif

/* Value type.  */
#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED
union YYSTYPE
{
#line 106 "src\\parser.y"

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

#line 147 "src\\parser.tab.h"

};
typedef union YYSTYPE YYSTYPE;
# define YYSTYPE_IS_TRIVIAL 1
# define YYSTYPE_IS_DECLARED 1
#endif


extern YYSTYPE yylval;


int yyparse (void);


#endif /* !YY_YY_SRC_PARSER_TAB_H_INCLUDED  */
