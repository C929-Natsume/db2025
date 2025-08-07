/* A Bison parser, made by GNU Bison 3.5.1.  */

/* Bison implementation for Yacc-like parsers in C

   Copyright (C) 1984, 1989-1990, 2000-2015, 2018-2020 Free Software Foundation,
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
   along with this program.  If not, see <http://www.gnu.org/licenses/>.  */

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

/* All symbols defined below should begin with yy or YY, to avoid
   infringing on user name space.  This should be done even for local
   variables, as they might otherwise be expanded by user macros.
   There are some unavoidable exceptions within include files to
   define necessary library symbols; they are noted "INFRINGES ON
   USER NAME SPACE" below.  */

/* Undocumented macros, especially those whose name start with YY_,
   are private implementation details.  Do not rely on them.  */

/* Identify Bison output.  */
#define YYBISON 1

/* Bison version.  */
#define YYBISON_VERSION "3.5.1"

/* Skeleton name.  */
#define YYSKELETON_NAME "yacc.c"

/* Pure parsers.  */
#define YYPURE 2

/* Push parsers.  */
#define YYPUSH 0

/* Pull parsers.  */
#define YYPULL 1




/* First part of user prologue.  */
#line 1 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"

#include "ast.h"
#include "yacc.tab.h"
#include <iostream>
#include <memory>

int yylex(YYSTYPE *yylval, YYLTYPE *yylloc);

void yyerror(YYLTYPE *locp, const char* s) {
    std::cerr << "Parser Error at line " << locp->first_line << " column " << locp->first_column << ": " << s << std::endl;
}

using namespace ast;

#line 85 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"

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

/* Enabling verbose error messages.  */
#ifdef YYERROR_VERBOSE
# undef YYERROR_VERBOSE
# define YYERROR_VERBOSE 1
#else
# define YYERROR_VERBOSE 1
#endif

/* Use api.header.include to #include this header
   instead of duplicating it here.  */
#ifndef YY_YY_HOME_GABRIEL_DB2025_JINLUOBO_SRC_PARSER_YACC_TAB_H_INCLUDED
# define YY_YY_HOME_GABRIEL_DB2025_JINLUOBO_SRC_PARSER_YACC_TAB_H_INCLUDED
/* Debug traces.  */
#ifndef YYDEBUG
# define YYDEBUG 0
#endif
#if YYDEBUG
extern int yydebug;
#endif

/* Token type.  */
#ifndef YYTOKENTYPE
# define YYTOKENTYPE
  enum yytokentype
  {
    SHOW = 258,
    TABLES = 259,
    CREATE = 260,
    TABLE = 261,
    DROP = 262,
    DESC = 263,
    INSERT = 264,
    INTO = 265,
    VALUES = 266,
    DELETE = 267,
    FROM = 268,
    ASC = 269,
    ORDER = 270,
    BY = 271,
    LIMIT = 272,
    COUNT = 273,
    SUM = 274,
    MAX = 275,
    MIN = 276,
    AVG = 277,
    AS = 278,
    GROUP = 279,
    HAVING = 280,
    STATIC_CHECKPOINT = 281,
    WHERE = 282,
    UPDATE = 283,
    SET = 284,
    SELECT = 285,
    INT = 286,
    CHAR = 287,
    FLOAT = 288,
    INDEX = 289,
    AND = 290,
    JOIN = 291,
    EXIT = 292,
    HELP = 293,
    TXN_BEGIN = 294,
    TXN_COMMIT = 295,
    TXN_ABORT = 296,
    TXN_ROLLBACK = 297,
    ORDER_BY = 298,
    ENABLE_NESTLOOP = 299,
    ENABLE_SORTMERGE = 300,
    LEQ = 301,
    NEQ = 302,
    GEQ = 303,
    T_EOF = 304,
    IDENTIFIER = 305,
    VALUE_STRING = 306,
    VALUE_INT = 307,
    VALUE_FLOAT = 308,
    VALUE_BOOL = 309
  };
#endif

/* Value type.  */

/* Location type.  */
#if ! defined YYLTYPE && ! defined YYLTYPE_IS_DECLARED
typedef struct YYLTYPE YYLTYPE;
struct YYLTYPE
{
  int first_line;
  int first_column;
  int last_line;
  int last_column;
};
# define YYLTYPE_IS_DECLARED 1
# define YYLTYPE_IS_TRIVIAL 1
#endif



int yyparse (void);

#endif /* !YY_YY_HOME_GABRIEL_DB2025_JINLUOBO_SRC_PARSER_YACC_TAB_H_INCLUDED  */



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
typedef yytype_uint8 yy_state_t;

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
# define YYUSE(E) ((void) (E))
#else
# define YYUSE(E) /* empty */
#endif

#if defined __GNUC__ && ! defined __ICC && 407 <= __GNUC__ * 100 + __GNUC_MINOR__
/* Suppress an incorrect diagnostic about yylval being uninitialized.  */
# define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                            \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")              \
    _Pragma ("GCC diagnostic ignored \"-Wmaybe-uninitialized\"")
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

#if ! defined yyoverflow || YYERROR_VERBOSE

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
#endif /* ! defined yyoverflow || YYERROR_VERBOSE */


#if (! defined yyoverflow \
     && (! defined __cplusplus \
         || (defined YYLTYPE_IS_TRIVIAL && YYLTYPE_IS_TRIVIAL \
             && defined YYSTYPE_IS_TRIVIAL && YYSTYPE_IS_TRIVIAL)))

/* A type that is properly aligned for any stack member.  */
union yyalloc
{
  yy_state_t yyss_alloc;
  YYSTYPE yyvs_alloc;
  YYLTYPE yyls_alloc;
};

/* The size of the maximum gap between one aligned stack and the next.  */
# define YYSTACK_GAP_MAXIMUM (YYSIZEOF (union yyalloc) - 1)

/* The size of an array large to enough to hold all stacks, each with
   N elements.  */
# define YYSTACK_BYTES(N) \
     ((N) * (YYSIZEOF (yy_state_t) + YYSIZEOF (YYSTYPE) \
             + YYSIZEOF (YYLTYPE)) \
      + 2 * YYSTACK_GAP_MAXIMUM)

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
#define YYFINAL  52
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   196

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  67
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  39
/* YYNRULES -- Number of rules.  */
#define YYNRULES  104
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  201

#define YYUNDEFTOK  2
#define YYMAXUTOK   309


/* YYTRANSLATE(TOKEN-NUM) -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex, with out-of-bounds checking.  */
#define YYTRANSLATE(YYX)                                                \
  (0 <= (YYX) && (YYX) <= YYMAXUTOK ? yytranslate[YYX] : YYUNDEFTOK)

/* YYTRANSLATE[TOKEN-NUM] -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex.  */
static const yytype_int8 yytranslate[] =
{
       0,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
      57,    58,    61,    64,    59,    65,    60,    66,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,    55,
      62,    56,    63,     2,     2,     2,     2,     2,     2,     2,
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
      45,    46,    47,    48,    49,    50,    51,    52,    53,    54
};

