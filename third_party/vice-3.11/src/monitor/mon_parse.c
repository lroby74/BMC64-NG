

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













#define YYBISON 30802


#define YYBISON_VERSION "3.8.2"


#define YYSKELETON_NAME "yacc.c"


#define YYPURE 0


#define YYPUSH 0


#define YYPULL 1





#line 1 "mon_parse.y"

/* -*- C -*-
 *
 * mon_parse.y - Parser for the VICE built-in monitor.
 *
 * Written by
 *  Daniel Sladic <sladic@eecg.toronto.edu>
 *  Andreas Boose <viceteam@t-online.de>
 *  Thomas Giesel <skoe@directbox.com>
 *
 * This file is part of VICE, the Versatile Commodore Emulator.
 * See README for copyright notice.
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA
 *  02111-1307  USA.
 *
 */

#include "vice.h"

#ifdef __GNUC__
#undef alloca
#define        alloca(n)       __builtin_alloca (n)
#else /* not __GNUC__ */
#ifdef HAVE_ALLOCA_H
#include <alloca.h>
#else  /* Not HAVE_ALLOCA_H  */
char *alloca();
#endif /* HAVE_ALLOCA_H.  */
#endif /* __GNUC__ */

#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "asm.h"
#include "console.h"
#include "drive.h"
#include "interrupt.h"
#include "lib.h"
#include "machine.h"
#include "mon_breakpoint.h"
#include "mon_command.h"
#include "mon_disassemble.h"
#include "mon_drive.h"
#include "mon_file.h"
#include "mon_input.h"
#include "mon_memmap.h"
#include "mon_memory.h"
#include "mon_register.h"
#include "mon_util.h"
#include "montypes.h"
#include "tapeport.h"
#include "resources.h"
#include "types.h"
#include "uimon.h"
#include "vsync.h"
#include "mon_profile.h"

#define join_ints(x,y) (LO16_TO_HI16(x)|y)
#define separate_int1(x) (HI16_TO_LO16(x))
#define separate_int2(x) (LO16(x))

static int yyerror(char *s);
static int temp;
static int resolve_datatype(unsigned guess_type, const char *num);
static int resolve_range(enum t_memspace memspace, MON_ADDR range[2],
                         const char *num);

/* Defined in the lexer */
extern int new_cmd, opt_asm;
extern int cur_len, last_len;

void free_buffer(void);
void make_buffer(char *str);
int yylex(void);

void set_yydebug(int val);

#define ERR_ILLEGAL_INPUT 1     /* Generic error as returned by yacc.  */
#define ERR_RANGE_BAD_START 2
#define ERR_RANGE_BAD_END 3
#define ERR_BAD_CMD 4
#define ERR_EXPECT_CHECKNUM 5
#define ERR_EXPECT_END_CMD 6
#define ERR_MISSING_CLOSE_PAREN 7
#define ERR_INCOMPLETE_COND_OP 8
#define ERR_EXPECT_FILENAME 9
#define ERR_ADDR_TOO_BIG 10
#define ERR_IMM_TOO_BIG 11
#define ERR_EXPECT_STRING 12
#define ERR_UNDEFINED_LABEL 13
#define ERR_EXPECT_DEVICE_NUM 14
#define ERR_EXPECT_ADDRESS 15
#define ERR_INVALID_REGISTER 16

#define BAD_ADDR (new_addr(e_invalid_space, 0))
#define CHECK_ADDR(x) ((x) == addr_mask(x))

/* set to YYDEBUG 1 to get parser debugging via "yydebug" command, requires to
   set_yydebug(1) in monitor.c:monitor_init */
#ifdef DEBUG
#define YYDEBUG 1
#else
#define YYDEBUG 0
#endif


#line 194 "mon_parse.c"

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

#include "mon_parse.h"

enum yysymbol_kind_t
{
  YYSYMBOL_YYEMPTY = -2,
  YYSYMBOL_YYEOF = 0,
  YYSYMBOL_YYerror = 1,
  YYSYMBOL_YYUNDEF = 2,
  YYSYMBOL_H_NUMBER = 3,
  YYSYMBOL_D_NUMBER = 4,
  YYSYMBOL_O_NUMBER = 5,
  YYSYMBOL_B_NUMBER = 6,
  YYSYMBOL_CONVERT_OP = 7,
  YYSYMBOL_B_DATA = 8,
  YYSYMBOL_H_RANGE_GUESS = 9,
  YYSYMBOL_D_NUMBER_GUESS = 10,
  YYSYMBOL_O_NUMBER_GUESS = 11,
  YYSYMBOL_B_NUMBER_GUESS = 12,
  YYSYMBOL_BAD_CMD = 13,
  YYSYMBOL_MEM_OP = 14,
  YYSYMBOL_IF = 15,
  YYSYMBOL_MEM_COMP = 16,
  YYSYMBOL_MEM_DISK8 = 17,
  YYSYMBOL_MEM_DISK9 = 18,
  YYSYMBOL_MEM_DISK10 = 19,
  YYSYMBOL_MEM_DISK11 = 20,
  YYSYMBOL_EQUALS = 21,
  YYSYMBOL_TRAIL = 22,
  YYSYMBOL_CMD_SEP = 23,
  YYSYMBOL_LABEL_ASGN_COMMENT = 24,
  YYSYMBOL_CMD_LOG = 25,
  YYSYMBOL_CMD_LOGNAME = 26,
  YYSYMBOL_CMD_SIDEFX = 27,
  YYSYMBOL_CMD_DUMMY = 28,
  YYSYMBOL_CMD_RETURN = 29,
  YYSYMBOL_CMD_BLOCK_READ = 30,
  YYSYMBOL_CMD_BLOCK_WRITE = 31,
  YYSYMBOL_CMD_UP = 32,
  YYSYMBOL_CMD_DOWN = 33,
  YYSYMBOL_CMD_LOAD = 34,
  YYSYMBOL_CMD_BASICLOAD = 35,
  YYSYMBOL_CMD_SAVE = 36,
  YYSYMBOL_CMD_VERIFY = 37,
  YYSYMBOL_CMD_BVERIFY = 38,
  YYSYMBOL_CMD_IGNORE = 39,
  YYSYMBOL_CMD_HUNT = 40,
  YYSYMBOL_CMD_FILL = 41,
  YYSYMBOL_CMD_MOVE = 42,
  YYSYMBOL_CMD_GOTO = 43,
  YYSYMBOL_CMD_REGISTERS = 44,
  YYSYMBOL_CMD_READSPACE = 45,
  YYSYMBOL_CMD_WRITESPACE = 46,
  YYSYMBOL_CMD_RADIX = 47,
  YYSYMBOL_CMD_MEM_DISPLAY = 48,
  YYSYMBOL_CMD_BREAK = 49,
  YYSYMBOL_CMD_TRACE = 50,
  YYSYMBOL_CMD_IO = 51,
  YYSYMBOL_CMD_BRMON = 52,
  YYSYMBOL_CMD_COMPARE = 53,
  YYSYMBOL_CMD_DUMP = 54,
  YYSYMBOL_CMD_UNDUMP = 55,
  YYSYMBOL_CMD_EXIT = 56,
  YYSYMBOL_CMD_DELETE = 57,
  YYSYMBOL_CMD_CONDITION = 58,
  YYSYMBOL_CMD_COMMAND = 59,
  YYSYMBOL_CMD_ASSEMBLE = 60,
  YYSYMBOL_CMD_DISASSEMBLE = 61,
  YYSYMBOL_CMD_NEXT = 62,
  YYSYMBOL_CMD_STEP = 63,
  YYSYMBOL_CMD_PRINT = 64,
  YYSYMBOL_CMD_DEVICE = 65,
  YYSYMBOL_CMD_HELP = 66,
  YYSYMBOL_CMD_WATCH = 67,
  YYSYMBOL_CMD_DISK = 68,
  YYSYMBOL_CMD_QUIT = 69,
  YYSYMBOL_CMD_CHDIR = 70,
  YYSYMBOL_CMD_BANK = 71,
  YYSYMBOL_CMD_LOAD_LABELS = 72,
  YYSYMBOL_CMD_SAVE_LABELS = 73,
  YYSYMBOL_CMD_ADD_LABEL = 74,
  YYSYMBOL_CMD_DEL_LABEL = 75,
  YYSYMBOL_CMD_SHOW_LABELS = 76,
  YYSYMBOL_CMD_CLEAR_LABELS = 77,
  YYSYMBOL_CMD_RECORD = 78,
  YYSYMBOL_CMD_MON_STOP = 79,
  YYSYMBOL_CMD_PLAYBACK = 80,
  YYSYMBOL_CMD_CHAR_DISPLAY = 81,
  YYSYMBOL_CMD_SPRITE_DISPLAY = 82,
  YYSYMBOL_CMD_TEXT_DISPLAY = 83,
  YYSYMBOL_CMD_SCREENCODE_DISPLAY = 84,
  YYSYMBOL_CMD_ENTER_DATA = 85,
  YYSYMBOL_CMD_ENTER_BIN_DATA = 86,
  YYSYMBOL_CMD_KEYBUF = 87,
  YYSYMBOL_CMD_BLOAD = 88,
  YYSYMBOL_CMD_BSAVE = 89,
  YYSYMBOL_CMD_SCREEN = 90,
  YYSYMBOL_CMD_UNTIL = 91,
  YYSYMBOL_CMD_CPU = 92,
  YYSYMBOL_CMD_YYDEBUG = 93,
  YYSYMBOL_CMD_BACKTRACE = 94,
  YYSYMBOL_CMD_SCREENSHOT = 95,
  YYSYMBOL_CMD_PWD = 96,
  YYSYMBOL_CMD_DIR = 97,
  YYSYMBOL_CMD_MKDIR = 98,
  YYSYMBOL_CMD_RMDIR = 99,
  YYSYMBOL_CMD_RESOURCE_GET = 100,
  YYSYMBOL_CMD_RESOURCE_SET = 101,
  YYSYMBOL_CMD_LOAD_RESOURCES = 102,
  YYSYMBOL_CMD_SAVE_RESOURCES = 103,
  YYSYMBOL_CMD_ATTACH = 104,
  YYSYMBOL_CMD_DETACH = 105,
  YYSYMBOL_CMD_MON_RESET = 106,
  YYSYMBOL_CMD_TAPECTRL = 107,
  YYSYMBOL_CMD_TAPEOFFS = 108,
  YYSYMBOL_CMD_CARTFREEZE = 109,
  YYSYMBOL_CMD_UPDB = 110,
  YYSYMBOL_CMD_JPDB = 111,
  YYSYMBOL_CMD_CPUHISTORY = 112,
  YYSYMBOL_CMD_MEMMAPZAP = 113,
  YYSYMBOL_CMD_MEMMAPSHOW = 114,
  YYSYMBOL_CMD_MEMMAPSAVE = 115,
  YYSYMBOL_CMD_COMMENT = 116,
  YYSYMBOL_CMD_LIST = 117,
  YYSYMBOL_CMD_STOPWATCH = 118,
  YYSYMBOL_RESET = 119,
  YYSYMBOL_CMD_KEYMATRIX = 120,
  YYSYMBOL_CMD_JOYSTICK = 121,
  YYSYMBOL_KEY_RESTORE = 122,
  YYSYMBOL_CMD_EXPORT = 123,
  YYSYMBOL_CMD_AUTOSTART = 124,
  YYSYMBOL_CMD_AUTOLOAD = 125,
  YYSYMBOL_CMD_MAINCPU_TRACE = 126,
  YYSYMBOL_CMD_WARP = 127,
  YYSYMBOL_CMD_PROFILE = 128,
  YYSYMBOL_FLAT = 129,
  YYSYMBOL_GRAPH = 130,
  YYSYMBOL_FUNC = 131,
  YYSYMBOL_DEPTH = 132,
  YYSYMBOL_DISASS = 133,
  YYSYMBOL_PROFILE_CONTEXT = 134,
  YYSYMBOL_CLEAR = 135,
  YYSYMBOL_CMD_LABEL_ASGN = 136,
  YYSYMBOL_L_PAREN = 137,
  YYSYMBOL_R_PAREN = 138,
  YYSYMBOL_ARG_IMMEDIATE = 139,
  YYSYMBOL_REG_A = 140,
  YYSYMBOL_REG_X = 141,
  YYSYMBOL_REG_Y = 142,
  YYSYMBOL_COMMA = 143,
  YYSYMBOL_INST_SEP = 144,
  YYSYMBOL_L_BRACKET = 145,
  YYSYMBOL_R_BRACKET = 146,
  YYSYMBOL_LESS_THAN = 147,
  YYSYMBOL_REG_U = 148,
  YYSYMBOL_REG_S = 149,
  YYSYMBOL_REG_PC = 150,
  YYSYMBOL_REG_PCR = 151,
  YYSYMBOL_REG_B = 152,
  YYSYMBOL_REG_C = 153,
  YYSYMBOL_REG_D = 154,
  YYSYMBOL_REG_E = 155,
  YYSYMBOL_REG_H = 156,
  YYSYMBOL_REG_L = 157,
  YYSYMBOL_REG_AF = 158,
  YYSYMBOL_REG_BC = 159,
  YYSYMBOL_REG_DE = 160,
  YYSYMBOL_REG_HL = 161,
  YYSYMBOL_REG_IX = 162,
  YYSYMBOL_REG_IY = 163,
  YYSYMBOL_REG_SP = 164,
  YYSYMBOL_REG_IXH = 165,
  YYSYMBOL_REG_IXL = 166,
  YYSYMBOL_REG_IYH = 167,
  YYSYMBOL_REG_IYL = 168,
  YYSYMBOL_PLUS = 169,
  YYSYMBOL_MINUS = 170,
  YYSYMBOL_STRING = 171,
  YYSYMBOL_FILENAME = 172,
  YYSYMBOL_R_O_L = 173,
  YYSYMBOL_R_O_L_Q = 174,
  YYSYMBOL_OPCODE = 175,
  YYSYMBOL_LABEL = 176,
  YYSYMBOL_BANKNAME = 177,
  YYSYMBOL_CPUTYPE = 178,
  YYSYMBOL_MON_REGISTER = 179,
  YYSYMBOL_COND_OP = 180,
  YYSYMBOL_RADIX_TYPE = 181,
  YYSYMBOL_INPUT_SPEC = 182,
  YYSYMBOL_CMD_CHECKPT_ON = 183,
  YYSYMBOL_CMD_CHECKPT_OFF = 184,
  YYSYMBOL_TOGGLE = 185,
  YYSYMBOL_MASK = 186,
  YYSYMBOL_187_ = 187,
  YYSYMBOL_188_ = 188,
  YYSYMBOL_189_ = 189,
  YYSYMBOL_190_ = 190,
  YYSYMBOL_191_ = 191,
  YYSYMBOL_192_ = 192,
  YYSYMBOL_193_ = 193,
  YYSYMBOL_194_ = 194,
  YYSYMBOL_YYACCEPT = 195,
  YYSYMBOL_top_level = 196,
  YYSYMBOL_command_list = 197,
  YYSYMBOL_end_cmd = 198,
  YYSYMBOL_command = 199,
  YYSYMBOL_machine_state_rules = 200,
  YYSYMBOL_register_mod = 201,
  YYSYMBOL_symbol_table_rules = 202,
  YYSYMBOL_asm_rules = 203,
  YYSYMBOL_204_1 = 204,
  YYSYMBOL_memory_rules = 205,
  YYSYMBOL_checkpoint_rules = 206,
  YYSYMBOL_checkpoint_control_rules = 207,
  YYSYMBOL_monitor_state_rules = 208,
  YYSYMBOL_monitor_misc_rules = 209,
  YYSYMBOL_disk_rules = 210,
  YYSYMBOL_cmd_file_rules = 211,
  YYSYMBOL_data_entry_rules = 212,
  YYSYMBOL_monitor_debug_rules = 213,
  YYSYMBOL_rest_of_line = 214,
  YYSYMBOL_opt_rest_of_line = 215,
  YYSYMBOL_rest_of_line_or_quoted = 216,
  YYSYMBOL_filename = 217,
  YYSYMBOL_device_num = 218,
  YYSYMBOL_mem_op = 219,
  YYSYMBOL_opt_mem_op = 220,
  YYSYMBOL_register = 221,
  YYSYMBOL_reg_list = 222,
  YYSYMBOL_reg_asgn = 223,
  YYSYMBOL_checkpt_num = 224,
  YYSYMBOL_opt_context_num = 225,
  YYSYMBOL_address_opt_range = 226,
  YYSYMBOL_address_range = 227,
  YYSYMBOL_opt_address = 228,
  YYSYMBOL_address = 229,
  YYSYMBOL_opt_sep = 230,
  YYSYMBOL_memspace = 231,
  YYSYMBOL_memloc = 232,
  YYSYMBOL_memaddr = 233,
  YYSYMBOL_expression = 234,
  YYSYMBOL_opt_if_cond_expr = 235,
  YYSYMBOL_cond_expr = 236,
  YYSYMBOL_cond_operand = 237,
  YYSYMBOL_data_list = 238,
  YYSYMBOL_data_element = 239,
  YYSYMBOL_hunt_list = 240,
  YYSYMBOL_hunt_element = 241,
  YYSYMBOL_value = 242,
  YYSYMBOL_d_number = 243,
  YYSYMBOL_opt_d_number = 244,
  YYSYMBOL_guess_default = 245,
  YYSYMBOL_number = 246,
  YYSYMBOL_assembly_instr_list = 247,
  YYSYMBOL_assembly_instruction = 248,
  YYSYMBOL_post_assemble = 249,
  YYSYMBOL_asm_operand_mode = 250,
  YYSYMBOL_index_reg = 251,
  YYSYMBOL_index_ureg = 252
};
typedef enum yysymbol_kind_t yysymbol_kind_t;




#ifdef short
# undef short
#endif





#ifndef __PTRDIFF_MAX__
# include <limits.h>
# if defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stdint.h>
#  define YY_STDINT_H
# endif
#endif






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
#   include <stddef.h>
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
#  include <stddef.h>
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



typedef yytype_int16 yy_state_t;


typedef int yy_state_fast_t;

#ifndef YY_
# if defined YYENABLE_NLS && YYENABLE_NLS
#  if ENABLE_NLS
#   include <libintl.h>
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


#if ! defined lint || defined __GNUC__
# define YY_USE(E) ((void) (E))
#else
# define YY_USE(E)
#endif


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
# define YY_INITIAL_VALUE(Value)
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

#if !defined yyoverflow



# ifdef YYSTACK_USE_ALLOCA
#  if YYSTACK_USE_ALLOCA
#   ifdef __GNUC__
#    define YYSTACK_ALLOC __builtin_alloca
#   elif defined __BUILTIN_VA_ARG_INCR
#    include <alloca.h>
#   elif defined _AIX
#    define YYSTACK_ALLOC __alloca
#   elif defined _MSC_VER
#    include <malloc.h>
#    define alloca _alloca
#   else
#    define YYSTACK_ALLOC alloca
#    if ! defined _ALLOCA_H && ! defined EXIT_SUCCESS
#     include <stdlib.h>

#     ifndef EXIT_SUCCESS
#      define EXIT_SUCCESS 0
#     endif
#    endif
#   endif
#  endif
# endif

# ifdef YYSTACK_ALLOC

#  define YYSTACK_FREE(Ptr) do {  ; } while (0)
#  ifndef YYSTACK_ALLOC_MAXIMUM




#   define YYSTACK_ALLOC_MAXIMUM 4032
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
#   include <stdlib.h>
#   ifndef EXIT_SUCCESS
#    define EXIT_SUCCESS 0
#   endif
#  endif
#  ifndef YYMALLOC
#   define YYMALLOC malloc
#   if ! defined malloc && ! defined EXIT_SUCCESS
void *malloc (YYSIZE_T);
#   endif
#  endif
#  ifndef YYFREE
#   define YYFREE free
#   if ! defined free && ! defined EXIT_SUCCESS
void free (void *);
#   endif
#  endif
# endif
#endif

#if (! defined yyoverflow \
     && (! defined __cplusplus \
         || (defined YYSTYPE_IS_TRIVIAL && YYSTYPE_IS_TRIVIAL)))


union yyalloc
{
  yy_state_t yyss_alloc;
  YYSTYPE yyvs_alloc;
};


# define YYSTACK_GAP_MAXIMUM (YYSIZEOF (union yyalloc) - 1)



# define YYSTACK_BYTES(N) \
     ((N) * (YYSIZEOF (yy_state_t) + YYSIZEOF (YYSTYPE)) \
      + YYSTACK_GAP_MAXIMUM)

# define YYCOPY_NEEDED 1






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
#endif


#define YYFINAL  361

#define YYLAST   2049


#define YYNTOKENS  195

#define YYNNTS  58

#define YYNRULES  372

#define YYNSTATES  764


#define YYMAXUTOK   441




#define YYTRANSLATE(YYX)                                \
  (0 <= (YYX) && (YYX) <= YYMAXUTOK                     \
   ? YY_CAST (yysymbol_kind_t, yytranslate[YYX])        \
   : YYSYMBOL_YYUNDEF)



static const yytype_uint8 yytranslate[] =
{
       0,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
     191,   192,   189,   187,     2,   188,     2,   190,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   194,     2,
       2,     2,     2,     2,   193,     2,     2,     2,     2,     2,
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
      45,    46,    47,    48,    49,    50,    51,    52,    53,    54,
      55,    56,    57,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      75,    76,    77,    78,    79,    80,    81,    82,    83,    84,
      85,    86,    87,    88,    89,    90,    91,    92,    93,    94,
      95,    96,    97,    98,    99,   100,   101,   102,   103,   104,
     105,   106,   107,   108,   109,   110,   111,   112,   113,   114,
     115,   116,   117,   118,   119,   120,   121,   122,   123,   124,
     125,   126,   127,   128,   129,   130,   131,   132,   133,   134,
     135,   136,   137,   138,   139,   140,   141,   142,   143,   144,
     145,   146,   147,   148,   149,   150,   151,   152,   153,   154,
     155,   156,   157,   158,   159,   160,   161,   162,   163,   164,
     165,   166,   167,   168,   169,   170,   171,   172,   173,   174,
     175,   176,   177,   178,   179,   180,   181,   182,   183,   184,
     185,   186
};

