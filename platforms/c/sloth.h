/* Must be defined before any system header is */
/* included so that glibc exposes POSIX */
/* declarations (e.g. readlink, getcwd) under the */
/* strict -std=c90 flag used to build Sloth. */
#if defined(SLOTH_DESKTOP)                            \
    && !defined(_POSIX_C_SOURCE) && !defined(WIN32)   \
    && !defined(_WIN32) && !defined(_WIN64)
#define _POSIX_C_SOURCE 200809L
#endif

#ifndef SLOTH_LIB
#define SLOTH_LIB

#include <setjmp.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <limits.h> /* for CHAR_BIT */
#include <stddef.h> /* for ptrdiff_t, size_t */

#if CHAR_BIT != 8
#error "Sloth requires 8-bit bytes"
#endif

#if SHRT_MAX != 32767
#error "Sloth requires a 16-bit short"
#endif

typedef signed char i8;
typedef unsigned char u8;
typedef short i16;
typedef unsigned short u16;

#if INT_MAX == 2147483647
typedef int i32;
typedef unsigned int u32;
#elif LONG_MAX == 2147483647
typedef long i32;
typedef unsigned long u32;
#else
#error "Sloth requires a 32-bit int or long"
#endif

struct sloth_VM;

/* Host input/output contract.  The hooks are host */
/* callbacks; the Forth words stay ordinary F */
/* primitives and call these functions. */
/* A bare-metal build omits SLOTH_DESKTOP and must */
/* install both hooks with */
/* sloth_set_input/sloth_set_output; the default */
/* keyboard, console and file helpers are */
/* desktop-only. */
typedef i32 (*SlothInput)(struct sloth_VM* x, int op);
typedef i32 (*SlothOutput)(struct sloth_VM* x, int op,
                           u8 c);

/* Input operations. */
/* KEY_READ returns a byte, */
/* KEY_AVAILABLE a flag, */
/* EKEY_READ an event and EKEY_AVAILABLE a flag. */
#define SLOTH_IO_KEY_READ       0
#define SLOTH_IO_KEY_AVAILABLE  1
#define SLOTH_IO_EKEY_READ      2
#define SLOTH_IO_EKEY_AVAILABLE 3

/* Output operations.  EMIT_WRITE consumes c; */
/* EMIT_AVAILABLE returns a flag. */
#define SLOTH_IO_EMIT_WRITE     0
#define SLOTH_IO_EMIT_AVAILABLE 1

#if defined(_WIN32) || defined(WIN32)
#define SLOTH_RETURN_KEY    13
#define SLOTH_BACKSPACE_KEY 8
#else
#define SLOTH_RETURN_KEY    10
#define SLOTH_BACKSPACE_KEY 127
#endif

/* Event encoding for 32/64-bit cells, compatible */
/* with CPNBI. */
/* bits 0-21: key value (0-0x10FFFF characters, */
/* above that special keys) */
/* bits 22-29: modifiers */
/* bits 30-31: reserved event type */
/* A 16-bit CELL build would need a compact */
/* profile (for example a 9-bit key: 0-255 */
/* characters and 256-277 special keys, plus 7 */
/* modifier bits) or a CELL-sized token table; */
/* see the 16-bit SOMEDAY in proj.sloth.org. */
#define SLOTH_EVENT_VALUE_MASK  0x3FFFFF
#define SLOTH_EVENT_MOD_OFFSET  22
#define SLOTH_EVENT_MOD_MASK    0xFF
#define SLOTH_EVENT_TYPE_OFFSET 30
#define SLOTH_EVENT_TYPE_MASK   0x3

#define SLOTH_MOD_SHIFT     (1 << 0)
#define SLOTH_MOD_ALT       (1 << 1)
#define SLOTH_MOD_CTRL      (1 << 2)
#define SLOTH_MOD_SUPER     (1 << 3)
#define SLOTH_MOD_HYPER     (1 << 4)
#define SLOTH_MOD_META      (1 << 5)
#define SLOTH_MOD_CAPS_LOCK (1 << 6)
#define SLOTH_MOD_NUM_LOCK  (1 << 7)