#if YYDEBUG
  /* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,    65,    65,    70,    75,    80,    88,    89,    90,    91,
      92,    96,   100,   104,   108,   115,   119,   123,   130,   137,
     141,   145,   149,   153,   160,   164,   168,   172,   179,   183,
     190,   194,   201,   208,   212,   216,   223,   227,   234,   238,
     242,   246,   253,   260,   261,   268,   272,   279,   283,   290,
     294,   298,   302,   306,   310,   314,   321,   325,   332,   336,
     340,   344,   348,   352,   359,   363,   370,   374,   381,   385,
     389,   393,   397,   401,   406,   410,   417,   422,   426,   434,
     438,   445,   449,   453,   460,   465,   472,   476,   480,   484,
     488,   495,   499,   503,   511,   515,   522,   523,   524,   528,
     532,   538,   539,   542,   544
};
#endif

#if YYDEBUG || YYERROR_VERBOSE || 1
/* YYTNAME[SYMBOL-NUM] -- String name of the symbol SYMBOL-NUM.
   First, the terminals, then, starting at YYNTOKENS, nonterminals.  */
static const char *const yytname[] =
{
  "$end", "error", "$undefined", "SHOW", "TABLES", "CREATE", "TABLE",
  "DROP", "DESC", "INSERT", "INTO", "VALUES", "DELETE", "FROM", "ASC",
  "ORDER", "BY", "LIMIT", "COUNT", "SUM", "MAX", "MIN", "AVG", "AS",
  "GROUP", "HAVING", "STATIC_CHECKPOINT", "WHERE", "UPDATE", "SET",
  "SELECT", "INT", "CHAR", "FLOAT", "INDEX", "AND", "JOIN", "EXIT", "HELP",
  "TXN_BEGIN", "TXN_COMMIT", "TXN_ABORT", "TXN_ROLLBACK", "ORDER_BY",
  "ENABLE_NESTLOOP", "ENABLE_SORTMERGE", "LEQ", "NEQ", "GEQ", "T_EOF",
  "IDENTIFIER", "VALUE_STRING", "VALUE_INT", "VALUE_FLOAT", "VALUE_BOOL",
  "';'", "'='", "'('", "')'", "','", "'.'", "'*'", "'<'", "'>'", "'+'",
  "'-'", "'/'", "$accept", "start", "stmt", "txnStmt", "dbStmt", "setStmt",
  "ddl", "dml", "fieldList", "colNameList", "field", "type", "valueList",
  "value", "condition", "optWhereClause", "whereClause", "col",
  "aggregate_col", "colList", "op", "expr", "setClauses", "setClause",
  "sub_selector", "selector", "opt_Groupby_Clause", "having",
  "having_Clause", "opt_Having_Clause", "tableList", "opt_order_clause",
  "sub_order_clause", "order_clause", "opt_asc_desc", "opt_limit_clause",
  "set_knob_type", "tbName", "colName", YY_NULLPTR
};
#endif

# ifdef YYPRINT
/* YYTOKNUM[NUM] -- (External) token number corresponding to the
   (internal) symbol number NUM (which must be that of a token).  */
static const yytype_int16 yytoknum[] =
{
       0,   256,   257,   258,   259,   260,   261,   262,   263,   264,
     265,   266,   267,   268,   269,   270,   271,   272,   273,   274,
     275,   276,   277,   278,   279,   280,   281,   282,   283,   284,
     285,   286,   287,   288,   289,   290,   291,   292,   293,   294,
     295,   296,   297,   298,   299,   300,   301,   302,   303,   304,
     305,   306,   307,   308,   309,    59,    61,    40,    41,    44,
      46,    42,    60,    62,    43,    45,    47
};
# endif

#define YYPACT_NINF (-105)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-104)

#define yytable_value_is_error(Yyn) \
  0

  /* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
     STATE-NUM.  */
static const yytype_int16 yypact[] =
{
     123,     5,    58,    29,   -22,    52,    61,   -22,    24,    -1,
    -105,  -105,  -105,  -105,  -105,  -105,  -105,    71,    28,  -105,
    -105,  -105,  -105,  -105,  -105,    95,   -22,  -105,   -22,   -22,
     -22,  -105,  -105,   -22,   -22,    77,  -105,  -105,    53,    57,
      59,    64,    65,    66,    55,  -105,  -105,   102,  -105,   -16,
      69,  -105,  -105,  -105,   -22,    76,    79,  -105,    80,   107,
     111,    84,    85,   -17,    98,    98,    98,    98,    84,    37,
      -1,   136,    84,  -105,    84,    84,    84,   109,  -105,  -105,
     -12,  -105,    94,  -105,   101,   110,   112,   113,   115,   116,
    -105,  -105,   132,    19,  -105,   -22,  -105,    27,  -105,    62,
      30,  -105,    43,    25,    84,  -105,    93,  -105,  -105,  -105,
    -105,  -105,  -105,    37,  -105,  -105,  -105,  -105,  -105,  -105,
     104,   -13,  -105,  -105,    84,  -105,   118,  -105,  -105,  -105,
      84,  -105,  -105,  -105,  -105,  -105,    45,  -105,  -105,   -51,
      46,  -105,  -105,  -105,  -105,   -22,   -22,   145,  -105,   124,
    -105,  -105,    25,    84,    84,    25,    25,    25,    25,  -105,
    -105,  -105,   161,   153,   121,  -105,  -105,  -105,  -105,  -105,
    -105,  -105,    98,    37,   165,  -105,  -105,   122,    19,  -105,
     147,   167,   168,    98,    25,    37,    98,   134,  -105,  -105,
    -105,  -105,    23,  -105,   125,  -105,  -105,  -105,  -105,    98,
    -105
};

  /* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
     Performed when YYTABLE does not specify something else to do.  Zero
     means the default is an error.  */
static const yytype_int8 yydefact[] =
{
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       4,     3,    11,    12,    13,    14,     5,     0,     0,     9,
       6,    10,     7,     8,    15,     0,     0,    17,     0,     0,
       0,   103,    21,     0,     0,     0,   101,   102,     0,     0,
       0,     0,     0,     0,   104,    78,    49,    77,    79,    43,
       0,    48,     1,     2,     0,     0,     0,    20,     0,     0,
      43,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,    16,     0,     0,     0,     0,    25,   104,
      43,    66,     0,    18,     0,     0,     0,     0,     0,     0,
      76,    45,    44,     0,    80,     0,    47,     0,    28,     0,
       0,    30,     0,     0,     0,    26,     0,    55,    51,    50,
      52,    53,    54,     0,    62,    61,    63,    58,    59,    60,
       0,    43,    88,    19,     0,    33,     0,    35,    32,    22,
       0,    23,    40,    38,    39,    41,     0,    36,    67,    68,
       0,    46,    64,    65,    42,     0,     0,    82,    29,     0,
      31,    24,     0,     0,     0,     0,     0,     0,     0,    69,
      90,    89,     0,    87,     0,    37,    75,    74,    72,    70,
      71,    73,     0,     0,    92,    34,    56,    81,     0,    84,
      86,     0,   100,     0,     0,     0,     0,     0,    27,    57,
      83,    85,    98,    94,    91,    99,    97,    96,    93,     0,
      95
};

  /* YYPGOTO[NTERM-NUM].  */