#if YYDEBUG

static const yytype_int16 yyrline[] =
{
       0,   191,   191,   192,   193,   196,   197,   200,   201,   202,
     205,   206,   207,   208,   209,   210,   211,   212,   213,   214,
     215,   216,   217,   220,   222,   224,   226,   228,   230,   232,
     234,   236,   238,   240,   242,   244,   246,   248,   250,   252,
     254,   256,   258,   260,   262,   264,   266,   268,   270,   272,
     274,   276,   278,   280,   282,   284,   286,   288,   290,   295,
     299,   302,   304,   306,   309,   314,   319,   321,   323,   325,
     327,   329,   331,   333,   335,   337,   341,   348,   347,   350,
     352,   354,   358,   360,   362,   364,   366,   368,   370,   372,
     374,   376,   378,   380,   382,   384,   386,   388,   390,   392,
     394,   396,   400,   409,   412,   416,   419,   428,   431,   440,
     445,   447,   449,   451,   453,   455,   457,   459,   461,   463,
     465,   469,   471,   476,   483,   491,   498,   510,   514,   516,
     534,   536,   538,   540,   542,   544,   546,   550,   552,   554,
     556,   558,   560,   562,   564,   566,   568,   570,   572,   574,
     576,   578,   580,   582,   584,   586,   588,   590,   592,   594,
     596,   598,   600,   602,   604,   606,   608,   610,   612,   614,
     616,   618,   620,   622,   624,   626,   628,   630,   632,   634,
     636,   638,   640,   642,   644,   646,   648,   650,   652,   656,
     658,   660,   662,   664,   666,   668,   670,   672,   674,   676,
     678,   680,   682,   684,   686,   688,   690,   692,   694,   696,
     698,   702,   704,   706,   710,   712,   716,   724,   727,   728,
     731,   734,   735,   738,   739,   742,   743,   746,   747,   750,
     756,   764,   765,   768,   772,   773,   776,   777,   780,   781,
     784,   785,   787,   791,   792,   795,   800,   805,   815,   816,
     819,   820,   821,   822,   823,   826,   828,   853,   854,   855,
     856,   857,   858,   859,   862,   863,   865,   870,   872,   874,
     876,   880,   886,   893,   906,   920,   921,   924,   925,   928,
     929,   932,   933,   934,   937,   938,   941,   942,   943,   944,
     947,   948,   951,   952,   953,   956,   957,   958,   959,   960,
     963,   964,   965,   968,   978,   979,   982,   989,  1000,  1011,
    1019,  1038,  1044,  1052,  1060,  1062,  1064,  1065,  1066,  1067,
    1068,  1069,  1070,  1072,  1074,  1076,  1078,  1079,  1080,  1081,
    1082,  1083,  1084,  1085,  1086,  1087,  1088,  1089,  1090,  1091,
    1092,  1093,  1094,  1095,  1096,  1098,  1099,  1114,  1118,  1122,
    1126,  1130,  1134,  1138,  1142,  1146,  1158,  1173,  1177,  1181,
    1185,  1189,  1193,  1197,  1201,  1205,  1217,  1222,  1230,  1231,
    1232,  1233,  1237
};
#endif


#define YY_ACCESSING_SYMBOL(State) YY_CAST (yysymbol_kind_t, yystos[State])

#if YYDEBUG || 0


static const char *yysymbol_name (yysymbol_kind_t yysymbol) YY_ATTRIBUTE_UNUSED;



static const char *const yytname[] =
{
  "\"end of file\"", "error", "\"invalid token\"", "H_NUMBER", "D_NUMBER",
  "O_NUMBER", "B_NUMBER", "CONVERT_OP", "B_DATA", "H_RANGE_GUESS",
  "D_NUMBER_GUESS", "O_NUMBER_GUESS", "B_NUMBER_GUESS", "BAD_CMD",
  "MEM_OP", "IF", "MEM_COMP", "MEM_DISK8", "MEM_DISK9", "MEM_DISK10",
  "MEM_DISK11", "EQUALS", "TRAIL", "CMD_SEP", "LABEL_ASGN_COMMENT",
  "CMD_LOG", "CMD_LOGNAME", "CMD_SIDEFX", "CMD_DUMMY", "CMD_RETURN",
  "CMD_BLOCK_READ", "CMD_BLOCK_WRITE", "CMD_UP", "CMD_DOWN", "CMD_LOAD",
  "CMD_BASICLOAD", "CMD_SAVE", "CMD_VERIFY", "CMD_BVERIFY", "CMD_IGNORE",
  "CMD_HUNT", "CMD_FILL", "CMD_MOVE", "CMD_GOTO", "CMD_REGISTERS",
  "CMD_READSPACE", "CMD_WRITESPACE", "CMD_RADIX", "CMD_MEM_DISPLAY",
  "CMD_BREAK", "CMD_TRACE", "CMD_IO", "CMD_BRMON", "CMD_COMPARE",
  "CMD_DUMP", "CMD_UNDUMP", "CMD_EXIT", "CMD_DELETE", "CMD_CONDITION",
  "CMD_COMMAND", "CMD_ASSEMBLE", "CMD_DISASSEMBLE", "CMD_NEXT", "CMD_STEP",
  "CMD_PRINT", "CMD_DEVICE", "CMD_HELP", "CMD_WATCH", "CMD_DISK",
  "CMD_QUIT", "CMD_CHDIR", "CMD_BANK", "CMD_LOAD_LABELS",
  "CMD_SAVE_LABELS", "CMD_ADD_LABEL", "CMD_DEL_LABEL", "CMD_SHOW_LABELS",
  "CMD_CLEAR_LABELS", "CMD_RECORD", "CMD_MON_STOP", "CMD_PLAYBACK",
  "CMD_CHAR_DISPLAY", "CMD_SPRITE_DISPLAY", "CMD_TEXT_DISPLAY",
  "CMD_SCREENCODE_DISPLAY", "CMD_ENTER_DATA", "CMD_ENTER_BIN_DATA",
  "CMD_KEYBUF", "CMD_BLOAD", "CMD_BSAVE", "CMD_SCREEN", "CMD_UNTIL",
  "CMD_CPU", "CMD_YYDEBUG", "CMD_BACKTRACE", "CMD_SCREENSHOT", "CMD_PWD",
  "CMD_DIR", "CMD_MKDIR", "CMD_RMDIR", "CMD_RESOURCE_GET",
  "CMD_RESOURCE_SET", "CMD_LOAD_RESOURCES", "CMD_SAVE_RESOURCES",
  "CMD_ATTACH", "CMD_DETACH", "CMD_MON_RESET", "CMD_TAPECTRL",
  "CMD_TAPEOFFS", "CMD_CARTFREEZE", "CMD_UPDB", "CMD_JPDB",
  "CMD_CPUHISTORY", "CMD_MEMMAPZAP", "CMD_MEMMAPSHOW", "CMD_MEMMAPSAVE",
  "CMD_COMMENT", "CMD_LIST", "CMD_STOPWATCH", "RESET", "CMD_KEYMATRIX",
  "CMD_JOYSTICK", "KEY_RESTORE", "CMD_EXPORT", "CMD_AUTOSTART",
  "CMD_AUTOLOAD", "CMD_MAINCPU_TRACE", "CMD_WARP", "CMD_PROFILE", "FLAT",
  "GRAPH", "FUNC", "DEPTH", "DISASS", "PROFILE_CONTEXT", "CLEAR",
  "CMD_LABEL_ASGN", "L_PAREN", "R_PAREN", "ARG_IMMEDIATE", "REG_A",
  "REG_X", "REG_Y", "COMMA", "INST_SEP", "L_BRACKET", "R_BRACKET",
  "LESS_THAN", "REG_U", "REG_S", "REG_PC", "REG_PCR", "REG_B", "REG_C",
  "REG_D", "REG_E", "REG_H", "REG_L", "REG_AF", "REG_BC", "REG_DE",
  "REG_HL", "REG_IX", "REG_IY", "REG_SP", "REG_IXH", "REG_IXL", "REG_IYH",
  "REG_IYL", "PLUS", "MINUS", "STRING", "FILENAME", "R_O_L", "R_O_L_Q",
  "OPCODE", "LABEL", "BANKNAME", "CPUTYPE", "MON_REGISTER", "COND_OP",
  "RADIX_TYPE", "INPUT_SPEC", "CMD_CHECKPT_ON", "CMD_CHECKPT_OFF",
  "TOGGLE", "MASK", "'+'", "'-'", "'*'", "'/'", "'('", "')'", "'@'", "':'",
  "$accept", "top_level", "command_list", "end_cmd", "command",
  "machine_state_rules", "register_mod", "symbol_table_rules", "asm_rules",
  "$@1", "memory_rules", "checkpoint_rules", "checkpoint_control_rules",
  "monitor_state_rules", "monitor_misc_rules", "disk_rules",
  "cmd_file_rules", "data_entry_rules", "monitor_debug_rules",
  "rest_of_line", "opt_rest_of_line", "rest_of_line_or_quoted", "filename",
  "device_num", "mem_op", "opt_mem_op", "register", "reg_list", "reg_asgn",
  "checkpt_num", "opt_context_num", "address_opt_range", "address_range",
  "opt_address", "address", "opt_sep", "memspace", "memloc", "memaddr",
  "expression", "opt_if_cond_expr", "cond_expr", "cond_operand",
  "data_list", "data_element", "hunt_list", "hunt_element", "value",
  "d_number", "opt_d_number", "guess_default", "number",
  "assembly_instr_list", "assembly_instruction", "post_assemble",
  "asm_operand_mode", "index_reg", "index_ureg", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-404)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-250)

#define yytable_value_is_error(Yyn) \
  0



static const yytype_int16 yypact[] =
{
    1417,  1121,  -404,  -404,    22,     8,    96,   168,   427,  1121,
    1121,   155,   155,     8,     8,     8,     8,     8,   757,  1819,
    1819,  1819,  1546,   811,     2,  1193,  1372,  1372,  1546,  1819,
       8,     8,   427,   999,   757,   757,  1855,  1409,   155,   155,
    1121,  1155,   385,  1372,  -161,   427,  -140,   490,   482,   482,
    1855,   572,  1155,  1155,     8,   427,     8,  1409,  1409,  1409,
    1409,  1855,   427,  -161,     8,     8,  1546,  1409,   362,   427,
     427,     8,   427,  -133,  -140,  -140,   -97,   -78,     8,     8,
       8,  1121,   155,   -11,   155,   427,  1249,  1342,  1319,   427,
     155,     8,  -133,  1339,   411,  1894,  1571,   427,     8,     8,
     262,   309,   286,   118,  1881,   999,   999,   149,  1577,  -404,
    -404,  -404,  -404,  -404,  -404,  -404,  -404,  -404,  -404,  -404,
    -404,  -404,  -404,   128,  -404,  -404,  -404,  -404,  -404,  -404,
    -404,  -404,  -404,  -404,  -404,  -404,  -404,  1121,  -404,   -28,
     105,  -404,  -404,  -404,  -404,  -404,  -404,   427,  -404,  -404,
    -404,   427,   427,  -404,   427,  -404,  -404,   614,   614,  -404,
    -404,  1121,  -404,  1121,   920,   920,   953,   920,   920,  -404,
    -404,  -404,  -404,  -404,   155,  -404,  -404,  -404,   -11,   -11,
     -11,  -404,  -404,  -404,   -11,   -11,  -404,   427,   -11,  -404,
     143,   523,  -404,     7,   427,  -404,   -11,  -404,   427,  -404,
     417,  -404,  -404,   162,  1819,  -404,  1819,  -404,   427,   -11,
     427,   427,  -404,   584,  -404,   427,   142,    54,   130,  -404,
     427,  -404,  1121,  -404,  1121,   105,  -404,   427,  -404,  -404,
     427,  -404,  1819,   427,  -404,  -404,   427,   427,  -404,   318,
     427,   -11,   427,   -11,   -11,   427,   -11,  -404,   427,  -404,
     427,   427,  -404,   427,  -404,   427,  -404,   427,  -404,   427,
    -404,   427,   678,  -404,   427,   920,   920,  -404,   427,  -404,
     427,   427,  -404,  -404,  -404,   155,  -404,  -404,   427,   427,
     427,   427,    11,   427,   427,  1121,   105,  -404,  1121,  1121,
    -404,  1121,  -404,  -404,   427,  1249,  -404,  1903,  -404,  -404,
    1121,   -11,   427,   673,  -404,   427,  -404,   427,  -404,   132,
     427,  -404,  1342,   427,  -404,  1342,  -404,  1220,  1220,   427,
    -404,   427,  -404,   377,   377,  1855,  1855,   377,  1855,   427,
    -404,  1855,   868,  1342,    41,   234,   934,  1342,    75,  -404,
      77,  -404,  -404,  -404,  -404,  -404,  -404,  -404,  -404,  -404,
    -404,  -404,  -404,  -404,  -404,    79,  -404,  -404,   427,  -404,
     427,  -404,  -404,  -404,     6,  -404,  1121,  1121,  1121,  1121,
    -404,  -404,  -404,  -404,  -404,   237,   893,   105,   105,  -404,
     582,   582,  1714,  1734,   582,  1781,  -404,  1121,   333,  1855,
    1921,   678,  1855,  -404,  1342,  1342,   461,  -404,  -404,  -404,
    1819,  -404,  -404,   208,   208,  -404,  1855,  -404,  -404,  -404,
    1043,   427,    55,  -404,    53,  -404,   105,   105,  -404,  -404,
    -404,   208,  -404,  -404,  -404,  -404,    58,  -404,     8,  -404,
       8,    56,  -404,    61,  -404,  -404,  -404,  -404,  -404,  -404,
    -404,  -404,  -404,   841,  -404,  -404,  -404,  1801,  1761,  -404,
    -404,  -404,  -404,  1121,  -404,  -404,  -404,  -404,   427,  -404,
    -404,   105,  -404,   105,   105,   105,  -404,  -404,   427,  1262,
    1262,  1100,  1121,  -404,  -404,  -404,   427,  -404,   427,  -404,
     391,  -404,  1249,  -404,  1342,  -404,  1342,  -404,  -404,  -404,
     427,   445,  -404,   427,   427,   427,   427,  -404,   742,   102,
     108,   114,   116,   133,   141,  -100,  -404,   408,  -404,  -404,
    -404,  -404,   281,    74,  -404,   113,   467,   125,   127,    65,
    -404,   408,   408,  1156,  -404,  -404,  -404,  -404,   -77,   -77,
    -404,  -404,   427,  1855,   427,  -404,  -404,   427,   427,  -404,
     427,   427,  -404,   427,   105,  -404,  -404,   356,  -404,  -404,
    -404,  -404,  -404,   841,   427,  -404,  -404,   427,  1043,   427,
     427,   427,  1043,   109,  -404,    49,  -404,  -404,  -404,   427,
     138,   146,   427,  -404,  -404,   427,   427,   427,   427,   427,
     427,  -404,   678,  -404,   427,  -404,   427,   105,  -404,  -404,
    -404,  -404,  -404,  -404,  -404,  1048,  -404,  1048,  -404,   427,
     105,  -404,  -404,   427,  -404,   427,  -404,   427,   427,   427,
    -404,   377,  -404,  -404,  -404,  -404,  -404,   427,  -404,  -404,
    -404,  -404,  -404,  -404,  -404,   148,    21,  -404,   408,  -404,
     131,   408,   480,   -71,   408,   408,   766,   159,  -404,  -404,
    -404,  -404,  -404,  -404,  -404,  -404,  -404,  -404,  -404,  -404,
    -404,  -404,  -404,  -404,  -404,  -404,  -404,  -404,  -404,  -404,
     126,  -404,  -404,  -404,     9,   120,   104,  -404,  -404,    53,
      53,  -404,  -404,  -404,  -404,  -404,  -404,  -404,  -404,  -404,
    -404,  -404,  1262,  1262,  -404,  -404,  -404,  -404,  -404,  -404,
    -404,   427,  -404,   579,   178,   180,  -404,  -404,   174,   408,
     181,  -404,   -29,   187,   189,   196,   203,   182,  -404,  -404,
    1837,  -404,  -404,  -404,  -404,  -404,  1048,  -404,  1048,  -404,
    -404,  -404,  -404,  -404,  -404,  -404,   207,  -404,   209,  -404,
    -404,   210,  -404,  -404,  -404,  -404,  -404,  1043,  -404,  1262,
    1262,   216,  -404,  -404,  -110,  -404,  1048,  -404,  1048,  -404,
    -404,  1262,  1262,  -404,  1048,  -404,  1048,   427,  1262,  -404,
    -404,  1048,   427,  -404
};




static const yytype_int16 yydefact[] =
{
       0,     0,    22,     4,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   219,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   249,     0,     0,     0,     0,     0,     0,
       0,     0,   219,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   326,     0,     0,     0,     2,     5,
      10,    60,    11,    13,    12,    14,    15,    16,    17,    18,
      19,    20,    21,     0,   295,   297,   298,   296,   293,   294,
     292,   250,   251,   252,   253,   254,   229,     0,   285,     0,
       0,   263,   299,   284,     9,     8,     7,     0,   126,   222,
     221,     0,     0,   122,     0,   124,    45,     0,     0,   248,
      52,     0,    54,     0,     0,     0,     0,     0,     0,   235,
     286,   288,   289,   287,     0,   234,   241,   247,   249,   249,
     249,   245,   255,   256,   249,   249,    28,     0,   249,    61,
       0,     0,   232,     0,     0,   129,   249,    88,     0,   238,
     249,   226,   103,   227,     0,   109,     0,    29,     0,   249,
       0,     0,   134,     9,   117,     0,     0,     0,     0,    81,
       0,    50,     0,    48,     0,     0,   130,     0,   217,   139,
       0,   107,     0,     0,   133,   220,     0,     0,    23,     0,
       0,   249,     0,   249,   249,     0,   249,    72,     0,    74,
       0,     0,   212,     0,    90,     0,    92,     0,    94,     0,
      96,     0,     0,   215,     0,     0,     0,    56,     0,   105,
       0,     0,    31,   216,   144,     0,   146,   218,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   155,     0,     0,
     158,     0,   160,   162,     0,     0,    33,     0,    97,    98,
       0,   249,     0,     9,   203,     0,   223,     0,   179,     0,
       0,   165,     0,     0,   173,     0,   132,     0,     0,     0,
     135,     0,    58,   291,   237,     0,     0,     0,     0,     0,
     181,     0,     0,     0,   327,     0,     0,     0,   328,   329,
     330,   331,   332,   335,   338,   339,   340,   341,   342,   343,
     344,   333,   336,   334,   337,   307,   303,   111,     0,   113,
       0,     1,     6,     3,     0,   230,     0,     0,     0,     0,
     141,   125,   127,   121,   123,   249,     0,     0,     0,   224,
     249,   249,   194,     0,   249,     0,   114,     0,     0,     0,
       0,     0,     0,    27,     0,     0,     0,    63,    62,   128,
       0,    87,   225,   265,   265,    30,     0,    46,    47,   116,
       0,     0,     0,    79,     0,    80,     0,     0,   138,   131,
     140,   265,   137,   142,    25,    24,     0,    65,     0,    67,
       0,     0,    69,     0,    71,    73,   211,   213,    89,    91,
      93,    95,   278,     0,   276,   277,   143,     0,     0,    57,
     104,    32,   149,     0,   145,   147,   148,   151,     0,   153,
     154,     0,   206,     0,     0,     0,   161,   164,     0,     0,
       0,     0,     0,   177,   204,   178,     0,   170,     0,   166,
       0,   174,     0,   207,     0,   209,     0,   136,    59,   290,
       0,     0,   236,     0,     0,     0,     0,   180,     0,     0,
       0,     0,     0,     0,     0,     0,   306,     0,   368,   369,
     372,   371,     0,   351,   370,     0,     0,     0,     0,     0,
     345,     0,     0,     0,   110,   112,   262,   261,   257,   258,
     259,   260,     0,     0,     0,    53,    55,     0,     0,   195,
       0,     0,   200,     0,     0,   283,   282,     0,   280,   281,
     240,   242,   246,     0,     0,   233,   231,     0,     0,     0,
       0,     0,     0,     0,   271,     0,   270,   272,   120,     0,
     305,   304,     0,    51,    49,     0,     0,     0,     0,     0,
       0,   214,     0,   192,     0,   197,     0,     0,   152,   205,
     156,   157,   159,   163,    34,     0,    39,     0,    99,     0,
       0,   172,   171,     0,   167,     0,   175,     0,     0,     0,
     182,     0,   183,   185,   186,   188,   187,     0,    75,   316,
     317,   318,   319,   320,   321,   312,     0,   353,     0,   349,
     347,     0,     0,     0,     0,     0,     0,   366,   352,   354,
     308,   309,   310,   355,   311,   346,   201,   243,   202,   189,
     190,   193,   198,   199,   115,    85,   279,    84,    82,    86,
     264,   102,   108,    83,     0,     0,     0,   118,   119,     0,
     302,    78,   106,    26,    64,    66,    68,    70,   275,   191,
     196,   150,     0,     0,   100,   101,   169,   168,   176,   208,
     210,     0,    76,     0,     0,     0,   350,   348,     0,     0,
       0,   361,     0,     0,     0,     0,     0,     0,   269,   268,
       0,   267,   266,   300,   301,    35,     0,    40,     0,   184,
     322,   315,   323,   324,   325,   313,     0,   363,     0,   359,
     357,     0,   362,   364,   365,   356,   367,     0,   274,     0,
       0,     0,   360,   358,     0,    36,     0,    41,     0,   314,
     273,     0,     0,    37,     0,    42,     0,     0,     0,    38,
      43,     0,     0,    44
};


static const yytype_int16 yypgoto[] =
{
    -404,  -404,  -404,    -6,   256,  -404,  -404,  -404,  -404,  -404,
    -404,  -404,  -404,  -404,  -404,  -404,  -404,  -404,  -404,    29,
     282,    51,   871,   571,  -404,   136,   -19,  -404,   -23,   -20,
    -404,    44,    48,  -181,   759,   575,   650,  -177,  -404,   360,
    -356,  -301,  -404,    -1,  -184,  -404,  -148,  -404,    24,  -404,
    -404,   704,  -404,  -403,  -404,  -404,  -306,  -117
};


