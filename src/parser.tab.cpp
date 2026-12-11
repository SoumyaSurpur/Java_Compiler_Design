/* A Bison parser, made by GNU Bison 3.8.2.  */

/* Bison implementation for Yacc-like parsers in C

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

/* C LALR(1) parser skeleton written by Richard Stallman, by
   simplifying the original so-called "semantic" parser.  */

/* DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
   especially those whose name start with YY_ or yy_.  They are
   private implementation details that can be changed or removed.  */

/* All symbols defined below should begin with yy or YY, to avoid
   infringing on user name space.  This should be done even for local
   variables, as they might otherwise be expanded by user macros.
   There are some unavoidable exceptions within include files to
   define necessary library symbols; they are noted "INFRINGES ON
   USER NAME SPACE" below.  */

/* Identify Bison output, and Bison version.  */
#define YYBISON 30802

/* Bison version string.  */
#define YYBISON_VERSION "3.8.2"

/* Skeleton name.  */
#define YYSKELETON_NAME "yacc.c"

/* Pure parsers.  */
#define YYPURE 0

/* Push parsers.  */
#define YYPUSH 0

/* Pull parsers.  */
#define YYPULL 1




/* First part of user prologue.  */
#line 1 "src\\parser.y"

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


#line 164 "src\\parser.tab.cpp"

# ifndef YY_CAST
#  ifdef __cplusplus
#   define YY_CAST(Type, Val) static_cast<Type> (Val)
#   define YY_REINTERPRET_CAST(Type, Val) reinterpret_cast<Type> (Val)
#  else
#   define YY_CAST(Type, Val) ((Type) (Val))
#   define YY_REINTERPRET_CAST(Type, Val) ((Type) (Val))
#  endif
# endif
# ifndef YY_NULLPTR
#  if defined __cplusplus
#   if 201103L <= __cplusplus
#    define YY_NULLPTR nullptr
#   else
#    define YY_NULLPTR 0
#   endif
#  else
#   define YY_NULLPTR ((void*)0)
#  endif
# endif

#include "parser.tab.h"
/* Symbol kind.  */
enum yysymbol_kind_t
{
  YYSYMBOL_YYEMPTY = -2,
  YYSYMBOL_YYEOF = 0,                      /* "end of file"  */
  YYSYMBOL_YYerror = 1,                    /* error  */
  YYSYMBOL_YYUNDEF = 2,                    /* "invalid token"  */
  YYSYMBOL_INT_LIT = 3,                    /* INT_LIT  */
  YYSYMBOL_TRUE_LIT = 4,                   /* TRUE_LIT  */
  YYSYMBOL_FALSE_LIT = 5,                  /* FALSE_LIT  */
  YYSYMBOL_CLASS = 6,                      /* CLASS  */
  YYSYMBOL_FLOAT_LIT = 7,                  /* FLOAT_LIT  */
  YYSYMBOL_CHAR_LIT = 8,                   /* CHAR_LIT  */
  YYSYMBOL_STRING_LIT = 9,                 /* STRING_LIT  */
  YYSYMBOL_IDENT = 10,                     /* IDENT  */
  YYSYMBOL_ABSTRACT = 11,                  /* ABSTRACT  */
  YYSYMBOL_BOOLEAN = 12,                   /* BOOLEAN  */
  YYSYMBOL_BREAK = 13,                     /* BREAK  */
  YYSYMBOL_CHAR = 14,                      /* CHAR  */
  YYSYMBOL_CONTINUE = 15,                  /* CONTINUE  */
  YYSYMBOL_ELSE = 16,                      /* ELSE  */
  YYSYMBOL_EXTENDS = 17,                   /* EXTENDS  */
  YYSYMBOL_FINAL = 18,                     /* FINAL  */
  YYSYMBOL_FLOAT_KW = 19,                  /* FLOAT_KW  */
  YYSYMBOL_FOR = 20,                       /* FOR  */
  YYSYMBOL_IF = 21,                        /* IF  */
  YYSYMBOL_INT_KW = 22,                    /* INT_KW  */
  YYSYMBOL_NEW = 23,                       /* NEW  */
  YYSYMBOL_NULL_KW = 24,                   /* NULL_KW  */
  YYSYMBOL_PRIVATE = 25,                   /* PRIVATE  */
  YYSYMBOL_PROTECTED = 26,                 /* PROTECTED  */
  YYSYMBOL_PUBLIC = 27,                    /* PUBLIC  */
  YYSYMBOL_RETURN = 28,                    /* RETURN  */
  YYSYMBOL_STATIC = 29,                    /* STATIC  */
  YYSYMBOL_STRING_KW = 30,                 /* STRING_KW  */
  YYSYMBOL_SUPER = 31,                     /* SUPER  */
  YYSYMBOL_THIS_KW = 32,                   /* THIS_KW  */
  YYSYMBOL_VOID = 33,                      /* VOID  */
  YYSYMBOL_WHILE = 34,                     /* WHILE  */
  YYSYMBOL_INC = 35,                       /* INC  */
  YYSYMBOL_DEC = 36,                       /* DEC  */
  YYSYMBOL_PLUS_ASSIGN = 37,               /* PLUS_ASSIGN  */
  YYSYMBOL_MINUS_ASSIGN = 38,              /* MINUS_ASSIGN  */
  YYSYMBOL_STAR_ASSIGN = 39,               /* STAR_ASSIGN  */
  YYSYMBOL_SLASH_ASSIGN = 40,              /* SLASH_ASSIGN  */
  YYSYMBOL_MOD_ASSIGN = 41,                /* MOD_ASSIGN  */
  YYSYMBOL_AND = 42,                       /* AND  */
  YYSYMBOL_OR = 43,                        /* OR  */
  YYSYMBOL_EQ = 44,                        /* EQ  */
  YYSYMBOL_NEQ = 45,                       /* NEQ  */
  YYSYMBOL_LE = 46,                        /* LE  */
  YYSYMBOL_GE = 47,                        /* GE  */
  YYSYMBOL_ARROW = 48,                     /* ARROW  */
  YYSYMBOL_49_ = 49,                       /* '='  */
  YYSYMBOL_50_ = 50,                       /* '?'  */
  YYSYMBOL_51_ = 51,                       /* ':'  */
  YYSYMBOL_52_ = 52,                       /* '<'  */
  YYSYMBOL_53_ = 53,                       /* '>'  */
  YYSYMBOL_54_ = 54,                       /* '+'  */
  YYSYMBOL_55_ = 55,                       /* '-'  */
  YYSYMBOL_56_ = 56,                       /* '*'  */
  YYSYMBOL_57_ = 57,                       /* '/'  */
  YYSYMBOL_58_ = 58,                       /* '%'  */
  YYSYMBOL_UMINUS = 59,                    /* UMINUS  */
  YYSYMBOL_60_ = 60,                       /* '!'  */
  YYSYMBOL_61_ = 61,                       /* '~'  */
  YYSYMBOL_62_ = 62,                       /* '.'  */
  YYSYMBOL_63_ = 63,                       /* '['  */
  YYSYMBOL_THEN = 64,                      /* THEN  */
  YYSYMBOL_65_ = 65,                       /* '{'  */
  YYSYMBOL_66_ = 66,                       /* '}'  */
  YYSYMBOL_67_ = 67,                       /* ';'  */
  YYSYMBOL_68_ = 68,                       /* '('  */
  YYSYMBOL_69_ = 69,                       /* ')'  */
  YYSYMBOL_70_ = 70,                       /* ','  */
  YYSYMBOL_71_ = 71,                       /* ']'  */
  YYSYMBOL_YYACCEPT = 72,                  /* $accept  */
  YYSYMBOL_program_root = 73,              /* program_root  */
  YYSYMBOL_classDecls = 74,                /* classDecls  */
  YYSYMBOL_classDecl = 75,                 /* classDecl  */
  YYSYMBOL_classBody = 76,                 /* classBody  */
  YYSYMBOL_classMembers = 77,              /* classMembers  */
  YYSYMBOL_modifiers = 78,                 /* modifiers  */
  YYSYMBOL_fieldDecl = 79,                 /* fieldDecl  */
  YYSYMBOL_methodDecl = 80,                /* methodDecl  */
  YYSYMBOL_constructorDecl = 81,           /* constructorDecl  */
  YYSYMBOL_paramListOpt = 82,              /* paramListOpt  */
  YYSYMBOL_paramList = 83,                 /* paramList  */
  YYSYMBOL_param = 84,                     /* param  */
  YYSYMBOL_type = 85,                      /* type  */
  YYSYMBOL_primitiveType = 86,             /* primitiveType  */
  YYSYMBOL_block = 87,                     /* block  */
  YYSYMBOL_stmtList = 88,                  /* stmtList  */
  YYSYMBOL_stmt = 89,                      /* stmt  */
  YYSYMBOL_varDeclStmt = 90,               /* varDeclStmt  */
  YYSYMBOL_exprStmt = 91,                  /* exprStmt  */
  YYSYMBOL_ifStmt = 92,                    /* ifStmt  */
  YYSYMBOL_whileStmt = 93,                 /* whileStmt  */
  YYSYMBOL_forStmt = 94,                   /* forStmt  */
  YYSYMBOL_forInit = 95,                   /* forInit  */
  YYSYMBOL_returnStmt = 96,                /* returnStmt  */
  YYSYMBOL_expr = 97,                      /* expr  */
  YYSYMBOL_assignExpr = 98,                /* assignExpr  */
  YYSYMBOL_ternaryExpr = 99,               /* ternaryExpr  */
  YYSYMBOL_orExpr = 100,                   /* orExpr  */
  YYSYMBOL_andExpr = 101,                  /* andExpr  */
  YYSYMBOL_eqExpr = 102,                   /* eqExpr  */
  YYSYMBOL_relExpr = 103,                  /* relExpr  */
  YYSYMBOL_addExpr = 104,                  /* addExpr  */
  YYSYMBOL_mulExpr = 105,                  /* mulExpr  */
  YYSYMBOL_unaryExpr = 106,                /* unaryExpr  */
  YYSYMBOL_postfixExpr = 107,              /* postfixExpr  */
  YYSYMBOL_primaryExpr = 108,              /* primaryExpr  */
  YYSYMBOL_newExpr = 109,                  /* newExpr  */
  YYSYMBOL_arrayCreationExpr = 110,        /* arrayCreationExpr  */
  YYSYMBOL_argListOpt = 111,               /* argListOpt  */
  YYSYMBOL_argList = 112                   /* argList  */
};
typedef enum yysymbol_kind_t yysymbol_kind_t;




#ifdef short
# undef short
#endif

/* On compilers that do not define __PTRDIFF_MAX__ etc., make sure
   <limits.h> and (if available) <stdint.h> are included
   so that the code can choose integer types of a good width.  */

#ifndef __PTRDIFF_MAX__
# include <limits.h> /* INFRINGES ON USER NAME SPACE */
# if defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stdint.h> /* INFRINGES ON USER NAME SPACE */
#  define YY_STDINT_H
# endif
#endif

/* Narrow types that promote to a signed type and that can represent a
   signed or unsigned integer of at least N bits.  In tables they can
   save space and decrease cache pressure.  Promoting to a signed type
   helps avoid bugs in integer arithmetic.  */

#ifdef __INT_LEAST8_MAX__
typedef __INT_LEAST8_TYPE__ yytype_int8;
#elif defined YY_STDINT_H
typedef int_least8_t yytype_int8;
#else
typedef signed char yytype_int8;
#endif

#ifdef __INT_LEAST16_MAX__
typedef __INT_LEAST16_TYPE__ yytype_int16;
#elif defined YY_STDINT_H
typedef int_least16_t yytype_int16;
#else
typedef short yytype_int16;
#endif

/* Work around bug in HP-UX 11.23, which defines these macros
   incorrectly for preprocessor constants.  This workaround can likely
   be removed in 2023, as HPE has promised support for HP-UX 11.23
   (aka HP-UX 11i v2) only through the end of 2022; see Table 2 of
   <https://h20195.www2.hpe.com/V2/getpdf.aspx/4AA4-7673ENW.pdf>.  */
#ifdef __hpux
# undef UINT_LEAST8_MAX
# undef UINT_LEAST16_MAX
# define UINT_LEAST8_MAX 255
# define UINT_LEAST16_MAX 65535
#endif

#if defined __UINT_LEAST8_MAX__ && __UINT_LEAST8_MAX__ <= __INT_MAX__
typedef __UINT_LEAST8_TYPE__ yytype_uint8;
#elif (!defined __UINT_LEAST8_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST8_MAX <= INT_MAX)
typedef uint_least8_t yytype_uint8;
#elif !defined __UINT_LEAST8_MAX__ && UCHAR_MAX <= INT_MAX
typedef unsigned char yytype_uint8;
#else
typedef short yytype_uint8;
#endif

#if defined __UINT_LEAST16_MAX__ && __UINT_LEAST16_MAX__ <= __INT_MAX__
typedef __UINT_LEAST16_TYPE__ yytype_uint16;
#elif (!defined __UINT_LEAST16_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST16_MAX <= INT_MAX)
typedef uint_least16_t yytype_uint16;
#elif !defined __UINT_LEAST16_MAX__ && USHRT_MAX <= INT_MAX
typedef unsigned short yytype_uint16;
#else
typedef int yytype_uint16;
#endif

#ifndef YYPTRDIFF_T
# if defined __PTRDIFF_TYPE__ && defined __PTRDIFF_MAX__
#  define YYPTRDIFF_T __PTRDIFF_TYPE__
#  define YYPTRDIFF_MAXIMUM __PTRDIFF_MAX__
# elif defined PTRDIFF_MAX
#  ifndef ptrdiff_t
#   include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  endif
#  define YYPTRDIFF_T ptrdiff_t
#  define YYPTRDIFF_MAXIMUM PTRDIFF_MAX
# else
#  define YYPTRDIFF_T long
#  define YYPTRDIFF_MAXIMUM LONG_MAX
# endif
#endif

#ifndef YYSIZE_T
# ifdef __SIZE_TYPE__
#  define YYSIZE_T __SIZE_TYPE__
# elif defined size_t
#  define YYSIZE_T size_t
# elif defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  define YYSIZE_T size_t
# else
#  define YYSIZE_T unsigned
# endif
#endif

#define YYSIZE_MAXIMUM                                  \
  YY_CAST (YYPTRDIFF_T,                                 \
           (YYPTRDIFF_MAXIMUM < YY_CAST (YYSIZE_T, -1)  \
            ? YYPTRDIFF_MAXIMUM                         \
            : YY_CAST (YYSIZE_T, -1)))

#define YYSIZEOF(X) YY_CAST (YYPTRDIFF_T, sizeof (X))


/* Stored state numbers (used for stacks). */
typedef yytype_int16 yy_state_t;

/* State numbers in computations.  */
typedef int yy_state_fast_t;

#ifndef YY_
# if defined YYENABLE_NLS && YYENABLE_NLS
#  if ENABLE_NLS
#   include <libintl.h> /* INFRINGES ON USER NAME SPACE */
#   define YY_(Msgid) dgettext ("bison-runtime", Msgid)
#  endif
# endif
# ifndef YY_
#  define YY_(Msgid) Msgid
# endif
#endif