static const yytype_int8 yypgoto[] =
{
    -105,  -105,  -105,  -105,  -105,  -105,  -105,  -105,  -105,   114,
      63,  -105,  -105,  -104,    75,   -48,  -105,   -59,   -68,  -105,
      11,  -105,  -105,    87,   126,  -105,  -105,     7,  -105,  -105,
    -105,  -105,    -6,  -105,  -105,  -105,  -105,    -4,   -34
};

  /* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
      -1,    17,    18,    19,    20,    21,    22,    23,    97,   100,
      98,   128,   136,   137,    91,    71,    92,    46,    47,   177,
     120,   144,    80,    81,    48,    49,   163,   179,   180,   174,
     121,   182,   193,   194,   198,   188,    38,    50,    51
};

  /* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
     positive, shift that token.  If negative, reduce the rule whose
     number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      32,    93,   139,    35,    85,    86,    87,    88,    89,    24,
     153,    69,    78,   154,    69,    69,   142,    39,    40,    41,
      42,    43,    55,   145,    56,    57,    58,    82,    31,    59,
      60,   196,   105,    44,    90,    29,   159,   197,    96,    25,
      99,   101,   101,    70,    84,    93,   146,   104,   165,    44,
      73,   168,   169,   170,   171,    39,    40,    41,    42,    43,
      45,   143,    33,    30,    26,   114,   115,   116,    36,    37,
      82,    52,   140,   147,    34,   117,   132,   133,   134,   135,
     190,   118,   119,    53,    27,   123,   124,    44,   129,   130,
      99,   122,    28,   125,   126,   127,   150,   132,   133,   134,
     135,   131,   130,   151,   152,   178,    61,   155,    54,    62,
     156,   157,   158,   176,    63,  -103,    64,   178,    77,   166,
     167,    65,    66,    67,   189,    68,     1,   192,     2,    72,
       3,     4,     5,    74,    79,     6,    75,    76,    69,    83,
     192,   160,   161,    79,   132,   133,   134,   135,    44,    95,
     106,     7,     8,     9,    44,   132,   133,   134,   135,   107,
      10,    11,    12,    13,    14,    15,   103,   113,   108,   162,
     109,   110,    16,   111,   112,   149,   164,   172,   173,   175,
     181,   183,   185,   186,   199,   187,   195,   148,   141,   184,
     102,   138,   191,   200,     0,     0,    94
};

static const yytype_int16 yycheck[] =
{
       4,    69,   106,     7,    63,    64,    65,    66,    67,     4,
      61,    27,    60,    64,    27,    27,   120,    18,    19,    20,
      21,    22,    26,    36,    28,    29,    30,    61,    50,    33,
      34,     8,    80,    50,    68,     6,   140,    14,    72,    34,
      74,    75,    76,    59,    61,   113,    59,    59,   152,    50,
      54,   155,   156,   157,   158,    18,    19,    20,    21,    22,
      61,   120,    10,    34,     6,    46,    47,    48,    44,    45,
     104,     0,   106,   121,    13,    56,    51,    52,    53,    54,
     184,    62,    63,    55,    26,    58,    59,    50,    58,    59,
     124,    95,    34,    31,    32,    33,   130,    51,    52,    53,
      54,    58,    59,    58,    59,   173,    29,    61,    13,    56,
      64,    65,    66,   172,    57,    60,    57,   185,    11,   153,
     154,    57,    57,    57,   183,    23,     3,   186,     5,    60,
       7,     8,     9,    57,    50,    12,    57,    57,    27,    54,
     199,   145,   146,    50,    51,    52,    53,    54,    50,    13,
      56,    28,    29,    30,    50,    51,    52,    53,    54,    58,
      37,    38,    39,    40,    41,    42,    57,    35,    58,    24,
      58,    58,    49,    58,    58,    57,    52,    16,    25,    58,
      15,    59,    35,    16,    59,    17,    52,   124,   113,   178,
      76,   104,   185,   199,    -1,    -1,    70
};

  /* YYSTOS[STATE-NUM] -- The (internal number of the) accessing
     symbol of state STATE-NUM.  */
static const yytype_int8 yystos[] =
{
       0,     3,     5,     7,     8,     9,    12,    28,    29,    30,
      37,    38,    39,    40,    41,    42,    49,    68,    69,    70,
      71,    72,    73,    74,     4,    34,     6,    26,    34,     6,
      34,    50,   104,    10,    13,   104,    44,    45,   103,    18,
      19,    20,    21,    22,    50,    61,    84,    85,    91,    92,
     104,   105,     0,    55,    13,   104,   104,   104,   104,   104,
     104,    29,    56,    57,    57,    57,    57,    57,    23,    27,
      59,    82,    60,   104,    57,    57,    57,    11,    82,    50,
      89,    90,   105,    54,    61,    84,    84,    84,    84,    84,
     105,    81,    83,    85,    91,    13,   105,    75,    77,   105,
      76,   105,    76,    57,    59,    82,    56,    58,    58,    58,
      58,    58,    58,    35,    46,    47,    48,    56,    62,    63,
      87,    97,   104,    58,    59,    31,    32,    33,    78,    58,
      59,    58,    51,    52,    53,    54,    79,    80,    90,    80,
     105,    81,    80,    84,    88,    36,    59,    82,    77,    57,
     105,    58,    59,    61,    64,    61,    64,    65,    66,    80,
     104,   104,    24,    93,    52,    80,   105,   105,    80,    80,
      80,    80,    16,    25,    96,    58,    84,    86,    85,    94,
      95,    15,    98,    59,    87,    35,    16,    17,   102,    84,
      80,    94,    84,    99,   100,    52,     8,    14,   101,    59,
      99
};

  /* YYR1[YYN] -- Symbol number of symbol that rule YYN derives.  */