#define SLOTH_KEY_BASE      0x110000
#define SLOTH_KEY_UP        (SLOTH_KEY_BASE + 256)
#define SLOTH_KEY_DOWN      (SLOTH_KEY_BASE + 257)
#define SLOTH_KEY_LEFT      (SLOTH_KEY_BASE + 258)
#define SLOTH_KEY_RIGHT     (SLOTH_KEY_BASE + 259)
#define SLOTH_KEY_HOME      (SLOTH_KEY_BASE + 260)
#define SLOTH_KEY_END       (SLOTH_KEY_BASE + 261)
#define SLOTH_KEY_INSERT    (SLOTH_KEY_BASE + 262)
#define SLOTH_KEY_DELETE    (SLOTH_KEY_BASE + 263)
#define SLOTH_KEY_PAGE_UP   (SLOTH_KEY_BASE + 264)
#define SLOTH_KEY_PAGE_DOWN (SLOTH_KEY_BASE + 265)
#define SLOTH_KEY_F1        (SLOTH_KEY_BASE + 266)
#define SLOTH_KEY_F2        (SLOTH_KEY_BASE + 267)
#define SLOTH_KEY_F3        (SLOTH_KEY_BASE + 268)
#define SLOTH_KEY_F4        (SLOTH_KEY_BASE + 269)
#define SLOTH_KEY_F5        (SLOTH_KEY_BASE + 270)
#define SLOTH_KEY_F6        (SLOTH_KEY_BASE + 271)
#define SLOTH_KEY_F7        (SLOTH_KEY_BASE + 272)
#define SLOTH_KEY_F8        (SLOTH_KEY_BASE + 273)
#define SLOTH_KEY_F9        (SLOTH_KEY_BASE + 274)
#define SLOTH_KEY_F10       (SLOTH_KEY_BASE + 275)
#define SLOTH_KEY_F11       (SLOTH_KEY_BASE + 276)
#define SLOTH_KEY_F12       (SLOTH_KEY_BASE + 277)

#define SLOTH_EVENT_KEY(e)                            \
	((e) & SLOTH_EVENT_VALUE_MASK)
#define SLOTH_EVENT_MOD(e)                            \
	(((e) >> SLOTH_EVENT_MOD_OFFSET)                    \
	 & SLOTH_EVENT_MOD_MASK)
#define SLOTH_EVENT_IS_SPECIAL(e)                     \
	(SLOTH_EVENT_KEY(e) > 0x10FFFF)

/* TODO This needs more platforms and */
/* ensure works ok */
#if defined(WIN32) || defined(_WIN32)                 \
    || defined(_WIN64)
#define WINDOWS
#else
#define LINUX
#endif

#ifndef SLOTH_WITHOUT_FLOATING_POINT
#ifdef WINDOWS
#define _USE_MATH_DEFINES
#endif
#include <math.h>
#ifndef M_E
#define M_E 2.71828182845904523536
#endif
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#endif

/* getch multiplatform definition and implementation */

/* The default input hook uses the local getch */
/* on the desktop host; a bare-metal build (no */
/* SLOTH_DESKTOP) returns RETURN-KEY and must */
/* install its own input hook with */
/* sloth_set_input(). CPNBI is used by the */
/* desktop Facility adapter only; the */
/* VM/bootstrap stays free of it. */

#ifdef SLOTH_DESKTOP
#ifdef WINDOWS
#include <conio.h>
#else
#include <termios.h>
#include <unistd.h>
#include <sys/types.h> /* off_t */
#endif

#ifdef WINDOWS
#include <direct.h>
#include <libloaderapi.h>
#include <io.h>
#endif
#endif