#ifndef YY_ATTRIBUTE_PURE
# if defined __GNUC__ && 2 < __GNUC__ + (96 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_PURE __attribute__ ((__pure__))
# else
#  define YY_ATTRIBUTE_PURE
# endif
#endif

#ifndef YY_ATTRIBUTE_UNUSED
# if defined __GNUC__ && 2 < __GNUC__ + (7 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_UNUSED __attribute__ ((__unused__))
# else
#  define YY_ATTRIBUTE_UNUSED
# endif
#endif

/* Suppress unused-variable warnings by "using" E.  */
#if ! defined lint || defined __GNUC__
# define YY_USE(E) ((void) (E))
#else
# define YY_USE(E) /* empty */
#endif

/* Suppress an incorrect diagnostic about yylval being uninitialized.  */
#if defined __GNUC__ && ! defined __ICC && 406 <= __GNUC__ * 100 + __GNUC_MINOR__
# if __GNUC__ * 100 + __GNUC_MINOR__ < 407
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")
# else
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")              \
    _Pragma ("GCC diagnostic ignored \"-Wmaybe-uninitialized\"")
# endif
# define YY_IGNORE_MAYBE_UNINITIALIZED_END      \
    _Pragma ("GCC diagnostic pop")
#else
# define YY_INITIAL_VALUE(Value) Value
#endif
#ifndef YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_END
#endif
#ifndef YY_INITIAL_VALUE
# define YY_INITIAL_VALUE(Value) /* Nothing. */
#endif

#if defined __cplusplus && defined __GNUC__ && ! defined __ICC && 6 <= __GNUC__
# define YY_IGNORE_USELESS_CAST_BEGIN                          \
    _Pragma ("GCC diagnostic push")                            \
    _Pragma ("GCC diagnostic ignored \"-Wuseless-cast\"")
# define YY_IGNORE_USELESS_CAST_END            \
    _Pragma ("GCC diagnostic pop")
#endif
#ifndef YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_END
#endif


#define YY_ASSERT(E) ((void) (0 && (E)))

#if 1

/* The parser invokes alloca or malloc; define the necessary symbols.  */

# ifdef YYSTACK_USE_ALLOCA
#  if YYSTACK_USE_ALLOCA
#   ifdef __GNUC__
#    define YYSTACK_ALLOC __builtin_alloca
#   elif defined __BUILTIN_VA_ARG_INCR
#    include <alloca.h> /* INFRINGES ON USER NAME SPACE */
#   elif defined _AIX
#    define YYSTACK_ALLOC __alloca
#   elif defined _MSC_VER
#    include <malloc.h> /* INFRINGES ON USER NAME SPACE */
#    define alloca _alloca
#   else
#    define YYSTACK_ALLOC alloca
#    if ! defined _ALLOCA_H && ! defined EXIT_SUCCESS
#     include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
      /* Use EXIT_SUCCESS as a witness for stdlib.h.  */
#     ifndef EXIT_SUCCESS
#      define EXIT_SUCCESS 0
#     endif
#    endif
#   endif
#  endif
# endif

# ifdef YYSTACK_ALLOC
   /* Pacify GCC's 'empty if-body' warning.  */
#  define YYSTACK_FREE(Ptr) do { /* empty */; } while (0)
#  ifndef YYSTACK_ALLOC_MAXIMUM
    /* The OS might guarantee only one guard page at the bottom of the stack,
       and a page size can be as small as 4096 bytes.  So we cannot safely
       invoke alloca (N) if N exceeds 4096.  Use a slightly smaller number
       to allow for a few compiler-allocated temporary stack slots.  */
#   define YYSTACK_ALLOC_MAXIMUM 4032 /* reasonable circa 2006 */
#  endif
# else
#  define YYSTACK_ALLOC YYMALLOC
#  define YYSTACK_FREE YYFREE
#  ifndef YYSTACK_ALLOC_MAXIMUM
#   define YYSTACK_ALLOC_MAXIMUM YYSIZE_MAXIMUM
#  endif
#  if (defined __cplusplus && ! defined EXIT_SUCCESS \
       && ! ((defined YYMALLOC || defined malloc) \
             && (defined YYFREE || defined free)))
#   include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
#   ifndef EXIT_SUCCESS
#    define EXIT_SUCCESS 0
#   endif
#  endif
#  ifndef YYMALLOC
#   define YYMALLOC malloc
#   if ! defined malloc && ! defined EXIT_SUCCESS
void *malloc (YYSIZE_T); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
#  ifndef YYFREE
#   define YYFREE free
#   if ! defined free && ! defined EXIT_SUCCESS
void free (void *); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
# endif
#endif /* 1 */

#if (! defined yyoverflow \
     && (! defined __cplusplus \
         || (defined YYSTYPE_IS_TRIVIAL && YYSTYPE_IS_TRIVIAL)))

/* A type that is properly aligned for any stack member.  */
union yyalloc
{
  yy_state_t yyss_alloc;
  YYSTYPE yyvs_alloc;
};

/* The size of the maximum gap between one aligned stack and the next.  */
# define YYSTACK_GAP_MAXIMUM (YYSIZEOF (union yyalloc) - 1)

/* The size of an array large to enough to hold all stacks, each with
   N elements.  */
# define YYSTACK_BYTES(N) \
     ((N) * (YYSIZEOF (yy_state_t) + YYSIZEOF (YYSTYPE)) \
      + YYSTACK_GAP_MAXIMUM)

# define YYCOPY_NEEDED 1

/* Relocate STACK from its old location to the new one.  The
   local variables YYSIZE and YYSTACKSIZE give the old and new number of
   elements in the stack, and YYPTR gives the new location of the
   stack.  Advance YYPTR to a properly aligned location for the next
   stack.  */
# define YYSTACK_RELOCATE(Stack_alloc, Stack)                           \
    do                                                                  \
      {                                                                 \
        YYPTRDIFF_T yynewbytes;                                         \
        YYCOPY (&yyptr->Stack_alloc, Stack, yysize);                    \
        Stack = &yyptr->Stack_alloc;                                    \
        yynewbytes = yystacksize * YYSIZEOF (*Stack) + YYSTACK_GAP_MAXIMUM; \
        yyptr += yynewbytes / YYSIZEOF (*yyptr);                        \
      }                                                                 \
    while (0)

#endif

#if defined YYCOPY_NEEDED && YYCOPY_NEEDED
/* Copy COUNT objects from SRC to DST.  The source and destination do
   not overlap.  */
# ifndef YYCOPY
#  if defined __GNUC__ && 1 < __GNUC__
#   define YYCOPY(Dst, Src, Count) \
      __builtin_memcpy (Dst, Src, YY_CAST (YYSIZE_T, (Count)) * sizeof (*(Src)))
#  else
#   define YYCOPY(Dst, Src, Count)              \
      do                                        \
        {                                       \
          YYPTRDIFF_T yyi;                      \
          for (yyi = 0; yyi < (Count); yyi++)   \
            (Dst)[yyi] = (Src)[yyi];            \
        }                                       \
      while (0)
#  endif
# endif
#endif /* !YYCOPY_NEEDED */

/* YYFINAL -- State number of the termination state.  */
#define YYFINAL  5
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   650

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  72
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  41
/* YYNRULES -- Number of rules.  */
#define YYNRULES  137
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  269

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   305


/* YYTRANSLATE(TOKEN-NUM) -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex, with out-of-bounds checking.  */
#define YYTRANSLATE(YYX)                                \
  (0 <= (YYX) && (YYX) <= YYMAXUTOK                     \
   ? YY_CAST (yysymbol_kind_t, yytranslate[YYX])        \
   : YYSYMBOL_YYUNDEF)

/* YYTRANSLATE[TOKEN-NUM] -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex.  */
static const yytype_int8 yytranslate[] =
{
       0,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,    60,     2,     2,     2,    58,     2,     2,
      68,    69,    56,    54,    70,    55,    62,    57,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,    51,    67,
      52,    49,    53,    50,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,    63,     2,    71,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,    65,     2,    66,    61,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     1,     2,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    59,    64
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   190,   190,   200,   202,   210,   218,   230,   231,   236,
     238,   240,   246,   247,   248,   249,   250,   251,   252,   259,
     266,   280,   291,   301,   311,   325,   340,   341,   345,   347,
     352,   365,   366,   368,   373,   374,   375,   376,   377,   384,
     386,   391,   393,   398,   399,   400,   401,   402,   403,   404,
     405,   406,   407,   412,   414,   420,   425,   426,   431,   436,
     438,   440,   442,   447,   449,   451,   457,   458,   465,   469,
     470,   471,   472,   473,   474,   475,   479,   480,   484,   485,
     489,   490,   494,   495,   496,   500,   501,   502,   503,   504,
     508,   509,   510,   514,   515,   516,   517,   521,   522,   523,
     524,   525,   526,   527,   528,   529,   530,   534,   535,   536,
     537,   539,   545,   550,   551,   552,   553,   554,   555,   556,
     557,   558,   559,   560,   561,   562,   563,   568,   573,   574,
     575,   576,   577,   578,   582,   583,   587,   589
};
#endif

/** Accessing symbol of state STATE.  */
#define YY_ACCESSING_SYMBOL(State) YY_CAST (yysymbol_kind_t, yystos[State])

#if 1
/* The user-facing name of the symbol whose (internal) number is
   YYSYMBOL.  No bounds checking.  */
static const char *yysymbol_name (yysymbol_kind_t yysymbol) YY_ATTRIBUTE_UNUSED;

/* YYTNAME[SYMBOL-NUM] -- String name of the symbol SYMBOL-NUM.
   First, the terminals, then, starting at YYNTOKENS, nonterminals.  */