static const yytype_int8 yyr1[] =
{
       0,    67,    68,    68,    68,    68,    69,    69,    69,    69,
      69,    70,    70,    70,    70,    71,    71,    71,    72,    73,
      73,    73,    73,    73,    74,    74,    74,    74,    75,    75,
      76,    76,    77,    78,    78,    78,    79,    79,    80,    80,
      80,    80,    81,    82,    82,    83,    83,    84,    84,    85,
      85,    85,    85,    85,    85,    85,    86,    86,    87,    87,
      87,    87,    87,    87,    88,    88,    89,    89,    90,    90,
      90,    90,    90,    90,    90,    90,    91,    91,    91,    92,
      92,    93,    93,    94,    95,    95,    96,    96,    97,    97,
      97,    98,    98,    99,   100,   100,   101,   101,   101,   102,
     102,   103,   103,   104,   105
};

  /* YYR2[YYN] -- Number of symbols on the right hand side of rule YYN.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     2,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     2,     4,     2,     4,     6,
       3,     2,     6,     6,     7,     4,     5,    10,     1,     3,
       1,     3,     2,     1,     4,     1,     1,     3,     1,     1,
       1,     1,     3,     0,     2,     1,     3,     3,     1,     1,
       4,     4,     4,     4,     4,     4,     1,     3,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     3,     3,     4,
       5,     5,     5,     5,     5,     5,     3,     1,     1,     1,
       3,     3,     0,     3,     1,     3,     2,     0,     1,     3,
       3,     3,     0,     2,     1,     3,     1,     1,     0,     2,
       0,     1,     1,     1,     1
};


#define yyerrok         (yyerrstatus = 0)
#define yyclearin       (yychar = YYEMPTY)
#define YYEMPTY         (-2)
#define YYEOF           0

#define YYACCEPT        goto yyacceptlab
#define YYABORT         goto yyabortlab
#define YYERROR         goto yyerrorlab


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
        yyerror (&yylloc, YY_("syntax error: cannot back up")); \
        YYERROR;                                                  \
      }                                                           \
  while (0)

/* Error token number */
#define YYTERROR        1
#define YYERRCODE       256


/* YYLLOC_DEFAULT -- Set CURRENT to span from RHS[1] to RHS[N].
   If N is 0, then set CURRENT to the empty location which ends
   the previous symbol: RHS[0] (always defined).  */

#ifndef YYLLOC_DEFAULT
# define YYLLOC_DEFAULT(Current, Rhs, N)                                \
    do                                                                  \
      if (N)                                                            \
        {                                                               \
          (Current).first_line   = YYRHSLOC (Rhs, 1).first_line;        \
          (Current).first_column = YYRHSLOC (Rhs, 1).first_column;      \
          (Current).last_line    = YYRHSLOC (Rhs, N).last_line;         \
          (Current).last_column  = YYRHSLOC (Rhs, N).last_column;       \
        }                                                               \
      else                                                              \
        {                                                               \
          (Current).first_line   = (Current).last_line   =              \
            YYRHSLOC (Rhs, 0).last_line;                                \
          (Current).first_column = (Current).last_column =              \
            YYRHSLOC (Rhs, 0).last_column;                              \
        }                                                               \
    while (0)
#endif

#define YYRHSLOC(Rhs, K) ((Rhs)[K])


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


/* YY_LOCATION_PRINT -- Print the location on the stream.
   This macro was not mandated originally: define only if we know
   we won't break user code: when these are the locations we know.  */

#ifndef YY_LOCATION_PRINT
# if defined YYLTYPE_IS_TRIVIAL && YYLTYPE_IS_TRIVIAL

/* Print *YYLOCP on YYO.  Private, do not rely on its existence. */

YY_ATTRIBUTE_UNUSED
static int
yy_location_print_ (FILE *yyo, YYLTYPE const * const yylocp)
{
  int res = 0;
  int end_col = 0 != yylocp->last_column ? yylocp->last_column - 1 : 0;
  if (0 <= yylocp->first_line)
    {
      res += YYFPRINTF (yyo, "%d", yylocp->first_line);
      if (0 <= yylocp->first_column)
        res += YYFPRINTF (yyo, ".%d", yylocp->first_column);
    }
  if (0 <= yylocp->last_line)
    {
      if (yylocp->first_line < yylocp->last_line)
        {
          res += YYFPRINTF (yyo, "-%d", yylocp->last_line);
          if (0 <= end_col)
            res += YYFPRINTF (yyo, ".%d", end_col);
        }
      else if (0 <= end_col && yylocp->first_column < end_col)
        res += YYFPRINTF (yyo, "-%d", end_col);
    }
  return res;
 }

#  define YY_LOCATION_PRINT(File, Loc)          \
  yy_location_print_ (File, &(Loc))

# else
#  define YY_LOCATION_PRINT(File, Loc) ((void) 0)
# endif
#endif


# define YY_SYMBOL_PRINT(Title, Type, Value, Location)                    \
do {                                                                      \
  if (yydebug)                                                            \
    {                                                                     \
      YYFPRINTF (stderr, "%s ", Title);                                   \
      yy_symbol_print (stderr,                                            \
                  Type, Value, Location); \
      YYFPRINTF (stderr, "\n");                                           \
    }                                                                     \
} while (0)


/*-----------------------------------.
| Print this symbol's value on YYO.  |
`-----------------------------------*/

static void
yy_symbol_value_print (FILE *yyo, int yytype, YYSTYPE const * const yyvaluep, YYLTYPE const * const yylocationp)
{
  FILE *yyoutput = yyo;
  YYUSE (yyoutput);
  YYUSE (yylocationp);
  if (!yyvaluep)
    return;
# ifdef YYPRINT
  if (yytype < YYNTOKENS)
    YYPRINT (yyo, yytoknum[yytype], *yyvaluep);
# endif
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YYUSE (yytype);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/*---------------------------.
| Print this symbol on YYO.  |
`---------------------------*/

static void
yy_symbol_print (FILE *yyo, int yytype, YYSTYPE const * const yyvaluep, YYLTYPE const * const yylocationp)
{
  YYFPRINTF (yyo, "%s %s (",
             yytype < YYNTOKENS ? "token" : "nterm", yytname[yytype]);

  YY_LOCATION_PRINT (yyo, *yylocationp);
  YYFPRINTF (yyo, ": ");
  yy_symbol_value_print (yyo, yytype, yyvaluep, yylocationp);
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
yy_reduce_print (yy_state_t *yyssp, YYSTYPE *yyvsp, YYLTYPE *yylsp, int yyrule)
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
                       yystos[+yyssp[yyi + 1 - yynrhs]],
                       &yyvsp[(yyi + 1) - (yynrhs)]
                       , &(yylsp[(yyi + 1) - (yynrhs)])                       );
      YYFPRINTF (stderr, "\n");
    }
}

# define YY_REDUCE_PRINT(Rule)          \
do {                                    \
  if (yydebug)                          \
    yy_reduce_print (yyssp, yyvsp, yylsp, Rule); \
} while (0)

/* Nonzero means print parse trace.  It is left uninitialized so that
   multiple parsers can coexist.  */
int yydebug;
#else /* !YYDEBUG */
# define YYDPRINTF(Args)
# define YY_SYMBOL_PRINT(Title, Type, Value, Location)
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


#if YYERROR_VERBOSE

# ifndef yystrlen
#  if defined __GLIBC__ && defined _STRING_H
#   define yystrlen(S) (YY_CAST (YYPTRDIFF_T, strlen (S)))
#  else
/* Return the length of YYSTR.  */
static YYPTRDIFF_T
yystrlen (const char *yystr)
{
  YYPTRDIFF_T yylen;
  for (yylen = 0; yystr[yylen]; yylen++)
    continue;
  return yylen;
}
#  endif
# endif