/* Host file-offset type and large-file calls */
/* used by the file words. */
#if defined(SLOTH_DESKTOP)
#if defined(WINDOWS)
#if defined(_MSC_VER) && !defined(__clang__)
typedef __int64 sloth_off_t;
typedef unsigned __int64 sloth_uoff_t;
#else
__extension__ typedef long long sloth_off_t;
__extension__ typedef unsigned long long sloth_uoff_t;
#endif
#define SLOTH_FTELL(f)       _ftelli64(f)
#define SLOTH_FSEEK(f, o, w) _fseeki64((f), (o), (w))
#define SLOTH_FTRUNCATE(f, o)                         \
	_chsize_s(_fileno(f), (o))
#else
typedef off_t sloth_off_t;
typedef unsigned long sloth_uoff_t;
#define SLOTH_FTELL(f)        ftello(f)
#define SLOTH_FSEEK(f, o, w)  fseeko((f), (o), (w))
#define SLOTH_FTRUNCATE(f, o) ftruncate(fileno(f), (o))
#endif
#else
typedef long sloth_off_t;
typedef unsigned long sloth_uoff_t;
#define SLOTH_FTELL(f)        ftell(f)
#define SLOTH_FSEEK(f, o, w)  fseek((f), (o), (w))
#define SLOTH_FTRUNCATE(f, o) (-1)
#endif

/* ------------------------------------------------- */
/* ---------------- Virtual machine ---------------- */
/* ------------------------------------------------- */
/* This is the 2nd reference implementation of the */
/* SLOTH Virtual Machine. */
/* ------------------------------------------------- */
/* This API defines how the virtual machine works */
/* and allows access to its internals from the host. */
/* ------------------------------------------------- */
/* It uses a table of primitives (C functions that */
/* can be called from Forth) that the bootstrapped */
/* programming language can use to interact with */
/* the virtual machine. */
/* ------------------------------------------------- */

/* -- Virtual Machine constants -------------------- */

typedef i8 BYTE_; /* BYTEs are needed for MOVE */
typedef u8 uCHAR; /* CHARs are always unsigned */
/* CELL/uCELL are pointer-sized. Converting a */
/* pointer to CELL is implementation-defined in */
/* C89 but is the address model. */
typedef ptrdiff_t CELL;
typedef size_t uCELL;
#define suCHAR sizeof(uCHAR)

#ifndef SLOTH_WITHOUT_FLOATING_POINT

typedef double FCELL;
typedef float SFCELL;
typedef double DFCELL;

#define sFCELL  sizeof(FCELL)
#define sSFCELL sizeof(SFCELL)
#define sDFCELL sizeof(DFCELL)

#define sFCELL_BITS sFCELL * 8

#endif

#define ALIGNED(a, t) (((a) + ((t) - 1)) & ~((t) - 1))

#define sCELL      ((CELL)sizeof(CELL))
#define CELL_BITS  ((int)(sizeof(CELL) * CHAR_BIT))
#define hCELL_BITS (CELL_BITS / 2)
#define hCELL_MASK ((((uCELL)1) << hCELL_BITS) - 1)

#ifndef SLOTH_STACK_SIZE
#define SLOTH_STACK_SIZE 64
#endif

#ifndef SLOTH_RETURN_STACK_SIZE
#define SLOTH_RETURN_STACK_SIZE 64
#endif

#ifndef SLOTH_FLOAT_STACK_SIZE
#define SLOTH_FLOAT_STACK_SIZE 64
#endif

/* Maximum source line length.  The include buffer is */
/* allocated with two extra bytes for READ-LINE. */
#ifndef SLOTH_LINE_BUFFER_SIZE
#define SLOTH_LINE_BUFFER_SIZE 1024
#endif

/* -- Virtual Machine context definition ----------- */

struct sloth_VM;
typedef void (*F)(struct sloth_VM*);

typedef struct sloth_PRIMITIVES {
	CELL pz;
	CELL last;
	u8 frozen;
	F* p;
} sloth_P;

struct SlothFile;