static const yytype_int16 yydefgoto[] =
{
       0,   107,   108,   148,   109,   110,   111,   112,   113,   414,
     114,   115,   116,   117,   118,   119,   120,   121,   122,   230,
     278,   236,   151,   305,   203,   204,   138,   191,   192,   174,
     491,   198,   199,   532,   200,   533,   139,   181,   182,   140,
     559,   565,   566,   443,   444,   547,   548,   141,   306,   490,
     142,   183,   570,   123,   572,   356,   513,   514
};




static const yytype_int16 yytable[] =
{
     153,   155,   156,   144,   190,   160,   162,   526,   144,   149,
     708,   571,   228,   215,   216,   217,   186,   189,   195,   197,
     202,   205,   207,   144,   145,   146,   212,   214,   750,   145,
     146,   219,   221,   223,   235,   226,   229,   231,   625,   234,
     277,   238,   175,   626,   145,   146,   247,   249,   560,   252,
     144,   254,   256,   258,   260,   411,   263,   175,   175,   175,
     267,   269,   272,   273,   274,   575,   276,   178,   184,   185,
     666,   145,   146,   233,   281,   701,   287,   209,   290,   292,
     293,   220,   296,   298,   299,   358,   360,   304,   308,   311,
     314,   316,   264,   282,   320,   322,   330,   144,   702,   357,
     359,   255,   257,   259,   261,   711,   144,   124,   125,   126,
     127,   270,   368,   369,   128,   129,   130,   730,   145,   146,
     131,   132,   133,   134,   135,   279,   280,   145,   146,   175,
     175,   144,   159,   144,   370,   124,   125,   126,   127,   331,
     731,   371,   128,   129,   130,   372,   373,   709,   374,   361,
     363,   365,   145,   146,   145,   146,   144,   410,  -249,  -249,
    -249,  -249,   694,   206,   395,  -249,  -249,  -249,   386,   144,
     695,  -249,  -249,  -249,  -249,  -249,   402,   145,   146,   232,
     150,   393,   458,   194,   507,   397,   365,   398,   399,   666,
     145,   146,   401,   366,   367,   368,   369,   159,   527,   537,
     538,   627,   405,   541,   407,   408,   629,   147,   636,   409,
     633,   637,   413,   552,   415,   638,   639,   552,   521,   418,
     522,   419,   523,   558,   420,  -249,   569,   422,   104,   666,
     423,   424,   579,   425,   427,   576,   429,   580,  -244,   432,
     619,   562,   434,   630,   435,   436,   620,   437,   403,   438,
     404,   439,   621,   440,   622,   441,   631,   660,   446,  -244,
    -244,   664,   449,   144,   450,   451,   713,   714,   634,   452,
     635,   623,   454,   455,   456,   457,   421,   459,   460,   624,
     462,   152,   669,   136,   145,   146,   665,   144,   466,   467,
     670,   693,   366,   367,   368,   369,   473,   563,   159,   474,
     697,   475,   707,   477,   479,   -77,   666,   481,   145,   146,
     144,   483,   485,   487,   710,   488,   725,   476,   726,   144,
     727,   470,   696,   497,   736,   698,   700,   729,   703,   704,
     706,   145,   146,   732,  -249,   733,   124,   125,   126,   127,
     145,   146,   734,   128,   129,   130,  -249,   489,   492,   735,
     741,   495,   524,   154,   525,   742,   743,   144,   749,   124,
     125,   126,   127,   144,   362,   712,   128,   129,   130,   157,
     158,   535,   536,   556,   302,   508,   509,   190,   145,   146,
     159,   170,   510,   511,   145,   146,   144,   171,   172,   173,
     553,   564,   144,   728,   124,   125,   126,   127,   678,   656,
     225,   128,   129,   130,   512,   568,   645,   145,   146,     0,
     573,   574,   144,   145,   146,   323,   324,   325,  -239,   326,
     327,   328,   508,   509,   366,   367,   368,   369,   144,   510,
     511,   540,  -239,   145,   146,     0,   744,   581,     0,  -239,
    -239,   286,     0,     0,   557,     0,   144,   319,     0,   145,
     146,   628,   588,     0,     0,   589,     0,   590,   591,   592,
       0,   159,   593,   594,   596,   598,     0,   145,   146,     0,
     601,   329,   602,     0,   604,     0,   606,   131,   132,   133,
     134,   135,     0,   149,   610,   612,     0,   613,   614,   615,
     616,   144,   618,     0,   321,  -249,   586,   364,   131,   132,
     133,   134,   135,     0,   545,     0,   131,   132,   133,   134,
     135,     0,   145,   146,     0,   599,     0,   375,   376,   546,
       0,   377,     0,   378,   144,     0,   646,   545,   648,     0,
     307,   649,   650,     0,   651,   652,     0,   653,   654,   564,
     271,   655,   546,   564,     0,   145,   146,   657,   658,   508,
     509,   659,     0,   661,   662,   663,   510,   511,   228,   667,
     159,     0,     0,   668,     0,     0,   671,     0,     0,   672,
     673,   674,   675,   676,   677,     0,   603,   611,   679,     0,
     680,   681,   416,  -244,   417,  -235,   161,   163,   131,   132,
     133,   134,   135,   684,   685,     0,     0,   686,     0,   687,
       0,   688,   689,   690,  -244,  -244,  -235,  -235,   508,   509,
       0,   692,     0,   222,   224,   510,   511,   124,   125,   126,
     127,   508,   509,     0,   128,   129,   130,     0,   510,   511,
     131,   132,   133,   134,   135,   691,     0,   632,     0,     0,
     136,     0,     0,     0,     0,   461,     0,   564,   463,   464,
     699,   465,     0,     0,   150,     0,     0,   288,   289,   291,
     471,     0,     0,   297,     0,   300,   396,   237,     0,   180,
     180,   180,   188,   193,  -224,   180,   715,   717,   188,   180,
       0,   124,   125,   126,   127,   719,   188,   180,   128,   129,
     130,   227,     0,     0,     0,  -224,  -224,   239,   241,   243,
     188,   246,   248,   250,     0,   143,     0,   180,   180,   180,
     180,   188,     0,   143,   143,     0,   188,   180,   564,   720,
       0,   721,     0,     0,     0,   159,   528,   529,   530,   531,
       0,     0,     0,   745,   747,   380,   381,   383,   384,   385,
     722,   723,   724,   144,   143,   753,   755,   544,   245,   387,
       0,   759,   760,   388,   389,   390,   763,     0,   169,   391,
     392,   170,     0,   394,   145,   146,   617,   171,   172,   173,
       0,   400,     0,     0,     0,   389,     0,     0,   179,   179,
     179,   187,     0,     0,   406,   143,     0,   208,   179,     0,
     294,   295,   412,   136,     0,   218,     0,     0,     0,   312,
     315,   366,   367,   368,   369,   137,     0,     0,   355,   244,
       0,     0,   144,   587,   426,     0,   428,     0,   430,   431,
     262,   433,     0,     0,     0,   268,     0,   131,   132,   133,
     134,   135,   600,   145,   146,     0,   447,   448,     0,     0,
       0,   143,   144,     0,  -249,  -249,  -249,  -249,     0,   442,
     453,  -249,  -249,  -249,   180,     0,   180,     0,     0,     0,
       0,   143,   143,   145,   146,   143,     0,   143,     0,     0,
       0,   124,   125,   126,   127,     0,   472,     0,   128,   129,
     130,     0,   180,     0,   164,   165,   166,   167,   168,     0,
       0,     0,   484,   486,     0,     0,   124,   125,   126,   127,
       0,   210,   211,   128,   129,   130,     0,   508,   509,   131,
     132,   133,   134,   135,   510,   511,   705,     0,     0,   240,
     242,   379,     0,     0,   170,   251,   143,   253,   143,     0,
     171,   172,   173,     0,     0,   265,   266,   124,   125,   126,
     127,     0,   275,     0,   128,   129,   130,   469,     0,   283,
     284,   285,     0,     0,   382,     0,     0,   170,     0,     0,
       0,     0,   301,   171,   172,   173,   445,     0,     0,   317,
     318,     0,     0,     0,     0,   188,   188,     0,   188,     0,
       0,   188,     0,     0,   159,     0,     0,     0,     0,   143,
     136,     0,   143,   143,     0,   143,     0,     0,     0,   468,
     213,     0,     0,   170,   143,     0,     0,     0,     0,   171,
     172,   173,  -249,   478,     0,     0,   480,     0,   582,   482,
       0,   145,   146,     0,     0,     0,   188,   499,   500,   501,
     502,   503,   504,   180,     0,   188,   505,   506,     0,   188,
     519,   520,   188,     0,   595,   597,   124,   125,   126,   127,
     180,     0,     0,   128,   129,   130,   188,     0,     0,   131,
     132,   133,   134,   135,   131,   132,   133,   134,   135,   177,
     143,   143,   143,   143,   515,     0,     0,   516,     0,     0,
     366,   367,   368,   369,   493,   494,   517,   496,   518,     0,
     498,   143,   549,     0,     0,   445,     0,   188,   180,   555,
       0,   144,     0,   124,   125,   126,   127,     0,     0,   176,
     128,   129,   130,     0,   567,     0,   131,   132,   133,   134,
     135,   180,   145,   146,   124,   125,   126,   127,   582,     0,
       0,   128,   129,   130,     0,   534,     0,   131,   132,   133,
     134,   135,   179,     0,   543,     0,     0,     0,   550,     0,
       0,   554,     0,     0,     0,     0,   144,   143,     0,   124,
     125,   126,   127,     0,     0,   561,   128,   129,   130,     0,
       0,   131,   132,   133,   134,   135,   143,   145,   146,     0,
     562,     0,     0,   188,   605,     0,   607,     0,   608,     0,
     609,     0,     0,     0,   144,     0,   124,   125,   126,   127,
       0,     0,   176,   128,   129,   130,   584,   179,     0,   131,
     132,   133,   134,   135,     0,   145,   146,     0,     0,     0,
       0,   144,   136,  -249,  -249,  -249,  -249,   644,     0,     0,
    -249,  -249,  -249,     0,     0,     0,   563,     0,     0,     0,
       0,     0,   145,   146,     0,   682,     0,   683,     0,     0,
     144,   549,   124,   125,   126,   127,     0,   716,   718,   128,
     129,   130,   567,   144,     0,     0,   567,     0,     0,     0,
       0,   145,   146,     0,     0,     0,   177,     0,  -249,  -249,
    -249,  -249,  -249,     0,   145,   146,   445,   366,   367,   368,
     369,     0,   647,     0,     0,     0,     0,   640,   641,   577,
     136,   578,     0,     0,   510,   642,   643,     0,     0,     0,
       0,     0,   137,     0,   746,   748,     0,     0,     0,     0,
     144,     0,     0,  -249,     0,     0,   754,   756,     0,  -249,
    -249,  -249,     0,   761,     0,  -249,  -249,  -249,  -249,  -249,
     303,   145,   146,   170,     0,   124,   125,   126,   127,   171,
     172,   173,   128,   129,   130,     0,     0,     0,     0,     0,
     188,   145,   146,   159,     0,     0,   739,     0,   740,   177,
     567,     0,     0,   144,   196,  -228,  -228,  -228,  -228,     0,
       0,  -228,  -228,  -228,  -228,     0,   201,     0,  -228,  -228,
    -228,  -228,  -228,     0,   145,   146,   751,     0,   752,     0,
       0,     0,     0,     0,   757,   159,   758,     0,     0,     0,
     144,   762,   124,   125,   126,   127,     0,     0,   176,   128,
     129,   130,     0,     0,     1,   131,   132,   133,   134,   135,
       2,   145,   146,     0,     0,     0,     0,     0,     0,     3,
       0,   567,     4,     5,     6,     7,     8,     9,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    19,    20,    21,
      22,    23,   159,     0,    24,    25,    26,    27,    28,   738,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    53,    54,    55,    56,    57,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    75,    76,    77,    78,
      79,    80,    81,    82,    83,    84,    85,    86,    87,    88,
      89,    90,    91,    92,    93,    94,     0,    95,    96,     0,
      97,    98,    99,   100,   101,   102,     0,   144,  -228,   124,
     125,   126,   127,   103,     0,     0,   128,   129,   130,     0,
       0,     0,   131,   132,   133,   134,   135,     0,   145,   146,
       0,     0,   144,     0,   124,   125,   126,   127,     0,     0,
       0,   128,   129,   130,     1,   177,     0,     0,     0,     0,
       2,     0,   104,   145,   146,     0,     0,     0,     0,     0,
     105,   106,     4,     5,     6,     7,     8,     9,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    19,    20,    21,
      22,    23,     0,     0,    24,    25,    26,    27,    28,     0,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    53,    54,    55,    56,    57,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    75,    76,    77,    78,
      79,    80,    81,    82,    83,    84,    85,    86,    87,    88,
      89,    90,    91,    92,    93,    94,     0,    95,    96,     0,
      97,    98,    99,   100,   101,   102,   313,     0,     0,     0,
       0,     0,     0,   103,     0,  -224,     0,  -224,  -224,  -224,
    -224,     0,   177,  -224,  -224,  -224,  -224,     0,     0,     0,
    -224,  -224,  -224,  -224,  -224,   539,     0,   124,   125,   126,
     127,     0,     0,   176,   128,   129,   130,     0,     0,     0,
     131,   132,   133,   134,   135,     0,     0,     0,     0,     0,
     105,   106,   585,     0,   124,   125,   126,   127,     0,     0,
     176,   128,   129,   130,     0,     0,     0,   131,   132,   133,
     134,   135,   542,     0,   124,   125,   126,   127,     0,     0,
       0,   128,   129,   130,     0,     0,     0,   131,   132,   133,
     134,   135,   583,     0,   124,   125,   126,   127,     0,     0,
       0,   128,   129,   130,     0,     0,     0,   131,   132,   133,
     134,   135,   124,   125,   126,   127,     0,     0,   176,   128,
     129,   130,     0,     0,     0,   131,   132,   133,   134,   135,
     124,   125,   126,   127,     0,     0,     0,   128,   129,   130,
       0,     0,     0,   131,   132,   133,   134,   135,   124,   125,
     126,   127,     0,     0,     0,   128,   129,   130,     0,     0,
       0,   131,   132,   133,   134,   135,     0,     0,     0,     0,
       0,     0,     0,     0,   124,   125,   126,   127,     0,     0,
    -224,   128,   129,   130,     0,   144,     0,   124,   125,   126,
     127,     0,     0,     0,   128,   129,   130,   170,     0,     0,
     177,     0,     0,   171,   172,   173,   145,   146,     0,   131,
     132,   133,   134,   135,   124,   125,   126,   127,     0,     0,
     551,   128,   129,   130,     0,     0,     0,   177,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   177,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   737,     0,     0,   177,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   177,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   177,     0,     0,   309,     0,   332,     0,
     333,   334,     0,     0,   335,     0,   336,     0,   337,   310,
       0,   177,     0,   338,   339,   340,   341,   342,   343,   344,
     345,   346,   347,   348,   349,   350,   351,   352,   353,   354
};