# ifndef yystpcpy
#  if defined __GLIBC__ && defined _STRING_H && defined _GNU_SOURCE
#   define yystpcpy stpcpy
#  else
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
#  endif
# endif

# ifndef yytnamerr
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
# endif

/* Copy into *YYMSG, which is of size *YYMSG_ALLOC, an error message
   about the unexpected token YYTOKEN for the state stack whose top is
   YYSSP.

   Return 0 if *YYMSG was successfully written.  Return 1 if *YYMSG is
   not large enough to hold the message.  In that case, also set
   *YYMSG_ALLOC to the required number of bytes.  Return 2 if the
   required number of bytes is too large to store.  */
static int
yysyntax_error (YYPTRDIFF_T *yymsg_alloc, char **yymsg,
                yy_state_t *yyssp, int yytoken)
{
  enum { YYERROR_VERBOSE_ARGS_MAXIMUM = 5 };
  /* Internationalized format string. */
  const char *yyformat = YY_NULLPTR;
  /* Arguments of yyformat: reported tokens (one for the "unexpected",
     one per "expected"). */
  char const *yyarg[YYERROR_VERBOSE_ARGS_MAXIMUM];
  /* Actual size of YYARG. */
  int yycount = 0;
  /* Cumulated lengths of YYARG.  */
  YYPTRDIFF_T yysize = 0;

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
  if (yytoken != YYEMPTY)
    {
      int yyn = yypact[+*yyssp];
      YYPTRDIFF_T yysize0 = yytnamerr (YY_NULLPTR, yytname[yytoken]);
      yysize = yysize0;
      yyarg[yycount++] = yytname[yytoken];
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
            if (yycheck[yyx + yyn] == yyx && yyx != YYTERROR
                && !yytable_value_is_error (yytable[yyx + yyn]))
              {
                if (yycount == YYERROR_VERBOSE_ARGS_MAXIMUM)
                  {
                    yycount = 1;
                    yysize = yysize0;
                    break;
                  }
                yyarg[yycount++] = yytname[yyx];
                {
                  YYPTRDIFF_T yysize1
                    = yysize + yytnamerr (YY_NULLPTR, yytname[yyx]);
                  if (yysize <= yysize1 && yysize1 <= YYSTACK_ALLOC_MAXIMUM)
                    yysize = yysize1;
                  else
                    return 2;
                }
              }
        }
    }

  switch (yycount)
    {
# define YYCASE_(N, S)                      \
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
# undef YYCASE_
    }

  {
    /* Don't count the "%s"s in the final size, but reserve room for
       the terminator.  */
    YYPTRDIFF_T yysize1 = yysize + (yystrlen (yyformat) - 2 * yycount) + 1;
    if (yysize <= yysize1 && yysize1 <= YYSTACK_ALLOC_MAXIMUM)
      yysize = yysize1;
    else
      return 2;
  }

  if (*yymsg_alloc < yysize)
    {
      *yymsg_alloc = 2 * yysize;
      if (! (yysize <= *yymsg_alloc
             && *yymsg_alloc <= YYSTACK_ALLOC_MAXIMUM))
        *yymsg_alloc = YYSTACK_ALLOC_MAXIMUM;
      return 1;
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
          yyp += yytnamerr (yyp, yyarg[yyi++]);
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
#endif /* YYERROR_VERBOSE */

/*-----------------------------------------------.
| Release the memory associated to this symbol.  |
`-----------------------------------------------*/

static void
yydestruct (const char *yymsg, int yytype, YYSTYPE *yyvaluep, YYLTYPE *yylocationp)
{
  YYUSE (yyvaluep);
  YYUSE (yylocationp);
  if (!yymsg)
    yymsg = "Deleting";
  YY_SYMBOL_PRINT (yymsg, yytype, yyvaluep, yylocationp);

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YYUSE (yytype);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}




/*----------.
| yyparse.  |
`----------*/

int
yyparse (void)
{
/* The lookahead symbol.  */
int yychar;


/* The semantic value of the lookahead symbol.  */
/* Default value used for initialization, for pacifying older GCCs
   or non-GCC compilers.  */
YY_INITIAL_VALUE (static YYSTYPE yyval_default;)
YYSTYPE yylval YY_INITIAL_VALUE (= yyval_default);

/* Location data for the lookahead symbol.  */
static YYLTYPE yyloc_default
# if defined YYLTYPE_IS_TRIVIAL && YYLTYPE_IS_TRIVIAL
  = { 1, 1, 1, 1 }
# endif
;
YYLTYPE yylloc = yyloc_default;

    /* Number of syntax errors so far.  */
    int yynerrs;

    yy_state_fast_t yystate;
    /* Number of tokens to shift before error messages enabled.  */
    int yyerrstatus;

    /* The stacks and their tools:
       'yyss': related to states.
       'yyvs': related to semantic values.
       'yyls': related to locations.

       Refer to the stacks through separate pointers, to allow yyoverflow
       to reallocate them elsewhere.  */

    /* The state stack.  */
    yy_state_t yyssa[YYINITDEPTH];
    yy_state_t *yyss;
    yy_state_t *yyssp;

    /* The semantic value stack.  */
    YYSTYPE yyvsa[YYINITDEPTH];
    YYSTYPE *yyvs;
    YYSTYPE *yyvsp;

    /* The location stack.  */
    YYLTYPE yylsa[YYINITDEPTH];
    YYLTYPE *yyls;
    YYLTYPE *yylsp;

    /* The locations where the error started and ended.  */
    YYLTYPE yyerror_range[3];

    YYPTRDIFF_T yystacksize;

  int yyn;
  int yyresult;
  /* Lookahead token as an internal (translated) token number.  */
  int yytoken = 0;
  /* The variables used to return semantic value and location from the
     action routines.  */
  YYSTYPE yyval;
  YYLTYPE yyloc;

#if YYERROR_VERBOSE
  /* Buffer for error messages, and its allocated size.  */
  char yymsgbuf[128];
  char *yymsg = yymsgbuf;
  YYPTRDIFF_T yymsg_alloc = sizeof yymsgbuf;
#endif

#define YYPOPSTACK(N)   (yyvsp -= (N), yyssp -= (N), yylsp -= (N))

  /* The number of symbols on the RHS of the reduced rule.
     Keep to zero when no symbol should be popped.  */
  int yylen = 0;

  yyssp = yyss = yyssa;
  yyvsp = yyvs = yyvsa;
  yylsp = yyls = yylsa;
  yystacksize = YYINITDEPTH;

  YYDPRINTF ((stderr, "Starting parse\n"));

  yystate = 0;
  yyerrstatus = 0;
  yynerrs = 0;
  yychar = YYEMPTY; /* Cause a token to be read.  */
  yylsp[0] = yylloc;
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

  if (yyss + yystacksize - 1 <= yyssp)
#if !defined yyoverflow && !defined YYSTACK_RELOCATE
    goto yyexhaustedlab;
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
        YYLTYPE *yyls1 = yyls;

        /* Each stack pointer address is followed by the size of the
           data in use in that stack, in bytes.  This used to be a
           conditional around just the two extra args, but that might
           be undefined if yyoverflow is a macro.  */
        yyoverflow (YY_("memory exhausted"),
                    &yyss1, yysize * YYSIZEOF (*yyssp),
                    &yyvs1, yysize * YYSIZEOF (*yyvsp),
                    &yyls1, yysize * YYSIZEOF (*yylsp),
                    &yystacksize);
        yyss = yyss1;
        yyvs = yyvs1;
        yyls = yyls1;
      }
# else /* defined YYSTACK_RELOCATE */
      /* Extend the stack our own way.  */
      if (YYMAXDEPTH <= yystacksize)
        goto yyexhaustedlab;
      yystacksize *= 2;
      if (YYMAXDEPTH < yystacksize)
        yystacksize = YYMAXDEPTH;

      {
        yy_state_t *yyss1 = yyss;
        union yyalloc *yyptr =
          YY_CAST (union yyalloc *,
                   YYSTACK_ALLOC (YY_CAST (YYSIZE_T, YYSTACK_BYTES (yystacksize))));
        if (! yyptr)
          goto yyexhaustedlab;
        YYSTACK_RELOCATE (yyss_alloc, yyss);
        YYSTACK_RELOCATE (yyvs_alloc, yyvs);
        YYSTACK_RELOCATE (yyls_alloc, yyls);
# undef YYSTACK_RELOCATE
        if (yyss1 != yyssa)
          YYSTACK_FREE (yyss1);
      }
# endif

      yyssp = yyss + yysize - 1;
      yyvsp = yyvs + yysize - 1;
      yylsp = yyls + yysize - 1;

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

  /* YYCHAR is either YYEMPTY or YYEOF or a valid lookahead symbol.  */
  if (yychar == YYEMPTY)
    {
      YYDPRINTF ((stderr, "Reading a token: "));
      yychar = yylex (&yylval, &yylloc);
    }

  if (yychar <= YYEOF)
    {
      yychar = yytoken = YYEOF;
      YYDPRINTF ((stderr, "Now at end of input.\n"));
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
  *++yylsp = yylloc;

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

  /* Default location. */
  YYLLOC_DEFAULT (yyloc, (yylsp - yylen), yylen);
  yyerror_range[1] = yyloc;
  YY_REDUCE_PRINT (yyn);
  switch (yyn)
    {
  case 2:
#line 66 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        parse_tree = (yyvsp[-1].sv_node);
        YYACCEPT;
    }
#line 1624 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 3:
#line 71 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        parse_tree = std::make_shared<Help>();
        YYACCEPT;
    }
#line 1633 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 4:
#line 76 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        parse_tree = nullptr;
        YYACCEPT;
    }