static const char *const yytname[] =
{
  "\"end of file\"", "error", "\"invalid token\"", "INT_LIT", "TRUE_LIT",
  "FALSE_LIT", "CLASS", "FLOAT_LIT", "CHAR_LIT", "STRING_LIT", "IDENT",
  "ABSTRACT", "BOOLEAN", "BREAK", "CHAR", "CONTINUE", "ELSE", "EXTENDS",
  "FINAL", "FLOAT_KW", "FOR", "IF", "INT_KW", "NEW", "NULL_KW", "PRIVATE",
  "PROTECTED", "PUBLIC", "RETURN", "STATIC", "STRING_KW", "SUPER",
  "THIS_KW", "VOID", "WHILE", "INC", "DEC", "PLUS_ASSIGN", "MINUS_ASSIGN",
  "STAR_ASSIGN", "SLASH_ASSIGN", "MOD_ASSIGN", "AND", "OR", "EQ", "NEQ",
  "LE", "GE", "ARROW", "'='", "'?'", "':'", "'<'", "'>'", "'+'", "'-'",
  "'*'", "'/'", "'%'", "UMINUS", "'!'", "'~'", "'.'", "'['", "THEN", "'{'",
  "'}'", "';'", "'('", "')'", "','", "']'", "$accept", "program_root",
  "classDecls", "classDecl", "classBody", "classMembers", "modifiers",
  "fieldDecl", "methodDecl", "constructorDecl", "paramListOpt",
  "paramList", "param", "type", "primitiveType", "block", "stmtList",
  "stmt", "varDeclStmt", "exprStmt", "ifStmt", "whileStmt", "forStmt",
  "forInit", "returnStmt", "expr", "assignExpr", "ternaryExpr", "orExpr",
  "andExpr", "eqExpr", "relExpr", "addExpr", "mulExpr", "unaryExpr",
  "postfixExpr", "primaryExpr", "newExpr", "arrayCreationExpr",
  "argListOpt", "argList", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-158)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-34)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
    -158,    21,    30,  -158,    11,  -158,  -158,    29,  -158,  -158,
    -158,  -158,  -158,  -158,   -11,    32,  -158,    10,    -9,  -158,
    -158,  -158,   222,  -158,  -158,  -158,    -1,    15,  -158,  -158,
    -158,  -158,  -158,    81,   100,    58,  -158,    36,    55,   -35,
      53,  -158,    56,    57,  -158,   118,    36,   582,  -158,    36,
    -158,    65,    36,  -158,    77,  -158,  -158,  -158,  -158,  -158,
    -158,    85,    37,  -158,  -158,  -158,   582,   582,   582,   582,
     582,   480,    87,  -158,  -158,   -31,   114,     8,    47,     6,
      45,    33,   -28,  -158,  -158,  -158,    88,   274,  -158,  -158,
     -54,   582,   -48,    95,    96,    97,    99,   102,  -158,  -158,
    -158,  -158,  -158,     0,    98,   101,   110,   111,  -158,   582,
     582,   582,   582,   582,   582,   582,   582,   582,   582,   582,
     582,   582,   582,   582,   582,   582,   582,   582,   582,  -158,
    -158,   156,   582,   -22,    -6,   115,   117,   113,   122,   514,
     123,  -158,  -158,   158,  -158,   340,  -158,  -158,  -158,  -158,
    -158,  -158,  -158,   125,  -158,  -158,  -158,   116,   124,   582,
     582,   582,   582,   582,   582,   582,   582,   582,   582,   582,
    -158,   114,  -158,   142,     8,    47,    47,     6,     6,     6,
       6,    45,    45,  -158,  -158,  -158,  -158,  -158,  -158,  -158,
    -158,  -158,   129,   127,  -158,  -158,  -158,  -158,   446,   582,
    -158,   132,   582,   -40,  -158,  -158,  -158,  -158,   582,   131,
     135,   134,   136,   147,   148,   149,  -158,  -158,  -158,  -158,
     582,   582,  -158,  -158,   159,   548,   146,   152,  -158,   153,
     582,  -158,  -158,  -158,  -158,  -158,  -158,  -158,  -158,  -158,
    -158,   154,   175,   140,   160,  -158,   406,   406,   161,  -158,
     582,   406,   157,   207,   209,  -158,  -158,   162,  -158,   406,
     406,   166,   406,  -158,  -158,  -158,   406,  -158,  -158
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_uint8 yydefact[] =
{
      12,     0,    12,     4,     0,     1,     3,     0,    18,    17,
      14,    15,    13,    16,     0,     0,     7,     0,    12,     7,
       5,     8,     0,    10,     9,    11,    12,    33,    36,    37,
      35,    34,    38,     0,     0,    31,     6,    26,     0,     0,
       0,    33,     0,    27,    28,     0,    26,     0,    19,    26,
      32,     0,     0,    30,     0,   113,   115,   116,   114,   117,
     118,   122,     0,   119,   121,   120,     0,     0,     0,     0,
       0,     0,     0,    68,    69,    76,    78,    80,    82,    85,
      90,    93,    97,   107,   124,   125,     0,     0,    25,    29,
       0,   134,     0,     0,     0,     0,     0,     0,   101,   102,
      98,    99,   100,   122,     0,     0,     0,     0,    20,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   108,
     109,     0,     0,     0,   122,     0,     0,     0,     0,     0,
       0,    40,    52,     0,    51,     0,    41,    43,    44,    45,
      46,    47,    48,     0,    22,    21,   136,     0,   135,     0,
     134,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     123,    79,    93,     0,    81,    83,    84,    88,    89,    86,
      87,    91,    92,    94,    95,    96,    71,    72,    73,    74,
      75,    70,   110,     0,    24,    23,    49,    50,     0,     0,
      67,     0,     0,     0,    39,    42,    55,   126,     0,     0,
       0,     0,     0,     0,     0,     0,   106,   105,   104,   103,
       0,   134,   112,    65,     0,     0,     0,     0,    66,     0,
       0,    53,   137,   133,   127,   130,   131,   129,   128,   132,
      77,     0,     0,     0,     0,    64,     0,     0,     0,   111,
       0,     0,     0,     0,    56,    58,    54,     0,    62,     0,
       0,     0,     0,    63,    60,    61,     0,    57,    59
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -158,  -158,  -158,   235,   226,  -158,    -8,  -158,  -158,  -158,
     -23,  -158,   194,   -21,  -158,   -49,  -158,  -140,  -158,  -158,
    -158,  -158,  -158,  -158,  -158,   -47,  -158,  -158,  -158,   141,
     143,    -4,   -19,   -14,    20,  -158,  -158,  -158,  -158,  -157,
    -158
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_uint8 yydefgoto[] =
{
       0,     1,     2,     3,    18,    21,     4,    23,    24,    25,
      42,    43,    44,   143,    35,   144,   145,   146,   147,   148,
     149,   150,   151,   225,   152,   153,    73,    74,    75,    76,
      77,    78,    79,    80,    81,    82,    83,    84,    85,   157,
     158
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      72,    34,    88,   210,   -33,   205,    15,   129,   130,   230,
      22,    87,   109,   154,    47,   159,    45,     7,    22,   110,
     160,     5,     8,    54,   107,    45,    86,   231,    45,     9,
      -2,    45,    48,    49,   131,   132,    10,    11,    12,    14,
      13,   155,    17,    87,   156,   194,    41,    92,    28,    93,
      29,    94,   112,   113,    16,    30,    95,    20,    31,    96,
     118,   119,    91,   173,   241,    36,    32,    97,    91,   166,
     123,   124,   125,   126,   127,    19,   186,   187,   188,   189,
     190,   191,   128,    37,   195,   193,    98,    99,   100,   101,
     102,    38,   201,   114,   115,   177,   178,   179,   180,   116,
     117,   120,   121,   122,   181,   182,   254,   255,   175,   176,
      39,   258,   209,   156,   211,   212,   213,   214,   215,   264,
     265,    40,   267,    46,    50,    51,   268,    52,    53,   172,
      87,   172,   172,   172,   172,   172,   172,   172,   172,   172,
     183,   184,   185,    55,    56,    57,    90,    58,    59,    60,
      61,   226,   227,    91,   108,   229,   111,   133,   161,   162,
     163,   232,   164,    62,    63,   165,   192,   167,   203,   242,
     168,    64,    65,   240,   156,    66,    67,   224,   244,   169,
     170,   198,   196,   248,   197,   207,   216,   217,   218,   219,
     199,   202,   206,   220,   208,    68,   252,   221,   222,   228,
      69,    70,   233,   257,   234,   235,   261,   236,    71,   251,
      55,    56,    57,   245,    58,    59,    60,    61,   237,   238,
     239,   246,   247,   249,   250,   262,   259,   253,   256,   263,
      62,    63,    27,     8,    28,   266,    29,     6,    64,    65,
       9,    30,    66,    67,    31,    26,    89,    10,    11,    12,
     171,    13,    32,     0,   174,    33,     0,     0,     0,     0,
       0,     0,    68,     0,     0,     0,     0,    69,    70,     0,
       0,     0,     0,     0,     0,    71,   260,    55,    56,    57,
       0,    58,    59,    60,   134,     0,    28,   135,    29,   136,
       0,     0,     0,    30,   137,   138,    31,    62,    63,     0,
       0,     0,   139,     0,    32,    64,    65,     0,   140,    66,
      67,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,    68,
       0,     0,     0,     0,    69,    70,     0,     0,     0,    87,
     141,   142,    71,    55,    56,    57,     0,    58,    59,    60,
     134,     0,    28,   135,    29,   136,     0,     0,     0,    30,
     137,   138,    31,    62,    63,     0,     0,     0,   139,     0,
      32,    64,    65,     0,   140,    66,    67,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,    68,     0,     0,     0,     0,
      69,    70,     0,     0,     0,    87,   204,   142,    71,    55,
      56,    57,     0,    58,    59,    60,   134,     0,    28,   135,
      29,   136,     0,     0,     0,    30,   137,   138,    31,    62,
      63,     0,     0,     0,   139,     0,    32,    64,    65,     0,
     140,    66,    67,     0,     0,     0,     0,     0,     0,    55,
      56,    57,     0,    58,    59,    60,   134,     0,    28,     0,
      29,    68,     0,     0,     0,    30,    69,    70,    31,    62,
      63,    87,     0,   142,    71,     0,    32,    64,    65,     0,
       0,    66,    67,    55,    56,    57,     0,    58,    59,    60,
     103,     0,     0,     0,   104,     0,     0,     0,     0,   105,
       0,    68,   106,    62,    63,     0,    69,    70,     0,     0,
       0,    64,    65,   223,    71,    66,    67,    55,    56,    57,
       0,    58,    59,    60,    61,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,    68,     0,    62,    63,     0,
      69,    70,     0,     0,     0,    64,    65,     0,    71,    66,
      67,    55,    56,    57,     0,    58,    59,    60,    61,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,    68,
       0,    62,    63,     0,    69,    70,     0,     0,     0,    64,
      65,   200,    71,    66,    67,    55,    56,    57,     0,    58,
      59,    60,    61,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,    68,     0,    62,    63,     0,    69,    70,
       0,     0,     0,    64,    65,   243,    71,    66,    67,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,    68,     0,     0,
       0,     0,    69,    70,     0,     0,     0,     0,     0,     0,
      71
};

static const yytype_int16 yycheck[] =
{
      47,    22,    51,   160,    10,   145,    17,    35,    36,    49,
      18,    65,    43,    67,    49,    63,    37,     6,    26,    50,
      68,     0,    11,    46,    71,    46,    49,    67,    49,    18,
       0,    52,    67,    68,    62,    63,    25,    26,    27,    10,
      29,    90,    10,    65,    91,    67,    10,    10,    12,    12,
      14,    14,    44,    45,    65,    19,    19,    66,    22,    22,
      54,    55,    68,   110,   221,    66,    30,    30,    68,    69,
      37,    38,    39,    40,    41,    65,   123,   124,   125,   126,
     127,   128,    49,    68,   133,   132,    66,    67,    68,    69,
      70,    10,   139,    46,    47,   114,   115,   116,   117,    52,
      53,    56,    57,    58,   118,   119,   246,   247,   112,   113,
      10,   251,   159,   160,   161,   162,   163,   164,   165,   259,
     260,    63,   262,    68,    71,    69,   266,    70,    10,   109,
      65,   111,   112,   113,   114,   115,   116,   117,   118,   119,
     120,   121,   122,     3,     4,     5,    69,     7,     8,     9,
      10,   198,   199,    68,    67,   202,    42,    69,    63,    63,
      63,   208,    63,    23,    24,    63,    10,    69,    10,    10,
      69,    31,    32,   220,   221,    35,    36,   198,   225,    69,
      69,    68,    67,   230,    67,    69,   166,   167,   168,   169,
      68,    68,    67,    51,    70,    55,   243,    68,    71,    67,
      60,    61,    71,   250,    69,    71,   253,    71,    68,    69,
       3,     4,     5,    67,     7,     8,     9,    10,    71,    71,
      71,    69,    69,    69,    49,    16,    69,    67,    67,    67,
      23,    24,    10,    11,    12,    69,    14,     2,    31,    32,
      18,    19,    35,    36,    22,    19,    52,    25,    26,    27,
     109,    29,    30,    -1,   111,    33,    -1,    -1,    -1,    -1,
      -1,    -1,    55,    -1,    -1,    -1,    -1,    60,    61,    -1,
      -1,    -1,    -1,    -1,    -1,    68,    69,     3,     4,     5,
      -1,     7,     8,     9,    10,    -1,    12,    13,    14,    15,
      -1,    -1,    -1,    19,    20,    21,    22,    23,    24,    -1,
      -1,    -1,    28,    -1,    30,    31,    32,    -1,    34,    35,
      36,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    55,
      -1,    -1,    -1,    -1,    60,    61,    -1,    -1,    -1,    65,
      66,    67,    68,     3,     4,     5,    -1,     7,     8,     9,
      10,    -1,    12,    13,    14,    15,    -1,    -1,    -1,    19,
      20,    21,    22,    23,    24,    -1,    -1,    -1,    28,    -1,
      30,    31,    32,    -1,    34,    35,    36,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    55,    -1,    -1,    -1,    -1,
      60,    61,    -1,    -1,    -1,    65,    66,    67,    68,     3,
       4,     5,    -1,     7,     8,     9,    10,    -1,    12,    13,
      14,    15,    -1,    -1,    -1,    19,    20,    21,    22,    23,
      24,    -1,    -1,    -1,    28,    -1,    30,    31,    32,    -1,
      34,    35,    36,    -1,    -1,    -1,    -1,    -1,    -1,     3,
       4,     5,    -1,     7,     8,     9,    10,    -1,    12,    -1,
      14,    55,    -1,    -1,    -1,    19,    60,    61,    22,    23,
      24,    65,    -1,    67,    68,    -1,    30,    31,    32,    -1,
      -1,    35,    36,     3,     4,     5,    -1,     7,     8,     9,
      10,    -1,    -1,    -1,    14,    -1,    -1,    -1,    -1,    19,
      -1,    55,    22,    23,    24,    -1,    60,    61,    -1,    -1,
      -1,    31,    32,    67,    68,    35,    36,     3,     4,     5,
      -1,     7,     8,     9,    10,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    55,    -1,    23,    24,    -1,
      60,    61,    -1,    -1,    -1,    31,    32,    -1,    68,    35,
      36,     3,     4,     5,    -1,     7,     8,     9,    10,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    55,
      -1,    23,    24,    -1,    60,    61,    -1,    -1,    -1,    31,
      32,    67,    68,    35,    36,     3,     4,     5,    -1,     7,
       8,     9,    10,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    55,    -1,    23,    24,    -1,    60,    61,
      -1,    -1,    -1,    31,    32,    67,    68,    35,    36,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    55,    -1,    -1,
      -1,    -1,    60,    61,    -1,    -1,    -1,    -1,    -1,    -1,
      68
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int8 yystos[] =
{
       0,    73,    74,    75,    78,     0,    75,     6,    11,    18,
      25,    26,    27,    29,    10,    17,    65,    10,    76,    65,
      66,    77,    78,    79,    80,    81,    76,    10,    12,    14,
      19,    22,    30,    33,    85,    86,    66,    68,    10,    10,
      63,    10,    82,    83,    84,    85,    68,    49,    67,    68,
      71,    69,    70,    10,    82,     3,     4,     5,     7,     8,
       9,    10,    23,    24,    31,    32,    35,    36,    55,    60,
      61,    68,    97,    98,    99,   100,   101,   102,   103,   104,
     105,   106,   107,   108,   109,   110,    82,    65,    87,    84,
      69,    68,    10,    12,    14,    19,    22,    30,   106,   106,
     106,   106,   106,    10,    14,    19,    22,    97,    67,    43,
      50,    42,    44,    45,    46,    47,    52,    53,    54,    55,
      56,    57,    58,    37,    38,    39,    40,    41,    49,    35,
      36,    62,    63,    69,    10,    13,    15,    20,    21,    28,
      34,    66,    67,    85,    87,    88,    89,    90,    91,    92,
      93,    94,    96,    97,    67,    87,    97,   111,   112,    63,
      68,    63,    63,    63,    63,    63,    69,    69,    69,    69,
      69,   101,   106,    97,   102,   103,   103,   104,   104,   104,
     104,   105,   105,   106,   106,   106,    97,    97,    97,    97,
      97,    97,    10,    97,    67,    87,    67,    67,    68,    68,
      67,    97,    68,    10,    66,    89,    67,    69,    70,    97,
     111,    97,    97,    97,    97,    97,   106,   106,   106,   106,
      51,    68,    71,    67,    85,    95,    97,    97,    67,    97,
      49,    67,    97,    71,    69,    71,    71,    71,    71,    71,
      97,   111,    10,    67,    97,    67,    69,    69,    97,    69,
      49,    69,    97,    67,    89,    89,    67,    97,    89,    69,
      69,    97,    16,    67,    89,    89,    69,    89,    89
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr1[] =
{
       0,    72,    73,    74,    74,    75,    75,    76,    76,    77,
      77,    77,    78,    78,    78,    78,    78,    78,    78,    79,
      79,    80,    80,    80,    80,    81,    82,    82,    83,    83,
      84,    85,    85,    85,    86,    86,    86,    86,    86,    87,
      87,    88,    88,    89,    89,    89,    89,    89,    89,    89,
      89,    89,    89,    90,    90,    91,    92,    92,    93,    94,
      94,    94,    94,    95,    95,    95,    96,    96,    97,    98,
      98,    98,    98,    98,    98,    98,    99,    99,   100,   100,
     101,   101,   102,   102,   102,   103,   103,   103,   103,   103,
     104,   104,   104,   105,   105,   105,   105,   106,   106,   106,
     106,   106,   106,   106,   106,   106,   106,   107,   107,   107,
     107,   107,   107,   108,   108,   108,   108,   108,   108,   108,
     108,   108,   108,   108,   108,   108,   108,   109,   110,   110,
     110,   110,   110,   110,   111,   111,   112,   112
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     1,     2,     1,     6,     8,     0,     2,     1,
       1,     1,     0,     2,     2,     2,     2,     2,     2,     4,
       6,     7,     7,     7,     7,     6,     0,     1,     1,     3,
       2,     1,     3,     1,     1,     1,     1,     1,     1,     3,
       2,     1,     2,     1,     1,     1,     1,     1,     1,     2,
       2,     1,     1,     3,     5,     2,     5,     7,     5,     8,
       7,     7,     6,     5,     2,     1,     3,     2,     1,     1,
       3,     3,     3,     3,     3,     3,     1,     5,     1,     3,
       1,     3,     1,     3,     3,     1,     3,     3,     3,     3,
       1,     3,     3,     1,     3,     3,     3,     1,     2,     2,
       2,     2,     2,     4,     4,     4,     4,     1,     2,     2,
       3,     6,     4,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     3,     1,     1,     4,     5,     5,     5,
       5,     5,     5,     5,     0,     1,     1,     3
};


enum { YYENOMEM = -2 };

#define yyerrok         (yyerrstatus = 0)
#define yyclearin       (yychar = YYEMPTY)

#define YYACCEPT        goto yyacceptlab
#define YYABORT         goto yyabortlab
#define YYERROR         goto yyerrorlab
#define YYNOMEM         goto yyexhaustedlab


#define YYRECOVERING()  (!!yyerrstatus)

#define YYBACKUP(Token, Value)                                    \
  do                                                              \
    if (yychar == YYEMPTY)                                        \
      {                                                           \
        yychar = (Token);                                         \
        yylval = (Value);                                         \
        YYPOPSTACK (yylen);                                       \
        yystate = *yyssp;                                         \
        goto yybackup;                                            \
      }                                                           \
    else                                                          \
      {                                                           \
        yyerror (YY_("syntax error: cannot back up")); \
        YYERROR;                                                  \
      }                                                           \
  while (0)

/* Backward compatibility with an undocumented macro.
   Use YYerror or YYUNDEF. */
#define YYERRCODE YYUNDEF


/* Enable debugging if requested.  */
#if YYDEBUG

# ifndef YYFPRINTF
#  include <stdio.h> /* INFRINGES ON USER NAME SPACE */
#  define YYFPRINTF fprintf
# endif

# define YYDPRINTF(Args)                        \
do {                                            \
  if (yydebug)                                  \
    YYFPRINTF Args;                             \
} while (0)




# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)                    \
do {                                                                      \
  if (yydebug)                                                            \
    {                                                                     \
      YYFPRINTF (stderr, "%s ", Title);                                   \
      yy_symbol_print (stderr,                                            \
                  Kind, Value); \
      YYFPRINTF (stderr, "\n");                                           \
    }                                                                     \
} while (0)


/*-----------------------------------.
| Print this symbol's value on YYO.  |
`-----------------------------------*/

static void
yy_symbol_value_print (FILE *yyo,
                       yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep)
{
  FILE *yyoutput = yyo;
  YY_USE (yyoutput);
  if (!yyvaluep)
    return;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/*---------------------------.
| Print this symbol on YYO.  |
`---------------------------*/

static void
yy_symbol_print (FILE *yyo,
                 yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep)
{
  YYFPRINTF (yyo, "%s %s (",
             yykind < YYNTOKENS ? "token" : "nterm", yysymbol_name (yykind));

  yy_symbol_value_print (yyo, yykind, yyvaluep);
  YYFPRINTF (yyo, ")");
}

/*------------------------------------------------------------------.
| yy_stack_print -- Print the state stack from its BOTTOM up to its |
| TOP (included).                                                   |
`------------------------------------------------------------------*/

static void
yy_stack_print (yy_state_t *yybottom, yy_state_t *yytop)
{
  YYFPRINTF (stderr, "Stack now");
  for (; yybottom <= yytop; yybottom++)
    {
      int yybot = *yybottom;
      YYFPRINTF (stderr, " %d", yybot);
    }
  YYFPRINTF (stderr, "\n");
}

# define YY_STACK_PRINT(Bottom, Top)                            \
do {                                                            \
  if (yydebug)                                                  \
    yy_stack_print ((Bottom), (Top));                           \
} while (0)


/*------------------------------------------------.
| Report that the YYRULE is going to be reduced.  |
`------------------------------------------------*/

static void
yy_reduce_print (yy_state_t *yyssp, YYSTYPE *yyvsp,
                 int yyrule)
{
  int yylno = yyrline[yyrule];
  int yynrhs = yyr2[yyrule];
  int yyi;
  YYFPRINTF (stderr, "Reducing stack by rule %d (line %d):\n",
             yyrule - 1, yylno);
  /* The symbols being reduced.  */
  for (yyi = 0; yyi < yynrhs; yyi++)
    {
      YYFPRINTF (stderr, "   $%d = ", yyi + 1);
      yy_symbol_print (stderr,
                       YY_ACCESSING_SYMBOL (+yyssp[yyi + 1 - yynrhs]),
                       &yyvsp[(yyi + 1) - (yynrhs)]);
      YYFPRINTF (stderr, "\n");
    }
}

# define YY_REDUCE_PRINT(Rule)          \
do {                                    \
  if (yydebug)                          \
    yy_reduce_print (yyssp, yyvsp, Rule); \
} while (0)

/* Nonzero means print parse trace.  It is left uninitialized so that
   multiple parsers can coexist.  */
int yydebug;
#else /* !YYDEBUG */
# define YYDPRINTF(Args) ((void) 0)
# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)
# define YY_STACK_PRINT(Bottom, Top)
# define YY_REDUCE_PRINT(Rule)
#endif /* !YYDEBUG */


/* YYINITDEPTH -- initial size of the parser's stacks.  */
#ifndef YYINITDEPTH
# define YYINITDEPTH 200
#endif

/* YYMAXDEPTH -- maximum size the stacks can grow to (effective only
   if the built-in stack extension method is used).

   Do not make this value too large; the results are undefined if
   YYSTACK_ALLOC_MAXIMUM < YYSTACK_BYTES (YYMAXDEPTH)
   evaluated with infinite-precision integer arithmetic.  */

#ifndef YYMAXDEPTH
# define YYMAXDEPTH 10000
#endif


/* Context of a parse error.  */
typedef struct
{
  yy_state_t *yyssp;
  yysymbol_kind_t yytoken;
} yypcontext_t;

/* Put in YYARG at most YYARGN of the expected tokens given the
   current YYCTX, and return the number of tokens stored in YYARG.  If
   YYARG is null, return the number of expected tokens (guaranteed to
   be less than YYNTOKENS).  Return YYENOMEM on memory exhaustion.
   Return 0 if there are more than YYARGN expected tokens, yet fill
   YYARG up to YYARGN. */
static int
yypcontext_expected_tokens (const yypcontext_t *yyctx,
                            yysymbol_kind_t yyarg[], int yyargn)
{
  /* Actual size of YYARG. */
  int yycount = 0;
  int yyn = yypact[+*yyctx->yyssp];
  if (!yypact_value_is_default (yyn))
    {
      /* Start YYX at -YYN if negative to avoid negative indexes in
         YYCHECK.  In other words, skip the first -YYN actions for
         this state because they are default actions.  */
      int yyxbegin = yyn < 0 ? -yyn : 0;
      /* Stay within bounds of both yycheck and yytname.  */
      int yychecklim = YYLAST - yyn + 1;
      int yyxend = yychecklim < YYNTOKENS ? yychecklim : YYNTOKENS;
      int yyx;
      for (yyx = yyxbegin; yyx < yyxend; ++yyx)
        if (yycheck[yyx + yyn] == yyx && yyx != YYSYMBOL_YYerror
            && !yytable_value_is_error (yytable[yyx + yyn]))
          {
            if (!yyarg)
              ++yycount;
            else if (yycount == yyargn)
              return 0;
            else
              yyarg[yycount++] = YY_CAST (yysymbol_kind_t, yyx);
          }
    }
  if (yyarg && yycount == 0 && 0 < yyargn)
    yyarg[0] = YYSYMBOL_YYEMPTY;
  return yycount;
}




#ifndef yystrlen
# if defined __GLIBC__ && defined _STRING_H
#  define yystrlen(S) (YY_CAST (YYPTRDIFF_T, strlen (S)))
# else
/* Return the length of YYSTR.  */
static YYPTRDIFF_T
yystrlen (const char *yystr)
{
  YYPTRDIFF_T yylen;
  for (yylen = 0; yystr[yylen]; yylen++)
    continue;
  return yylen;
}
# endif
#endif

#ifndef yystpcpy
# if defined __GLIBC__ && defined _STRING_H && defined _GNU_SOURCE
#  define yystpcpy stpcpy
# else
/* Copy YYSRC to YYDEST, returning the address of the terminating '\0' in
   YYDEST.  */
static char *
yystpcpy (char *yydest, const char *yysrc)
{
  char *yyd = yydest;
  const char *yys = yysrc;

  while ((*yyd++ = *yys++) != '\0')
    continue;

  return yyd - 1;
}
# endif
#endif

#ifndef yytnamerr
/* Copy to YYRES the contents of YYSTR after stripping away unnecessary
   quotes and backslashes, so that it's suitable for yyerror.  The
   heuristic is that double-quoting is unnecessary unless the string
   contains an apostrophe, a comma, or backslash (other than
   backslash-backslash).  YYSTR is taken from yytname.  If YYRES is
   null, do not copy; instead, return the length of what the result
   would have been.  */
static YYPTRDIFF_T
yytnamerr (char *yyres, const char *yystr)
{
  if (*yystr == '"')
    {
      YYPTRDIFF_T yyn = 0;
      char const *yyp = yystr;
      for (;;)
        switch (*++yyp)
          {
          case '\'':
          case ',':
            goto do_not_strip_quotes;

          case '\\':
            if (*++yyp != '\\')
              goto do_not_strip_quotes;
            else
              goto append;

          append:
          default:
            if (yyres)
              yyres[yyn] = *yyp;
            yyn++;
            break;

          case '"':
            if (yyres)
              yyres[yyn] = '\0';
            return yyn;
          }
    do_not_strip_quotes: ;
    }

  if (yyres)
    return yystpcpy (yyres, yystr) - yyres;
  else
    return yystrlen (yystr);
}
#endif


static int
yy_syntax_error_arguments (const yypcontext_t *yyctx,
                           yysymbol_kind_t yyarg[], int yyargn)
{
  /* Actual size of YYARG. */
  int yycount = 0;
  /* There are many possibilities here to consider:
     - If this state is a consistent state with a default action, then
       the only way this function was invoked is if the default action
       is an error action.  In that case, don't check for expected
       tokens because there are none.
     - The only way there can be no lookahead present (in yychar) is if
       this state is a consistent state with a default action.  Thus,
       detecting the absence of a lookahead is sufficient to determine
       that there is no unexpected or expected token to report.  In that
       case, just report a simple "syntax error".
     - Don't assume there isn't a lookahead just because this state is a
       consistent state with a default action.  There might have been a
       previous inconsistent state, consistent state with a non-default
       action, or user semantic action that manipulated yychar.
     - Of course, the expected token list depends on states to have
       correct lookahead information, and it depends on the parser not
       to perform extra reductions after fetching a lookahead from the
       scanner and before detecting a syntax error.  Thus, state merging
       (from LALR or IELR) and default reductions corrupt the expected
       token list.  However, the list is correct for canonical LR with
       one exception: it will still contain any token that will not be
       accepted due to an error action in a later state.
  */
  if (yyctx->yytoken != YYSYMBOL_YYEMPTY)
    {
      int yyn;
      if (yyarg)
        yyarg[yycount] = yyctx->yytoken;
      ++yycount;
      yyn = yypcontext_expected_tokens (yyctx,
                                        yyarg ? yyarg + 1 : yyarg, yyargn - 1);
      if (yyn == YYENOMEM)
        return YYENOMEM;
      else
        yycount += yyn;
    }
  return yycount;
}

/* Copy into *YYMSG, which is of size *YYMSG_ALLOC, an error message
   about the unexpected token YYTOKEN for the state stack whose top is
   YYSSP.

   Return 0 if *YYMSG was successfully written.  Return -1 if *YYMSG is
   not large enough to hold the message.  In that case, also set
   *YYMSG_ALLOC to the required number of bytes.  Return YYENOMEM if the
   required number of bytes is too large to store.  */
static int
yysyntax_error (YYPTRDIFF_T *yymsg_alloc, char **yymsg,
                const yypcontext_t *yyctx)
{
  enum { YYARGS_MAX = 5 };
  /* Internationalized format string. */
  const char *yyformat = YY_NULLPTR;
  /* Arguments of yyformat: reported tokens (one for the "unexpected",
     one per "expected"). */
  yysymbol_kind_t yyarg[YYARGS_MAX];
  /* Cumulated lengths of YYARG.  */
  YYPTRDIFF_T yysize = 0;

  /* Actual size of YYARG. */
  int yycount = yy_syntax_error_arguments (yyctx, yyarg, YYARGS_MAX);
  if (yycount == YYENOMEM)
    return YYENOMEM;

  switch (yycount)
    {
#define YYCASE_(N, S)                       \
      case N:                               \
        yyformat = S;                       \
        break
    default: /* Avoid compiler warnings. */
      YYCASE_(0, YY_("syntax error"));
      YYCASE_(1, YY_("syntax error, unexpected %s"));
      YYCASE_(2, YY_("syntax error, unexpected %s, expecting %s"));
      YYCASE_(3, YY_("syntax error, unexpected %s, expecting %s or %s"));
      YYCASE_(4, YY_("syntax error, unexpected %s, expecting %s or %s or %s"));
      YYCASE_(5, YY_("syntax error, unexpected %s, expecting %s or %s or %s or %s"));
#undef YYCASE_
    }

  /* Compute error message size.  Don't count the "%s"s, but reserve
     room for the terminator.  */
  yysize = yystrlen (yyformat) - 2 * yycount + 1;
  {
    int yyi;
    for (yyi = 0; yyi < yycount; ++yyi)
      {
        YYPTRDIFF_T yysize1
          = yysize + yytnamerr (YY_NULLPTR, yytname[yyarg[yyi]]);
        if (yysize <= yysize1 && yysize1 <= YYSTACK_ALLOC_MAXIMUM)
          yysize = yysize1;
        else
          return YYENOMEM;
      }
  }

  if (*yymsg_alloc < yysize)
    {
      *yymsg_alloc = 2 * yysize;
      if (! (yysize <= *yymsg_alloc
             && *yymsg_alloc <= YYSTACK_ALLOC_MAXIMUM))
        *yymsg_alloc = YYSTACK_ALLOC_MAXIMUM;
      return -1;
    }

  /* Avoid sprintf, as that infringes on the user's name space.
     Don't have undefined behavior even if the translation
     produced a string with the wrong number of "%s"s.  */
  {
    char *yyp = *yymsg;
    int yyi = 0;
    while ((*yyp = *yyformat) != '\0')
      if (*yyp == '%' && yyformat[1] == 's' && yyi < yycount)
        {
          yyp += yytnamerr (yyp, yytname[yyarg[yyi++]]);
          yyformat += 2;
        }
      else
        {
          ++yyp;
          ++yyformat;
        }
  }
  return 0;
}


/*-----------------------------------------------.
| Release the memory associated to this symbol.  |
`-----------------------------------------------*/

static void
yydestruct (const char *yymsg,
            yysymbol_kind_t yykind, YYSTYPE *yyvaluep)
{
  YY_USE (yyvaluep);
  if (!yymsg)
    yymsg = "Deleting";
  YY_SYMBOL_PRINT (yymsg, yykind, yyvaluep, yylocationp);

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/* Lookahead token kind.  */
int yychar;

/* The semantic value of the lookahead symbol.  */
YYSTYPE yylval;
/* Number of syntax errors so far.  */
int yynerrs;




/*----------.
| yyparse.  |
`----------*/

int
yyparse (void)
{
    yy_state_fast_t yystate = 0;
    /* Number of tokens to shift before error messages enabled.  */
    int yyerrstatus = 0;

    /* Refer to the stacks through separate pointers, to allow yyoverflow
       to reallocate them elsewhere.  */

    /* Their size.  */
    YYPTRDIFF_T yystacksize = YYINITDEPTH;

    /* The state stack: array, bottom, top.  */
    yy_state_t yyssa[YYINITDEPTH];
    yy_state_t *yyss = yyssa;
    yy_state_t *yyssp = yyss;

    /* The semantic value stack: array, bottom, top.  */
    YYSTYPE yyvsa[YYINITDEPTH];
    YYSTYPE *yyvs = yyvsa;
    YYSTYPE *yyvsp = yyvs;

  int yyn;
  /* The return value of yyparse.  */
  int yyresult;
  /* Lookahead symbol kind.  */
  yysymbol_kind_t yytoken = YYSYMBOL_YYEMPTY;
  /* The variables used to return semantic value and location from the
     action routines.  */
  YYSTYPE yyval;

  /* Buffer for error messages, and its allocated size.  */
  char yymsgbuf[128];
  char *yymsg = yymsgbuf;
  YYPTRDIFF_T yymsg_alloc = sizeof yymsgbuf;

#define YYPOPSTACK(N)   (yyvsp -= (N), yyssp -= (N))

  /* The number of symbols on the RHS of the reduced rule.
     Keep to zero when no symbol should be popped.  */
  int yylen = 0;

  YYDPRINTF ((stderr, "Starting parse\n"));

  yychar = YYEMPTY; /* Cause a token to be read.  */

  goto yysetstate;


/*------------------------------------------------------------.
| yynewstate -- push a new state, which is found in yystate.  |
`------------------------------------------------------------*/
yynewstate:
  /* In all cases, when you get here, the value and location stacks
     have just been pushed.  So pushing a state here evens the stacks.  */
  yyssp++;


/*--------------------------------------------------------------------.
| yysetstate -- set current state (the top of the stack) to yystate.  |
`--------------------------------------------------------------------*/
yysetstate:
  YYDPRINTF ((stderr, "Entering state %d\n", yystate));
  YY_ASSERT (0 <= yystate && yystate < YYNSTATES);
  YY_IGNORE_USELESS_CAST_BEGIN
  *yyssp = YY_CAST (yy_state_t, yystate);
  YY_IGNORE_USELESS_CAST_END
  YY_STACK_PRINT (yyss, yyssp);

  if (yyss + yystacksize - 1 <= yyssp)
#if !defined yyoverflow && !defined YYSTACK_RELOCATE
    YYNOMEM;
#else
    {
      /* Get the current used size of the three stacks, in elements.  */
      YYPTRDIFF_T yysize = yyssp - yyss + 1;

# if defined yyoverflow
      {
        /* Give user a chance to reallocate the stack.  Use copies of
           these so that the &'s don't force the real ones into
           memory.  */
        yy_state_t *yyss1 = yyss;
        YYSTYPE *yyvs1 = yyvs;

        /* Each stack pointer address is followed by the size of the
           data in use in that stack, in bytes.  This used to be a
           conditional around just the two extra args, but that might
           be undefined if yyoverflow is a macro.  */
        yyoverflow (YY_("memory exhausted"),
                    &yyss1, yysize * YYSIZEOF (*yyssp),
                    &yyvs1, yysize * YYSIZEOF (*yyvsp),
                    &yystacksize);
        yyss = yyss1;
        yyvs = yyvs1;
      }
# else /* defined YYSTACK_RELOCATE */
      /* Extend the stack our own way.  */
      if (YYMAXDEPTH <= yystacksize)
        YYNOMEM;
      yystacksize *= 2;
      if (YYMAXDEPTH < yystacksize)
        yystacksize = YYMAXDEPTH;

      {
        yy_state_t *yyss1 = yyss;
        union yyalloc *yyptr =
          YY_CAST (union yyalloc *,
                   YYSTACK_ALLOC (YY_CAST (YYSIZE_T, YYSTACK_BYTES (yystacksize))));
        if (! yyptr)
          YYNOMEM;
        YYSTACK_RELOCATE (yyss_alloc, yyss);
        YYSTACK_RELOCATE (yyvs_alloc, yyvs);
#  undef YYSTACK_RELOCATE
        if (yyss1 != yyssa)
          YYSTACK_FREE (yyss1);
      }
# endif

      yyssp = yyss + yysize - 1;
      yyvsp = yyvs + yysize - 1;

      YY_IGNORE_USELESS_CAST_BEGIN
      YYDPRINTF ((stderr, "Stack size increased to %ld\n",
                  YY_CAST (long, yystacksize)));
      YY_IGNORE_USELESS_CAST_END

      if (yyss + yystacksize - 1 <= yyssp)
        YYABORT;
    }
#endif /* !defined yyoverflow && !defined YYSTACK_RELOCATE */


  if (yystate == YYFINAL)
    YYACCEPT;

  goto yybackup;


/*-----------.
| yybackup.  |
`-----------*/
yybackup:
  /* Do appropriate processing given the current state.  Read a
     lookahead token if we need one and don't already have one.  */

  /* First try to decide what to do without reference to lookahead token.  */
  yyn = yypact[yystate];
  if (yypact_value_is_default (yyn))
    goto yydefault;

  /* Not known => get a lookahead token if don't already have one.  */

  /* YYCHAR is either empty, or end-of-input, or a valid lookahead.  */
  if (yychar == YYEMPTY)
    {
      YYDPRINTF ((stderr, "Reading a token\n"));
      yychar = yylex ();
    }

  if (yychar <= YYEOF)
    {
      yychar = YYEOF;
      yytoken = YYSYMBOL_YYEOF;
      YYDPRINTF ((stderr, "Now at end of input.\n"));
    }
  else if (yychar == YYerror)
    {
      /* The scanner already issued an error message, process directly
         to error recovery.  But do not keep the error token as
         lookahead, it is too special and may lead us to an endless
         loop in error recovery. */
      yychar = YYUNDEF;
      yytoken = YYSYMBOL_YYerror;
      goto yyerrlab1;
    }
  else
    {
      yytoken = YYTRANSLATE (yychar);
      YY_SYMBOL_PRINT ("Next token is", yytoken, &yylval, &yylloc);
    }

  /* If the proper action on seeing token YYTOKEN is to reduce or to
     detect an error, take that action.  */
  yyn += yytoken;
  if (yyn < 0 || YYLAST < yyn || yycheck[yyn] != yytoken)
    goto yydefault;
  yyn = yytable[yyn];
  if (yyn <= 0)
    {
      if (yytable_value_is_error (yyn))
        goto yyerrlab;
      yyn = -yyn;
      goto yyreduce;
    }

  /* Count tokens shifted since error; after three, turn off error
     status.  */
  if (yyerrstatus)
    yyerrstatus--;

  /* Shift the lookahead token.  */
  YY_SYMBOL_PRINT ("Shifting", yytoken, &yylval, &yylloc);
  yystate = yyn;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END

  /* Discard the shifted token.  */
  yychar = YYEMPTY;
  goto yynewstate;


/*-----------------------------------------------------------.
| yydefault -- do the default action for the current state.  |
`-----------------------------------------------------------*/
yydefault:
  yyn = yydefact[yystate];
  if (yyn == 0)
    goto yyerrlab;
  goto yyreduce;


/*-----------------------------.
| yyreduce -- do a reduction.  |
`-----------------------------*/
yyreduce:
  /* yyn is the number of a rule to reduce with.  */
  yylen = yyr2[yyn];

  /* If YYLEN is nonzero, implement the default value of the action:
     '$$ = $1'.

     Otherwise, the following line sets YYVAL to garbage.
     This behavior is undocumented and Bison
     users should not rely upon it.  Assigning to YYVAL
     unconditionally makes the parser a bit smaller, and it avoids a
     GCC warning that YYVAL may be used uninitialized.  */
  yyval = yyvsp[1-yylen];


  YY_REDUCE_PRINT (yyn);
  switch (yyn)
    {
  case 2: /* program_root: classDecls  */
#line 191 "src\\parser.y"
      {
          recordBNFRule(1); // Rule 1: <program>
          g_program = new ProgramNode();
          g_program->classes = *(yyvsp[0].classList);
          delete (yyvsp[0].classList);
      }
#line 1800 "src\\parser.tab.cpp"
    break;

  case 3: /* classDecls: classDecls classDecl  */
#line 201 "src\\parser.y"
      { (yyvsp[-1].classList)->push_back((yyvsp[0].classDecl)); (yyval.classList) = (yyvsp[-1].classList); }
#line 1806 "src\\parser.tab.cpp"
    break;

  case 4: /* classDecls: classDecl  */
#line 203 "src\\parser.y"
      { (yyval.classList) = new std::vector<ClassDecl*>(); (yyval.classList)->push_back((yyvsp[0].classDecl)); }
#line 1812 "src\\parser.tab.cpp"
    break;

  case 5: /* classDecl: modifiers CLASS IDENT '{' classBody '}'  */
#line 211 "src\\parser.y"
      {
          recordBNFRule(2); // Rule 2: <class-declaration>
          (yyvsp[-1].classDecl)->modifiers = *(yyvsp[-5].strList); (yyvsp[-1].classDecl)->name = (yyvsp[-3].sval);
          (yyvsp[-1].classDecl)->line = (yyvsp[-4].ival);
          delete (yyvsp[-5].strList); free((yyvsp[-3].sval));
          (yyval.classDecl) = (yyvsp[-1].classDecl);
      }
#line 1824 "src\\parser.tab.cpp"
    break;

  case 6: /* classDecl: modifiers CLASS IDENT EXTENDS IDENT '{' classBody '}'  */
#line 219 "src\\parser.y"
      {
          recordBNFRule(2); // Rule 2: <class-declaration>
          (yyvsp[-1].classDecl)->modifiers = *(yyvsp[-7].strList); (yyvsp[-1].classDecl)->name = (yyvsp[-5].sval); (yyvsp[-1].classDecl)->superClass = (yyvsp[-3].sval);
          (yyvsp[-1].classDecl)->line = (yyvsp[-6].ival);
          delete (yyvsp[-7].strList); free((yyvsp[-5].sval)); free((yyvsp[-3].sval));
          (yyval.classDecl) = (yyvsp[-1].classDecl);
      }
#line 1836 "src\\parser.tab.cpp"
    break;

  case 7: /* classBody: %empty  */
#line 230 "src\\parser.y"
      { recordBNFRule(4); (yyval.classDecl) = new ClassDecl(); g_curClass = (yyval.classDecl); }
#line 1842 "src\\parser.tab.cpp"
    break;

  case 8: /* classBody: classBody classMembers  */
#line 232 "src\\parser.y"
      { recordBNFRule(4); g_curClass = (yyvsp[-1].classDecl); (yyval.classDecl) = (yyvsp[-1].classDecl); }
#line 1848 "src\\parser.tab.cpp"
    break;

  case 9: /* classMembers: methodDecl  */
#line 237 "src\\parser.y"
      { recordBNFRule(5); recordBNFRule(6); g_curClass->methods.push_back((yyvsp[0].methodDecl)); }
#line 1854 "src\\parser.tab.cpp"
    break;

  case 10: /* classMembers: fieldDecl  */
#line 239 "src\\parser.y"
      { recordBNFRule(5); recordBNFRule(6); g_curClass->fields.push_back((yyvsp[0].fieldDecl)); }
#line 1860 "src\\parser.tab.cpp"
    break;

  case 11: /* classMembers: constructorDecl  */
#line 241 "src\\parser.y"
      { recordBNFRule(5); recordBNFRule(6); g_curClass->methods.push_back((yyvsp[0].methodDecl)); }
#line 1866 "src\\parser.tab.cpp"
    break;

  case 12: /* modifiers: %empty  */
#line 246 "src\\parser.y"
                             { g_declLine = yylineno; (yyval.strList) = new std::vector<std::string>(); }
#line 1872 "src\\parser.tab.cpp"
    break;

  case 13: /* modifiers: modifiers PUBLIC  */
#line 247 "src\\parser.y"
                             { recordBNFRule(3); recordBNFRule(42); (yyvsp[-1].strList)->push_back("public");    (yyval.strList) = (yyvsp[-1].strList); }
#line 1878 "src\\parser.tab.cpp"
    break;

  case 14: /* modifiers: modifiers PRIVATE  */
#line 248 "src\\parser.y"
                             { recordBNFRule(3); recordBNFRule(42); (yyvsp[-1].strList)->push_back("private");   (yyval.strList) = (yyvsp[-1].strList); }
#line 1884 "src\\parser.tab.cpp"
    break;

  case 15: /* modifiers: modifiers PROTECTED  */
#line 249 "src\\parser.y"
                             { recordBNFRule(3); recordBNFRule(42); (yyvsp[-1].strList)->push_back("protected"); (yyval.strList) = (yyvsp[-1].strList); }
#line 1890 "src\\parser.tab.cpp"
    break;

  case 16: /* modifiers: modifiers STATIC  */
#line 250 "src\\parser.y"
                             { recordBNFRule(3); recordBNFRule(42); (yyvsp[-1].strList)->push_back("static");    (yyval.strList) = (yyvsp[-1].strList); }
#line 1896 "src\\parser.tab.cpp"
    break;

  case 17: /* modifiers: modifiers FINAL  */
#line 251 "src\\parser.y"
                             { recordBNFRule(3); recordBNFRule(42); (yyvsp[-1].strList)->push_back("final");     (yyval.strList) = (yyvsp[-1].strList); }
#line 1902 "src\\parser.tab.cpp"
    break;

  case 18: /* modifiers: modifiers ABSTRACT  */
#line 252 "src\\parser.y"
                             { recordBNFRule(3); recordBNFRule(42); (yyvsp[-1].strList)->push_back("abstract");  (yyval.strList) = (yyvsp[-1].strList); }
#line 1908 "src\\parser.tab.cpp"
    break;

  case 19: /* fieldDecl: modifiers type IDENT ';'  */
#line 260 "src\\parser.y"
      {
          auto* f = new FieldDecl();
          f->modifiers = *(yyvsp[-3].strList); f->type = *(yyvsp[-2].typeNode); f->name = (yyvsp[-1].sval); f->line = g_declLine;
          delete (yyvsp[-3].strList); delete (yyvsp[-2].typeNode); free((yyvsp[-1].sval));
          (yyval.fieldDecl) = f;
      }
#line 1919 "src\\parser.tab.cpp"
    break;

  case 20: /* fieldDecl: modifiers type IDENT '=' expr ';'  */
#line 267 "src\\parser.y"
      {
          auto* f = new FieldDecl();
          f->modifiers = *(yyvsp[-5].strList); f->type = *(yyvsp[-4].typeNode); f->name = (yyvsp[-3].sval); f->init = (yyvsp[-1].expr);
          f->line = g_declLine;
          delete (yyvsp[-5].strList); delete (yyvsp[-4].typeNode); free((yyvsp[-3].sval));
          (yyval.fieldDecl) = f;
      }
#line 1931 "src\\parser.tab.cpp"
    break;

  case 21: /* methodDecl: modifiers VOID IDENT '(' paramListOpt ')' block  */
#line 281 "src\\parser.y"
      {
          recordBNFRule(41); // Rule 41: <method-declaration>
          recordBNFRule(43); // Rule 43: <type-or-void>
          if ((yyvsp[-4].sval) && strcmp((yyvsp[-4].sval), "main") == 0) recordBNFRule(7); // Rule 7: <main-method>
          auto* m = new MethodDecl();
          m->modifiers = *(yyvsp[-6].strList); m->returnType = makeType("void"); m->name = (yyvsp[-4].sval);
          m->params = *(yyvsp[-2].paramList); m->body = (yyvsp[0].block); m->line = g_declLine;
          delete (yyvsp[-6].strList); free((yyvsp[-4].sval)); delete (yyvsp[-2].paramList);
          (yyval.methodDecl) = m;
      }
#line 1946 "src\\parser.tab.cpp"
    break;

  case 22: /* methodDecl: modifiers VOID IDENT '(' paramListOpt ')' ';'  */
#line 292 "src\\parser.y"
      {
          recordBNFRule(41); recordBNFRule(43);
          if ((yyvsp[-4].sval) && strcmp((yyvsp[-4].sval), "main") == 0) recordBNFRule(7);
          auto* m = new MethodDecl();
          m->modifiers = *(yyvsp[-6].strList); m->returnType = makeType("void"); m->name = (yyvsp[-4].sval);
          m->params = *(yyvsp[-2].paramList); m->body = nullptr; m->line = g_declLine;
          delete (yyvsp[-6].strList); free((yyvsp[-4].sval)); delete (yyvsp[-2].paramList);
          (yyval.methodDecl) = m;
      }
#line 1960 "src\\parser.tab.cpp"
    break;

  case 23: /* methodDecl: modifiers type IDENT '(' paramListOpt ')' block  */
#line 302 "src\\parser.y"
      {
          recordBNFRule(41); recordBNFRule(43);
          if ((yyvsp[-4].sval) && strcmp((yyvsp[-4].sval), "main") == 0) recordBNFRule(7);
          auto* m = new MethodDecl();
          m->modifiers = *(yyvsp[-6].strList); m->returnType = *(yyvsp[-5].typeNode); m->name = (yyvsp[-4].sval);
          m->params = *(yyvsp[-2].paramList); m->body = (yyvsp[0].block); m->line = g_declLine;
          delete (yyvsp[-6].strList); delete (yyvsp[-5].typeNode); free((yyvsp[-4].sval)); delete (yyvsp[-2].paramList);
          (yyval.methodDecl) = m;
      }
#line 1974 "src\\parser.tab.cpp"
    break;

  case 24: /* methodDecl: modifiers type IDENT '(' paramListOpt ')' ';'  */
#line 312 "src\\parser.y"
      {
          recordBNFRule(41); recordBNFRule(43);
          if ((yyvsp[-4].sval) && strcmp((yyvsp[-4].sval), "main") == 0) recordBNFRule(7);
          auto* m = new MethodDecl();
          m->modifiers = *(yyvsp[-6].strList); m->returnType = *(yyvsp[-5].typeNode); m->name = (yyvsp[-4].sval);
          m->params = *(yyvsp[-2].paramList); m->body = nullptr; m->line = g_declLine;
          delete (yyvsp[-6].strList); delete (yyvsp[-5].typeNode); free((yyvsp[-4].sval)); delete (yyvsp[-2].paramList);
          (yyval.methodDecl) = m;
      }
#line 1988 "src\\parser.tab.cpp"
    break;

  case 25: /* constructorDecl: modifiers IDENT '(' paramListOpt ')' block  */
#line 326 "src\\parser.y"
      {
          recordBNFRule(6);
          auto* m = new MethodDecl();
          m->modifiers = *(yyvsp[-5].strList);
          m->returnType = makeType("void");
          m->name = "<init>";
          m->params = *(yyvsp[-2].paramList); m->body = (yyvsp[0].block); m->line = g_declLine;
          delete (yyvsp[-5].strList); free((yyvsp[-4].sval)); delete (yyvsp[-2].paramList);
          (yyval.methodDecl) = m;
      }
#line 2003 "src\\parser.tab.cpp"
    break;

  case 26: /* paramListOpt: %empty  */
#line 340 "src\\parser.y"
                  { (yyval.paramList) = new std::vector<ParamNode>(); }
#line 2009 "src\\parser.tab.cpp"
    break;

  case 27: /* paramListOpt: paramList  */
#line 341 "src\\parser.y"
                  { (yyval.paramList) = (yyvsp[0].paramList); }
#line 2015 "src\\parser.tab.cpp"
    break;

  case 28: /* paramList: param  */
#line 346 "src\\parser.y"
      { recordBNFRule(44); (yyval.paramList) = new std::vector<ParamNode>(); (yyval.paramList)->push_back(*(yyvsp[0].paramNode)); delete (yyvsp[0].paramNode); }
#line 2021 "src\\parser.tab.cpp"
    break;

  case 29: /* paramList: paramList ',' param  */
#line 348 "src\\parser.y"
      { recordBNFRule(44); (yyvsp[-2].paramList)->push_back(*(yyvsp[0].paramNode)); delete (yyvsp[0].paramNode); (yyval.paramList) = (yyvsp[-2].paramList); }
#line 2027 "src\\parser.tab.cpp"
    break;

  case 30: /* param: type IDENT  */
#line 353 "src\\parser.y"
      {
          recordBNFRule(45);
          auto* p = new ParamNode(); p->type = *(yyvsp[-1].typeNode); p->name = (yyvsp[0].sval);
          p->line = yylineno;
          delete (yyvsp[-1].typeNode); free((yyvsp[0].sval)); (yyval.paramNode) = p;
      }
#line 2038 "src\\parser.tab.cpp"
    break;

  case 31: /* type: primitiveType  */
#line 365 "src\\parser.y"
                                { recordBNFRule(14); (yyval.typeNode) = (yyvsp[0].typeNode); }
#line 2044 "src\\parser.tab.cpp"
    break;

  case 32: /* type: primitiveType '[' ']'  */
#line 367 "src\\parser.y"
      { recordBNFRule(14); (yyvsp[-2].typeNode)->arrayDim++; (yyval.typeNode) = (yyvsp[-2].typeNode); }
#line 2050 "src\\parser.tab.cpp"
    break;

  case 33: /* type: IDENT  */
#line 369 "src\\parser.y"
      { recordBNFRule(14); (yyval.typeNode) = new TypeNode(); (yyval.typeNode)->name = (yyvsp[0].sval); free((yyvsp[0].sval)); }
#line 2056 "src\\parser.tab.cpp"
    break;

  case 34: /* primitiveType: INT_KW  */
#line 373 "src\\parser.y"
                { recordBNFRule(14); recordBNFRule(43); (yyval.typeNode) = new TypeNode(); (yyval.typeNode)->name = "int"; }
#line 2062 "src\\parser.tab.cpp"
    break;

  case 35: /* primitiveType: FLOAT_KW  */
#line 374 "src\\parser.y"
                { recordBNFRule(14); recordBNFRule(43); (yyval.typeNode) = new TypeNode(); (yyval.typeNode)->name = "float"; }
#line 2068 "src\\parser.tab.cpp"
    break;

  case 36: /* primitiveType: BOOLEAN  */
#line 375 "src\\parser.y"
                { recordBNFRule(14); recordBNFRule(43); (yyval.typeNode) = new TypeNode(); (yyval.typeNode)->name = "boolean"; }
#line 2074 "src\\parser.tab.cpp"
    break;

  case 37: /* primitiveType: CHAR  */
#line 376 "src\\parser.y"
                { recordBNFRule(14); recordBNFRule(43); (yyval.typeNode) = new TypeNode(); (yyval.typeNode)->name = "char"; }
#line 2080 "src\\parser.tab.cpp"
    break;

  case 38: /* primitiveType: STRING_KW  */
#line 377 "src\\parser.y"
                { recordBNFRule(14); recordBNFRule(43); (yyval.typeNode) = new TypeNode(); (yyval.typeNode)->name = "String"; }
#line 2086 "src\\parser.tab.cpp"
    break;

  case 39: /* block: '{' stmtList '}'  */
#line 385 "src\\parser.y"
      { recordBNFRule(8); (yyval.block) = new Block(*(yyvsp[-1].stmtList), yylineno); delete (yyvsp[-1].stmtList); }
#line 2092 "src\\parser.tab.cpp"
    break;

  case 40: /* block: '{' '}'  */
#line 387 "src\\parser.y"
      { recordBNFRule(8); (yyval.block) = new Block({}, yylineno); }
#line 2098 "src\\parser.tab.cpp"
    break;

  case 41: /* stmtList: stmt  */
#line 392 "src\\parser.y"
      { recordBNFRule(9); (yyval.stmtList) = new std::vector<StmtNode*>(); if ((yyvsp[0].stmt)) (yyval.stmtList)->push_back((yyvsp[0].stmt)); }
#line 2104 "src\\parser.tab.cpp"
    break;

  case 42: /* stmtList: stmtList stmt  */
#line 394 "src\\parser.y"
      { recordBNFRule(9); if ((yyvsp[0].stmt)) (yyvsp[-1].stmtList)->push_back((yyvsp[0].stmt)); (yyval.stmtList) = (yyvsp[-1].stmtList); }
#line 2110 "src\\parser.tab.cpp"
    break;

  case 43: /* stmt: varDeclStmt  */
#line 398 "src\\parser.y"
                   { recordBNFRule(10); (yyval.stmt) = (yyvsp[0].stmt); }
#line 2116 "src\\parser.tab.cpp"
    break;

  case 44: /* stmt: exprStmt  */
#line 399 "src\\parser.y"
                   { recordBNFRule(10); (yyval.stmt) = (yyvsp[0].stmt); }
#line 2122 "src\\parser.tab.cpp"
    break;

  case 45: /* stmt: ifStmt  */
#line 400 "src\\parser.y"
                   { recordBNFRule(10); (yyval.stmt) = (yyvsp[0].stmt); }
#line 2128 "src\\parser.tab.cpp"
    break;

  case 46: /* stmt: whileStmt  */
#line 401 "src\\parser.y"
                   { recordBNFRule(10); (yyval.stmt) = (yyvsp[0].stmt); }
#line 2134 "src\\parser.tab.cpp"
    break;

  case 47: /* stmt: forStmt  */
#line 402 "src\\parser.y"
                   { recordBNFRule(10); (yyval.stmt) = (yyvsp[0].stmt); }
#line 2140 "src\\parser.tab.cpp"
    break;

  case 48: /* stmt: returnStmt  */
#line 403 "src\\parser.y"
                   { recordBNFRule(10); (yyval.stmt) = (yyvsp[0].stmt); }
#line 2146 "src\\parser.tab.cpp"
    break;

  case 49: /* stmt: BREAK ';'  */
#line 404 "src\\parser.y"
                   { recordBNFRule(10); recordBNFRule(38); (yyval.stmt) = new BreakStmt(yylineno); }
#line 2152 "src\\parser.tab.cpp"
    break;

  case 50: /* stmt: CONTINUE ';'  */
#line 405 "src\\parser.y"
                   { recordBNFRule(10); recordBNFRule(39); (yyval.stmt) = new ContinueStmt(yylineno); }
#line 2158 "src\\parser.tab.cpp"
    break;

  case 51: /* stmt: block  */
#line 406 "src\\parser.y"
                   { recordBNFRule(10); (yyval.stmt) = (yyvsp[0].block); }
#line 2164 "src\\parser.tab.cpp"
    break;

  case 52: /* stmt: ';'  */
#line 407 "src\\parser.y"
                   { recordBNFRule(10); recordBNFRule(11); (yyval.stmt) = nullptr; }
#line 2170 "src\\parser.tab.cpp"
    break;

  case 53: /* varDeclStmt: type IDENT ';'  */
#line 413 "src\\parser.y"
      { recordBNFRule(12); recordBNFRule(13); (yyval.stmt) = new VarDeclStmt(*(yyvsp[-2].typeNode), (yyvsp[-1].sval), nullptr, yylineno); delete (yyvsp[-2].typeNode); free((yyvsp[-1].sval)); }
#line 2176 "src\\parser.tab.cpp"
    break;

  case 54: /* varDeclStmt: type IDENT '=' expr ';'  */
#line 415 "src\\parser.y"
      { recordBNFRule(12); recordBNFRule(13); (yyval.stmt) = new VarDeclStmt(*(yyvsp[-4].typeNode), (yyvsp[-3].sval), (yyvsp[-1].expr), yylineno); delete (yyvsp[-4].typeNode); free((yyvsp[-3].sval)); }
#line 2182 "src\\parser.tab.cpp"
    break;

  case 55: /* exprStmt: expr ';'  */
#line 420 "src\\parser.y"
               { recordBNFRule(10); (yyval.stmt) = new ExprStmt((yyvsp[-1].expr), yylineno); }
#line 2188 "src\\parser.tab.cpp"
    break;

  case 56: /* ifStmt: IF '(' expr ')' stmt  */
#line 425 "src\\parser.y"
                                         { recordBNFRule(29); recordBNFRule(32); (yyval.stmt) = new IfStmt((yyvsp[-2].expr), (yyvsp[0].stmt), nullptr, yylineno); }
#line 2194 "src\\parser.tab.cpp"
    break;

  case 57: /* ifStmt: IF '(' expr ')' stmt ELSE stmt  */
#line 426 "src\\parser.y"
                                         { recordBNFRule(29); recordBNFRule(32); (yyval.stmt) = new IfStmt((yyvsp[-4].expr), (yyvsp[-2].stmt), (yyvsp[0].stmt), yylineno); }
#line 2200 "src\\parser.tab.cpp"
    break;

  case 58: /* whileStmt: WHILE '(' expr ')' stmt  */
#line 431 "src\\parser.y"
                              { recordBNFRule(29); recordBNFRule(33); (yyval.stmt) = new WhileStmt((yyvsp[-2].expr), (yyvsp[0].stmt), yylineno); }
#line 2206 "src\\parser.tab.cpp"
    break;

  case 59: /* forStmt: FOR '(' forInit expr ';' expr ')' stmt  */
#line 437 "src\\parser.y"
      { recordBNFRule(34); recordBNFRule(36); recordBNFRule(37); (yyval.stmt) = new ForStmt((yyvsp[-5].stmt), (yyvsp[-4].expr), (yyvsp[-2].expr), (yyvsp[0].stmt), yylineno); }
#line 2212 "src\\parser.tab.cpp"
    break;

  case 60: /* forStmt: FOR '(' forInit ';' expr ')' stmt  */
#line 439 "src\\parser.y"
      { recordBNFRule(34); recordBNFRule(37); (yyval.stmt) = new ForStmt((yyvsp[-4].stmt), nullptr, (yyvsp[-2].expr), (yyvsp[0].stmt), yylineno); }
#line 2218 "src\\parser.tab.cpp"
    break;

  case 61: /* forStmt: FOR '(' forInit expr ';' ')' stmt  */
#line 441 "src\\parser.y"
      { recordBNFRule(34); recordBNFRule(36); (yyval.stmt) = new ForStmt((yyvsp[-4].stmt), (yyvsp[-3].expr), nullptr, (yyvsp[0].stmt), yylineno); }
#line 2224 "src\\parser.tab.cpp"
    break;

  case 62: /* forStmt: FOR '(' forInit ';' ')' stmt  */
#line 443 "src\\parser.y"
      { recordBNFRule(34); (yyval.stmt) = new ForStmt((yyvsp[-3].stmt), nullptr, nullptr, (yyvsp[0].stmt), yylineno); }
#line 2230 "src\\parser.tab.cpp"
    break;

  case 63: /* forInit: type IDENT '=' expr ';'  */
#line 448 "src\\parser.y"
      { recordBNFRule(35); (yyval.stmt) = new VarDeclStmt(*(yyvsp[-4].typeNode), (yyvsp[-3].sval), (yyvsp[-1].expr), yylineno); delete (yyvsp[-4].typeNode); free((yyvsp[-3].sval)); }
#line 2236 "src\\parser.tab.cpp"
    break;

  case 64: /* forInit: expr ';'  */
#line 450 "src\\parser.y"
      { recordBNFRule(35); (yyval.stmt) = new ExprStmt((yyvsp[-1].expr), yylineno); }
#line 2242 "src\\parser.tab.cpp"
    break;

  case 65: /* forInit: ';'  */
#line 452 "src\\parser.y"
      { (yyval.stmt) = nullptr; }
#line 2248 "src\\parser.tab.cpp"
    break;

  case 66: /* returnStmt: RETURN expr ';'  */
#line 457 "src\\parser.y"
                      { recordBNFRule(40); (yyval.stmt) = new ReturnStmt((yyvsp[-1].expr), yylineno); }
#line 2254 "src\\parser.tab.cpp"
    break;

  case 67: /* returnStmt: RETURN ';'  */
#line 458 "src\\parser.y"
                      { recordBNFRule(40); (yyval.stmt) = new ReturnStmt(nullptr, yylineno); }
#line 2260 "src\\parser.tab.cpp"
    break;

  case 68: /* expr: assignExpr  */
#line 465 "src\\parser.y"
                 { recordBNFRule(18); (yyval.expr) = (yyvsp[0].expr); }
#line 2266 "src\\parser.tab.cpp"
    break;

  case 69: /* assignExpr: ternaryExpr  */
#line 469 "src\\parser.y"
                  { (yyval.expr) = (yyvsp[0].expr); }
#line 2272 "src\\parser.tab.cpp"
    break;

  case 70: /* assignExpr: unaryExpr '=' expr  */
#line 470 "src\\parser.y"
                                   { recordBNFRule(15); recordBNFRule(16); (yyval.expr) = new AssignExpr("=",  (yyvsp[-2].expr), (yyvsp[0].expr), yylineno); }
#line 2278 "src\\parser.tab.cpp"
    break;

  case 71: /* assignExpr: unaryExpr PLUS_ASSIGN expr  */
#line 471 "src\\parser.y"
                                   { recordBNFRule(17); (yyval.expr) = new AssignExpr("+=", (yyvsp[-2].expr), (yyvsp[0].expr), yylineno); }
#line 2284 "src\\parser.tab.cpp"
    break;

  case 72: /* assignExpr: unaryExpr MINUS_ASSIGN expr  */
#line 472 "src\\parser.y"
                                   { recordBNFRule(17); (yyval.expr) = new AssignExpr("-=", (yyvsp[-2].expr), (yyvsp[0].expr), yylineno); }
#line 2290 "src\\parser.tab.cpp"
    break;

  case 73: /* assignExpr: unaryExpr STAR_ASSIGN expr  */
#line 473 "src\\parser.y"
                                   { recordBNFRule(17); (yyval.expr) = new AssignExpr("*=", (yyvsp[-2].expr), (yyvsp[0].expr), yylineno); }
#line 2296 "src\\parser.tab.cpp"
    break;

  case 74: /* assignExpr: unaryExpr SLASH_ASSIGN expr  */
#line 474 "src\\parser.y"
                                   { recordBNFRule(17); (yyval.expr) = new AssignExpr("/=", (yyvsp[-2].expr), (yyvsp[0].expr), yylineno); }
#line 2302 "src\\parser.tab.cpp"
    break;

  case 75: /* assignExpr: unaryExpr MOD_ASSIGN expr  */
#line 475 "src\\parser.y"
                                   { recordBNFRule(17); (yyval.expr) = new AssignExpr("%=", (yyvsp[-2].expr), (yyvsp[0].expr), yylineno); }
#line 2308 "src\\parser.tab.cpp"
    break;

  case 76: /* ternaryExpr: orExpr  */
#line 479 "src\\parser.y"
             { (yyval.expr) = (yyvsp[0].expr); }
#line 2314 "src\\parser.tab.cpp"
    break;

  case 77: /* ternaryExpr: orExpr '?' expr ':' expr  */
#line 480 "src\\parser.y"
                               { recordBNFRule(29); (yyval.expr) = new TernaryExpr((yyvsp[-4].expr), (yyvsp[-2].expr), (yyvsp[0].expr), yylineno); }
#line 2320 "src\\parser.tab.cpp"
    break;

  case 78: /* orExpr: andExpr  */
#line 484 "src\\parser.y"
              { (yyval.expr) = (yyvsp[0].expr); }
#line 2326 "src\\parser.tab.cpp"
    break;

  case 79: /* orExpr: orExpr OR andExpr  */
#line 485 "src\\parser.y"
                        { recordBNFRule(28); (yyval.expr) = new BinaryExpr("||", (yyvsp[-2].expr), (yyvsp[0].expr), yylineno); }
#line 2332 "src\\parser.tab.cpp"
    break;

  case 80: /* andExpr: eqExpr  */
#line 489 "src\\parser.y"
             { (yyval.expr) = (yyvsp[0].expr); }
#line 2338 "src\\parser.tab.cpp"
    break;

  case 81: /* andExpr: andExpr AND eqExpr  */
#line 490 "src\\parser.y"
                         { recordBNFRule(27); (yyval.expr) = new BinaryExpr("&&", (yyvsp[-2].expr), (yyvsp[0].expr), yylineno); }
#line 2344 "src\\parser.tab.cpp"
    break;

  case 82: /* eqExpr: relExpr  */
#line 494 "src\\parser.y"
              { (yyval.expr) = (yyvsp[0].expr); }
#line 2350 "src\\parser.tab.cpp"
    break;

  case 83: /* eqExpr: eqExpr EQ relExpr  */
#line 495 "src\\parser.y"
                         { recordBNFRule(26); (yyval.expr) = new BinaryExpr("==", (yyvsp[-2].expr), (yyvsp[0].expr), yylineno); }
#line 2356 "src\\parser.tab.cpp"
    break;

  case 84: /* eqExpr: eqExpr NEQ relExpr  */
#line 496 "src\\parser.y"
                         { recordBNFRule(26); (yyval.expr) = new BinaryExpr("!=", (yyvsp[-2].expr), (yyvsp[0].expr), yylineno); }
#line 2362 "src\\parser.tab.cpp"
    break;

  case 85: /* relExpr: addExpr  */
#line 500 "src\\parser.y"
              { (yyval.expr) = (yyvsp[0].expr); }
#line 2368 "src\\parser.tab.cpp"
    break;

  case 86: /* relExpr: relExpr '<' addExpr  */
#line 501 "src\\parser.y"
                           { recordBNFRule(25); (yyval.expr) = new BinaryExpr("<",  (yyvsp[-2].expr), (yyvsp[0].expr), yylineno); }
#line 2374 "src\\parser.tab.cpp"
    break;

  case 87: /* relExpr: relExpr '>' addExpr  */
#line 502 "src\\parser.y"
                           { recordBNFRule(25); (yyval.expr) = new BinaryExpr(">",  (yyvsp[-2].expr), (yyvsp[0].expr), yylineno); }
#line 2380 "src\\parser.tab.cpp"
    break;

  case 88: /* relExpr: relExpr LE addExpr  */
#line 503 "src\\parser.y"
                           { recordBNFRule(25); (yyval.expr) = new BinaryExpr("<=", (yyvsp[-2].expr), (yyvsp[0].expr), yylineno); }
#line 2386 "src\\parser.tab.cpp"
    break;

  case 89: /* relExpr: relExpr GE addExpr  */
#line 504 "src\\parser.y"
                           { recordBNFRule(25); (yyval.expr) = new BinaryExpr(">=", (yyvsp[-2].expr), (yyvsp[0].expr), yylineno); }
#line 2392 "src\\parser.tab.cpp"
    break;

  case 90: /* addExpr: mulExpr  */
#line 508 "src\\parser.y"
              { (yyval.expr) = (yyvsp[0].expr); }
#line 2398 "src\\parser.tab.cpp"
    break;

  case 91: /* addExpr: addExpr '+' mulExpr  */
#line 509 "src\\parser.y"
                          { recordBNFRule(19); (yyval.expr) = new BinaryExpr("+", (yyvsp[-2].expr), (yyvsp[0].expr), yylineno); }
#line 2404 "src\\parser.tab.cpp"
    break;

  case 92: /* addExpr: addExpr '-' mulExpr  */
#line 510 "src\\parser.y"
                          { recordBNFRule(19); (yyval.expr) = new BinaryExpr("-", (yyvsp[-2].expr), (yyvsp[0].expr), yylineno); }
#line 2410 "src\\parser.tab.cpp"
    break;

  case 93: /* mulExpr: unaryExpr  */
#line 514 "src\\parser.y"
                { (yyval.expr) = (yyvsp[0].expr); }
#line 2416 "src\\parser.tab.cpp"
    break;

  case 94: /* mulExpr: mulExpr '*' unaryExpr  */
#line 515 "src\\parser.y"
                            { recordBNFRule(20); recordBNFRule(24); (yyval.expr) = new BinaryExpr("*", (yyvsp[-2].expr), (yyvsp[0].expr), yylineno); }
#line 2422 "src\\parser.tab.cpp"
    break;

  case 95: /* mulExpr: mulExpr '/' unaryExpr  */
#line 516 "src\\parser.y"
                            { recordBNFRule(20); recordBNFRule(24); (yyval.expr) = new BinaryExpr("/", (yyvsp[-2].expr), (yyvsp[0].expr), yylineno); }
#line 2428 "src\\parser.tab.cpp"
    break;

  case 96: /* mulExpr: mulExpr '%' unaryExpr  */
#line 517 "src\\parser.y"
                            { recordBNFRule(20); recordBNFRule(24); (yyval.expr) = new BinaryExpr("%", (yyvsp[-2].expr), (yyvsp[0].expr), yylineno); }
#line 2434 "src\\parser.tab.cpp"
    break;

  case 97: /* unaryExpr: postfixExpr  */
#line 521 "src\\parser.y"
                                     { (yyval.expr) = (yyvsp[0].expr); }
#line 2440 "src\\parser.tab.cpp"
    break;

  case 98: /* unaryExpr: '-' unaryExpr  */
#line 522 "src\\parser.y"
                                     { recordBNFRule(21); (yyval.expr) = new UnaryExpr("-",  (yyvsp[0].expr), false, yylineno); }
#line 2446 "src\\parser.tab.cpp"
    break;

  case 99: /* unaryExpr: '!' unaryExpr  */
#line 523 "src\\parser.y"
                                     { recordBNFRule(21); (yyval.expr) = new UnaryExpr("!",  (yyvsp[0].expr), false, yylineno); }
#line 2452 "src\\parser.tab.cpp"
    break;

  case 100: /* unaryExpr: '~' unaryExpr  */
#line 524 "src\\parser.y"
                                     { recordBNFRule(21); (yyval.expr) = new UnaryExpr("~",  (yyvsp[0].expr), false, yylineno); }
#line 2458 "src\\parser.tab.cpp"
    break;

  case 101: /* unaryExpr: INC unaryExpr  */
#line 525 "src\\parser.y"
                                     { recordBNFRule(21); (yyval.expr) = new UnaryExpr("++", (yyvsp[0].expr), false, yylineno); }
#line 2464 "src\\parser.tab.cpp"
    break;

  case 102: /* unaryExpr: DEC unaryExpr  */
#line 526 "src\\parser.y"
                                     { recordBNFRule(21); (yyval.expr) = new UnaryExpr("--", (yyvsp[0].expr), false, yylineno); }
#line 2470 "src\\parser.tab.cpp"
    break;

  case 103: /* unaryExpr: '(' INT_KW ')' unaryExpr  */
#line 527 "src\\parser.y"
                                     { recordBNFRule(21); (yyval.expr) = new CastExpr(makeType("int"),   (yyvsp[0].expr), yylineno); }
#line 2476 "src\\parser.tab.cpp"
    break;

  case 104: /* unaryExpr: '(' FLOAT_KW ')' unaryExpr  */
#line 528 "src\\parser.y"
                                     { recordBNFRule(21); (yyval.expr) = new CastExpr(makeType("float"), (yyvsp[0].expr), yylineno); }
#line 2482 "src\\parser.tab.cpp"
    break;

  case 105: /* unaryExpr: '(' CHAR ')' unaryExpr  */
#line 529 "src\\parser.y"
                                     { recordBNFRule(21); (yyval.expr) = new CastExpr(makeType("char"),  (yyvsp[0].expr), yylineno); }
#line 2488 "src\\parser.tab.cpp"
    break;

  case 106: /* unaryExpr: '(' IDENT ')' unaryExpr  */
#line 530 "src\\parser.y"
                                     { recordBNFRule(21); (yyval.expr) = new CastExpr(makeType((yyvsp[-2].sval)),      (yyvsp[0].expr), yylineno); free((yyvsp[-2].sval)); }
#line 2494 "src\\parser.tab.cpp"
    break;

  case 107: /* postfixExpr: primaryExpr  */
#line 534 "src\\parser.y"
                               { recordBNFRule(23); (yyval.expr) = (yyvsp[0].expr); }
#line 2500 "src\\parser.tab.cpp"
    break;

  case 108: /* postfixExpr: postfixExpr INC  */
#line 535 "src\\parser.y"
                               { recordBNFRule(23); (yyval.expr) = new UnaryExpr("++", (yyvsp[-1].expr), true,  yylineno); }
#line 2506 "src\\parser.tab.cpp"
    break;

  case 109: /* postfixExpr: postfixExpr DEC  */
#line 536 "src\\parser.y"
                               { recordBNFRule(23); (yyval.expr) = new UnaryExpr("--", (yyvsp[-1].expr), true,  yylineno); }
#line 2512 "src\\parser.tab.cpp"
    break;

  case 110: /* postfixExpr: postfixExpr '.' IDENT  */
#line 538 "src\\parser.y"
      { (yyval.expr) = new FieldAccessExpr((yyvsp[-2].expr), (yyvsp[0].sval), yylineno); free((yyvsp[0].sval)); }
#line 2518 "src\\parser.tab.cpp"
    break;

  case 111: /* postfixExpr: postfixExpr '.' IDENT '(' argListOpt ')'  */
#line 540 "src\\parser.y"
      {
          recordBNFRule(46);
          if ((yyvsp[-3].sval) && (strcmp((yyvsp[-3].sval), "println") == 0 || strcmp((yyvsp[-3].sval), "print") == 0)) recordBNFRule(30);
          (yyval.expr) = new MethodCallExpr((yyvsp[-5].expr), (yyvsp[-3].sval), *(yyvsp[-1].exprList), yylineno); free((yyvsp[-3].sval)); delete (yyvsp[-1].exprList);
      }
#line 2528 "src\\parser.tab.cpp"
    break;

  case 112: /* postfixExpr: postfixExpr '[' expr ']'  */
#line 546 "src\\parser.y"
      { recordBNFRule(48); (yyval.expr) = new ArrayAccessExpr((yyvsp[-3].expr), (yyvsp[-1].expr), yylineno); }
#line 2534 "src\\parser.tab.cpp"
    break;

  case 113: /* primaryExpr: INT_LIT  */
#line 550 "src\\parser.y"
                            { recordBNFRule(22); (yyval.expr) = new IntLiteral((yyvsp[0].ival), yylineno); }
#line 2540 "src\\parser.tab.cpp"
    break;

  case 114: /* primaryExpr: FLOAT_LIT  */
#line 551 "src\\parser.y"
                            { recordBNFRule(22); (yyval.expr) = new FloatLiteral((yyvsp[0].fval), yylineno); }
#line 2546 "src\\parser.tab.cpp"
    break;

  case 115: /* primaryExpr: TRUE_LIT  */
#line 552 "src\\parser.y"
                            { recordBNFRule(22); (yyval.expr) = new BoolLiteral(true,  yylineno); }
#line 2552 "src\\parser.tab.cpp"
    break;

  case 116: /* primaryExpr: FALSE_LIT  */
#line 553 "src\\parser.y"
                            { recordBNFRule(22); (yyval.expr) = new BoolLiteral(false, yylineno); }
#line 2558 "src\\parser.tab.cpp"
    break;

  case 117: /* primaryExpr: CHAR_LIT  */
#line 554 "src\\parser.y"
                            { recordBNFRule(22); (yyval.expr) = new CharLiteral((yyvsp[0].cval), yylineno); }
#line 2564 "src\\parser.tab.cpp"
    break;

  case 118: /* primaryExpr: STRING_LIT  */
#line 555 "src\\parser.y"
                            { recordBNFRule(22); (yyval.expr) = new StringLiteral((yyvsp[0].sval), yylineno); free((yyvsp[0].sval)); }
#line 2570 "src\\parser.tab.cpp"
    break;

  case 119: /* primaryExpr: NULL_KW  */
#line 556 "src\\parser.y"
                            { recordBNFRule(22); (yyval.expr) = new NullLiteral(yylineno); }
#line 2576 "src\\parser.tab.cpp"
    break;

  case 120: /* primaryExpr: THIS_KW  */
#line 557 "src\\parser.y"
                            { recordBNFRule(22); (yyval.expr) = new IdentExpr("this", yylineno); }
#line 2582 "src\\parser.tab.cpp"
    break;

  case 121: /* primaryExpr: SUPER  */
#line 558 "src\\parser.y"
                            { recordBNFRule(22); (yyval.expr) = new IdentExpr("super", yylineno); }
#line 2588 "src\\parser.tab.cpp"
    break;

  case 122: /* primaryExpr: IDENT  */
#line 559 "src\\parser.y"
                            { recordBNFRule(22); (yyval.expr) = new IdentExpr((yyvsp[0].sval), yylineno); free((yyvsp[0].sval)); }
#line 2594 "src\\parser.tab.cpp"
    break;

  case 123: /* primaryExpr: '(' expr ')'  */
#line 560 "src\\parser.y"
                            { (yyval.expr) = (yyvsp[-1].expr); }
#line 2600 "src\\parser.tab.cpp"
    break;

  case 124: /* primaryExpr: newExpr  */
#line 561 "src\\parser.y"
                            { recordBNFRule(22); (yyval.expr) = (yyvsp[0].expr); }
#line 2606 "src\\parser.tab.cpp"
    break;

  case 125: /* primaryExpr: arrayCreationExpr  */
#line 562 "src\\parser.y"
                            { recordBNFRule(22); (yyval.expr) = (yyvsp[0].expr); }
#line 2612 "src\\parser.tab.cpp"
    break;

  case 126: /* primaryExpr: IDENT '(' argListOpt ')'  */
#line 564 "src\\parser.y"
      { recordBNFRule(22); recordBNFRule(46); (yyval.expr) = new MethodCallExpr(nullptr, (yyvsp[-3].sval), *(yyvsp[-1].exprList), yylineno); free((yyvsp[-3].sval)); delete (yyvsp[-1].exprList); }
#line 2618 "src\\parser.tab.cpp"
    break;

  case 127: /* newExpr: NEW IDENT '(' argListOpt ')'  */
#line 569 "src\\parser.y"
      { (yyval.expr) = new NewObjectExpr((yyvsp[-3].sval), *(yyvsp[-1].exprList), yylineno); free((yyvsp[-3].sval)); delete (yyvsp[-1].exprList); }
#line 2624 "src\\parser.tab.cpp"
    break;

  case 128: /* arrayCreationExpr: NEW INT_KW '[' expr ']'  */
#line 573 "src\\parser.y"
                                 { recordBNFRule(47); (yyval.expr) = new NewArrayExpr(makeType("int"),     (yyvsp[-1].expr), yylineno); }
#line 2630 "src\\parser.tab.cpp"
    break;

  case 129: /* arrayCreationExpr: NEW FLOAT_KW '[' expr ']'  */
#line 574 "src\\parser.y"
                                 { recordBNFRule(47); (yyval.expr) = new NewArrayExpr(makeType("float"),   (yyvsp[-1].expr), yylineno); }
#line 2636 "src\\parser.tab.cpp"
    break;

  case 130: /* arrayCreationExpr: NEW BOOLEAN '[' expr ']'  */
#line 575 "src\\parser.y"
                                 { recordBNFRule(47); (yyval.expr) = new NewArrayExpr(makeType("boolean"), (yyvsp[-1].expr), yylineno); }
#line 2642 "src\\parser.tab.cpp"
    break;

  case 131: /* arrayCreationExpr: NEW CHAR '[' expr ']'  */
#line 576 "src\\parser.y"
                                 { recordBNFRule(47); (yyval.expr) = new NewArrayExpr(makeType("char"),    (yyvsp[-1].expr), yylineno); }
#line 2648 "src\\parser.tab.cpp"
    break;

  case 132: /* arrayCreationExpr: NEW STRING_KW '[' expr ']'  */
#line 577 "src\\parser.y"
                                 { recordBNFRule(47); (yyval.expr) = new NewArrayExpr(makeType("String"),  (yyvsp[-1].expr), yylineno); }
#line 2654 "src\\parser.tab.cpp"
    break;

  case 133: /* arrayCreationExpr: NEW IDENT '[' expr ']'  */
#line 578 "src\\parser.y"
                                 { recordBNFRule(47); (yyval.expr) = new NewArrayExpr(makeType((yyvsp[-3].sval)),        (yyvsp[-1].expr), yylineno); free((yyvsp[-3].sval)); }
#line 2660 "src\\parser.tab.cpp"
    break;

  case 134: /* argListOpt: %empty  */
#line 582 "src\\parser.y"
                  { (yyval.exprList) = new std::vector<ExprNode*>(); }
#line 2666 "src\\parser.tab.cpp"
    break;

  case 135: /* argListOpt: argList  */
#line 583 "src\\parser.y"
                  { (yyval.exprList) = (yyvsp[0].exprList); }
#line 2672 "src\\parser.tab.cpp"
    break;

  case 136: /* argList: expr  */
#line 588 "src\\parser.y"
      { recordBNFRule(31); (yyval.exprList) = new std::vector<ExprNode*>(); (yyval.exprList)->push_back((yyvsp[0].expr)); }
#line 2678 "src\\parser.tab.cpp"
    break;

  case 137: /* argList: argList ',' expr  */
#line 590 "src\\parser.y"
      { recordBNFRule(31); (yyvsp[-2].exprList)->push_back((yyvsp[0].expr)); (yyval.exprList) = (yyvsp[-2].exprList); }
#line 2684 "src\\parser.tab.cpp"
    break;


#line 2688 "src\\parser.tab.cpp"

      default: break;
    }
  /* User semantic actions sometimes alter yychar, and that requires
     that yytoken be updated with the new translation.  We take the
     approach of translating immediately before every use of yytoken.
     One alternative is translating here after every semantic action,
     but that translation would be missed if the semantic action invokes
     YYABORT, YYACCEPT, or YYERROR immediately after altering yychar or
     if it invokes YYBACKUP.  In the case of YYABORT or YYACCEPT, an
     incorrect destructor might then be invoked immediately.  In the
     case of YYERROR or YYBACKUP, subsequent parser actions might lead
     to an incorrect destructor call or verbose syntax error message
     before the lookahead is translated.  */
  YY_SYMBOL_PRINT ("-> $$ =", YY_CAST (yysymbol_kind_t, yyr1[yyn]), &yyval, &yyloc);

  YYPOPSTACK (yylen);
  yylen = 0;

  *++yyvsp = yyval;

  /* Now 'shift' the result of the reduction.  Determine what state
     that goes to, based on the state we popped back to and the rule
     number reduced by.  */
  {
    const int yylhs = yyr1[yyn] - YYNTOKENS;
    const int yyi = yypgoto[yylhs] + *yyssp;
    yystate = (0 <= yyi && yyi <= YYLAST && yycheck[yyi] == *yyssp
               ? yytable[yyi]
               : yydefgoto[yylhs]);
  }

  goto yynewstate;


/*--------------------------------------.
| yyerrlab -- here on detecting error.  |
`--------------------------------------*/
yyerrlab:
  /* Make sure we have latest lookahead translation.  See comments at
     user semantic actions for why this is necessary.  */
  yytoken = yychar == YYEMPTY ? YYSYMBOL_YYEMPTY : YYTRANSLATE (yychar);
  /* If not already recovering from an error, report this error.  */
  if (!yyerrstatus)
    {
      ++yynerrs;
      {
        yypcontext_t yyctx
          = {yyssp, yytoken};
        char const *yymsgp = YY_("syntax error");
        int yysyntax_error_status;
        yysyntax_error_status = yysyntax_error (&yymsg_alloc, &yymsg, &yyctx);
        if (yysyntax_error_status == 0)
          yymsgp = yymsg;
        else if (yysyntax_error_status == -1)
          {
            if (yymsg != yymsgbuf)
              YYSTACK_FREE (yymsg);
            yymsg = YY_CAST (char *,
                             YYSTACK_ALLOC (YY_CAST (YYSIZE_T, yymsg_alloc)));
            if (yymsg)
              {
                yysyntax_error_status
                  = yysyntax_error (&yymsg_alloc, &yymsg, &yyctx);
                yymsgp = yymsg;
              }
            else
              {
                yymsg = yymsgbuf;
                yymsg_alloc = sizeof yymsgbuf;
                yysyntax_error_status = YYENOMEM;
              }
          }
        yyerror (yymsgp);
        if (yysyntax_error_status == YYENOMEM)
          YYNOMEM;
      }
    }

  if (yyerrstatus == 3)
    {
      /* If just tried and failed to reuse lookahead token after an
         error, discard it.  */

      if (yychar <= YYEOF)
        {
          /* Return failure if at end of input.  */
          if (yychar == YYEOF)
            YYABORT;
        }
      else
        {
          yydestruct ("Error: discarding",
                      yytoken, &yylval);
          yychar = YYEMPTY;
        }
    }

  /* Else will try to reuse lookahead token after shifting the error
     token.  */
  goto yyerrlab1;


/*---------------------------------------------------.
| yyerrorlab -- error raised explicitly by YYERROR.  |
`---------------------------------------------------*/
yyerrorlab:
  /* Pacify compilers when the user code never invokes YYERROR and the
     label yyerrorlab therefore never appears in user code.  */
  if (0)
    YYERROR;
  ++yynerrs;

  /* Do not reclaim the symbols of the rule whose action triggered
     this YYERROR.  */
  YYPOPSTACK (yylen);
  yylen = 0;
  YY_STACK_PRINT (yyss, yyssp);
  yystate = *yyssp;
  goto yyerrlab1;


/*-------------------------------------------------------------.
| yyerrlab1 -- common code for both syntax error and YYERROR.  |
`-------------------------------------------------------------*/
yyerrlab1:
  yyerrstatus = 3;      /* Each real token shifted decrements this.  */

  /* Pop stack until we find a state that shifts the error token.  */
  for (;;)
    {
      yyn = yypact[yystate];
      if (!yypact_value_is_default (yyn))
        {
          yyn += YYSYMBOL_YYerror;
          if (0 <= yyn && yyn <= YYLAST && yycheck[yyn] == YYSYMBOL_YYerror)
            {
              yyn = yytable[yyn];
              if (0 < yyn)
                break;
            }
        }

      /* Pop the current state because it cannot handle the error token.  */
      if (yyssp == yyss)
        YYABORT;


      yydestruct ("Error: popping",
                  YY_ACCESSING_SYMBOL (yystate), yyvsp);
      YYPOPSTACK (1);
      yystate = *yyssp;
      YY_STACK_PRINT (yyss, yyssp);
    }

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END


  /* Shift the error token.  */
  YY_SYMBOL_PRINT ("Shifting", YY_ACCESSING_SYMBOL (yyn), yyvsp, yylsp);

  yystate = yyn;
  goto yynewstate;


/*-------------------------------------.
| yyacceptlab -- YYACCEPT comes here.  |
`-------------------------------------*/
yyacceptlab:
  yyresult = 0;
  goto yyreturnlab;


/*-----------------------------------.
| yyabortlab -- YYABORT comes here.  |
`-----------------------------------*/
yyabortlab:
  yyresult = 1;
  goto yyreturnlab;


/*-----------------------------------------------------------.
| yyexhaustedlab -- YYNOMEM (memory exhaustion) comes here.  |
`-----------------------------------------------------------*/
yyexhaustedlab:
  yyerror (YY_("memory exhausted"));
  yyresult = 2;
  goto yyreturnlab;


/*----------------------------------------------------------.
| yyreturnlab -- parsing is finished, clean up and return.  |
`----------------------------------------------------------*/
yyreturnlab:
  if (yychar != YYEMPTY)
    {
      /* Make sure we have latest lookahead translation.  See comments at
         user semantic actions for why this is necessary.  */
      yytoken = YYTRANSLATE (yychar);
      yydestruct ("Cleanup: discarding lookahead",
                  yytoken, &yylval);
    }
  /* Do not reclaim the symbols of the rule whose action triggered
     this YYABORT or YYACCEPT.  */
  YYPOPSTACK (yylen);
  YY_STACK_PRINT (yyss, yyssp);
  while (yyssp != yyss)
    {
      yydestruct ("Cleanup: popping",
                  YY_ACCESSING_SYMBOL (+*yyssp), yyvsp);
      YYPOPSTACK (1);
    }
#ifndef yyoverflow
  if (yyss != yyssa)
    YYSTACK_FREE (yyss);
#endif
  if (yymsg != yymsgbuf)
    YYSTACK_FREE (yymsg);
  return yyresult;
}

#line 593 "src\\parser.y"


void yyerror(const char* msg) {
    fprintf(stderr, "Parse error at line %d: %s (near '%s')\n",
            yylineno, msg, yytext ? yytext : "");
}