static const yytype_int16 yycheck[] =
{
       6,     7,     8,     1,    23,    11,    12,     1,     1,     1,
       1,   414,   173,    33,    34,    35,    22,    23,    24,    25,
      26,    27,    28,     1,    22,    23,    32,    33,   138,    22,
      23,    37,    38,    39,   174,    41,    42,    43,   138,    45,
     173,    47,    18,   143,    22,    23,    52,    53,   404,    55,
       1,    57,    58,    59,    60,     1,    62,    33,    34,    35,
      66,    67,    68,    69,    70,   421,    72,    19,    20,    21,
     180,    22,    23,    44,   171,   146,    82,    29,    84,    85,
      86,    37,    88,    89,    90,   105,   106,    93,    94,    95,
      96,    97,    63,   171,   100,   101,   102,     1,   169,   105,
     106,    57,    58,    59,    60,     1,     1,     3,     4,     5,
       6,    67,   189,   190,    10,    11,    12,   146,    22,    23,
      16,    17,    18,    19,    20,    74,    75,    22,    23,   105,
     106,     1,   143,     1,   140,     3,     4,     5,     6,    21,
     169,   147,    10,    11,    12,   151,   152,   138,   154,     0,
      22,   179,    22,    23,    22,    23,     1,    15,     3,     4,
       5,     6,   141,    27,    21,    10,    11,    12,   174,     1,
     149,    16,    17,    18,    19,    20,    14,    22,    23,    43,
     172,   187,   171,   181,   143,   191,   179,   193,   194,   180,
      22,    23,   198,   187,   188,   189,   190,   143,   192,   380,
     381,   507,   208,   384,   210,   211,   512,   185,   143,   215,
     516,   146,   218,   390,   220,   521,   522,   394,   143,   225,
     143,   227,   143,    15,   230,   171,   171,   233,   175,   180,
     236,   237,   176,   239,   240,   177,   242,   176,     1,   245,
     138,   137,   248,   169,   250,   251,   138,   253,   204,   255,
     206,   257,   138,   259,   138,   261,   143,   558,   264,    22,
      23,   562,   268,     1,   270,   271,   669,   670,   143,   275,
     143,   138,   278,   279,   280,   281,   232,   283,   284,   138,
     286,   185,   144,   179,    22,    23,   177,     1,   294,   295,
     144,   143,   187,   188,   189,   190,   302,   193,   143,   305,
     169,   307,   143,   309,   310,   175,   180,   313,    22,    23,
       1,   317,   318,   319,   194,   321,   138,   185,   138,     1,
     146,   297,   628,   329,   142,   631,   632,   146,   634,   635,
     636,    22,    23,   146,   179,   146,     3,     4,     5,     6,
      22,    23,   146,    10,    11,    12,   191,   323,   324,   146,
     143,   327,   358,   185,   360,   146,   146,     1,   142,     3,
       4,     5,     6,     1,   108,   666,    10,    11,    12,     9,
      10,   377,   378,   396,    92,   141,   142,   396,    22,    23,
     143,     4,   148,   149,    22,    23,     1,    10,    11,    12,
     391,   410,     1,   699,     3,     4,     5,     6,   582,   547,
      40,    10,    11,    12,   170,   411,   523,    22,    23,    -1,
     416,   417,     1,    22,    23,   129,   130,   131,     1,   133,
     134,   135,   141,   142,   187,   188,   189,   190,     1,   148,
     149,   383,    15,    22,    23,    -1,   737,   443,    -1,    22,
      23,    81,    -1,    -1,   400,    -1,     1,   185,    -1,    22,
      23,   170,   458,    -1,    -1,   461,    -1,   463,   464,   465,
      -1,   143,   468,   469,   470,   471,    -1,    22,    23,    -1,
     476,   185,   478,    -1,   480,    -1,   482,    16,    17,    18,
      19,    20,    -1,     1,   490,   491,    -1,   493,   494,   495,
     496,     1,   498,    -1,   185,   177,   448,   137,    16,    17,
      18,    19,    20,    -1,   171,    -1,    16,    17,    18,    19,
      20,    -1,    22,    23,    -1,   471,    -1,   157,   158,   186,
      -1,   161,    -1,   163,     1,    -1,   532,   171,   534,    -1,
     119,   537,   538,    -1,   540,   541,    -1,   543,   544,   558,
     178,   547,   186,   562,    -1,    22,    23,   553,   554,   141,
     142,   557,    -1,   559,   560,   561,   148,   149,   173,   565,
     143,    -1,    -1,   569,    -1,    -1,   572,    -1,    -1,   575,
     576,   577,   578,   579,   580,    -1,   185,   132,   584,    -1,
     586,   587,   222,     1,   224,     1,    11,    12,    16,    17,
      18,    19,    20,   599,   600,    -1,    -1,   603,    -1,   605,
      -1,   607,   608,   609,    22,    23,    22,    23,   141,   142,
      -1,   617,    -1,    38,    39,   148,   149,     3,     4,     5,
       6,   141,   142,    -1,    10,    11,    12,    -1,   148,   149,
      16,    17,    18,    19,    20,   611,    -1,   170,    -1,    -1,
     179,    -1,    -1,    -1,    -1,   285,    -1,   666,   288,   289,
     170,   291,    -1,    -1,   172,    -1,    -1,    82,    83,    84,
     300,    -1,    -1,    88,    -1,    90,   143,   177,    -1,    19,
      20,    21,    22,    23,     1,    25,   682,   683,    28,    29,
      -1,     3,     4,     5,     6,   691,    36,    37,    10,    11,
      12,    41,    -1,    -1,    -1,    22,    23,    47,    48,    49,
      50,    51,    52,    53,    -1,     1,    -1,    57,    58,    59,
      60,    61,    -1,     9,    10,    -1,    66,    67,   737,   140,
      -1,   142,    -1,    -1,    -1,   143,   366,   367,   368,   369,
      -1,    -1,    -1,   739,   740,   164,   165,   166,   167,   168,
     161,   162,   163,     1,    40,   751,   752,   387,   176,   174,
      -1,   757,   758,   178,   179,   180,   762,    -1,     1,   184,
     185,     4,    -1,   188,    22,    23,    24,    10,    11,    12,
      -1,   196,    -1,    -1,    -1,   200,    -1,    -1,    19,    20,
      21,    22,    -1,    -1,   209,    81,    -1,    28,    29,    -1,
      86,    87,   217,   179,    -1,    36,    -1,    -1,    -1,    95,
      96,   187,   188,   189,   190,   191,    -1,    -1,   104,    50,
      -1,    -1,     1,   453,   239,    -1,   241,    -1,   243,   244,
      61,   246,    -1,    -1,    -1,    66,    -1,    16,    17,    18,
      19,    20,   472,    22,    23,    -1,   265,   266,    -1,    -1,
      -1,   137,     1,    -1,     3,     4,     5,     6,    -1,   171,
     275,    10,    11,    12,   204,    -1,   206,    -1,    -1,    -1,
      -1,   157,   158,    22,    23,   161,    -1,   163,    -1,    -1,
      -1,     3,     4,     5,     6,    -1,   301,    -1,    10,    11,
      12,    -1,   232,    -1,    13,    14,    15,    16,    17,    -1,
      -1,    -1,   317,   318,    -1,    -1,     3,     4,     5,     6,
      -1,    30,    31,    10,    11,    12,    -1,   141,   142,    16,
      17,    18,    19,    20,   148,   149,   150,    -1,    -1,    48,
      49,     1,    -1,    -1,     4,    54,   222,    56,   224,    -1,
      10,    11,    12,    -1,    -1,    64,    65,     3,     4,     5,
       6,    -1,    71,    -1,    10,    11,    12,   297,    -1,    78,
      79,    80,    -1,    -1,     1,    -1,    -1,     4,    -1,    -1,
      -1,    -1,    91,    10,    11,    12,   262,    -1,    -1,    98,
      99,    -1,    -1,    -1,    -1,   325,   326,    -1,   328,    -1,
      -1,   331,    -1,    -1,   143,    -1,    -1,    -1,    -1,   285,
     179,    -1,   288,   289,    -1,   291,    -1,    -1,    -1,   295,
       1,    -1,    -1,     4,   300,    -1,    -1,    -1,    -1,    10,
      11,    12,   171,   309,    -1,    -1,   312,    -1,   443,   315,
      -1,    22,    23,    -1,    -1,    -1,   376,   159,   160,   161,
     162,   163,   164,   383,    -1,   385,   332,   333,    -1,   389,
     336,   337,   392,    -1,   469,   470,     3,     4,     5,     6,
     400,    -1,    -1,    10,    11,    12,   406,    -1,    -1,    16,
      17,    18,    19,    20,    16,    17,    18,    19,    20,   176,
     366,   367,   368,   369,   140,    -1,    -1,   143,    -1,    -1,
     187,   188,   189,   190,   325,   326,   152,   328,   154,    -1,
     331,   387,   388,    -1,    -1,   391,    -1,   447,   448,   395,
      -1,     1,    -1,     3,     4,     5,     6,    -1,    -1,     9,
      10,    11,    12,    -1,   410,    -1,    16,    17,    18,    19,
      20,   471,    22,    23,     3,     4,     5,     6,   553,    -1,
      -1,    10,    11,    12,    -1,   376,    -1,    16,    17,    18,
      19,    20,   383,    -1,   385,    -1,    -1,    -1,   389,    -1,
      -1,   392,    -1,    -1,    -1,    -1,     1,   453,    -1,     3,
       4,     5,     6,    -1,    -1,   406,    10,    11,    12,    -1,
      -1,    16,    17,    18,    19,    20,   472,    22,    23,    -1,
     137,    -1,    -1,   533,   480,    -1,   482,    -1,   484,    -1,
     486,    -1,    -1,    -1,     1,    -1,     3,     4,     5,     6,
      -1,    -1,     9,    10,    11,    12,   447,   448,    -1,    16,
      17,    18,    19,    20,    -1,    22,    23,    -1,    -1,    -1,
      -1,     1,   179,     3,     4,     5,     6,   523,    -1,    -1,
      10,    11,    12,    -1,    -1,    -1,   193,    -1,    -1,    -1,
      -1,    -1,    22,    23,    -1,   595,    -1,   597,    -1,    -1,
       1,   547,     3,     4,     5,     6,    -1,   682,   683,    10,
      11,    12,   558,     1,    -1,    -1,   562,    -1,    -1,    -1,
      -1,    22,    23,    -1,    -1,    -1,   176,    -1,    16,    17,
      18,    19,    20,    -1,    22,    23,   582,   187,   188,   189,
     190,    -1,   533,    -1,    -1,    -1,    -1,   141,   142,   428,
     179,   430,    -1,    -1,   148,   149,   150,    -1,    -1,    -1,
      -1,    -1,   191,    -1,   739,   740,    -1,    -1,    -1,    -1,
       1,    -1,    -1,     4,    -1,    -1,   751,   752,    -1,    10,
      11,    12,    -1,   758,    -1,    16,    17,    18,    19,    20,
       1,    22,    23,     4,    -1,     3,     4,     5,     6,    10,
      11,    12,    10,    11,    12,    -1,    -1,    -1,    -1,    -1,
     710,    22,    23,   143,    -1,    -1,   716,    -1,   718,   176,
     666,    -1,    -1,     1,   181,     3,     4,     5,     6,    -1,
      -1,     9,    10,    11,    12,    -1,    14,    -1,    16,    17,
      18,    19,    20,    -1,    22,    23,   746,    -1,   748,    -1,
      -1,    -1,    -1,    -1,   754,   143,   756,    -1,    -1,    -1,
       1,   761,     3,     4,     5,     6,    -1,    -1,     9,    10,
      11,    12,    -1,    -1,     7,    16,    17,    18,    19,    20,
      13,    22,    23,    -1,    -1,    -1,    -1,    -1,    -1,    22,
      -1,   737,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    39,    40,    41,    42,
      43,    44,   143,    -1,    47,    48,    49,    50,    51,   710,
      53,    54,    55,    56,    57,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    75,    76,    77,    78,    79,    80,    81,    82,
      83,    84,    85,    86,    87,    88,    89,    90,    91,    92,
      93,    94,    95,    96,    97,    98,    99,   100,   101,   102,
     103,   104,   105,   106,   107,   108,   109,   110,   111,   112,
     113,   114,   115,   116,   117,   118,    -1,   120,   121,    -1,
     123,   124,   125,   126,   127,   128,    -1,     1,   176,     3,
       4,     5,     6,   136,    -1,    -1,    10,    11,    12,    -1,
      -1,    -1,    16,    17,    18,    19,    20,    -1,    22,    23,
      -1,    -1,     1,    -1,     3,     4,     5,     6,    -1,    -1,
      -1,    10,    11,    12,     7,   176,    -1,    -1,    -1,    -1,
      13,    -1,   175,    22,    23,    -1,    -1,    -1,    -1,    -1,
     183,   184,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    39,    40,    41,    42,
      43,    44,    -1,    -1,    47,    48,    49,    50,    51,    -1,
      53,    54,    55,    56,    57,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    75,    76,    77,    78,    79,    80,    81,    82,
      83,    84,    85,    86,    87,    88,    89,    90,    91,    92,
      93,    94,    95,    96,    97,    98,    99,   100,   101,   102,
     103,   104,   105,   106,   107,   108,   109,   110,   111,   112,
     113,   114,   115,   116,   117,   118,    -1,   120,   121,    -1,
     123,   124,   125,   126,   127,   128,   135,    -1,    -1,    -1,
      -1,    -1,    -1,   136,    -1,     1,    -1,     3,     4,     5,
       6,    -1,   176,     9,    10,    11,    12,    -1,    -1,    -1,
      16,    17,    18,    19,    20,     1,    -1,     3,     4,     5,
       6,    -1,    -1,     9,    10,    11,    12,    -1,    -1,    -1,
      16,    17,    18,    19,    20,    -1,    -1,    -1,    -1,    -1,
     183,   184,     1,    -1,     3,     4,     5,     6,    -1,    -1,
       9,    10,    11,    12,    -1,    -1,    -1,    16,    17,    18,
      19,    20,     1,    -1,     3,     4,     5,     6,    -1,    -1,
      -1,    10,    11,    12,    -1,    -1,    -1,    16,    17,    18,
      19,    20,     1,    -1,     3,     4,     5,     6,    -1,    -1,
      -1,    10,    11,    12,    -1,    -1,    -1,    16,    17,    18,
      19,    20,     3,     4,     5,     6,    -1,    -1,     9,    10,
      11,    12,    -1,    -1,    -1,    16,    17,    18,    19,    20,
       3,     4,     5,     6,    -1,    -1,    -1,    10,    11,    12,
      -1,    -1,    -1,    16,    17,    18,    19,    20,     3,     4,
       5,     6,    -1,    -1,    -1,    10,    11,    12,    -1,    -1,
      -1,    16,    17,    18,    19,    20,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,     3,     4,     5,     6,    -1,    -1,
     176,    10,    11,    12,    -1,     1,    -1,     3,     4,     5,
       6,    -1,    -1,    -1,    10,    11,    12,     4,    -1,    -1,
     176,    -1,    -1,    10,    11,    12,    22,    23,    -1,    16,
      17,    18,    19,    20,     3,     4,     5,     6,    -1,    -1,
       9,    10,    11,    12,    -1,    -1,    -1,   176,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   176,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   137,    -1,    -1,   176,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   176,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   176,    -1,    -1,   122,    -1,   137,    -1,
     139,   140,    -1,    -1,   143,    -1,   145,    -1,   147,   135,
      -1,   176,    -1,   152,   153,   154,   155,   156,   157,   158,
     159,   160,   161,   162,   163,   164,   165,   166,   167,   168
};



static const yytype_uint8 yystos[] =
{
       0,     7,    13,    22,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    39,    40,
      41,    42,    43,    44,    47,    48,    49,    50,    51,    53,
      54,    55,    56,    57,    58,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    73,
      74,    75,    76,    77,    78,    79,    80,    81,    82,    83,
      84,    85,    86,    87,    88,    89,    90,    91,    92,    93,
      94,    95,    96,    97,    98,    99,   100,   101,   102,   103,
     104,   105,   106,   107,   108,   109,   110,   111,   112,   113,
     114,   115,   116,   117,   118,   120,   121,   123,   124,   125,
     126,   127,   128,   136,   175,   183,   184,   196,   197,   199,
     200,   201,   202,   203,   205,   206,   207,   208,   209,   210,
     211,   212,   213,   248,     3,     4,     5,     6,    10,    11,
      12,    16,    17,    18,    19,    20,   179,   191,   221,   231,
     234,   242,   245,   246,     1,    22,    23,   185,   198,     1,
     172,   217,   185,   198,   185,   198,   198,   234,   234,   143,
     198,   230,   198,   230,   217,   217,   217,   217,   217,     1,
       4,    10,    11,    12,   224,   243,     9,   176,   227,   229,
     231,   232,   233,   246,   227,   227,   198,   229,   231,   198,
     221,   222,   223,   231,   181,   198,   181,   198,   226,   227,
     229,    14,   198,   219,   220,   198,   220,   198,   229,   227,
     217,   217,   198,     1,   198,   224,   224,   224,   229,   198,
     226,   198,   230,   198,   230,   234,   198,   231,   173,   198,
     214,   198,   220,   214,   198,   174,   216,   177,   198,   231,
     217,   231,   217,   231,   229,   176,   231,   198,   231,   198,
     231,   217,   198,   217,   198,   226,   198,   226,   198,   226,
     198,   226,   229,   198,   214,   217,   217,   198,   229,   198,
     226,   178,   198,   198,   198,   217,   198,   173,   215,   216,
     216,   171,   171,   217,   217,   217,   234,   198,   230,   230,
     198,   230,   198,   198,   246,   246,   198,   230,   198,   198,
     230,   217,   215,     1,   198,   218,   243,   119,   198,   122,
     135,   198,   246,   135,   198,   246,   198,   217,   217,   185,
     198,   185,   198,   129,   130,   131,   133,   134,   135,   185,
     198,    21,   137,   139,   140,   143,   145,   147,   152,   153,
     154,   155,   156,   157,   158,   159,   160,   161,   162,   163,
     164,   165,   166,   167,   168,   246,   250,   198,   224,   198,
     224,     0,   199,    22,   234,   179,   187,   188,   189,   190,
     198,   198,   198,   198,   198,   234,   234,   234,   234,     1,
     218,   218,     1,   218,   218,   218,   198,   230,   230,   230,
     230,   230,   230,   198,   230,    21,   143,   198,   198,   198,
     230,   198,    14,   226,   226,   198,   230,   198,   198,   198,
      15,     1,   230,   198,   204,   198,   234,   234,   198,   198,
     198,   226,   198,   198,   198,   198,   230,   198,   230,   198,
     230,   230,   198,   230,   198,   198,   198,   198,   198,   198,
     198,   198,   171,   238,   239,   246,   198,   218,   218,   198,
     198,   198,   198,   230,   198,   198,   198,   198,   171,   198,
     198,   234,   198,   234,   234,   234,   198,   198,   246,   231,
     243,   234,   230,   198,   198,   198,   185,   198,   246,   198,
     246,   198,   246,   198,   230,   198,   230,   198,   198,   243,
     244,   225,   243,   229,   229,   243,   229,   198,   229,   159,
     160,   161,   162,   163,   164,   246,   246,   143,   141,   142,
     148,   149,   170,   251,   252,   140,   143,   152,   154,   246,
     246,   143,   143,   143,   198,   198,     1,   192,   234,   234,
     234,   234,   228,   230,   229,   198,   198,   228,   228,     1,
     227,   228,     1,   229,   234,   171,   186,   240,   241,   246,
     229,     9,   232,   238,   229,   246,   223,   226,    15,   235,
     235,   229,   137,   193,   221,   236,   237,   246,   198,   171,
     247,   248,   249,   198,   198,   235,   177,   217,   217,   176,
     176,   198,   230,     1,   229,     1,   227,   234,   198,   198,
     198,   198,   198,   198,   198,   230,   198,   230,   198,   226,
     234,   198,   198,   185,   198,   246,   198,   246,   246,   246,
     198,   132,   198,   198,   198,   198,   198,    24,   198,   138,
     138,   138,   138,   138,   138,   138,   143,   251,   170,   251,
     169,   143,   170,   251,   143,   143,   143,   146,   251,   251,
     141,   142,   149,   150,   246,   252,   198,   229,   198,   198,
     198,   198,   198,   198,   198,   198,   241,   198,   198,   198,
     236,   198,   198,   198,   236,   177,   180,   198,   198,   144,
     144,   198,   198,   198,   198,   198,   198,   198,   239,   198,
     198,   198,   231,   231,   198,   198,   198,   198,   198,   198,
     198,   243,   198,   143,   141,   149,   251,   169,   251,   170,
     251,   146,   169,   251,   251,   150,   251,   143,     1,   138,
     194,     1,   236,   248,   248,   198,   230,   198,   230,   198,
     140,   142,   161,   162,   163,   138,   138,   146,   251,   146,
     146,   169,   146,   146,   146,   146,   142,   137,   229,   231,
     231,   143,   146,   146,   236,   198,   230,   198,   230,   142,
     138,   231,   231,   198,   230,   198,   230,   231,   231,   198,
     198,   230,   231,   198
};


static const yytype_uint8 yyr1[] =
{
       0,   195,   196,   196,   196,   197,   197,   198,   198,   198,
     199,   199,   199,   199,   199,   199,   199,   199,   199,   199,
     199,   199,   199,   200,   200,   200,   200,   200,   200,   200,
     200,   200,   200,   200,   200,   200,   200,   200,   200,   200,
     200,   200,   200,   200,   200,   200,   200,   200,   200,   200,
     200,   200,   200,   200,   200,   200,   200,   200,   200,   200,
     200,   201,   201,   201,   202,   202,   202,   202,   202,   202,
     202,   202,   202,   202,   202,   202,   202,   204,   203,   203,
     203,   203,   205,   205,   205,   205,   205,   205,   205,   205,
     205,   205,   205,   205,   205,   205,   205,   205,   205,   205,
     205,   205,   206,   206,   206,   206,   206,   206,   206,   206,
     207,   207,   207,   207,   207,   207,   207,   207,   207,   207,
     207,   208,   208,   208,   208,   208,   208,   208,   208,   208,
     208,   208,   208,   208,   208,   208,   208,   209,   209,   209,
     209,   209,   209,   209,   209,   209,   209,   209,   209,   209,
     209,   209,   209,   209,   209,   209,   209,   209,   209,   209,
     209,   209,   209,   209,   209,   209,   209,   209,   209,   209,
     209,   209,   209,   209,   209,   209,   209,   209,   209,   209,
     209,   209,   209,   209,   209,   209,   209,   209,   209,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   211,   211,   211,   212,   212,   213,   214,   215,   215,
     216,   217,   217,   218,   218,   219,   219,   220,   220,   221,
     221,   222,   222,   223,   224,   224,   225,   225,   226,   226,
     227,   227,   227,   228,   228,   229,   229,   229,   230,   230,
     231,   231,   231,   231,   231,   232,   233,   234,   234,   234,
     234,   234,   234,   234,   235,   235,   236,   236,   236,   236,
     236,   237,   237,   237,   237,   238,   238,   239,   239,   240,
     240,   241,   241,   241,   242,   242,   243,   243,   243,   243,
     244,   244,   245,   245,   245,   246,   246,   246,   246,   246,
     247,   247,   247,   248,   249,   249,   250,   250,   250,   250,
     250,   250,   250,   250,   250,   250,   250,   250,   250,   250,
     250,   250,   250,   250,   250,   250,   250,   250,   250,   250,
     250,   250,   250,   250,   250,   250,   250,   250,   250,   250,
     250,   250,   250,   250,   250,   250,   250,   250,   250,   250,
     250,   250,   250,   250,   250,   250,   250,   250,   250,   250,
     250,   250,   250,   250,   250,   250,   250,   250,   251,   251,
     251,   251,   252
};