#line 1642 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 5:
#line 81 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        parse_tree = nullptr;
        YYACCEPT;
    }
#line 1651 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 11:
#line 97 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<TxnBegin>();
    }
#line 1659 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 12:
#line 101 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<TxnCommit>();
    }
#line 1667 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 13:
#line 105 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<TxnAbort>();
    }
#line 1675 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 14:
#line 109 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<TxnRollback>();
    }
#line 1683 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 15:
#line 116 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<ShowTables>();
    }
#line 1691 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 16:
#line 120 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<ShowIndex>((yyvsp[0].sv_str));
    }
#line 1699 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 17:
#line 124 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<CreateCheckpoint>();
    }
#line 1707 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 18:
#line 131 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<SetStmt>((yyvsp[-2].sv_setKnobType), (yyvsp[0].sv_bool));
    }
#line 1715 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 19:
#line 138 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<CreateTable>((yyvsp[-3].sv_str), (yyvsp[-1].sv_fields));
    }
#line 1723 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 20:
#line 142 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<DropTable>((yyvsp[0].sv_str));
    }
#line 1731 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 21:
#line 146 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<DescTable>((yyvsp[0].sv_str));
    }
#line 1739 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 22:
#line 150 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<CreateIndex>((yyvsp[-3].sv_str), (yyvsp[-1].sv_strs));
    }
#line 1747 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 23:
#line 154 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<DropIndex>((yyvsp[-3].sv_str), (yyvsp[-1].sv_strs));
    }
#line 1755 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 24:
#line 161 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<InsertStmt>((yyvsp[-4].sv_str), (yyvsp[-1].sv_vals));
    }
#line 1763 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 25:
#line 165 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<DeleteStmt>((yyvsp[-1].sv_str), (yyvsp[0].sv_conds));
    }
#line 1771 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 26:
#line 169 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<UpdateStmt>((yyvsp[-3].sv_str), (yyvsp[-1].sv_set_clauses), (yyvsp[0].sv_conds));
    }
#line 1779 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 27:
#line 173 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_node) = std::make_shared<SelectStmt>((yyvsp[-8].sv_aggregate_cols),(yyvsp[-7].sv_conds),(yyvsp[-5].sv_strs),(yyvsp[-4].sv_conds),(yyvsp[-3].sv_cols),(yyvsp[-2].sv_havings),(yyvsp[-1].sv_orderby),(yyvsp[0].sv_limit));
    }
#line 1787 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 28:
#line 180 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_fields) = std::vector<std::shared_ptr<Field>>{(yyvsp[0].sv_field)};
    }
#line 1795 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 29:
#line 184 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_fields).push_back((yyvsp[0].sv_field));
    }
#line 1803 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 30:
#line 191 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_strs) = std::vector<std::string>{(yyvsp[0].sv_str)};
    }
#line 1811 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 31:
#line 195 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_strs).push_back((yyvsp[0].sv_str));
    }
#line 1819 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 32:
#line 202 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_field) = std::make_shared<ColDef>((yyvsp[-1].sv_str), (yyvsp[0].sv_type_len));
    }
#line 1827 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 33:
#line 209 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_INT, sizeof(int));
    }
#line 1835 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 34:
#line 213 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_STRING, (yyvsp[-1].sv_int));
    }
#line 1843 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 35:
#line 217 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_type_len) = std::make_shared<TypeLen>(SV_TYPE_FLOAT, sizeof(float));
    }
#line 1851 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 36:
#line 224 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_vals) = std::vector<std::shared_ptr<Value>>{(yyvsp[0].sv_val)};
    }
#line 1859 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 37:
#line 228 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_vals).push_back((yyvsp[0].sv_val));
    }
#line 1867 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 38:
#line 235 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_val) = std::make_shared<IntLit>((yyvsp[0].sv_int));
    }
#line 1875 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 39:
#line 239 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_val) = std::make_shared<FloatLit>((yyvsp[0].sv_float));
    }
#line 1883 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 40:
#line 243 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_val) = std::make_shared<StringLit>((yyvsp[0].sv_str));
    }