/* All mutable VM state lives in the instance; do not add */
/* file-scope or global mutable state (see */
/* proj.sloth.org, "Concurrent virtual machines"). */
typedef struct sloth_VM {
	uCELL d, dz; /* Dict base address, dict size */
	uCELL u, uz; /* User area base address and size */
	CELL ip;

	CELL s[SLOTH_STACK_SIZE], sp;
	CELL r[SLOTH_RETURN_STACK_SIZE], rp;

#ifndef SLOTH_WITHOUT_FLOATING_POINT

	FCELL f[SLOTH_FLOAT_STACK_SIZE];
	CELL fp;

#endif

	/* Jump buffers used for exceptions */
	jmp_buf jmpbuf[8];
	int jmpbuf_idx;

	/* KEY/EMIT and Facility */
	/* input/output implementations */
	SlothInput input;
	SlothOutput output;

	/* Primitive set (shared or owned) and replay cursor */
	sloth_P* p;
	CELL pnext;
	u8 owns_p;

	/* Per-VM open-file table, allocated on first use */
	struct SlothFile* files;
} X;

/* -- Exceptions ----------------------------------- */

#define SLOTH_STACK_OVERFLOW           -3
#define SLOTH_STACK_UNDERFLOW          -4
#define SLOTH_RETURN_STACK_OVERFLOW    -5
#define SLOTH_RETURN_STACK_UNDERFLOW   -6
#define SLOTH_DIVISION_BY_ZERO         -10
#define SLOTH_UNDEFINED_WORD           -13
#define SLOTH_COMPILE_ONLY_WORD        -14
#define SLOTH_ZERO_LENGTH_NAME         -16
#define SLOTH_PARSED_STRING_OVERFLOW   -18
#define SLOTH_NAME_TOO_LONG            -19
#define SLOTH_INVALID_NUMERIC_ARGUMENT -24
#define SLOTH_COMPILER_NESTING         -29
#define SLOTH_FLOAT_STACK_OVERFLOW     -44
#define SLOTH_FLOAT_STACK_UNDERFLOW    -45
#define SLOTH_PRIMITIVE_SET_MISMATCH   -4095

/* Displacement of counted string buffer from here */

/* TODO CBuffer could be just another space of */
/* the normal strings circular buffer. */
#define SLOTH_CBUF 64 * suCHAR

/* -- Dictionary variables ------------------------- */

#define SLOTH_HERE        0
#define SLOTH_INTERNAL_WL 1 * sCELL
#define SLOTH_FORTH_WL    2 * sCELL

/* -- User area variables and buffers -------------- */

#define SLOTH_CURRENT         0 * sCELL
#define SLOTH_ORDER           1 * sCELL
#define SLOTH_LOCALS_WORDLIST 2 * sCELL
#define SLOTH_CONTEXT         3 * sCELL
/* There are 16 CELLS reserved to search order */
#define SLOTH_BASE       19 * sCELL
#define SLOTH_STATE      20 * sCELL
#define SLOTH_IBUF       21 * sCELL
#define SLOTH_IPOS       22 * sCELL
#define SLOTH_ILEN       23 * sCELL
#define SLOTH_SOURCE_ID  24 * sCELL
#define SLOTH_SOURCE_POS 25 * sCELL
#define SLOTH_LATESTXT   26 * sCELL
#define SLOTH_INTERPRET  27 * sCELL

#define SLOTH_ROOT_PATH_LENGTH 28 * sCELL
#define SLOTH_PATH_START       29 * sCELL
#define SLOTH_PATH_END         30 * sCELL
/* Continuous space to store path strings */
#define SLOTH_PATHS 31 * sCELL

/* Space between SLOTH_PATHS and */
/* SLOTH_INCLUDED_FILES reserved to store paths. */

#define SLOTH_INCLUDED_FILES 95 * sCELL

#ifndef SLOTH_WITHOUT_FLOATING_POINT