static const yytype_int8 yyr2[] =
{
       0,     2,     1,     2,     1,     1,     2,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     2,     3,     3,     5,     3,     2,     2,
       3,     2,     3,     2,     4,     6,     8,    10,    12,     4,
       6,     8,    10,    12,    14,     2,     3,     3,     2,     4,
       2,     4,     2,     4,     2,     4,     2,     3,     2,     3,
       1,     2,     3,     3,     5,     3,     5,     3,     5,     3,
       5,     3,     2,     3,     2,     4,     5,     0,     5,     3,
       3,     2,     5,     5,     5,     5,     5,     3,     2,     3,
       2,     3,     2,     3,     2,     3,     2,     2,     2,     4,
       5,     5,     5,     2,     3,     2,     5,     2,     5,     2,
       3,     2,     3,     2,     3,     5,     3,     2,     5,     5,
       4,     3,     2,     3,     2,     3,     2,     3,     3,     2,
       2,     3,     2,     2,     2,     2,     3,     3,     3,     2,
       3,     3,     3,     3,     2,     3,     2,     3,     3,     3,
       5,     3,     4,     3,     3,     2,     4,     4,     2,     4,
       2,     3,     2,     4,     3,     2,     3,     4,     5,     5,
       3,     4,     4,     2,     3,     4,     5,     3,     3,     2,
       3,     2,     4,     4,     6,     4,     4,     4,     4,     5,
       5,     5,     4,     5,     3,     4,     5,     4,     5,     5,
       4,     5,     5,     2,     3,     4,     3,     3,     5,     3,
       5,     3,     2,     3,     4,     2,     2,     1,     1,     0,
       1,     1,     1,     1,     1,     2,     1,     1,     0,     1,
       2,     3,     1,     3,     1,     1,     1,     0,     1,     1,
       3,     1,     3,     2,     0,     1,     3,     1,     1,     0,
       1,     1,     1,     1,     1,     1,     1,     3,     3,     3,
       3,     3,     3,     1,     2,     0,     3,     3,     3,     3,
       1,     1,     1,     6,     4,     3,     1,     1,     1,     2,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     0,     1,     1,     1,     1,     1,     1,     1,     1,
       3,     3,     2,     2,     1,     1,     2,     1,     3,     3,
       3,     3,     3,     5,     7,     5,     3,     3,     3,     3,
       3,     3,     5,     5,     5,     5,     0,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     2,     3,     3,     4,     3,
       4,     2,     3,     3,     3,     3,     5,     5,     6,     5,
       6,     4,     5,     5,     5,     5,     3,     5,     1,     1,
       1,     1,     1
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



#define YYERRCODE YYUNDEF



#if YYDEBUG

# ifndef YYFPRINTF
#  include <stdio.h>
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






static void
yy_symbol_print (FILE *yyo,
                 yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep)
{
  YYFPRINTF (yyo, "%s %s (",
             yykind < YYNTOKENS ? "token" : "nterm", yysymbol_name (yykind));

  yy_symbol_value_print (yyo, yykind, yyvaluep);
  YYFPRINTF (yyo, ")");
}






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






static void
yy_reduce_print (yy_state_t *yyssp, YYSTYPE *yyvsp,
                 int yyrule)
{
  int yylno = yyrline[yyrule];
  int yynrhs = yyr2[yyrule];
  int yyi;
  YYFPRINTF (stderr, "Reducing stack by rule %d (line %d):\n",
             yyrule - 1, yylno);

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



int yydebug;
#else
# define YYDPRINTF(Args) ((void) 0)
# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)
# define YY_STACK_PRINT(Bottom, Top)
# define YY_REDUCE_PRINT(Rule)
#endif



#ifndef YYINITDEPTH
# define YYINITDEPTH 200
#endif








#ifndef YYMAXDEPTH
# define YYMAXDEPTH 10000
#endif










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



int yychar;


YYSTYPE yylval;

int yynerrs;








int
yyparse (void)
{
    yy_state_fast_t yystate = 0;

    int yyerrstatus = 0;





    YYPTRDIFF_T yystacksize = YYINITDEPTH;


    yy_state_t yyssa[YYINITDEPTH];
    yy_state_t *yyss = yyssa;
    yy_state_t *yyssp = yyss;


    YYSTYPE yyvsa[YYINITDEPTH];
    YYSTYPE *yyvs = yyvsa;
    YYSTYPE *yyvsp = yyvs;

  int yyn;

  int yyresult;

  yysymbol_kind_t yytoken = YYSYMBOL_YYEMPTY;


  YYSTYPE yyval;



#define YYPOPSTACK(N)   (yyvsp -= (N), yyssp -= (N))



  int yylen = 0;

  YYDPRINTF ((stderr, "Starting parse\n"));

  yychar = YYEMPTY;

  goto yysetstate;





yynewstate:


  yyssp++;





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

      YYPTRDIFF_T yysize = yyssp - yyss + 1;

# if defined yyoverflow
      {



        yy_state_t *yyss1 = yyss;
        YYSTYPE *yyvs1 = yyvs;





        yyoverflow (YY_("memory exhausted"),
                    &yyss1, yysize * YYSIZEOF (*yyssp),
                    &yyvs1, yysize * YYSIZEOF (*yyvsp),
                    &yystacksize);
        yyss = yyss1;
        yyvs = yyvs1;
      }
# else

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
#endif


  if (yystate == YYFINAL)
    YYACCEPT;

  goto yybackup;





yybackup:




  yyn = yypact[yystate];
  if (yypact_value_is_default (yyn))
    goto yydefault;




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




      yychar = YYUNDEF;
      yytoken = YYSYMBOL_YYerror;
      goto yyerrlab1;
    }
  else
    {
      yytoken = YYTRANSLATE (yychar);
      YY_SYMBOL_PRINT ("Next token is", yytoken, &yylval, &yylloc);
    }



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



  if (yyerrstatus)
    yyerrstatus--;


  YY_SYMBOL_PRINT ("Shifting", yytoken, &yylval, &yylloc);
  yystate = yyn;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END


  yychar = YYEMPTY;
  goto yynewstate;





yydefault:
  yyn = yydefact[yystate];
  if (yyn == 0)
    goto yyerrlab;
  goto yyreduce;





yyreduce:

  yylen = yyr2[yyn];









  yyval = yyvsp[1-yylen];


  YY_REDUCE_PRINT (yyn);
  switch (yyn)
    {
  case 2:
#line 191 "mon_parse.y"
                        { (yyval.i) = 0; }
#line 2246 "mon_parse.c"
    break;

  case 3:
#line 192 "mon_parse.y"
                                      { (yyval.i) = 0; }
#line 2252 "mon_parse.c"
    break;

  case 4:
#line 193 "mon_parse.y"
                 { new_cmd = 1; asm_mode = 0;  (yyval.i) = 0; }
#line 2258 "mon_parse.c"
    break;

  case 9:
#line 202 "mon_parse.y"
               { return ERR_EXPECT_END_CMD; }
#line 2264 "mon_parse.c"
    break;

  case 22:
#line 217 "mon_parse.y"
                 { return ERR_BAD_CMD; }
#line 2270 "mon_parse.c"
    break;

  case 23:
#line 221 "mon_parse.y"
                     { mon_bank(e_default_space, NULL); }
#line 2276 "mon_parse.c"
    break;

  case 24:
#line 223 "mon_parse.y"
                     { mon_bank((yyvsp[-1].i), NULL); }
#line 2282 "mon_parse.c"
    break;

  case 25:
#line 225 "mon_parse.y"
                     { mon_bank(e_default_space, (yyvsp[-1].str)); }
#line 2288 "mon_parse.c"
    break;

  case 26:
#line 227 "mon_parse.y"
                     { mon_bank((yyvsp[-3].i), (yyvsp[-1].str)); }
#line 2294 "mon_parse.c"
    break;

  case 27:
#line 229 "mon_parse.y"
                     { mon_jump((yyvsp[-1].a)); }
#line 2300 "mon_parse.c"
    break;

  case 28:
#line 231 "mon_parse.y"
                     { mon_go(); }
#line 2306 "mon_parse.c"
    break;

  case 29:
#line 233 "mon_parse.y"
                     { mon_display_io_regs(0); }
#line 2312 "mon_parse.c"
    break;

  case 30:
#line 235 "mon_parse.y"
                     { mon_display_io_regs((yyvsp[-1].a)); }
#line 2318 "mon_parse.c"
    break;

  case 31:
#line 237 "mon_parse.y"
                     { monitor_cpu_type_set(""); }
#line 2324 "mon_parse.c"
    break;

  case 32:
#line 239 "mon_parse.y"
                     { monitor_cpu_type_set((yyvsp[-1].str)); }
#line 2330 "mon_parse.c"
    break;

  case 33:
#line 241 "mon_parse.y"
                     { mon_cpuhistory(-1, e_invalid_space,  e_invalid_space, e_invalid_space, e_invalid_space, e_invalid_space); }
#line 2336 "mon_parse.c"
    break;

  case 34:
#line 243 "mon_parse.y"
                     { mon_cpuhistory(-1, (yyvsp[-1].i), e_invalid_space, e_invalid_space, e_invalid_space, e_invalid_space); }
#line 2342 "mon_parse.c"
    break;

  case 35:
#line 245 "mon_parse.y"
                     { mon_cpuhistory(-1, (yyvsp[-3].i), (yyvsp[-1].i), e_invalid_space, e_invalid_space, e_invalid_space); }
#line 2348 "mon_parse.c"
    break;

  case 36:
#line 247 "mon_parse.y"
                     { mon_cpuhistory(-1, (yyvsp[-5].i), (yyvsp[-3].i), (yyvsp[-1].i), e_invalid_space, e_invalid_space); }
#line 2354 "mon_parse.c"
    break;

  case 37:
#line 249 "mon_parse.y"
                     { mon_cpuhistory(-1, (yyvsp[-7].i), (yyvsp[-5].i), (yyvsp[-3].i),  (yyvsp[-1].i), e_invalid_space); }
#line 2360 "mon_parse.c"
    break;

  case 38:
#line 251 "mon_parse.y"
                     { mon_cpuhistory(-1, (yyvsp[-9].i), (yyvsp[-7].i), (yyvsp[-5].i),  (yyvsp[-3].i), (yyvsp[-1].i)); }
#line 2366 "mon_parse.c"
    break;

  case 39:
#line 253 "mon_parse.y"
                     { mon_cpuhistory((yyvsp[-1].i), e_invalid_space, e_invalid_space, e_invalid_space, e_invalid_space, e_invalid_space); }
#line 2372 "mon_parse.c"
    break;

  case 40:
#line 255 "mon_parse.y"
                     { mon_cpuhistory((yyvsp[-3].i), (yyvsp[-1].i), e_invalid_space, e_invalid_space, e_invalid_space, e_invalid_space); }
#line 2378 "mon_parse.c"
    break;

  case 41:
#line 257 "mon_parse.y"
                     { mon_cpuhistory((yyvsp[-5].i), (yyvsp[-3].i), (yyvsp[-1].i), e_invalid_space, e_invalid_space, e_invalid_space); }
#line 2384 "mon_parse.c"
    break;

  case 42:
#line 259 "mon_parse.y"
                     { mon_cpuhistory((yyvsp[-7].i), (yyvsp[-5].i), (yyvsp[-3].i), (yyvsp[-1].i), e_invalid_space, e_invalid_space); }
#line 2390 "mon_parse.c"
    break;

  case 43:
#line 261 "mon_parse.y"
                     { mon_cpuhistory((yyvsp[-9].i), (yyvsp[-7].i), (yyvsp[-5].i), (yyvsp[-3].i), (yyvsp[-1].i), e_invalid_space); }
#line 2396 "mon_parse.c"
    break;

  case 44:
#line 263 "mon_parse.y"
                     { mon_cpuhistory((yyvsp[-11].i), (yyvsp[-9].i), (yyvsp[-7].i), (yyvsp[-5].i), (yyvsp[-3].i), (yyvsp[-1].i)); }
#line 2402 "mon_parse.c"
    break;

  case 45:
#line 265 "mon_parse.y"
                     { mon_instruction_return(); }
#line 2408 "mon_parse.c"
    break;

  case 46:
#line 267 "mon_parse.y"
                     { mon_write_snapshot((yyvsp[-1].str),0,0,0); /* FIXME */ }
#line 2414 "mon_parse.c"
    break;

  case 47:
#line 269 "mon_parse.y"
                     { mon_read_snapshot((yyvsp[-1].str), 0); }
#line 2420 "mon_parse.c"
    break;

  case 48:
#line 271 "mon_parse.y"
                     { mon_instructions_step(-1); }
#line 2426 "mon_parse.c"
    break;

  case 49:
#line 273 "mon_parse.y"
                     { mon_instructions_step((yyvsp[-1].i)); }
#line 2432 "mon_parse.c"
    break;

  case 50:
#line 275 "mon_parse.y"
                     { mon_instructions_next(-1); }
#line 2438 "mon_parse.c"
    break;

  case 51:
#line 277 "mon_parse.y"
                     { mon_instructions_next((yyvsp[-1].i)); }
#line 2444 "mon_parse.c"
    break;

  case 52:
#line 279 "mon_parse.y"
                     { mon_stack_up(-1); }
#line 2450 "mon_parse.c"
    break;

  case 53:
#line 281 "mon_parse.y"
                     { mon_stack_up((yyvsp[-1].i)); }
#line 2456 "mon_parse.c"
    break;

  case 54:
#line 283 "mon_parse.y"
                     { mon_stack_down(-1); }
#line 2462 "mon_parse.c"
    break;

  case 55:
#line 285 "mon_parse.y"
                     { mon_stack_down((yyvsp[-1].i)); }
#line 2468 "mon_parse.c"
    break;

  case 56:
#line 287 "mon_parse.y"
                     { mon_display_screen(-1); }
#line 2474 "mon_parse.c"
    break;

  case 57:
#line 289 "mon_parse.y"
                     { mon_display_screen((yyvsp[-1].a)); }
#line 2480 "mon_parse.c"
    break;

  case 58:
#line 291 "mon_parse.y"
                     {
                        mon_out("Warp mode is %s.\n",
                                vsync_get_warp_mode() ? "on" : "off");
                     }
#line 2489 "mon_parse.c"
    break;

  case 59:
#line 296 "mon_parse.y"
                     {
                        vsync_set_warp_mode((((yyvsp[-1].action) == e_TOGGLE) ? (vsync_get_warp_mode() ^ 1) : (yyvsp[-1].action)));
                     }
#line 2497 "mon_parse.c"
    break;

  case 61:
#line 303 "mon_parse.y"
              { (monitor_cpu_for_memspace[default_memspace]->mon_register_print)(default_memspace); }
#line 2503 "mon_parse.c"
    break;

  case 62:
#line 305 "mon_parse.y"
              { (monitor_cpu_for_memspace[(yyvsp[-1].i)]->mon_register_print)((yyvsp[-1].i)); }
#line 2509 "mon_parse.c"
    break;

  case 64:
#line 310 "mon_parse.y"
                    {
                        /* What about the memspace? */
                        mon_playback_commands((yyvsp[-1].str),true);
                    }
#line 2518 "mon_parse.c"
    break;

  case 65:
#line 315 "mon_parse.y"
                    {
                        /* What about the memspace? */
                        mon_playback_commands((yyvsp[-1].str),true);
                    }
#line 2527 "mon_parse.c"
    break;

  case 66:
#line 320 "mon_parse.y"
                    { mon_save_symbols((yyvsp[-3].i), (yyvsp[-1].str)); }
#line 2533 "mon_parse.c"
    break;

  case 67:
#line 322 "mon_parse.y"
                    { mon_save_symbols(e_default_space, (yyvsp[-1].str)); }
#line 2539 "mon_parse.c"
    break;

  case 68:
#line 324 "mon_parse.y"
                    { mon_add_name_to_symbol_table((yyvsp[-3].a), (yyvsp[-1].str)); }
#line 2545 "mon_parse.c"
    break;

  case 69:
#line 326 "mon_parse.y"
                    { mon_remove_name_from_symbol_table(e_default_space, (yyvsp[-1].str)); }
#line 2551 "mon_parse.c"
    break;

  case 70:
#line 328 "mon_parse.y"
                    { mon_remove_name_from_symbol_table((yyvsp[-3].i), (yyvsp[-1].str)); }
#line 2557 "mon_parse.c"
    break;

  case 71:
#line 330 "mon_parse.y"
                    { mon_print_symbol_table((yyvsp[-1].i)); }
#line 2563 "mon_parse.c"
    break;

  case 72:
#line 332 "mon_parse.y"
                    { mon_print_symbol_table(e_default_space); }
#line 2569 "mon_parse.c"
    break;

  case 73:
#line 334 "mon_parse.y"
                    { mon_clear_symbol_table((yyvsp[-1].i)); }
#line 2575 "mon_parse.c"
    break;

  case 74:
#line 336 "mon_parse.y"
                    { mon_clear_symbol_table(e_default_space); }
#line 2581 "mon_parse.c"
    break;

  case 75:
#line 338 "mon_parse.y"
                    {
                        mon_add_name_to_symbol_table((yyvsp[-1].a), mon_prepend_dot_to_name((yyvsp[-3].str)));
                    }
#line 2589 "mon_parse.c"
    break;

  case 76:
#line 342 "mon_parse.y"
                    {
                        mon_add_name_to_symbol_table((yyvsp[-2].a), mon_prepend_dot_to_name((yyvsp[-4].str)));
                    }
#line 2597 "mon_parse.c"
    break;

  case 77:
#line 348 "mon_parse.y"
           { mon_start_assemble_mode((yyvsp[0].a), NULL); }
#line 2603 "mon_parse.c"
    break;

  case 78:
#line 349 "mon_parse.y"
           { }
#line 2609 "mon_parse.c"
    break;

  case 79:
#line 351 "mon_parse.y"
           { mon_start_assemble_mode((yyvsp[-1].a), NULL); }
#line 2615 "mon_parse.c"
    break;

  case 80:
#line 353 "mon_parse.y"
           { mon_disassemble_lines((yyvsp[-1].range)[0], (yyvsp[-1].range)[1]); }
#line 2621 "mon_parse.c"
    break;

  case 81:
#line 355 "mon_parse.y"
           { mon_disassemble_lines(BAD_ADDR, BAD_ADDR); }
#line 2627 "mon_parse.c"
    break;

  case 82:
#line 359 "mon_parse.y"
              { mon_memory_move((yyvsp[-3].range)[0], (yyvsp[-3].range)[1], (yyvsp[-1].a)); }
#line 2633 "mon_parse.c"
    break;

  case 83:
#line 361 "mon_parse.y"
              { mon_memory_compare((yyvsp[-3].range)[0], (yyvsp[-3].range)[1], (yyvsp[-1].a)); }
#line 2639 "mon_parse.c"
    break;

  case 84:
#line 363 "mon_parse.y"
              { mon_memory_fill((yyvsp[-3].range)[0], (yyvsp[-3].range)[1],(unsigned char *)(yyvsp[-1].str)); }
#line 2645 "mon_parse.c"
    break;

  case 85:
#line 365 "mon_parse.y"
              { mon_memory_hunt((yyvsp[-3].range)[0], (yyvsp[-3].range)[1],(unsigned char *)(yyvsp[-1].str)); }
#line 2651 "mon_parse.c"
    break;

  case 86:
#line 367 "mon_parse.y"
              { mon_memory_display((yyvsp[-3].rt), (yyvsp[-1].range)[0], (yyvsp[-1].range)[1], DF_PETSCII); }
#line 2657 "mon_parse.c"
    break;

  case 87:
#line 369 "mon_parse.y"
              { mon_memory_display(default_radix, (yyvsp[-1].range)[0], (yyvsp[-1].range)[1], DF_PETSCII); }
#line 2663 "mon_parse.c"
    break;

  case 88:
#line 371 "mon_parse.y"
              { mon_memory_display(default_radix, BAD_ADDR, BAD_ADDR, DF_PETSCII); }
#line 2669 "mon_parse.c"
    break;

  case 89:
#line 373 "mon_parse.y"
              { mon_memory_display_data((yyvsp[-1].range)[0], (yyvsp[-1].range)[1], 8, 8); }
#line 2675 "mon_parse.c"
    break;

  case 90:
#line 375 "mon_parse.y"
              { mon_memory_display_data(BAD_ADDR, BAD_ADDR, 8, 8); }
#line 2681 "mon_parse.c"
    break;

  case 91:
#line 377 "mon_parse.y"
              { mon_memory_display_data((yyvsp[-1].range)[0], (yyvsp[-1].range)[1], 24, 21); }
#line 2687 "mon_parse.c"
    break;

  case 92:
#line 379 "mon_parse.y"
              { mon_memory_display_data(BAD_ADDR, BAD_ADDR, 24, 21); }
#line 2693 "mon_parse.c"
    break;

  case 93:
#line 381 "mon_parse.y"
              { mon_memory_display(e_text, (yyvsp[-1].range)[0], (yyvsp[-1].range)[1], DF_PETSCII); }
#line 2699 "mon_parse.c"
    break;

  case 94:
#line 383 "mon_parse.y"
              { mon_memory_display(e_text, BAD_ADDR, BAD_ADDR, DF_PETSCII); }
#line 2705 "mon_parse.c"
    break;

  case 95:
#line 385 "mon_parse.y"
              { mon_memory_display(e_text, (yyvsp[-1].range)[0], (yyvsp[-1].range)[1], DF_SCREEN_CODE); }
#line 2711 "mon_parse.c"
    break;

  case 96:
#line 387 "mon_parse.y"
              { mon_memory_display(e_text, BAD_ADDR, BAD_ADDR, DF_SCREEN_CODE); }
#line 2717 "mon_parse.c"
    break;

  case 97:
#line 389 "mon_parse.y"
              { mon_memmap_zap(); }
#line 2723 "mon_parse.c"
    break;

  case 98:
#line 391 "mon_parse.y"
              { mon_memmap_show(-1,BAD_ADDR,BAD_ADDR); }
#line 2729 "mon_parse.c"
    break;

  case 99:
#line 393 "mon_parse.y"
              { mon_memmap_show((yyvsp[-1].i),BAD_ADDR,BAD_ADDR); }
#line 2735 "mon_parse.c"
    break;

  case 100:
#line 395 "mon_parse.y"
              { mon_memmap_show((yyvsp[-2].i),(yyvsp[-1].range)[0],(yyvsp[-1].range)[1]); }
#line 2741 "mon_parse.c"
    break;

  case 101:
#line 397 "mon_parse.y"
              { mon_memmap_save((yyvsp[-3].str),(yyvsp[-1].i)); }
#line 2747 "mon_parse.c"
    break;

  case 102:
#line 401 "mon_parse.y"
                  {
                      if ((yyvsp[-3].i)) {
                          temp = mon_breakpoint_add_checkpoint((yyvsp[-2].range)[0], (yyvsp[-2].range)[1], TRUE, (yyvsp[-3].i), FALSE, TRUE);
                      } else {
                          temp = mon_breakpoint_add_checkpoint((yyvsp[-2].range)[0], (yyvsp[-2].range)[1], TRUE, e_exec, FALSE, TRUE);
                      }
                      mon_breakpoint_set_checkpoint_condition(temp, (yyvsp[-1].cond_node));
                  }
#line 2760 "mon_parse.c"
    break;

  case 103:
#line 410 "mon_parse.y"
                  { mon_breakpoint_print_checkpoints(); }
#line 2766 "mon_parse.c"
    break;

  case 104:
#line 413 "mon_parse.y"
                  {
                      mon_breakpoint_add_checkpoint((yyvsp[-1].range)[0], (yyvsp[-1].range)[1], TRUE, e_exec, TRUE, TRUE);
                  }
#line 2774 "mon_parse.c"
    break;

  case 105:
#line 417 "mon_parse.y"
                  { mon_breakpoint_print_checkpoints(); }
#line 2780 "mon_parse.c"
    break;

  case 106:
#line 420 "mon_parse.y"
                  {
                      if ((yyvsp[-3].i)) {
                          temp = mon_breakpoint_add_checkpoint((yyvsp[-2].range)[0], (yyvsp[-2].range)[1], TRUE, (yyvsp[-3].i), FALSE, TRUE);
                      } else {
                          temp = mon_breakpoint_add_checkpoint((yyvsp[-2].range)[0], (yyvsp[-2].range)[1], TRUE, e_load | e_store, FALSE, TRUE);
                      }
                      mon_breakpoint_set_checkpoint_condition(temp, (yyvsp[-1].cond_node));
                  }
#line 2793 "mon_parse.c"
    break;

  case 107:
#line 429 "mon_parse.y"
                  { mon_breakpoint_print_checkpoints(); }
#line 2799 "mon_parse.c"
    break;

  case 108:
#line 432 "mon_parse.y"
                  {
                      if ((yyvsp[-3].i)) {
                          temp = mon_breakpoint_add_checkpoint((yyvsp[-2].range)[0], (yyvsp[-2].range)[1], FALSE, (yyvsp[-3].i), FALSE, TRUE);
                      } else {
                          temp = mon_breakpoint_add_checkpoint((yyvsp[-2].range)[0], (yyvsp[-2].range)[1], FALSE, e_exec | e_load | e_store, FALSE, TRUE);
                      }
                      mon_breakpoint_set_checkpoint_condition(temp, (yyvsp[-1].cond_node));
                  }
#line 2812 "mon_parse.c"
    break;

  case 109:
#line 441 "mon_parse.y"
                  { mon_breakpoint_print_checkpoints(); }
#line 2818 "mon_parse.c"
    break;

  case 110:
#line 446 "mon_parse.y"
                          { mon_breakpoint_switch_checkpoint(e_ON, (yyvsp[-1].i)); }
#line 2824 "mon_parse.c"
    break;

  case 111:
#line 448 "mon_parse.y"
                          { mon_breakpoint_switch_checkpoint(e_ON, -1); }
#line 2830 "mon_parse.c"
    break;

  case 112:
#line 450 "mon_parse.y"
                          { mon_breakpoint_switch_checkpoint(e_OFF, (yyvsp[-1].i)); }
#line 2836 "mon_parse.c"
    break;

  case 113:
#line 452 "mon_parse.y"
                          { mon_breakpoint_switch_checkpoint(e_OFF, -1); }
#line 2842 "mon_parse.c"
    break;

  case 114:
#line 454 "mon_parse.y"
                          { mon_breakpoint_set_ignore_count((yyvsp[-1].i), -1); }
#line 2848 "mon_parse.c"
    break;

  case 115:
#line 456 "mon_parse.y"
                          { mon_breakpoint_set_ignore_count((yyvsp[-3].i), (yyvsp[-1].i)); }
#line 2854 "mon_parse.c"
    break;

  case 116:
#line 458 "mon_parse.y"
                          { mon_breakpoint_delete_checkpoint((yyvsp[-1].i)); }
#line 2860 "mon_parse.c"
    break;

  case 117:
#line 460 "mon_parse.y"
                          { mon_breakpoint_delete_checkpoint(-1); }
#line 2866 "mon_parse.c"
    break;

  case 118:
#line 462 "mon_parse.y"
                          { mon_breakpoint_set_checkpoint_condition((yyvsp[-3].i), (yyvsp[-1].cond_node)); }
#line 2872 "mon_parse.c"
    break;

  case 119:
#line 464 "mon_parse.y"
                          { mon_breakpoint_set_checkpoint_command((yyvsp[-3].i), (yyvsp[-1].str)); }
#line 2878 "mon_parse.c"
    break;

  case 120:
#line 466 "mon_parse.y"
                          { return ERR_EXPECT_STRING; }
#line 2884 "mon_parse.c"
    break;

  case 121:
#line 470 "mon_parse.y"
                     { sidefx = (((yyvsp[-1].action) == e_TOGGLE) ? (sidefx ^ 1) : (yyvsp[-1].action)); }
#line 2890 "mon_parse.c"
    break;

  case 122:
#line 472 "mon_parse.y"
                     {
                         mon_out("I/O side effects are %s\n",
                                   sidefx ? "enabled" : "disabled");
                     }
#line 2899 "mon_parse.c"
    break;

  case 123:
#line 477 "mon_parse.y"
                     { 
                         break_on_dummy_access = (((yyvsp[-1].action) == e_TOGGLE) ? (break_on_dummy_access ^ 1) : (yyvsp[-1].action)); 
                         /* FIXME: some day we might want to toggle the break-on-dummy-access 
                                   per MEMSPACE, for now its a global option */                         
                         mon_breakpoint_set_dummy_state(e_default_space, break_on_dummy_access);
                     }
#line 2910 "mon_parse.c"
    break;

  case 124:
#line 484 "mon_parse.y"
                     {
                         mon_out("Checkpoints will %strigger on dummy accesses.\n",
                                   break_on_dummy_access ? "" : "not ");
                         /* FIXME: some day we might want to toggle the break-on-dummy-access 
                                   per MEMSPACE, for now its a global option */                         
                         mon_breakpoint_set_dummy_state(e_default_space, break_on_dummy_access);
                     }
#line 2922 "mon_parse.c"
    break;

  case 125:
#line 492 "mon_parse.y"
                     { 
                        int logenabled;
                        resources_get_int("MonitorLogEnabled", &logenabled);
                        logenabled = (((yyvsp[-1].action) == e_TOGGLE) ? (logenabled ^ 1) : (yyvsp[-1].action));
                        resources_set_int("MonitorLogEnabled", logenabled);
                     }
#line 2933 "mon_parse.c"
    break;

  case 126:
#line 499 "mon_parse.y"
                     {
                         int logenabled;
                         const char *logfilename;
                         resources_get_int("MonitorLogEnabled", &logenabled);
                         resources_get_string("MonitorLogFileName", &logfilename);
                         if (logenabled) {
                            mon_out("Logging to '%s' is enabled.\n", logfilename);
                         } else {
                            mon_out("Logging is disabled.\n");
                         }
                     }
#line 2949 "mon_parse.c"
    break;

  case 127:
#line 511 "mon_parse.y"
                     { 
                        resources_set_string("MonitorLogFileName", (yyvsp[-1].str));
                     }
#line 2957 "mon_parse.c"
    break;

  case 128:
#line 515 "mon_parse.y"
                     { default_radix = (yyvsp[-1].rt); }
#line 2963 "mon_parse.c"
    break;

  case 129:
#line 517 "mon_parse.y"
                     {
                         const char *p;

                         if (default_radix == e_hexadecimal)
                             p = "Hexadecimal";
                         else if (default_radix == e_decimal)
                             p = "Decimal";
                         else if (default_radix == e_octal)
                             p = "Octal";
                         else if (default_radix == e_binary)
                             p = "Binary";
                         else
                             p = "Unknown";

                         mon_out("Default radix is %s\n", p);
                     }
#line 2984 "mon_parse.c"
    break;

  case 130:
#line 535 "mon_parse.y"
                     { monitor_change_device(e_default_space); }
#line 2990 "mon_parse.c"
    break;

  case 131:
#line 537 "mon_parse.y"
                     { monitor_change_device((yyvsp[-1].i)); }
#line 2996 "mon_parse.c"
    break;

  case 132:
#line 539 "mon_parse.y"
                     { mon_export(); }
#line 3002 "mon_parse.c"
    break;

  case 133:
#line 541 "mon_parse.y"
                     { mon_quit(); YYACCEPT; }
#line 3008 "mon_parse.c"
    break;

  case 134:
#line 543 "mon_parse.y"
                     { mon_exit(); YYACCEPT; }
#line 3014 "mon_parse.c"
    break;

  case 135:
#line 545 "mon_parse.y"
                     { mon_maincpu_trace(); }
#line 3020 "mon_parse.c"
    break;

  case 136:
#line 547 "mon_parse.y"
                     { mon_maincpu_toggle_trace((yyvsp[-1].action)); }
#line 3026 "mon_parse.c"
    break;

  case 137:
#line 551 "mon_parse.y"
                    { mon_drive_execute_disk_cmd((yyvsp[-1].str)); }
#line 3032 "mon_parse.c"
    break;

  case 138:
#line 553 "mon_parse.y"
                    { mon_out("\t%d\n",(yyvsp[-1].i)); }
#line 3038 "mon_parse.c"
    break;

  case 139:
#line 555 "mon_parse.y"
                    { mon_command_print_help(NULL); }
#line 3044 "mon_parse.c"
    break;

  case 140:
#line 557 "mon_parse.y"
                    { mon_command_print_help((yyvsp[-1].str)); }
#line 3050 "mon_parse.c"
    break;

  case 141:
#line 559 "mon_parse.y"
                    { mon_print_convert((yyvsp[-1].i)); }
#line 3056 "mon_parse.c"
    break;

  case 142:
#line 561 "mon_parse.y"
                    { mon_change_dir((yyvsp[-1].str)); }
#line 3062 "mon_parse.c"
    break;

  case 143:
#line 563 "mon_parse.y"
                    { mon_keyboard_feed((yyvsp[-1].str)); }
#line 3068 "mon_parse.c"
    break;

  case 144:
#line 565 "mon_parse.y"
                    { mon_backtrace(); }
#line 3074 "mon_parse.c"
    break;

  case 145:
#line 567 "mon_parse.y"
                     { mon_show_dir((yyvsp[-1].str)); }
#line 3080 "mon_parse.c"
    break;

  case 146:
#line 569 "mon_parse.y"
                     { mon_show_pwd(); }
#line 3086 "mon_parse.c"
    break;

  case 147:
#line 571 "mon_parse.y"
                    { mon_make_dir((yyvsp[-1].str)); }
#line 3092 "mon_parse.c"
    break;

  case 148:
#line 573 "mon_parse.y"
                    { mon_remove_dir((yyvsp[-1].str)); }
#line 3098 "mon_parse.c"
    break;

  case 149:
#line 575 "mon_parse.y"
                    { mon_screenshot_save((yyvsp[-1].str),-1); }
#line 3104 "mon_parse.c"
    break;

  case 150:
#line 577 "mon_parse.y"
                    { mon_screenshot_save((yyvsp[-3].str),(yyvsp[-1].i)); }
#line 3110 "mon_parse.c"
    break;

  case 151:
#line 579 "mon_parse.y"
                    { mon_resource_get((yyvsp[-1].str)); }
#line 3116 "mon_parse.c"
    break;

  case 152:
#line 581 "mon_parse.y"
                    { mon_resource_set((yyvsp[-2].str),(yyvsp[-1].str)); }
#line 3122 "mon_parse.c"
    break;

  case 153:
#line 583 "mon_parse.y"
                    { resources_load((yyvsp[-1].str)); }
#line 3128 "mon_parse.c"
    break;

  case 154:
#line 585 "mon_parse.y"
                    { resources_save((yyvsp[-1].str)); }
#line 3134 "mon_parse.c"
    break;

  case 155:
#line 587 "mon_parse.y"
                    { mon_reset_machine(-1); }
#line 3140 "mon_parse.c"
    break;

  case 156:
#line 589 "mon_parse.y"
                    { mon_reset_machine((yyvsp[-1].i)); }
#line 3146 "mon_parse.c"
    break;

  case 157:
#line 591 "mon_parse.y"
                    { mon_tape_ctrl(TAPEPORT_PORT_1, (yyvsp[-1].i)); }
#line 3152 "mon_parse.c"
    break;

  case 158:
#line 593 "mon_parse.y"
                    { mon_tape_offs(TAPEPORT_PORT_1, -1); }
#line 3158 "mon_parse.c"
    break;

  case 159:
#line 595 "mon_parse.y"
                    { mon_tape_offs(TAPEPORT_PORT_1, (yyvsp[-1].i)); }
#line 3164 "mon_parse.c"
    break;

  case 160:
#line 597 "mon_parse.y"
                    { mon_cart_freeze(); }
#line 3170 "mon_parse.c"
    break;

  case 161:
#line 599 "mon_parse.y"
                    { mon_userport_set_output((yyvsp[-1].i)); }
#line 3176 "mon_parse.c"
    break;

  case 162:
#line 601 "mon_parse.y"
                    { mon_userport_get_output(); }
#line 3182 "mon_parse.c"
    break;

  case 163:
#line 603 "mon_parse.y"
                    { mon_joyport_set_output((yyvsp[-2].i), (yyvsp[-1].i)); }
#line 3188 "mon_parse.c"
    break;

  case 164:
#line 605 "mon_parse.y"
                    { mon_joyport_get_output((yyvsp[-1].i)); }
#line 3194 "mon_parse.c"
    break;

  case 165:
#line 607 "mon_parse.y"
                    { mon_keymatrix_show(); }
#line 3200 "mon_parse.c"
    break;

  case 166:
#line 609 "mon_parse.y"
                    { mon_keymatrix_clear(); }
#line 3206 "mon_parse.c"
    break;

  case 167:
#line 611 "mon_parse.y"
                    { mon_keymatrix_set((yyvsp[-2].i), (yyvsp[-1].i), e_ON, 0); }
#line 3212 "mon_parse.c"
    break;

  case 168:
#line 613 "mon_parse.y"
                    { mon_keymatrix_set((yyvsp[-3].i), (yyvsp[-2].i), e_ON, (yyvsp[-1].i)); }
#line 3218 "mon_parse.c"
    break;

  case 169:
#line 615 "mon_parse.y"
                    { mon_keymatrix_set((yyvsp[-3].i), (yyvsp[-2].i), (yyvsp[-1].action), 0); }
#line 3224 "mon_parse.c"
    break;

  case 170:
#line 617 "mon_parse.y"
                    { mon_keymatrix_restore(e_ON, 0); }
#line 3230 "mon_parse.c"
    break;

  case 171:
#line 619 "mon_parse.y"
                    { mon_keymatrix_restore(e_ON, (yyvsp[-1].i)); }
#line 3236 "mon_parse.c"
    break;

  case 172:
#line 621 "mon_parse.y"
                    { mon_keymatrix_restore((yyvsp[-1].action), 0); }
#line 3242 "mon_parse.c"
    break;

  case 173:
#line 623 "mon_parse.y"
                    { mon_joystick_show(); }
#line 3248 "mon_parse.c"
    break;

  case 174:
#line 625 "mon_parse.y"
                    { mon_joystick_clear(); }
#line 3254 "mon_parse.c"
    break;

  case 175:
#line 627 "mon_parse.y"
                    { mon_joystick_set((yyvsp[-2].i), (yyvsp[-1].i), 0); }
#line 3260 "mon_parse.c"
    break;

  case 176:
#line 629 "mon_parse.y"
                    { mon_joystick_set((yyvsp[-3].i), (yyvsp[-2].i), (yyvsp[-1].i)); }
#line 3266 "mon_parse.c"
    break;

  case 177:
#line 631 "mon_parse.y"
                     { }
#line 3272 "mon_parse.c"
    break;

  case 178:
#line 633 "mon_parse.y"
                     { mon_stopwatch_reset(); }
#line 3278 "mon_parse.c"
    break;

  case 179:
#line 635 "mon_parse.y"
                     { mon_stopwatch_show(default_memspace, "Stopwatch: ", "\n"); }
#line 3284 "mon_parse.c"
    break;

  case 180:
#line 637 "mon_parse.y"
                     { mon_profile_action((yyvsp[-1].action)); }
#line 3290 "mon_parse.c"
    break;

  case 181:
#line 639 "mon_parse.y"
                     { mon_profile(); }
#line 3296 "mon_parse.c"
    break;

  case 182:
#line 641 "mon_parse.y"
                     { mon_profile_flat((yyvsp[-1].i)); }
#line 3302 "mon_parse.c"
    break;

  case 183:
#line 643 "mon_parse.y"
                     { mon_profile_graph((yyvsp[-1].i), -1); }
#line 3308 "mon_parse.c"
    break;

  case 184:
#line 645 "mon_parse.y"
                     { mon_profile_graph((yyvsp[-3].i), (yyvsp[-1].i)); }
#line 3314 "mon_parse.c"
    break;

  case 185:
#line 647 "mon_parse.y"
                     { mon_profile_func((yyvsp[-1].a)); }
#line 3320 "mon_parse.c"
    break;

  case 186:
#line 649 "mon_parse.y"
                     { mon_profile_disass((yyvsp[-1].a)); }
#line 3326 "mon_parse.c"
    break;

  case 187:
#line 651 "mon_parse.y"
                     { mon_profile_clear((yyvsp[-1].a)); }
#line 3332 "mon_parse.c"
    break;

  case 188:
#line 653 "mon_parse.y"
                     { mon_profile_disass_context((yyvsp[-1].i)); }
#line 3338 "mon_parse.c"
    break;

  case 189:
#line 657 "mon_parse.y"
            { mon_file_load((yyvsp[-3].str), (yyvsp[-2].i), (yyvsp[-1].a), FALSE, FALSE); }
#line 3344 "mon_parse.c"
    break;

  case 190:
#line 659 "mon_parse.y"
            { mon_file_load((yyvsp[-3].str), (yyvsp[-2].i), (yyvsp[-1].a), FALSE, TRUE); }
#line 3350 "mon_parse.c"
    break;

  case 191:
#line 661 "mon_parse.y"
            { mon_file_load((yyvsp[-3].str), (yyvsp[-2].i), (yyvsp[-1].a), TRUE, FALSE); }
#line 3356 "mon_parse.c"
    break;

  case 192:
#line 663 "mon_parse.y"
            { return ERR_EXPECT_ADDRESS; }
#line 3362 "mon_parse.c"
    break;

  case 193:
#line 665 "mon_parse.y"
            { mon_file_save((yyvsp[-3].str), (yyvsp[-2].i), (yyvsp[-1].range)[0], (yyvsp[-1].range)[1], FALSE); }
#line 3368 "mon_parse.c"
    break;

  case 194:
#line 667 "mon_parse.y"
            { return ERR_EXPECT_DEVICE_NUM; }
#line 3374 "mon_parse.c"
    break;

  case 195:
#line 669 "mon_parse.y"
            { return ERR_EXPECT_ADDRESS; }
#line 3380 "mon_parse.c"
    break;

  case 196:
#line 671 "mon_parse.y"
            { mon_file_save((yyvsp[-3].str), (yyvsp[-2].i), (yyvsp[-1].range)[0], (yyvsp[-1].range)[1], TRUE); }
#line 3386 "mon_parse.c"
    break;

  case 197:
#line 673 "mon_parse.y"
            { return ERR_EXPECT_ADDRESS; }
#line 3392 "mon_parse.c"
    break;

  case 198:
#line 675 "mon_parse.y"
            { mon_file_verify((yyvsp[-3].str),(yyvsp[-2].i),(yyvsp[-1].a),FALSE); }
#line 3398 "mon_parse.c"
    break;

  case 199:
#line 677 "mon_parse.y"
            { mon_file_verify((yyvsp[-3].str),(yyvsp[-2].i),(yyvsp[-1].a),TRUE); }
#line 3404 "mon_parse.c"
    break;

  case 200:
#line 679 "mon_parse.y"
            { return ERR_EXPECT_ADDRESS; }
#line 3410 "mon_parse.c"
    break;

  case 201:
#line 681 "mon_parse.y"
            { mon_drive_block_cmd(0,(yyvsp[-3].i),(yyvsp[-2].i),(yyvsp[-1].a)); }
#line 3416 "mon_parse.c"
    break;

  case 202:
#line 683 "mon_parse.y"
            { mon_drive_block_cmd(1,(yyvsp[-3].i),(yyvsp[-2].i),(yyvsp[-1].a)); }
#line 3422 "mon_parse.c"
    break;

  case 203:
#line 685 "mon_parse.y"
            { mon_drive_list(-1); }
#line 3428 "mon_parse.c"
    break;

  case 204:
#line 687 "mon_parse.y"
            { mon_drive_list((yyvsp[-1].i)); }
#line 3434 "mon_parse.c"
    break;

  case 205:
#line 689 "mon_parse.y"
            { mon_attach((yyvsp[-2].str),(yyvsp[-1].i)); }
#line 3440 "mon_parse.c"
    break;

  case 206:
#line 691 "mon_parse.y"
            { mon_detach((yyvsp[-1].i)); }
#line 3446 "mon_parse.c"
    break;

  case 207:
#line 693 "mon_parse.y"
            { mon_autostart((yyvsp[-1].str),0,1); }
#line 3452 "mon_parse.c"
    break;

  case 208:
#line 695 "mon_parse.y"
            { mon_autostart((yyvsp[-3].str),(yyvsp[-1].i),1); }
#line 3458 "mon_parse.c"
    break;

  case 209:
#line 697 "mon_parse.y"
            { mon_autostart((yyvsp[-1].str),0,0); }
#line 3464 "mon_parse.c"
    break;

  case 210:
#line 699 "mon_parse.y"
            { mon_autostart((yyvsp[-3].str),(yyvsp[-1].i),0); }
#line 3470 "mon_parse.c"
    break;

  case 211:
#line 703 "mon_parse.y"
                { mon_record_commands((yyvsp[-1].str)); }
#line 3476 "mon_parse.c"
    break;

  case 212:
#line 705 "mon_parse.y"
                { mon_end_recording(); }
#line 3482 "mon_parse.c"
    break;

  case 213:
#line 707 "mon_parse.y"
                { mon_playback_commands((yyvsp[-1].str),true); }
#line 3488 "mon_parse.c"
    break;

  case 214:
#line 711 "mon_parse.y"
                  { mon_memory_fill((yyvsp[-2].a), BAD_ADDR, (unsigned char *)(yyvsp[-1].str)); }
#line 3494 "mon_parse.c"
    break;

  case 215:
#line 713 "mon_parse.y"
                  { printf("Not yet.\n"); }
#line 3500 "mon_parse.c"
    break;

  case 216:
#line 717 "mon_parse.y"
                     {
#if YYDEBUG
                     yydebug = 1;
#endif
                     }
#line 3510 "mon_parse.c"
    break;

  case 217:
#line 724 "mon_parse.y"
                    { (yyval.str) = (yyvsp[0].str); }
#line 3516 "mon_parse.c"
    break;

  case 218:
#line 727 "mon_parse.y"
                        { (yyval.str) = (yyvsp[0].str); }
#line 3522 "mon_parse.c"
    break;

  case 219:
#line 728 "mon_parse.y"
                    { (yyval.str) = NULL; }
#line 3528 "mon_parse.c"
    break;

  case 220:
#line 731 "mon_parse.y"
                                { (yyval.str) = (yyvsp[0].str); }
#line 3534 "mon_parse.c"
    break;

  case 222:
#line 735 "mon_parse.y"
                { return ERR_EXPECT_FILENAME; }
#line 3540 "mon_parse.c"
    break;

  case 224:
#line 739 "mon_parse.y"
              { return ERR_EXPECT_DEVICE_NUM; }
#line 3546 "mon_parse.c"
    break;

  case 225:
#line 742 "mon_parse.y"
                      { (yyval.i) = (yyvsp[-1].i) | (yyvsp[0].i); }
#line 3552 "mon_parse.c"
    break;

  case 226:
#line 743 "mon_parse.y"
               { (yyval.i) = (yyvsp[0].i); }
#line 3558 "mon_parse.c"
    break;

  case 227:
#line 746 "mon_parse.y"
                   { (yyval.i) = (yyvsp[0].i); }
#line 3564 "mon_parse.c"
    break;

  case 228:
#line 747 "mon_parse.y"
            { (yyval.i) = 0; }
#line 3570 "mon_parse.c"
    break;

  case 229:
#line 750 "mon_parse.y"
                                {
                                    if (!mon_register_valid(default_memspace, (yyvsp[0].reg))) {
                                        return ERR_INVALID_REGISTER;
                                    }
                                    (yyval.i) = new_reg(default_memspace, (yyvsp[0].reg));
                                }
#line 3581 "mon_parse.c"
    break;

  case 230:
#line 756 "mon_parse.y"
                                {
                                    if (!mon_register_valid((yyvsp[-1].i), (yyvsp[0].reg))) {
                                        return ERR_INVALID_REGISTER;
                                    }
                                    (yyval.i) = new_reg((yyvsp[-1].i), (yyvsp[0].reg));
                                }
#line 3592 "mon_parse.c"
    break;

  case 233:
#line 769 "mon_parse.y"
          { (monitor_cpu_for_memspace[reg_memspace((yyvsp[-2].i))]->mon_register_set_val)(reg_memspace((yyvsp[-2].i)), reg_regid((yyvsp[-2].i)), (uint16_t) (yyvsp[0].i)); }
#line 3598 "mon_parse.c"
    break;

  case 234:
#line 772 "mon_parse.y"
                      { (yyval.i) = (yyvsp[0].i); }
#line 3604 "mon_parse.c"
    break;

  case 235:
#line 773 "mon_parse.y"
                   { return ERR_EXPECT_CHECKNUM; }
#line 3610 "mon_parse.c"
    break;

  case 236:
#line 776 "mon_parse.y"
                          { (yyval.i) = (yyvsp[0].i); }
#line 3616 "mon_parse.c"
    break;

  case 237:
#line 777 "mon_parse.y"
                 { (yyval.i) = -1; }
#line 3622 "mon_parse.c"
    break;

  case 239:
#line 781 "mon_parse.y"
                           { (yyval.range)[0] = (yyvsp[0].a); (yyval.range)[1] = BAD_ADDR; }
#line 3628 "mon_parse.c"
    break;

  case 240:
#line 784 "mon_parse.y"
                                       { (yyval.range)[0] = (yyvsp[-2].a); (yyval.range)[1] = (yyvsp[0].a); }
#line 3634 "mon_parse.c"
    break;

  case 241:
#line 786 "mon_parse.y"
               { if (resolve_range(e_default_space, (yyval.range), (yyvsp[0].str))) return ERR_ADDR_TOO_BIG; }
#line 3640 "mon_parse.c"
    break;

  case 242:
#line 788 "mon_parse.y"
               { if (resolve_range((yyvsp[-2].i), (yyval.range), (yyvsp[0].str))) return ERR_ADDR_TOO_BIG; }
#line 3646 "mon_parse.c"
    break;

  case 243:
#line 791 "mon_parse.y"
                             { (yyval.a) = (yyvsp[0].a); }
#line 3652 "mon_parse.c"
    break;

  case 244:
#line 792 "mon_parse.y"
             { (yyval.a) = BAD_ADDR; }
#line 3658 "mon_parse.c"
    break;

  case 245:
#line 796 "mon_parse.y"
         {
             (yyval.a) = new_addr(e_default_space,(yyvsp[0].i));
             if (opt_asm) new_cmd = asm_mode = 1;
         }
#line 3667 "mon_parse.c"
    break;

  case 246:
#line 801 "mon_parse.y"
         {
             (yyval.a) = new_addr((yyvsp[-2].i), (yyvsp[0].i));
             if (opt_asm) new_cmd = asm_mode = 1;
         }
#line 3676 "mon_parse.c"
    break;

  case 247:
#line 806 "mon_parse.y"
         {
             temp = mon_symbol_table_lookup_addr(e_default_space, (yyvsp[0].str));
             if (temp >= 0)
                 (yyval.a) = new_addr(e_default_space, temp);
             else
                 return ERR_UNDEFINED_LABEL;
         }
#line 3688 "mon_parse.c"
    break;

  case 250:
#line 819 "mon_parse.y"
                   { (yyval.i) = e_comp_space; }
#line 3694 "mon_parse.c"
    break;

  case 251:
#line 820 "mon_parse.y"
                    { (yyval.i) = e_disk8_space; }
#line 3700 "mon_parse.c"
    break;

  case 252:
#line 821 "mon_parse.y"
                    { (yyval.i) = e_disk9_space; }
#line 3706 "mon_parse.c"
    break;

  case 253:
#line 822 "mon_parse.y"
                     { (yyval.i) = e_disk10_space; }
#line 3712 "mon_parse.c"
    break;

  case 254:
#line 823 "mon_parse.y"
                     { (yyval.i) = e_disk11_space; }
#line 3718 "mon_parse.c"
    break;

  case 255:
#line 826 "mon_parse.y"
                { (yyval.i) = (yyvsp[0].i); if (!CHECK_ADDR((yyvsp[0].i))) return ERR_ADDR_TOO_BIG; }
#line 3724 "mon_parse.c"
    break;

  case 256:
#line 828 "mon_parse.y"
                { (yyval.i) = (yyvsp[0].i); }
#line 3730 "mon_parse.c"
    break;

  case 257:
#line 853 "mon_parse.y"
                                      { (yyval.i) = (yyvsp[-2].i) + (yyvsp[0].i); }
#line 3736 "mon_parse.c"
    break;

  case 258:
#line 854 "mon_parse.y"
                                      { (yyval.i) = (yyvsp[-2].i) - (yyvsp[0].i); }
#line 3742 "mon_parse.c"
    break;

  case 259:
#line 855 "mon_parse.y"
                                      { (yyval.i) = (yyvsp[-2].i) * (yyvsp[0].i); }
#line 3748 "mon_parse.c"
    break;

  case 260:
#line 856 "mon_parse.y"
                                      { (yyval.i) = ((yyvsp[0].i)) ? ((yyvsp[-2].i) / (yyvsp[0].i)) : 1; }
#line 3754 "mon_parse.c"
    break;

  case 261:
#line 857 "mon_parse.y"
                               { (yyval.i) = (yyvsp[-1].i); }
#line 3760 "mon_parse.c"
    break;

  case 262:
#line 858 "mon_parse.y"
                                 { return ERR_MISSING_CLOSE_PAREN; }
#line 3766 "mon_parse.c"
    break;

  case 263:
#line 859 "mon_parse.y"
                  { (yyval.i) = (yyvsp[0].i); }
#line 3772 "mon_parse.c"
    break;

  case 264:
#line 862 "mon_parse.y"
                               { (yyval.cond_node) = (yyvsp[0].cond_node); }
#line 3778 "mon_parse.c"
    break;

  case 265:
#line 863 "mon_parse.y"
                  { (yyval.cond_node) = 0; }
#line 3784 "mon_parse.c"
    break;

  case 266:
#line 866 "mon_parse.y"
           {
               (yyval.cond_node) = new_cond; (yyval.cond_node)->is_parenthized = FALSE;
               (yyval.cond_node)->child1 = (yyvsp[-2].cond_node); (yyval.cond_node)->child2 = (yyvsp[0].cond_node); (yyval.cond_node)->operation = (yyvsp[-1].cond_op);
           }
#line 3793 "mon_parse.c"
    break;

  case 267:
#line 871 "mon_parse.y"
           { return ERR_INCOMPLETE_COND_OP; }
#line 3799 "mon_parse.c"
    break;

  case 268:
#line 873 "mon_parse.y"
           { (yyval.cond_node) = (yyvsp[-1].cond_node); (yyval.cond_node)->is_parenthized = TRUE; }
#line 3805 "mon_parse.c"
    break;

  case 269:
#line 875 "mon_parse.y"
           { return ERR_MISSING_CLOSE_PAREN; }
#line 3811 "mon_parse.c"
    break;

  case 270:
#line 877 "mon_parse.y"
           { (yyval.cond_node) = (yyvsp[0].cond_node); }
#line 3817 "mon_parse.c"
    break;

  case 271:
#line 880 "mon_parse.y"
                          { (yyval.cond_node) = new_cond;
                            (yyval.cond_node)->operation = e_INV;
                            (yyval.cond_node)->is_parenthized = FALSE;
                            (yyval.cond_node)->reg_num = (yyvsp[0].i); (yyval.cond_node)->is_reg = TRUE; (yyval.cond_node)->banknum=-1;
                            (yyval.cond_node)->child1 = NULL; (yyval.cond_node)->child2 = NULL;
                          }
#line 3828 "mon_parse.c"
    break;

  case 272:
#line 886 "mon_parse.y"
                          { (yyval.cond_node) = new_cond;
                            (yyval.cond_node)->operation = e_INV;
                            (yyval.cond_node)->is_parenthized = FALSE;
                            (yyval.cond_node)->value = (yyvsp[0].i); (yyval.cond_node)->is_reg = FALSE; (yyval.cond_node)->banknum=-1;
                            (yyval.cond_node)->child1 = NULL; (yyval.cond_node)->child2 = NULL;
                          }
#line 3839 "mon_parse.c"
    break;

  case 273:
#line 893 "mon_parse.y"
                                                             {
                            (yyval.cond_node) = new_cond;
                            (yyval.cond_node)->operation = e_INV;
                            (yyval.cond_node)->is_parenthized = FALSE;
                            (yyval.cond_node)->banknum = mon_banknum_from_bank(e_default_space, (yyvsp[-4].str));
                            if ((yyval.cond_node)->banknum < 0) {
                                return ERR_ILLEGAL_INPUT;
                            }
                            (yyval.cond_node)->value = 0;
                            (yyval.cond_node)->is_reg = FALSE;
                            (yyval.cond_node)->child1 = (yyvsp[-1].cond_node);
                            (yyval.cond_node)->child2 = NULL;
                        }
#line 3857 "mon_parse.c"
    break;

  case 274:
#line 906 "mon_parse.y"
                                           {
                            (yyval.cond_node) = new_cond;
                            (yyval.cond_node)->operation = e_INV;
                            (yyval.cond_node)->is_parenthized = FALSE;
                            (yyval.cond_node)->banknum = mon_banknum_from_bank(e_default_space, (yyvsp[-2].str));
                            if ((yyval.cond_node)->banknum < 0) {
                                return ERR_ILLEGAL_INPUT;
                            }
                            (yyval.cond_node)->value = (yyvsp[0].a);
                            (yyval.cond_node)->is_reg = FALSE;
                            (yyval.cond_node)->child1 = NULL; (yyval.cond_node)->child2 = NULL;  
                        }
#line 3874 "mon_parse.c"
    break;

  case 277:
#line 924 "mon_parse.y"
                     { mon_add_number_to_buffer((yyvsp[0].i)); }
#line 3880 "mon_parse.c"
    break;

  case 278:
#line 925 "mon_parse.y"
                     { mon_add_string_to_buffer((yyvsp[0].str)); }
#line 3886 "mon_parse.c"
    break;

  case 281:
#line 932 "mon_parse.y"
                     { mon_add_number_to_buffer((yyvsp[0].i)); }
#line 3892 "mon_parse.c"
    break;

  case 282:
#line 933 "mon_parse.y"
                     { mon_add_number_masked_to_buffer((yyvsp[0].i), 0x00); }
#line 3898 "mon_parse.c"
    break;

  case 283:
#line 934 "mon_parse.y"
                     { mon_add_string_to_buffer((yyvsp[0].str)); }
#line 3904 "mon_parse.c"
    break;

  case 284:
#line 937 "mon_parse.y"
              { (yyval.i) = (yyvsp[0].i); }
#line 3910 "mon_parse.c"
    break;

  case 285:
#line 938 "mon_parse.y"
                { (yyval.i) = (monitor_cpu_for_memspace[reg_memspace((yyvsp[0].i))]->mon_register_get_val)(reg_memspace((yyvsp[0].i)), reg_regid((yyvsp[0].i))); }
#line 3916 "mon_parse.c"
    break;

  case 286:
#line 941 "mon_parse.y"
                   { (yyval.i) = (yyvsp[0].i); }
#line 3922 "mon_parse.c"
    break;

  case 287:
#line 942 "mon_parse.y"
                         { (yyval.i) = (int)strtol((yyvsp[0].str), NULL, 10); }
#line 3928 "mon_parse.c"
    break;

  case 288:
#line 943 "mon_parse.y"
                         { (yyval.i) = (int)strtol((yyvsp[0].str), NULL, 10); }
#line 3934 "mon_parse.c"
    break;

  case 289:
#line 944 "mon_parse.y"
                         { (yyval.i) = (int)strtol((yyvsp[0].str), NULL, 10); }
#line 3940 "mon_parse.c"
    break;

  case 290:
#line 947 "mon_parse.y"
                       { (yyval.i) = (yyvsp[0].i); }
#line 3946 "mon_parse.c"
    break;

  case 291:
#line 948 "mon_parse.y"
              { (yyval.i) = -1; }
#line 3952 "mon_parse.c"
    break;

  case 292:
#line 951 "mon_parse.y"
                              { (yyval.i) = resolve_datatype(B_NUMBER,(yyvsp[0].str)); }
#line 3958 "mon_parse.c"
    break;

  case 293:
#line 952 "mon_parse.y"
                              { (yyval.i) = resolve_datatype(D_NUMBER,(yyvsp[0].str)); }
#line 3964 "mon_parse.c"
    break;

  case 294:
#line 953 "mon_parse.y"
                              { (yyval.i) = resolve_datatype(O_NUMBER,(yyvsp[0].str)); }
#line 3970 "mon_parse.c"
    break;

  case 295:
#line 956 "mon_parse.y"
                 { (yyval.i) = (yyvsp[0].i); }
#line 3976 "mon_parse.c"
    break;

  case 296:
#line 957 "mon_parse.y"
                 { (yyval.i) = (yyvsp[0].i); }
#line 3982 "mon_parse.c"
    break;

  case 297:
#line 958 "mon_parse.y"
                 { (yyval.i) = (yyvsp[0].i); }
#line 3988 "mon_parse.c"
    break;

  case 298:
#line 959 "mon_parse.y"
                 { (yyval.i) = (yyvsp[0].i); }
#line 3994 "mon_parse.c"
    break;

  case 299:
#line 960 "mon_parse.y"
                      { (yyval.i) = (yyvsp[0].i); }
#line 4000 "mon_parse.c"
    break;

  case 303:
#line 968 "mon_parse.y"
                                              { (yyval.i) = 0;
                                                if ((yyvsp[-1].str)) {
                                                    (monitor_cpu_for_memspace[default_memspace]->mon_assemble_instr)((yyvsp[-1].str), (yyvsp[0].mode));
                                                } else {
                                                    new_cmd = 1;
                                                    asm_mode = 0;
                                                }
                                                opt_asm = 0;
                                              }
#line 4014 "mon_parse.c"
    break;

  case 305:
#line 979 "mon_parse.y"
                                   { asm_mode = 0; }
#line 4020 "mon_parse.c"
    break;

  case 306:
#line 982 "mon_parse.y"
                                       { if ((yyvsp[0].i) > 0xff) {
                          (yyval.mode).addr_mode = ASM_ADDR_MODE_IMMEDIATE_16;
                          (yyval.mode).param = (yyvsp[0].i);
                        } else {
                          (yyval.mode).addr_mode = ASM_ADDR_MODE_IMMEDIATE;
                          (yyval.mode).param = (yyvsp[0].i);
                        } }
#line 4032 "mon_parse.c"
    break;

  case 307:
#line 989 "mon_parse.y"
           { if ((yyvsp[0].i) >= 0x10000) {
               (yyval.mode).addr_mode = ASM_ADDR_MODE_ABSOLUTE_LONG;
               (yyval.mode).param = (yyvsp[0].i);
             } else if ((yyvsp[0].i) < 0x100) {
               (yyval.mode).addr_mode = ASM_ADDR_MODE_ZERO_PAGE;
               (yyval.mode).param = (yyvsp[0].i);
             } else {
               (yyval.mode).addr_mode = ASM_ADDR_MODE_ABSOLUTE;
               (yyval.mode).param = (yyvsp[0].i);
             }
           }
#line 4048 "mon_parse.c"
    break;

  case 308:
#line 1000 "mon_parse.y"
                        { if ((yyvsp[-2].i) >= 0x10000) {
                            (yyval.mode).addr_mode = ASM_ADDR_MODE_ABSOLUTE_LONG_X;
                            (yyval.mode).param = (yyvsp[-2].i);
                          } else if ((yyvsp[-2].i) < 0x100) { 
                            (yyval.mode).addr_mode = ASM_ADDR_MODE_ZERO_PAGE_X;
                            (yyval.mode).param = (yyvsp[-2].i);
                          } else {
                            (yyval.mode).addr_mode = ASM_ADDR_MODE_ABSOLUTE_X;
                            (yyval.mode).param = (yyvsp[-2].i);
                          }
                        }
#line 4064 "mon_parse.c"
    break;

  case 309:
#line 1011 "mon_parse.y"
                        { if ((yyvsp[-2].i) < 0x100) {
                            (yyval.mode).addr_mode = ASM_ADDR_MODE_ZERO_PAGE_Y;
                            (yyval.mode).param = (yyvsp[-2].i);
                          } else {
                            (yyval.mode).addr_mode = ASM_ADDR_MODE_ABSOLUTE_Y;
                            (yyval.mode).param = (yyvsp[-2].i);
                          }
                        }
#line 4077 "mon_parse.c"
    break;

  case 310:
#line 1019 "mon_parse.y"
                        { if ((yyvsp[-2].i) < 0x100) {
                            (yyval.mode).addr_mode = ASM_ADDR_MODE_STACK_RELATIVE;
                            (yyval.mode).param = (yyvsp[-2].i);
                          } else { /* 6809 */
                            (yyval.mode).addr_mode = ASM_ADDR_MODE_INDEXED;
                            if ((yyvsp[-2].i) >= -16 && (yyvsp[-2].i) < 16) {
                                (yyval.mode).addr_submode = (yyvsp[0].i) | ((yyvsp[-2].i) & 0x1F);
                            } else if ((yyvsp[-2].i) >= -128 && (yyvsp[-2].i) < 128) {
                                (yyval.mode).addr_submode = 0x80 | (yyvsp[0].i) | ASM_ADDR_MODE_INDEXED_OFF8;
                                (yyval.mode).param = (yyvsp[-2].i);
                            } else if ((yyvsp[-2].i) >= -32768 && (yyvsp[-2].i) < 32768) {
                                (yyval.mode).addr_submode = 0x80 | (yyvsp[0].i) | ASM_ADDR_MODE_INDEXED_OFF16;
                                (yyval.mode).param = (yyvsp[-2].i);
                            } else {
                                (yyval.mode).addr_mode = ASM_ADDR_MODE_ILLEGAL;
                                mon_out("offset too large even for 16 bits (signed)\n");
                            }
                          }
                        }
#line 4101 "mon_parse.c"
    break;

  case 311:
#line 1038 "mon_parse.y"
                        { if ((yyvsp[-2].i) < 0x100) {
                            (yyval.mode).addr_mode = ASM_ADDR_MODE_DOUBLE;
                            (yyval.mode).param = (yyvsp[0].i);
                            (yyval.mode).addr_submode = (yyvsp[-2].i);
                          }
                        }
#line 4112 "mon_parse.c"
    break;

  case 312:
#line 1044 "mon_parse.y"
                           { if ((yyvsp[-1].i) < 0x100) {
                               (yyval.mode).addr_mode = ASM_ADDR_MODE_INDIRECT;
                               (yyval.mode).param = (yyvsp[-1].i);
                             } else {
                               (yyval.mode).addr_mode = ASM_ADDR_MODE_ABS_INDIRECT;
                               (yyval.mode).param = (yyvsp[-1].i);
                             }
                           }
#line 4125 "mon_parse.c"
    break;

  case 313:
#line 1052 "mon_parse.y"
                                       { if ((yyvsp[-3].i) < 0x100) {
                                           (yyval.mode).addr_mode = ASM_ADDR_MODE_INDIRECT_X;
                                           (yyval.mode).param = (yyvsp[-3].i);
                                         } else {
                                           (yyval.mode).addr_mode = ASM_ADDR_MODE_ABS_INDIRECT_X;
                                           (yyval.mode).param = (yyvsp[-3].i);
                                         }
                                       }
#line 4138 "mon_parse.c"
    break;

  case 314:
#line 1061 "mon_parse.y"
    { (yyval.mode).addr_mode = ASM_ADDR_MODE_STACK_RELATIVE_Y; (yyval.mode).param = (yyvsp[-5].i); }
#line 4144 "mon_parse.c"
    break;

  case 315:
#line 1063 "mon_parse.y"
    { (yyval.mode).addr_mode = ASM_ADDR_MODE_INDIRECT_Y; (yyval.mode).param = (yyvsp[-3].i); }
#line 4150 "mon_parse.c"
    break;

  case 316:
#line 1064 "mon_parse.y"
                           { (yyval.mode).addr_mode = ASM_ADDR_MODE_REG_IND_BC; }
#line 4156 "mon_parse.c"
    break;

  case 317:
#line 1065 "mon_parse.y"
                           { (yyval.mode).addr_mode = ASM_ADDR_MODE_REG_IND_DE; }
#line 4162 "mon_parse.c"
    break;

  case 318:
#line 1066 "mon_parse.y"
                           { (yyval.mode).addr_mode = ASM_ADDR_MODE_REG_IND_HL; }
#line 4168 "mon_parse.c"
    break;

  case 319:
#line 1067 "mon_parse.y"
                           { (yyval.mode).addr_mode = ASM_ADDR_MODE_REG_IND_IX; }
#line 4174 "mon_parse.c"
    break;

  case 320:
#line 1068 "mon_parse.y"
                           { (yyval.mode).addr_mode = ASM_ADDR_MODE_REG_IND_IY; }
#line 4180 "mon_parse.c"
    break;

  case 321:
#line 1069 "mon_parse.y"
                           { (yyval.mode).addr_mode = ASM_ADDR_MODE_REG_IND_SP; }
#line 4186 "mon_parse.c"
    break;

  case 322:
#line 1071 "mon_parse.y"
    { (yyval.mode).addr_mode = ASM_ADDR_MODE_ABSOLUTE_A; (yyval.mode).param = (yyvsp[-3].i); }
#line 4192 "mon_parse.c"
    break;

  case 323:
#line 1073 "mon_parse.y"
    { (yyval.mode).addr_mode = ASM_ADDR_MODE_ABSOLUTE_HL; (yyval.mode).param = (yyvsp[-3].i); }
#line 4198 "mon_parse.c"
    break;

  case 324:
#line 1075 "mon_parse.y"
    { (yyval.mode).addr_mode = ASM_ADDR_MODE_ABSOLUTE_IX; (yyval.mode).param = (yyvsp[-3].i); }
#line 4204 "mon_parse.c"
    break;

  case 325:
#line 1077 "mon_parse.y"
    { (yyval.mode).addr_mode = ASM_ADDR_MODE_ABSOLUTE_IY; (yyval.mode).param = (yyvsp[-3].i); }
#line 4210 "mon_parse.c"
    break;

  case 326:
#line 1078 "mon_parse.y"
    { (yyval.mode).addr_mode = ASM_ADDR_MODE_IMPLIED; }
#line 4216 "mon_parse.c"
    break;

  case 327:
#line 1079 "mon_parse.y"
          { (yyval.mode).addr_mode = ASM_ADDR_MODE_ACCUMULATOR; }
#line 4222 "mon_parse.c"
    break;

  case 328:
#line 1080 "mon_parse.y"
          { (yyval.mode).addr_mode = ASM_ADDR_MODE_REG_B; }
#line 4228 "mon_parse.c"
    break;

  case 329:
#line 1081 "mon_parse.y"
          { (yyval.mode).addr_mode = ASM_ADDR_MODE_REG_C; }
#line 4234 "mon_parse.c"
    break;

  case 330:
#line 1082 "mon_parse.y"
          { (yyval.mode).addr_mode = ASM_ADDR_MODE_REG_D; }
#line 4240 "mon_parse.c"
    break;

  case 331:
#line 1083 "mon_parse.y"
          { (yyval.mode).addr_mode = ASM_ADDR_MODE_REG_E; }
#line 4246 "mon_parse.c"
    break;

  case 332:
#line 1084 "mon_parse.y"
          { (yyval.mode).addr_mode = ASM_ADDR_MODE_REG_H; }
#line 4252 "mon_parse.c"
    break;

  case 333:
#line 1085 "mon_parse.y"
            { (yyval.mode).addr_mode = ASM_ADDR_MODE_REG_IXH; }
#line 4258 "mon_parse.c"
    break;

  case 334:
#line 1086 "mon_parse.y"
            { (yyval.mode).addr_mode = ASM_ADDR_MODE_REG_IYH; }
#line 4264 "mon_parse.c"
    break;

  case 335:
#line 1087 "mon_parse.y"
          { (yyval.mode).addr_mode = ASM_ADDR_MODE_REG_L; }
#line 4270 "mon_parse.c"
    break;

  case 336:
#line 1088 "mon_parse.y"
            { (yyval.mode).addr_mode = ASM_ADDR_MODE_REG_IXL; }
#line 4276 "mon_parse.c"
    break;

  case 337:
#line 1089 "mon_parse.y"
            { (yyval.mode).addr_mode = ASM_ADDR_MODE_REG_IYL; }
#line 4282 "mon_parse.c"
    break;

  case 338:
#line 1090 "mon_parse.y"
           { (yyval.mode).addr_mode = ASM_ADDR_MODE_REG_AF; }
#line 4288 "mon_parse.c"
    break;

  case 339:
#line 1091 "mon_parse.y"
           { (yyval.mode).addr_mode = ASM_ADDR_MODE_REG_BC; }
#line 4294 "mon_parse.c"
    break;

  case 340:
#line 1092 "mon_parse.y"
           { (yyval.mode).addr_mode = ASM_ADDR_MODE_REG_DE; }
#line 4300 "mon_parse.c"
    break;

  case 341:
#line 1093 "mon_parse.y"
           { (yyval.mode).addr_mode = ASM_ADDR_MODE_REG_HL; }
#line 4306 "mon_parse.c"
    break;

  case 342:
#line 1094 "mon_parse.y"
           { (yyval.mode).addr_mode = ASM_ADDR_MODE_REG_IX; }
#line 4312 "mon_parse.c"
    break;

  case 343:
#line 1095 "mon_parse.y"
           { (yyval.mode).addr_mode = ASM_ADDR_MODE_REG_IY; }
#line 4318 "mon_parse.c"
    break;

  case 344:
#line 1096 "mon_parse.y"
           { (yyval.mode).addr_mode = ASM_ADDR_MODE_REG_SP; }
#line 4324 "mon_parse.c"
    break;

  case 345:
#line 1098 "mon_parse.y"
                     { (yyval.mode).addr_mode = ASM_ADDR_MODE_DIRECT; (yyval.mode).param = (yyvsp[0].i); }
#line 4330 "mon_parse.c"
    break;

  case 346:
#line 1099 "mon_parse.y"
                            {    /* Clash with addr,x addr,y addr,s modes! */
        (yyval.mode).addr_mode = ASM_ADDR_MODE_INDEXED;
        if ((yyvsp[-2].i) >= -16 && (yyvsp[-2].i) < 16) {
            (yyval.mode).addr_submode = (3 << 5) | ((yyvsp[-2].i) & 0x1F);
        } else if ((yyvsp[-2].i) >= -128 && (yyvsp[-2].i) < 128) {
            (yyval.mode).addr_submode = 0x80 | (3 << 5) | ASM_ADDR_MODE_INDEXED_OFF8;
            (yyval.mode).param = (yyvsp[-2].i);
        } else if ((yyvsp[-2].i) >= -32768 && (yyvsp[-2].i) < 32768) {
            (yyval.mode).addr_submode = 0x80 | (3 << 5) | ASM_ADDR_MODE_INDEXED_OFF16;
            (yyval.mode).param = (yyvsp[-2].i);
        } else {
            (yyval.mode).addr_mode = ASM_ADDR_MODE_ILLEGAL;
            mon_out("offset too large even for 16 bits (signed)\n");
        }
    }
#line 4350 "mon_parse.c"
    break;

  case 347:
#line 1114 "mon_parse.y"
                         {
        (yyval.mode).addr_mode = ASM_ADDR_MODE_INDEXED;
        (yyval.mode).addr_submode = 0x80 | (yyvsp[-1].i) | ASM_ADDR_MODE_INDEXED_INC1;
        }
#line 4359 "mon_parse.c"
    break;

  case 348:
#line 1118 "mon_parse.y"
                              {
        (yyval.mode).addr_mode = ASM_ADDR_MODE_INDEXED;
        (yyval.mode).addr_submode = 0x80 | (yyvsp[-2].i) | ASM_ADDR_MODE_INDEXED_INC2;
        }
#line 4368 "mon_parse.c"
    break;

  case 349:
#line 1122 "mon_parse.y"
                          {
        (yyval.mode).addr_mode = ASM_ADDR_MODE_INDEXED;
        (yyval.mode).addr_submode = 0x80 | (yyvsp[0].i) | ASM_ADDR_MODE_INDEXED_DEC1;
        }
#line 4377 "mon_parse.c"
    break;

  case 350:
#line 1126 "mon_parse.y"
                                {
        (yyval.mode).addr_mode = ASM_ADDR_MODE_INDEXED;
        (yyval.mode).addr_submode = 0x80 | (yyvsp[0].i) | ASM_ADDR_MODE_INDEXED_DEC2;
        }
#line 4386 "mon_parse.c"
    break;

  case 351:
#line 1130 "mon_parse.y"
                    {
        (yyval.mode).addr_mode = ASM_ADDR_MODE_INDEXED;
        (yyval.mode).addr_submode = 0x80 | (yyvsp[0].i) | ASM_ADDR_MODE_INDEXED_OFF0;
        }
#line 4395 "mon_parse.c"
    break;

  case 352:
#line 1134 "mon_parse.y"
                          {
        (yyval.mode).addr_mode = ASM_ADDR_MODE_INDEXED;
        (yyval.mode).addr_submode = 0x80 | (yyvsp[-1].i) | ASM_ADDR_MODE_INDEXED_OFFB;
        }
#line 4404 "mon_parse.c"
    break;

  case 353:
#line 1138 "mon_parse.y"
                          {
        (yyval.mode).addr_mode = ASM_ADDR_MODE_INDEXED;
        (yyval.mode).addr_submode = 0x80 | (yyvsp[-1].i) | ASM_ADDR_MODE_INDEXED_OFFA;
        }
#line 4413 "mon_parse.c"
    break;

  case 354:
#line 1142 "mon_parse.y"
                          {
        (yyval.mode).addr_mode = ASM_ADDR_MODE_INDEXED;
        (yyval.mode).addr_submode = 0x80 | (yyvsp[-1].i) | ASM_ADDR_MODE_INDEXED_OFFD;
        }
#line 4422 "mon_parse.c"
    break;

  case 355:
#line 1146 "mon_parse.y"
                        {
        (yyval.mode).addr_mode = ASM_ADDR_MODE_INDEXED;
        (yyval.mode).param = (yyvsp[-2].i);
        if ((yyvsp[-2].i) >= -128 && (yyvsp[-2].i) < 128) {
            (yyval.mode).addr_submode = ASM_ADDR_MODE_INDEXED_OFFPC8;
        } else if ((yyvsp[-2].i) >= -32768 && (yyvsp[-2].i) < 32768) {
            (yyval.mode).addr_submode = ASM_ADDR_MODE_INDEXED_OFFPC16;
        } else {
            (yyval.mode).addr_mode = ASM_ADDR_MODE_ILLEGAL;
            mon_out("offset too large even for 16 bits (signed)\n");
        }
    }
#line 4439 "mon_parse.c"
    break;

  case 356:
#line 1158 "mon_parse.y"
                                               {
        (yyval.mode).addr_mode = ASM_ADDR_MODE_INDEXED;
        if ((yyvsp[-3].i) >= -16 && (yyvsp[-3].i) < 16) {
            (yyval.mode).addr_submode = (yyvsp[-3].i) & 0x1F;
        } else if ((yyvsp[-4].i) >= -128 && (yyvsp[-4].i) < 128) {
            (yyval.mode).addr_submode = ASM_ADDR_MODE_INDEXED_OFF8;
            (yyval.mode).param = (yyvsp[-3].i);
        } else if ((yyvsp[-3].i) >= -32768 && (yyvsp[-3].i) < 32768) {
            (yyval.mode).addr_submode = ASM_ADDR_MODE_INDEXED_OFF16;
            (yyval.mode).param = (yyvsp[-3].i);
        } else {
            (yyval.mode).addr_mode = ASM_ADDR_MODE_ILLEGAL;
            mon_out("offset too large even for 16 bits (signed)\n");
        }
    }
#line 4459 "mon_parse.c"
    break;

  case 357:
#line 1173 "mon_parse.y"
                                             {
        (yyval.mode).addr_mode = ASM_ADDR_MODE_INDEXED;
        (yyval.mode).addr_submode = 0x80 | (yyvsp[-2].i) | ASM_ADDR_MODE_INDEXED_INC1;
        }
#line 4468 "mon_parse.c"
    break;

  case 358:
#line 1177 "mon_parse.y"
                                                  {
        (yyval.mode).addr_mode = ASM_ADDR_MODE_INDEXED;
        (yyval.mode).addr_submode = 0x80 | (yyvsp[-3].i) | ASM_ADDR_MODE_INDEXED_INC2;
        }
#line 4477 "mon_parse.c"
    break;

  case 359:
#line 1181 "mon_parse.y"
                                              {
        (yyval.mode).addr_mode = ASM_ADDR_MODE_INDEXED;
        (yyval.mode).addr_submode = 0x80 | (yyvsp[-1].i) | ASM_ADDR_MODE_INDEXED_DEC1;
        }
#line 4486 "mon_parse.c"
    break;

  case 360:
#line 1185 "mon_parse.y"
                                                    {
        (yyval.mode).addr_mode = ASM_ADDR_MODE_INDEXED;
        (yyval.mode).addr_submode = 0x80 | (yyvsp[-1].i) | ASM_ADDR_MODE_INDEXED_DEC2;
        }
#line 4495 "mon_parse.c"
    break;

  case 361:
#line 1189 "mon_parse.y"
                                        {
        (yyval.mode).addr_mode = ASM_ADDR_MODE_INDEXED;
        (yyval.mode).addr_submode = 0x80 | (yyvsp[-1].i) | ASM_ADDR_MODE_INDEXED_OFF0;
        }
#line 4504 "mon_parse.c"
    break;

  case 362:
#line 1193 "mon_parse.y"
                                              {
        (yyval.mode).addr_mode = ASM_ADDR_MODE_INDEXED;
        (yyval.mode).addr_submode = 0x80 | (yyvsp[-2].i) | ASM_ADDR_MODE_INDEXED_OFFB;
        }
#line 4513 "mon_parse.c"
    break;

  case 363:
#line 1197 "mon_parse.y"
                                              {
        (yyval.mode).addr_mode = ASM_ADDR_MODE_INDEXED;
        (yyval.mode).addr_submode = 0x80 | (yyvsp[-2].i) | ASM_ADDR_MODE_INDEXED_OFFA;
        }
#line 4522 "mon_parse.c"
    break;

  case 364:
#line 1201 "mon_parse.y"
                                              {
        (yyval.mode).addr_mode = ASM_ADDR_MODE_INDEXED;
        (yyval.mode).addr_submode = 0x80 | (yyvsp[-2].i) | ASM_ADDR_MODE_INDEXED_OFFD;
        }
#line 4531 "mon_parse.c"
    break;

  case 365:
#line 1205 "mon_parse.y"
                                            {
        (yyval.mode).addr_mode = ASM_ADDR_MODE_INDEXED;
        (yyval.mode).param = (yyvsp[-3].i);
        if ((yyvsp[-3].i) >= -128 && (yyvsp[-3].i) < 128) {
            (yyval.mode).addr_submode = ASM_ADDR_MODE_INDEXED_OFFPC8_IND;
        } else if ((yyvsp[-3].i) >= -32768 && (yyvsp[-3].i) < 32768) {
            (yyval.mode).addr_submode = ASM_ADDR_MODE_INDEXED_OFFPC16_IND;
        } else {
            (yyval.mode).addr_mode = ASM_ADDR_MODE_ILLEGAL;
            mon_out("offset too large even for 16 bits (signed)\n");
        }
    }
#line 4548 "mon_parse.c"
    break;

  case 366:
#line 1217 "mon_parse.y"
                               {
        (yyval.mode).addr_mode = ASM_ADDR_MODE_INDEXED;
        (yyval.mode).addr_submode = 0x80 | ASM_ADDR_MODE_EXTENDED_INDIRECT;
        (yyval.mode).param = (yyvsp[-1].i);
        }
#line 4558 "mon_parse.c"
    break;

  case 367:
#line 1222 "mon_parse.y"
                                           {
        (yyval.mode).addr_mode = ASM_ADDR_MODE_INDIRECT_LONG_Y;
        (yyval.mode).param = (yyvsp[-3].i);
        }
#line 4567 "mon_parse.c"
    break;

  case 368:
#line 1230 "mon_parse.y"
          { (yyval.i) = (0 << 5); printf("reg_x\n"); }
#line 4573 "mon_parse.c"
    break;

  case 369:
#line 1231 "mon_parse.y"
          { (yyval.i) = (1 << 5); printf("reg_y\n"); }
#line 4579 "mon_parse.c"
    break;

  case 370:
#line 1232 "mon_parse.y"
               { (yyval.i) = (yyvsp[0].i); }
#line 4585 "mon_parse.c"
    break;

  case 371:
#line 1233 "mon_parse.y"
          { (yyval.i) = (3 << 5); printf("reg_s\n"); }
#line 4591 "mon_parse.c"
    break;

  case 372:
#line 1237 "mon_parse.y"
          { (yyval.i) = (2 << 5); printf("reg_u\n"); }
#line 4597 "mon_parse.c"
    break;


#line 4601 "mon_parse.c"

      default: break;
    }











  YY_SYMBOL_PRINT ("-> $$ =", YY_CAST (yysymbol_kind_t, yyr1[yyn]), &yyval, &yyloc);

  YYPOPSTACK (yylen);
  yylen = 0;

  *++yyvsp = yyval;




  {
    const int yylhs = yyr1[yyn] - YYNTOKENS;
    const int yyi = yypgoto[yylhs] + *yyssp;
    yystate = (0 <= yyi && yyi <= YYLAST && yycheck[yyi] == *yyssp
               ? yytable[yyi]
               : yydefgoto[yylhs]);
  }

  goto yynewstate;





yyerrlab:


  yytoken = yychar == YYEMPTY ? YYSYMBOL_YYEMPTY : YYTRANSLATE (yychar);

  if (!yyerrstatus)
    {
      ++yynerrs;
      yyerror (YY_("syntax error"));
    }

  if (yyerrstatus == 3)
    {



      if (yychar <= YYEOF)
        {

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



  goto yyerrlab1;





yyerrorlab:


  if (0)
    YYERROR;
  ++yynerrs;



  YYPOPSTACK (yylen);
  yylen = 0;
  YY_STACK_PRINT (yyss, yyssp);
  yystate = *yyssp;
  goto yyerrlab1;





yyerrlab1:
  yyerrstatus = 3;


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



  YY_SYMBOL_PRINT ("Shifting", YY_ACCESSING_SYMBOL (yyn), yyvsp, yylsp);

  yystate = yyn;
  goto yynewstate;





yyacceptlab:
  yyresult = 0;
  goto yyreturnlab;





yyabortlab:
  yyresult = 1;
  goto yyreturnlab;





yyexhaustedlab:
  yyerror (YY_("memory exhausted"));
  yyresult = 2;
  goto yyreturnlab;





yyreturnlab:
  if (yychar != YYEMPTY)
    {


      yytoken = YYTRANSLATE (yychar);
      yydestruct ("Cleanup: discarding lookahead",
                  yytoken, &yylval);
    }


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

  return yyresult;
}

#line 1241 "mon_parse.y"


int parse_and_execute_line(char *input)
{
   char *temp_buf;
   int i, rc;

   if (default_memspace == e_comp_space) {
       /*
        * If the command is to be executed when the default address space is the main cpu,
        * Ensure drive CPU emulation is up to date with main cpu CLOCK.
        */
       /* FIXME: should this be drive_catch_up_hook() instead? */

       drive_catch_up_hook(maincpu_clk);
   }

   temp_buf = lib_malloc(strlen(input) + 3);
   strcpy(temp_buf,input);
   i = (int)strlen(input);
   temp_buf[i++] = '\n';
   temp_buf[i++] = '\0';
   temp_buf[i++] = '\0';

   make_buffer(temp_buf);
   mon_clear_buffer();
   if ((rc = yyparse()) != 0) {
       mon_out("ERROR -- ");
       switch(rc) {
         case ERR_BAD_CMD:
           mon_out("Bad command:\n");
           break;
         case ERR_RANGE_BAD_START:
           mon_out("Bad first address in range:\n");
           break;
         case ERR_RANGE_BAD_END:
           mon_out("Bad second address in range:\n");
           break;
         case ERR_EXPECT_CHECKNUM:
           mon_out("Checkpoint number expected:\n");
           break;
         case ERR_EXPECT_END_CMD:
           mon_out("Unexpected token:\n");
           break;
         case ERR_MISSING_CLOSE_PAREN:
           mon_out("')' expected:\n");
           break;
         case ERR_INCOMPLETE_COND_OP:
           mon_out("Conditional operation missing an operand:\n");
           break;
         case ERR_EXPECT_FILENAME:
           mon_out("Expecting a filename:\n");
           break;
         case ERR_ADDR_TOO_BIG:
           mon_out("Address too large:\n");
           break;
         case ERR_IMM_TOO_BIG:
           mon_out("Immediate argument too large:\n");
           break;
         case ERR_EXPECT_STRING:
           mon_out("Expecting a string.\n");
           break;
         case ERR_UNDEFINED_LABEL:
           mon_out("Found an undefined label.\n");
           break;
         case ERR_EXPECT_DEVICE_NUM:
           mon_out("Expecting a device number.\n");
           break;
         case ERR_EXPECT_ADDRESS:
           mon_out("Expecting an address.\n");
           break;
         case ERR_INVALID_REGISTER:
           mon_out("Invalid register.\n");
           break;
         case ERR_ILLEGAL_INPUT:
         default:
           mon_out("Wrong syntax:\n");
       }
       mon_out("  %s\n", input);
       for (i = 0; i < last_len; i++) {
           mon_out(" ");
       }
       mon_out("  ^\n");
       asm_mode = 0;
       new_cmd = 1;
   }
   lib_free(temp_buf);
   free_buffer();

   return rc;
}

void set_yydebug(int val)
{
#if YYDEBUG
    yydebug = val;
#else
#endif
}

static int yyerror(char *s)
{
#if 0
   fprintf(stderr, "ERR:%s\n", s);
#endif
   return 0;
}

/* convert the string in "num" to a numeric value, depending on radix. this 
   function does some magic conversion on addresses when radix is not hex.
*/
static int resolve_datatype(unsigned guess_type, const char *num)
{
    int binary = 1, hex = 0, octal = 0, decimal = 1;
    const char *c;

    /* FIXME: Handle cases when default type is non-numerical */
    if (default_radix == e_hexadecimal) {
        return (int)strtol(num, NULL, 16);
    }

    /* we do some educated guessing on what type of number we have here */
    if (num[0] == '0') {
        /* might be octal with leading zero */
        octal = 1;
    }
    /* a string containing any digits not 0 or 1 can't be a binary number */
    c = num;
    while (*c) {
        if ((*c != '0') && (*c != '1')) {
            binary = 0;
            break;
        }
        c++;
    }
    /* a string containing 8 or 9 can't be an octal number */
    c = num;
    while (*c) {
        if ((*c == '8') && (*c == '9')) {
            octal = 0;
            break;
        }
        c++;
    }
    /* a string containing any of A-F can only be a hex number */
    c = num;
    while (*c) {
        if ((tolower((unsigned char)*c) >= 'a') && (tolower((unsigned char)*c) <= 'f')) {
            hex = 1;
            octal = 0;
            binary = 0;
            decimal = 0;
            break;
        }
        c++;
    }

    /* a hex number can only be hex no matter what */
    if (hex) {
        return (int)strtol(num, NULL, 16);
    }

    /* first, if default radix and detected number matches, just do it */
    if (binary && (default_radix == e_binary)) {
        return (int)strtol(num, NULL, 2);
    }
    if (decimal && (default_radix == e_decimal)) {
        return (int)strtol(num, NULL, 10);
    }
    if (octal && (default_radix == e_octal)) {
        return (int)strtol(num, NULL, 8);
    }

    /* second, if detected number matches guess type, do it */
    if (binary && (guess_type == B_NUMBER)) {
        return (int)strtol(num, NULL, 2);
    }
    if (decimal && (guess_type == D_NUMBER)) {
        return (int)strtol(num, NULL, 10);
    }
    if (octal && (guess_type == O_NUMBER)) {
        return (int)strtol(num, NULL, 8);
    }

    /* third only use the detected type */
    if (binary) {
        return (int)strtol(num, NULL, 2);
    }
    if (decimal) {
        return (int)strtol(num, NULL, 10);
    }
    if (octal) {
        return (int)strtol(num, NULL, 8);
    }

    /* use hex as default, should we ever come here */
    return (int)strtol(num, NULL, 16);
}

/*
 * Resolve a character sequence containing 8 hex digits like "08001000".
 * This could be a lazy version of "0800 1000". If the default radix is not
 * hexadecimal, we handle it like a ordinary number, in the latter case there
 * is only one number in the range.
 */
static int resolve_range(enum t_memspace memspace, MON_ADDR range[2],
                         const char *num)
{
    char start[5];
    char end[5];
    long sa;

    range[1] = BAD_ADDR;

    switch (default_radix)
    {
    case e_hexadecimal:
        /* checked twice, but as the code must have exactly 8 digits: */
        if (strlen(num) == 8) {
            memcpy(start, num, 4);
            start[4] = '\0';
            memcpy(end, num + 4, 4);
            end[4] = '\0';
            sa = strtol(start, NULL, 16);
            range[1] = (int)new_addr(memspace, strtol(end, NULL, 16));
        }
        else
            sa = strtol(num, NULL, 16);
        break;

    case e_decimal:
       sa = strtol(num, NULL, 10);
       break;

    case e_octal:
       sa = strtol(num, NULL, 8);
       break;

    default:
       sa = strtol(num, NULL, 2);
    }

    if (!CHECK_ADDR(sa))
        return ERR_ADDR_TOO_BIG;

    range[0] = (int)new_addr(memspace, sa);
    return 0;
}