#line 1891 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 41:
#line 247 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_val) = std::make_shared<BoolLit>((yyvsp[0].sv_bool));
    }
#line 1899 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 42:
#line 254 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_cond) = std::make_shared<BinaryExpr>((yyvsp[-2].sv_aggregate_col), (yyvsp[-1].sv_comp_op), (yyvsp[0].sv_expr));
    }
#line 1907 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 43:
#line 260 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
                      { /* ignore*/ }
#line 1913 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 44:
#line 262 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_conds) = (yyvsp[0].sv_conds);
    }
#line 1921 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 45:
#line 269 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_conds) = std::vector<std::shared_ptr<BinaryExpr>>{(yyvsp[0].sv_cond)};
    }
#line 1929 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 46:
#line 273 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_conds).push_back((yyvsp[0].sv_cond));
    }
#line 1937 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 47:
#line 280 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>((yyvsp[-2].sv_str), (yyvsp[0].sv_str));
    }
#line 1945 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 48:
#line 284 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_col) = std::make_shared<Col>("", (yyvsp[0].sv_str));
    }
#line 1953 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 49:
#line 291 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_aggregate_col) = std::make_shared<AggregateCol>((yyvsp[0].sv_col));
    }
#line 1961 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 50:
#line 295 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_aggregate_col) = std::make_shared<AggregateCol>((yyvsp[-1].sv_col), SUM_);
    }
#line 1969 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 51:
#line 299 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_aggregate_col) = std::make_shared<AggregateCol>((yyvsp[-1].sv_col), COUNT_col);
    }
#line 1977 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 52:
#line 303 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_aggregate_col) = std::make_shared<AggregateCol>((yyvsp[-1].sv_col), MAX_);
    }
#line 1985 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 53:
#line 307 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_aggregate_col) = std::make_shared<AggregateCol>((yyvsp[-1].sv_col), MIN_);
    }
#line 1993 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 54:
#line 311 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_aggregate_col) = std::make_shared<AggregateCol>((yyvsp[-1].sv_col), AVG_);
    }
#line 2001 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 55:
#line 315 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_aggregate_col) = std::make_shared<AggregateCol>(COUNT_ALL);
    }
#line 2009 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 56:
#line 322 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_cols) = std::vector<std::shared_ptr<Col>>{(yyvsp[0].sv_col)};
    }
#line 2017 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 57:
#line 326 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_cols).push_back((yyvsp[0].sv_col));
    }
#line 2025 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 58:
#line 333 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_EQ;
    }
#line 2033 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 59:
#line 337 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_LT;
    }
#line 2041 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 60:
#line 341 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_GT;
    }
#line 2049 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 61:
#line 345 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_NE;
    }
#line 2057 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 62:
#line 349 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_LE;
    }
#line 2065 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 63:
#line 353 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_comp_op) = SV_OP_GE;
    }
#line 2073 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 64:
#line 360 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_expr) = std::static_pointer_cast<Expr>((yyvsp[0].sv_val));
    }
#line 2081 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 65:
#line 364 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_expr) = std::static_pointer_cast<Expr>((yyvsp[0].sv_col));
    }
#line 2089 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 66:
#line 371 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_set_clauses) = std::vector<std::shared_ptr<SetClause>>{(yyvsp[0].sv_set_clause)};
    }
#line 2097 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 67:
#line 375 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_set_clauses).push_back((yyvsp[0].sv_set_clause));
    }
#line 2105 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 68:
#line 382 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_set_clause) = std::make_shared<SetClause>((yyvsp[-2].sv_str), (yyvsp[0].sv_val));
    }
#line 2113 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 69:
#line 386 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_set_clause) = std::make_shared<SetClause>((yyvsp[-3].sv_str), (yyvsp[-1].sv_str), (yyvsp[0].sv_val));
    }
#line 2121 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 70:
#line 390 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_set_clause) = std::make_shared<SetClause>((yyvsp[-4].sv_str), (yyvsp[-2].sv_str), SV_OP_ADD, (yyvsp[0].sv_val));
    }
#line 2129 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 71:
#line 394 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_set_clause) = std::make_shared<SetClause>((yyvsp[-4].sv_str), (yyvsp[-2].sv_str), SV_OP_SUB, (yyvsp[0].sv_val));
    }
#line 2137 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 72:
#line 398 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_set_clause) = std::make_shared<SetClause>((yyvsp[-4].sv_str), (yyvsp[-2].sv_str), SV_OP_MUL, (yyvsp[0].sv_val));
    }
#line 2145 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 73:
#line 402 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_set_clause) = std::make_shared<SetClause>((yyvsp[-4].sv_str), (yyvsp[-2].sv_str), SV_OP_DIV, (yyvsp[0].sv_val));
    }
#line 2153 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 74:
#line 407 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_set_clause) = std::make_shared<SetClause>((yyvsp[-4].sv_str), (yyvsp[0].sv_str), SV_OP_ADD, (yyvsp[-2].sv_val));
    }
#line 2161 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 75:
#line 411 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_set_clause) = std::make_shared<SetClause>((yyvsp[-4].sv_str), (yyvsp[0].sv_str), SV_OP_MUL, (yyvsp[-2].sv_val));
    }
#line 2169 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 76:
#line 418 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyvsp[-2].sv_aggregate_col)->set_name((yyvsp[0].sv_str));
        (yyval.sv_aggregate_col) = (yyvsp[-2].sv_aggregate_col);
    }
#line 2178 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 77:
#line 423 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_aggregate_col) = (yyvsp[0].sv_aggregate_col);
    }
#line 2186 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 78:
#line 427 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_aggregate_col) = std::make_shared<AggregateCol>(ALL);
    }
#line 2194 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 79:
#line 435 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_aggregate_cols) = std::vector<std::shared_ptr<AggregateCol>>{(yyvsp[0].sv_aggregate_col)};
    }
#line 2202 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 80:
#line 439 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_aggregate_cols).push_back((yyvsp[0].sv_aggregate_col));
    }
#line 2210 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 81:
#line 446 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_cols) = (yyvsp[0].sv_cols);
    }
#line 2218 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 82:
#line 449 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
                      { /* ignore*/ }
#line 2224 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 83:
#line 454 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_having) = std::make_shared<havingExpr>((yyvsp[-2].sv_aggregate_col), (yyvsp[-1].sv_comp_op), (yyvsp[0].sv_val));
    }
#line 2232 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 84:
#line 461 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_havings) = std::vector<std::shared_ptr<havingExpr>>{(yyvsp[0].sv_having)};
    }
#line 2240 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 85:
#line 466 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_havings).push_back((yyvsp[0].sv_having));
    }
#line 2248 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 86:
#line 473 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_havings) = (yyvsp[0].sv_havings);
    }
#line 2256 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 87:
#line 476 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
                      { /* ignore*/ }
#line 2262 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 88:
#line 481 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_strs) = std::vector<std::string>{(yyvsp[0].sv_str)};
    }