#define SLOTH_PRECISION     96 * sCELL
#define SLOTH_LAST_USER_VAR 97 * sCELL

#else

#define SLOTH_LAST_USER_VAR 96 * sCELL

#endif

/* -- Flags for word status ------------------------ */

#define SLOTH_HIDDEN    1
#define SLOTH_IMMEDIATE 2

#ifdef __cplusplus
extern "C" {
#endif

/* -- Data and return stack ------------------------ */

int
sloth__check_data_stack(X* x, CELL n, CELL r);

void
sloth_push(X* x, CELL v);
CELL
sloth_pop(X* x);
void
sloth_rpush(X* x, CELL v);
CELL
sloth_rpop(X* x);

void
sloth_dup_(X* x);
void
sloth_drop_(X* x);
void
sloth_over_(X* x);
void
sloth_swap_(X* x);
void
sloth_to_r_(X* x);
void
sloth_r_from_(X* x);

#ifndef SLOTH_WITHOUT_FLOATING_POINT

/* -- Floating point stack ------------------------- */

int
sloth__check_float_stack(X* x, CELL n, CELL r);

void
sloth_f_push(X* x, FCELL v);
FCELL
sloth_f_pop(X* x);
FCELL
sloth_f_pick(X* x, CELL a);

#endif

/* -- Memory management ---------------------------- */

/* Transform from relative to absolute addresses. */
CELL
sloth_to_abs(X* x, CELL a);
CELL
sloth_to_rel(X* x, CELL a);

/* STORE/FETCH/CSTORE/cfetch work on absolute */
/* address units, not just inside SLOTH */
/* dictionary (memory block). */
void
sloth_b_store(X* x, CELL a, BYTE_ v);
BYTE_
sloth_b_fetch(X* x, CELL a);
void
sloth_c_store(X* x, CELL a, uCHAR v);
uCHAR
sloth_c_fetch(X* x, CELL a);
void
sloth_store(X* x, CELL a, CELL v);
CELL
sloth_fetch(X* x, CELL a);

#ifndef SLOTH_WITHOUT_FLOATING_POINT

void
sloth_f_store(X* x, CELL a, FCELL v);
FCELL
sloth_f_fetch(X* x, CELL a);
void
sloth_s_f_store(X* x, CELL a, SFCELL v);
SFCELL
sloth_s_f_fetch(X* x, CELL a);
void
sloth_d_f_store(X* x, CELL a, DFCELL v);
DFCELL
sloth_d_f_fetch(X* x, CELL a);

#endif

/* Setting and getting cells in memory */

void
sloth_set(X* x, CELL a, CELL v);
CELL
sloth_get(X* x, CELL a);

void
sloth_user_set(X* x, CELL a, CELL v);
CELL
sloth_user_get(X* x, CELL a);

/* Working with the HERE pointer */

CELL
sloth_here(X* x);
void
sloth_allot(X* x, CELL v);
CELL
sloth_aligned(CELL a);

void
sloth_here_(X* x);
void
sloth_allot_(X* x);
void
sloth_align_(X* x);

/* Moving data from stack to dictionary */
/* and viceversa */

void
sloth_c_fetch_(X* x);
void
sloth_c_store_(X* x);
void
sloth_fetch_(X* x);
void
sloth_store_(X* x);

void
sloth_cells_(X* x);
void
sloth_chars_(X* x);

/* Inspecting memory */

void
sloth_unused_(X* x);

/* -- Basic compilation ---------------------------- */

void
sloth_comma(X* x, CELL v);
void
sloth_c_comma(X* x, uCHAR v);

#ifndef SLOTH_WITHOUT_FLOATING_POINT

void
sloth_f_comma(X* x, FCELL v);

#endif

/* -- Headers -------------------------------------- */

CELL
sloth_get_latest(X* x);
void
sloth_set_latest(X* x, CELL w);

CELL
sloth_get_link(X* x, CELL w);

CELL
sloth_get_xt(X* x, CELL w);
void
sloth_set_xt(X* x, CELL w, CELL xt);

uCHAR
sloth_get_flags(X* x, CELL w);

void
sloth_set_flags(X* x, CELL w, uCHAR v);

CELL
sloth_has_flag(X* x, CELL w, CELL v);

void
sloth_set_flag(X* x, CELL w, uCHAR v);

void
sloth_unset_flag(X* x, CELL w, uCHAR v);

uCHAR
sloth_get_namelen(X* x, CELL w);

CELL
sloth_get_name_addr(X* x, CELL w);

/* Header structure: */
/* Link CELL					@ NT */
/* XT CELL						@ NT + sCELL */
/* Wordlist CELL			@ NT + 2*sCELL */
/* Flags uCHAR					@ NT + 3*sCELL */
/* Namelen uCHAR				@ NT + 3*sCELL + suCHAR */
/* Name uCHAR*namelen	@ NT + 3*sCELL + 2*suCHAR */

CELL
sloth_header(X* x, CELL n, CELL l);

/* -- Inner interpreter ---------------------------- */

CELL
sloth_op(X* x);
void
sloth__do_prim(X* x, CELL p);
void
sloth__call(X* x, CELL q);
void
sloth__execute(X* x, CELL q);
void
sloth__inner(X* x);

void
sloth_eval(X* x, CELL q);

#ifndef SLOTH_WITHOUT_FLOATING_POINT

FCELL
sloth_f_op(X* x);

#endif

/* -- Tracing inner interpreter -------------------- */

void
sloth__debug(X* x, CELL debug_xt);
void
sloth__debug_inner(X* x, CELL debug_xt);

void
sloth_debug_(X* x);

/* Inner interpreter primitives */

void
sloth_exit_(X* x);

void
sloth_lit_(X* x);
void
sloth_rip_(X* x);

#ifndef SLOTH_WITHOUT_FLOATING_POINT

void
sloth_f_lit_(X* x);

#endif

void
sloth_branch_(X* x);
void
sloth_zbranch_(X* x);

/* -- Exceptions ----------------------------------- */

CELL
sloth_catch(X* x, CELL q);
void
sloth_throw(X* x, CELL e);

void
sloth_catch_(X* x);
void
sloth_throw_(X* x);

/* -- Arithmetic and logical operations ------------ */

void
sloth_and_(X* x);
void
sloth_invert_(X* x);
void
sloth_l_shift_(X* x);
void
sloth_minus_(X* x);
void
sloth_plus_(X* x);
void
sloth_r_shift_(X* x);
void
sloth_star_(X* x);
void
sloth_two_slash_(X* x);
void
sloth_u_m_star_(X* x);
void
sloth_u_m_slash_mod_(X* x);

/* -- Comparison operations ------------------------ */

void
sloth_equals_(X* x);
void
sloth_less_than_(X* x);

/* -- Strings -------------------------------------- */

void
sloth_string_(X* x);

/* TODO (CSTRING) is used only by CLITERAL */
/* that is used only by C" that is never used. */
/* It could be taken from here by making a */
/* Forth version that stores a normal string */
/* literal and copies it to a transient region */
/* or to the CBuffer, or even to the normal */
/* string buffer. */
void
sloth_c_string_(X* x);

/* MOVE moves address units, not characters */
void
sloth_move_(X* x);

/* -- Searching for words -------------------------- */

/* Compare without case */
int
sloth__compare(X* x, CELL a1, uCELL u1, CELL a2,
               uCELL u2);
CELL
sloth__search_word(X* x, CELL n, int l);
CELL
sloth_find_word(X* x, const char* name);

void
sloth_find_(X* x);

/* -- More compilation ----------------------------- */

void
sloth_compile(X* x, CELL xt);
void
sloth_literal(X* x, CELL n);

#ifndef SLOTH_WITHOUT_FLOATING_POINT

void
sloth_fliteral(X* x, FCELL n);

#endif

/* -- Quotations ----------------------------------- */

void
sloth_quotation_(X* x);
void
sloth_start_quotation_(X* x);

void
sloth_end_quotation_(X* x);

/* -- End work session ----------------------------- */

void
sloth_bye_(X* x);

/* -- Input/output and parsing operations ---------- */

void
sloth_emit_(X* x);
void
sloth_key_(X* x);

void
sloth_set_output(X* x, SlothOutput fn);
void
sloth_set_input(X* x, SlothInput fn);

void
sloth_source_(X* x);
void
sloth_word_(X* x);

int
sloth__ud_to_off(uCELL hi, uCELL lo, sloth_off_t* out);
void
sloth__push_off(X* x, sloth_off_t v, CELL ior);

void
sloth_file_position_(X* x);
void
sloth_read_line_(X* x);

/* TODO Refill could be implemented in ans.4th. */
/* As I have created the api functions READ-LINE */
/* and FILE-POSITION. */
/* Except for the comments on the few first */
/* lines (that can be removed without problems */
/* as \ is the fourth definition found), REFILL */
/* is not used again until the definition of */
/* ( in line 196 */
void
sloth_refill_(X* x);

/* TODO Could SAVE-INPUT and RESTORE-INPUT be */
/* implemented in ANS Forth? SAVE-INPUT surely... */
void
sloth_save_input_(X* x);
void
sloth_restore_input_(X* x);

void
sloth__save_input_and_path(X* x);
void
sloth__restore_input_and_path(X* x);
void
sloth__add_to_included_files_list(X* x, const char* a,
                                  int l);

/* TODO INCLUDED can not be implemented in */
/* ANS Forth because its needed to include */
/* ans.4th itself. */
/* But this function is very complex and that */
/* will make it error prone when porting to */
/* another language. Try to simplify it and */
/* use READ-LINE, etc. from Forth */

/* INCLUDED is a complex function because it */
/* tries to find the indicated file in several */
/* directories. */
/* It first tries to open it as an absolute */
/* path/current directory. If its not possible */
/* to open it, it reuses the last path from the */
/* previous opened file. */
void
sloth_included_(X* x);

/* -- Defining words ------------------------------- */

void
sloth_colon_(X* x);
void
sloth_colon_no_name_(X* x);
void
sloth_semicolon_(X* x);
void
sloth_recurse_(X* x);
void
sloth_immediate_(X* x);
void
sloth_postpone_(X* x);

void
sloth_compile_comma_(X* x);
void
sloth_create_name_(X* x);
void
sloth_create_(X* x);
void
sloth_do_does_(X* x);
void
sloth_does_(X* x);

void
sloth_evaluate_(X* x);
void
sloth_execute_(X* x);

/* -- Outer interpreter ---------------------------- */

void
sloth_interpret_(X* x);

/* -- Environment queries -------------------------- */

void
sloth_environment_(X* x);

/* -- Floating point word set ---------------------- */

/* Constructing compiler and interpreter */
/* system extensions */

void
sloth_f_align_(X* x);
void
sloth_f_aligned_(X* x);
void
sloth_f_literal_(X* x);
void
sloth_floats_(X* x);
void
sloth_float_plus_(X* x);

void
sloth_s_f_aligned_(X* x);
void
sloth_d_f_aligned_(X* x);

void
sloth_s_floats_(X* x);
void
sloth_d_floats_(X* x);

/* Manipulating stack items */

void
sloth_f_depth_(X* x);
void
sloth_f_drop_(X* x);
void
sloth_f_dup_(X* x);
void
sloth_f_over_(X* x);
void
sloth_f_rot_(X* x);
void
sloth_f_swap_(X* x);

/* Comparison operations */

void
sloth_f_less_than_(X* x);
void
sloth_f_zero_less_than_(X* x);
void
sloth_f_zero_equals_(X* x);

/* Memory-stack transfer operations */

void
sloth_f_fetch_(X* x);
void
sloth_f_store_(X* x);
void
sloth_s_f_fetch_(X* x);
void
sloth_s_f_store_(X* x);
void
sloth_d_f_fetch_(X* x);
void
sloth_d_f_store_(X* x);

/* Commands to define data structures */

void
sloth_f_constant_(X* x);
void
sloth_f_variable_(X* x);

/* Number-type conversion operators */

void
sloth_d_to_f_(X* x);
void
sloth_f_to_d_(X* x);

/* Arithmetic and logical operations */

void
sloth_f_abs_(X* x);
void
sloth_f_plus_(X* x);
void
sloth_f_minus_(X* x);
void
sloth_f_star_(X* x);
void
sloth_f_star_star_(X* x);
void
sloth_f_slash_(X* x);
void
sloth_floor_(X* x);
void
sloth_f_max_(X* x);
void
sloth_f_min_(X* x);
void
sloth_f_negate_(X* x);
void
sloth_f_round_(X* x);
void
sloth_f_proximate_(X* x);
void
sloth_f_atan2_(X* x);
void
sloth_f_sqrt_(X* x);
void
sloth_f_l_n_(X* x);
void
sloth_f_sine_(X* x);
void
sloth_f_cos_(X* x);
void
sloth_f_sine_cos_(X* x);
void
sloth_f_tan_(X* x);
void
sloth_f_a_sine_(X* x);
void
sloth_f_a_cos_(X* x);
void
sloth_f_a_tan_(X* x);
void
sloth_f_exp_(X* x);
void
sloth_f_exp_m_one_(X* x);
void
sloth_f_log_ten_(X* x);
void
sloth_f_l_n_p_one_(X* x);
void
sloth_f_a_log_(X* x);
void
sloth_f_sin_h_(X* x);
void
sloth_f_cos_h_(X* x);
void
sloth_f_tan_h_(X* x);
void
sloth_f_a_sine_h_(X* x);
void
sloth_f_a_cos_h_(X* x);

/* String/numeric conversion */

void
sloth_to_float_(X* x);
void
sloth_represent_(X* x);

/* Output operations */

void
sloth_f_dot_(X* x);
void
sloth_f_s_dot_(X* x);
void
sloth_f_e_dot_(X* x);

/* Non ANS floating point helpers */

void
sloth_f_dot_s_(X* x);

/* -- Primitives that I don't like too much -------- */

void
sloth_self_(X* x);
void
sloth_dict_(X* x);
void
sloth_empty_return_stack_(X* x);

/* -- Primitive, word and user variable creation --- */

CELL
sloth_primitive(X* x, F f);
CELL
sloth_code(X* x, const char* name, CELL xt);
void
sloth_user_variable(X* x, const char* name, CELL d,
                    CELL v);

/* -- Bootstrapping -------------------------------- */

void
sloth_bootstrap_kernel(X* x);
void
sloth_bootstrap(X* x);

/* -- Context initialization and destruction ------- */

void
sloth__init(X* x, uCELL d, uCELL dz, uCELL u,
            uCELL uz);
X*
sloth_create(size_t psize, size_t dsize, size_t usize);
sloth_P*
sloth_primitives_new(size_t capacity);
void
sloth_primitives_seal(sloth_P* p);
void
sloth_primitives_free(sloth_P* p);
X*
sloth_create_with_primitives(sloth_P* p, size_t dsize,
                             size_t usize);
X*
sloth_new(void);
void
sloth_free(X* x);

/* -- Helpers to work with files from C ------------ */

void
sloth_set_root_path(X* x, const char* s);
int
sloth_include(X* x, const char* f);
void
sloth_evaluate(X* x, const char* s);
void
sloth_interpret_stdin(X* x);
int
sloth_include_path(X* x, const char* name);

/* -- Helper REPL ---------------------------------- */

void
sloth_repl(X* x);
void
sloth_run(X* x);

#ifdef __cplusplus
}
#endif

#endif