#line 2270 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 89:
#line 485 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_strs).push_back((yyvsp[0].sv_str));
    }
#line 2278 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 90:
#line 489 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_strs).push_back((yyvsp[0].sv_str));
    }
#line 2286 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 91:
#line 496 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    { 
        (yyval.sv_orderby) = (yyvsp[0].sv_orderby); 
    }
#line 2294 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 92:
#line 499 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
                      { /* ignore*/ }
#line 2300 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 93:
#line 504 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_orderby_col) = std::make_shared<OrderBy>((yyvsp[-1].sv_col), (yyvsp[0].sv_orderby_dir));
    }
#line 2308 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 94:
#line 512 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    { 
        (yyval.sv_orderby) = std::vector<std::shared_ptr<OrderBy>>{(yyvsp[0].sv_orderby_col)};
    }
#line 2316 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 95:
#line 516 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_orderby).push_back((yyvsp[0].sv_orderby_col));
    }
#line 2324 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 96:
#line 522 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
                 { (yyval.sv_orderby_dir) = OrderBy_ASC;     }
#line 2330 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 97:
#line 523 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
                 { (yyval.sv_orderby_dir) = OrderBy_DESC;    }
#line 2336 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 98:
#line 524 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
            { (yyval.sv_orderby_dir) = OrderBy_DEFAULT; }
#line 2342 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 99:
#line 529 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
    {
        (yyval.sv_limit) = std::make_shared<IntLit>((yyvsp[0].sv_int));
    }
#line 2350 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 100:
#line 532 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
                      { /* ignore*/ }
#line 2356 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 101:
#line 538 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
                    { (yyval.sv_setKnobType) = EnableNestLoop; }
#line 2362 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;

  case 102:
#line 539 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"
                         { (yyval.sv_setKnobType) = EnableSortMerge; }
#line 2368 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"
    break;


#line 2372 "/home/gabriel/db2025-jinluobo/src/parser/yacc.tab.cpp"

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
  YY_SYMBOL_PRINT ("-> $$ =", yyr1[yyn], &yyval, &yyloc);

  YYPOPSTACK (yylen);
  yylen = 0;
  YY_STACK_PRINT (yyss, yyssp);

  *++yyvsp = yyval;
  *++yylsp = yyloc;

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
  yytoken = yychar == YYEMPTY ? YYEMPTY : YYTRANSLATE (yychar);

  /* If not already recovering from an error, report this error.  */
  if (!yyerrstatus)
    {
      ++yynerrs;
#if ! YYERROR_VERBOSE
      yyerror (&yylloc, YY_("syntax error"));
#else
# define YYSYNTAX_ERROR yysyntax_error (&yymsg_alloc, &yymsg, \
                                        yyssp, yytoken)
      {
        char const *yymsgp = YY_("syntax error");
        int yysyntax_error_status;
        yysyntax_error_status = YYSYNTAX_ERROR;
        if (yysyntax_error_status == 0)
          yymsgp = yymsg;
        else if (yysyntax_error_status == 1)
          {
            if (yymsg != yymsgbuf)
              YYSTACK_FREE (yymsg);
            yymsg = YY_CAST (char *, YYSTACK_ALLOC (YY_CAST (YYSIZE_T, yymsg_alloc)));
            if (!yymsg)
              {
                yymsg = yymsgbuf;
                yymsg_alloc = sizeof yymsgbuf;
                yysyntax_error_status = 2;
              }
            else
              {
                yysyntax_error_status = YYSYNTAX_ERROR;
                yymsgp = yymsg;
              }
          }
        yyerror (&yylloc, yymsgp);
        if (yysyntax_error_status == 2)
          goto yyexhaustedlab;
      }
# undef YYSYNTAX_ERROR
#endif
    }

  yyerror_range[1] = yylloc;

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
                      yytoken, &yylval, &yylloc);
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

  for (;;)
    {
      yyn = yypact[yystate];
      if (!yypact_value_is_default (yyn))
        {
          yyn += YYTERROR;
          if (0 <= yyn && yyn <= YYLAST && yycheck[yyn] == YYTERROR)
            {
              yyn = yytable[yyn];
              if (0 < yyn)
                break;
            }
        }

      /* Pop the current state because it cannot handle the error token.  */
      if (yyssp == yyss)
        YYABORT;

      yyerror_range[1] = *yylsp;
      yydestruct ("Error: popping",
                  yystos[yystate], yyvsp, yylsp);
      YYPOPSTACK (1);
      yystate = *yyssp;
      YY_STACK_PRINT (yyss, yyssp);
    }

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END

  yyerror_range[2] = yylloc;
  /* Using YYLLOC is tempting, but would change the location of
     the lookahead.  YYLOC is available though.  */
  YYLLOC_DEFAULT (yyloc, yyerror_range, 2);
  *++yylsp = yyloc;

  /* Shift the error token.  */
  YY_SYMBOL_PRINT ("Shifting", yystos[yyn], yyvsp, yylsp);

  yystate = yyn;
  goto yynewstate;


/*-------------------------------------.
| yyacceptlab -- YYACCEPT comes here.  |
`-------------------------------------*/
yyacceptlab:
  yyresult = 0;
  goto yyreturn;


/*-----------------------------------.
| yyabortlab -- YYABORT comes here.  |
`-----------------------------------*/
yyabortlab:
  yyresult = 1;
  goto yyreturn;


#if !defined yyoverflow || YYERROR_VERBOSE
/*-------------------------------------------------.
| yyexhaustedlab -- memory exhaustion comes here.  |
`-------------------------------------------------*/
yyexhaustedlab:
  yyerror (&yylloc, YY_("memory exhausted"));
  yyresult = 2;
  /* Fall through.  */
#endif


/*-----------------------------------------------------.
| yyreturn -- parsing is finished, return the result.  |
`-----------------------------------------------------*/
yyreturn:
  if (yychar != YYEMPTY)
    {
      /* Make sure we have latest lookahead translation.  See comments at
         user semantic actions for why this is necessary.  */
      yytoken = YYTRANSLATE (yychar);
      yydestruct ("Cleanup: discarding lookahead",
                  yytoken, &yylval, &yylloc);
    }
  /* Do not reclaim the symbols of the rule whose action triggered
     this YYABORT or YYACCEPT.  */
  YYPOPSTACK (yylen);
  YY_STACK_PRINT (yyss, yyssp);
  while (yyssp != yyss)
    {
      yydestruct ("Cleanup: popping",
                  yystos[+*yyssp], yyvsp, yylsp);
      YYPOPSTACK (1);
    }
#ifndef yyoverflow
  if (yyss != yyssa)
    YYSTACK_FREE (yyss);
#endif
#if YYERROR_VERBOSE
  if (yymsg != yymsgbuf)
    YYSTACK_FREE (yymsg);
#endif
  return yyresult;
}
#line 545 "/home/gabriel/db2025-jinluobo/src/parser/yacc.y"

