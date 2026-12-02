#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#define PATH_SEP           '\\'
#define sloth_mkdir(p)     _mkdir(p)
#define sloth_rmdir(p)     _rmdir(p)
#define sloth_chdir(p)     _chdir(p)
#define sloth_getcwd(b, n) _getcwd((b), (n))
#else
#include <unistd.h>
#include <sys/stat.h>
#ifndef MAX_PATH
#define MAX_PATH 260
#endif
#define PATH_SEP           '/'
#define sloth_mkdir(p)     mkdir((p), 0777)
#define sloth_rmdir(p)     rmdir(p)
#define sloth_chdir(p)     chdir(p)
#define sloth_getcwd(b, n) getcwd((b), (n))
#endif

#include "sloth.h"
#ifndef SLOTH_WITHOUT_FACILITY_WORD_SET
#include "facility.h"
#endif
#include "file.h"
#include "sloth_file.h"
#include "unity.h"

#ifndef SLOTH_DICTIONARY_SIZE
#define SLOTH_DICTIONARY_SIZE 262144
#endif

/* Size of the continuous path region between */
/* SLOTH_PATHS and SLOTH_INCLUDED_FILES. */
#define SLOTH_PATHS_SIZE                              \
	(SLOTH_INCLUDED_FILES - SLOTH_PATHS)

/* Mock input/output hooks for testing */
char emitted_char = 0;
int emitted_op = -1;
i32 output_available = 1;
int mock_key_char = 0;
int mock_input_op = -1;

static i32
mock_output_(X* x, int op, u8 c) {
	(void)x;
	emitted_op = op;
	if (op == SLOTH_IO_EMIT_WRITE) {
		emitted_char = (char)c;
		return 0;
	}
	if (op == SLOTH_IO_EMIT_AVAILABLE)
		return output_available;
	return 0;
}

static i32
mock_input_(X* x, int op) {
	(void)x;
	mock_input_op = op;
	return mock_key_char;
}

X* x;
char ibuf[1024];

void
setUp(void) {
	/* Create a VM with 64 primitive slots and 32767 */
	/* bytes of dictionary. */
	x = sloth_create(256, 32767, 1024);
	sloth_set_input(x, mock_input_);
	sloth_set_output(x, mock_output_);
}

void
tearDown(void) {
	sloth_free(x);
}

void
test_context_init(void) {
	TEST_ASSERT_NOT_NULL(x);
	TEST_ASSERT_EQUAL(0, x->sp);
	TEST_ASSERT_EQUAL(0, x->rp);
	TEST_ASSERT_EQUAL(-1, x->ip);
	TEST_ASSERT_NOT_NULL((void*)x->d);
	TEST_ASSERT_NOT_NULL((void*)x->u);
	TEST_ASSERT_EQUAL(32767, x->dz);
	TEST_ASSERT_EQUAL(1024, x->uz);
	TEST_ASSERT_EQUAL(-1, x->jmpbuf_idx);
	TEST_ASSERT_EQUAL(*((CELL*)(x->d + 0 * sCELL)),
	                  x->d + 3 * sCELL);
	TEST_ASSERT_EQUAL(*((CELL*)(x->d + 1 * sCELL)), 0);
	TEST_ASSERT_EQUAL(*((CELL*)(x->d + 2 * sCELL)), 0);
	TEST_ASSERT_EQUAL(*((CELL*)(x->u + 0 * sCELL)),
	                  x->d + 2 * sCELL);
}

void
test_new(void) {
	X* x2 = sloth_new();
	TEST_ASSERT_NOT_NULL(x2);
	TEST_ASSERT_EQUAL(512, x2->p->pz);
	TEST_ASSERT_EQUAL(SLOTH_DICTIONARY_SIZE, x2->dz);
	TEST_ASSERT_EQUAL(
	    (CELL)(SLOTH_LAST_USER_VAR + sCELL), x2->uz);
	sloth_free(x2);
}

static void
shared_custom(X* x) {
	sloth_push(x, 1234);
}

void
test_shared_primitives(void) {
	sloth_P* p;
	X* a;
	X* b;
	CELL xt;

	p = sloth_primitives_new(512);
	TEST_ASSERT_NOT_NULL(p);

	a = sloth_create_with_primitives(p, 32767, 1024);
	TEST_ASSERT_NOT_NULL(a);
	sloth_bootstrap(a);
	xt = sloth_primitive(a, &shared_custom);
	sloth_code(a, "SHARED-CUSTOM", xt);

	sloth_primitives_seal(p);
	TEST_ASSERT_TRUE(p->frozen);
	TEST_ASSERT_EQUAL(p->last, p->pz);

	b = sloth_create_with_primitives(p, 32767, 1024);
	TEST_ASSERT_NOT_NULL(b);
	sloth_bootstrap(b);
	xt = sloth_primitive(b, &shared_custom);
	sloth_code(b, "SHARED-CUSTOM", xt);

	TEST_ASSERT_TRUE(a->p == b->p);
	TEST_ASSERT_TRUE(b->p == p);
	TEST_ASSERT_EQUAL(p->last, b->pnext);

	sloth__execute(
	    b, sloth_get_xt(
	           b, sloth_find_word(b, "SHARED-CUSTOM")));
	TEST_ASSERT_EQUAL(1234, sloth_pop(b));

	sloth_free(b);
	sloth_free(a);
	sloth_primitives_free(p);
}

/* -- Data and return stack ------------------------ */

void
test_data_stack(void) {
	sloth_push(x, 42);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(42, x->s[0]);

	sloth_push(x, 100);
	TEST_ASSERT_EQUAL(2, x->sp);
	TEST_ASSERT_EQUAL(100, x->s[1]);
	TEST_ASSERT_EQUAL(42, x->s[0]);

	sloth_dup_(x);
	TEST_ASSERT_EQUAL(3, x->sp);
	TEST_ASSERT_EQUAL(100, x->s[2]);
	TEST_ASSERT_EQUAL(100, x->s[1]);
	TEST_ASSERT_EQUAL(42, x->s[0]);
	sloth_drop_(x);
	TEST_ASSERT_EQUAL(2, x->sp);
	sloth_swap_(x);
	TEST_ASSERT_EQUAL(2, x->sp);
	TEST_ASSERT_EQUAL(42, sloth_pop(x));
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(100, sloth_pop(x));
	TEST_ASSERT_EQUAL(0, x->sp);
}

void
test_over_(void) {
	sloth_push(x, 42);
	sloth_push(x, 100);
	sloth_over_(x);
	TEST_ASSERT_EQUAL(3, x->sp);
	TEST_ASSERT_EQUAL(42, x->s[2]);
	TEST_ASSERT_EQUAL(100, x->s[1]);
	TEST_ASSERT_EQUAL(42, x->s[0]);
}

void
test_return_stack(void) {
	sloth_rpush(x, 42);
	TEST_ASSERT_EQUAL(1, x->rp);
	TEST_ASSERT_EQUAL(42, x->r[0]);

	sloth_rpush(x, 100);
	TEST_ASSERT_EQUAL(2, x->rp);
	TEST_ASSERT_EQUAL(100, x->r[1]);
	TEST_ASSERT_EQUAL(42, x->r[0]);

	sloth_r_from_(x);
	TEST_ASSERT_EQUAL(1, x->rp);
	TEST_ASSERT_EQUAL(42, x->r[0]);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(100, x->s[0]);

	sloth_to_r_(x);
	TEST_ASSERT_EQUAL(2, x->rp);
	TEST_ASSERT_EQUAL(100, x->r[1]);
	TEST_ASSERT_EQUAL(42, x->r[0]);

	TEST_ASSERT_EQUAL(100, sloth_rpop(x));
	TEST_ASSERT_EQUAL(1, x->rp);
	TEST_ASSERT_EQUAL(42, sloth_rpop(x));
	TEST_ASSERT_EQUAL(0, x->rp);
}

/* -- Memory management ---------------------------- */

void
test_memory(void) {
	TEST_ASSERT_EQUAL(x->d, sloth_to_abs(x, 0));
	TEST_ASSERT_EQUAL(0, sloth_to_rel(x, x->d));

	sloth_b_store(x, sloth_to_abs(x, 1000), -33);
	TEST_ASSERT_EQUAL(
	    -33, sloth_b_fetch(x, sloth_to_abs(x, 1000)));

	sloth_c_store(x, sloth_to_abs(x, 1000), 'a');
	TEST_ASSERT_EQUAL(
	    'a', sloth_c_fetch(x, sloth_to_abs(x, 1000)));

	sloth_store(x, sloth_to_abs(x, 1000), 123);
	TEST_ASSERT_EQUAL(
	    123, sloth_fetch(x, sloth_to_abs(x, 1000)));

	sloth_set(x, 1000, 13);
	TEST_ASSERT_EQUAL(13, sloth_get(x, 1000));

	sloth_user_set(x, 1000, 111);
	TEST_ASSERT_EQUAL(111, sloth_user_get(x, 1000));

	TEST_ASSERT_EQUAL(x->d + 3 * sCELL, sloth_here(x));
	sloth_allot(x, sCELL);
	TEST_ASSERT_EQUAL(x->d + 4 * sCELL, sloth_here(x));

	sloth_allot(x, suCHAR);
	TEST_ASSERT_EQUAL(x->d + 5 * sCELL,
	                  sloth_aligned(sloth_here(x)));
	sloth_align_(x);
	TEST_ASSERT_EQUAL(x->d + 5 * sCELL, sloth_here(x));

	sloth_push(x, 99);
	sloth_push(x, sloth_to_abs(x, 1000));
	sloth_store_(x);
	sloth_push(x, sloth_to_abs(x, 1000));
	sloth_fetch_(x);
	TEST_ASSERT_EQUAL(99, sloth_pop(x));

	sloth_push(x, 127);
	sloth_push(x, sloth_to_abs(x, 1000));
	sloth_c_store_(x);
	sloth_push(x, sloth_to_abs(x, 1000));
	sloth_c_fetch_(x);
	TEST_ASSERT_EQUAL(127, sloth_pop(x));

	sloth_push(x, 1);
	sloth_cells_(x);
	TEST_ASSERT_EQUAL(sCELL, sloth_pop(x));

	sloth_push(x, 1);
	sloth_chars_(x);
	TEST_ASSERT_EQUAL(suCHAR, sloth_pop(x));

	sloth_unused_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL((x->d + x->dz) - sloth_here(x),
	                  sloth_pop(x));
}

void
test_allot_(void) {
	CELL here = sloth_here(x);
	sloth_push(x, 10);
	sloth_allot_(x);
	TEST_ASSERT_EQUAL(0, x->sp);
	TEST_ASSERT_EQUAL(here + 10, sloth_here(x));
}

void
test_here_(void) {
	sloth_here_(x);
	TEST_ASSERT_EQUAL(sloth_here(x), sloth_pop(x));
	sloth_here_(x);
	TEST_ASSERT_EQUAL(sloth_fetch(x, x->d),
	                  sloth_pop(x));
}

/* -- Compilation ---------------------------------- */

void
test_compilation(void) {
	TEST_ASSERT_EQUAL(x->d + 3 * sCELL, sloth_here(x));
	sloth_comma(x, 13);
	TEST_ASSERT_EQUAL(x->d + 4 * sCELL, sloth_here(x));
	TEST_ASSERT_EQUAL(13,
	                  sloth_fetch(x, x->d + 3 * sCELL));

	sloth_c_comma(x, 17);
	TEST_ASSERT_EQUAL(x->d + 4 * sCELL + suCHAR,
	                  sloth_here(x));
	TEST_ASSERT_EQUAL(
	    17, sloth_c_fetch(x, x->d + 4 * sCELL));
}

/* -- Headers -------------------------------------- */

void
test_get_set_latest(void) {
	TEST_ASSERT_EQUAL(0, sloth_get_latest(x));
	sloth_set_latest(x, 13);
	TEST_ASSERT_EQUAL(13, sloth_get_latest(x));
}

void
test_get_link(void) {
	sloth_set(x, 100, 13);
	TEST_ASSERT_EQUAL(
	    13, sloth_get_link(x, sloth_to_abs(x, 100)));
}

void
test_get_set_xt(void) {
	sloth_set_xt(x, sloth_to_abs(x, 100), 17);
	TEST_ASSERT_EQUAL(
	    17, sloth_get_xt(x, sloth_to_abs(x, 100)));
}

void
test_get_set_flags(void) {
	sloth_set_flags(x, sloth_to_abs(x, 100), 33);
	TEST_ASSERT_EQUAL(
	    33, sloth_get_flags(x, sloth_to_abs(x, 100)));
}

void
test_has_set_unset_flag(void) {
	sloth_set_flags(x, sloth_to_abs(x, 100), 0);
	TEST_ASSERT_FALSE(
	    sloth_has_flag(x, sloth_to_abs(x, 100), 2));
	sloth_set_flag(x, sloth_to_abs(x, 100), 2);
	TEST_ASSERT_TRUE(
	    sloth_has_flag(x, sloth_to_abs(x, 100), 2));
	sloth_unset_flag(x, sloth_to_abs(x, 100), 2);
	TEST_ASSERT_FALSE(
	    sloth_has_flag(x, sloth_to_abs(x, 100), 2));
}

void
test_headers(void) {
	char name[] = "NEW-WORD";
	CELL w = sloth_here(x);
	sloth_header(x, (CELL)(uCELL)name,
	             (CELL)strlen(name));
	TEST_ASSERT_EQUAL(
	    sloth_aligned(w + 2 * sCELL + 2 * suCHAR
	                  + strlen(name) * suCHAR),
	    sloth_here(x));
	TEST_ASSERT_EQUAL(sloth_aligned(sloth_here(x)),
	                  sloth_here(x));
	TEST_ASSERT_EQUAL(x->d + 3 * sCELL,
	                  sloth_get_latest(x));
	TEST_ASSERT_EQUAL(0,
	                  sloth_fetch(x, x->d + 3 * sCELL));
	TEST_ASSERT_EQUAL(sloth_here(x),
	                  sloth_fetch(x, x->d + 4 * sCELL));
	TEST_ASSERT_EQUAL(
	    0, sloth_c_fetch(x, x->d + 5 * sCELL));
	TEST_ASSERT_EQUAL(
	    (uCHAR)strlen(name),
	    sloth_c_fetch(x, x->d + 5 * sCELL + 1 * suCHAR));
	TEST_ASSERT_EQUAL_MEMORY(
	    name, x->d + 5 * sCELL + 2 * suCHAR,
	    strlen(name));
}

void
test_name_and_len(void) {
	char name[] = "TEST-WORD";
	CELL w = sloth_header(x, (CELL)(uCELL)name,
	                      (CELL)strlen(name));
	TEST_ASSERT_EQUAL(strlen(name),
	                  sloth_get_namelen(x, w));
	TEST_ASSERT_EQUAL_MEMORY(
	    name, (char*)(uCELL)sloth_get_name_addr(x, w),
	    sloth_get_namelen(x, w));
}

/* -- Primitive and word creation ------------------ */

int my_var = 11;
void
my_primitive(X* x) {
	(void)x;
	my_var = 17;
}

void
test_primitive_and_word_creation(void) {
	TEST_ASSERT_EQUAL(0, x->p->last);
	TEST_ASSERT_EQUAL(-1,
	                  sloth_primitive(x, &my_primitive));
	TEST_ASSERT_EQUAL(1, x->p->last);
	TEST_ASSERT_EQUAL(&my_primitive, *x->p->p);

	sloth_code(x, "MY-PRIMITIVE", -1);
	TEST_ASSERT_EQUAL(-1,
	                  sloth_fetch(x, x->d + 4 * sCELL));
	TEST_ASSERT_EQUAL_MEMORY(
	    "MY-PRIMITIVE", x->d + 5 * sCELL + 2 * suCHAR,
	    strlen("MY-PRIMITIVE"));
}

/* -- Inner interpreter ---------------------------- */

void
test_op(void) {
	sloth_set(x, 3 * sCELL, 11);
	x->ip = sloth_to_abs(x, 3 * sCELL);
	TEST_ASSERT_EQUAL(11, sloth_op(x));
	TEST_ASSERT_EQUAL(sloth_to_abs(x, 4 * sCELL), x->ip);
}

void
test_do_prim(void) {
	TEST_ASSERT_EQUAL(11, my_var);
	sloth_primitive(x, &my_primitive);
	sloth__do_prim(x, -1);
	TEST_ASSERT_EQUAL(17, my_var);
}

void
test_call(void) {
	x->ip = -1;
	sloth__call(x, 17);
	TEST_ASSERT_EQUAL(17, x->ip);
	TEST_ASSERT_EQUAL(0, x->rp);

	/* This test ensures that if there's something in */
	/* the return stack (like storing input source */
	/* information) a call pushes the previous IP (in */
	/* this case -1) to the return stack to not EXIT */
	/* to a non IP value at the end of the called */
	/* word. */
	sloth_rpush(x, 13);
	x->ip = -1;
	sloth__call(x, 17);
	TEST_ASSERT_EQUAL(17, x->ip);
	TEST_ASSERT_EQUAL(2, x->rp);
	TEST_ASSERT_EQUAL(-1, x->r[1]);
	TEST_ASSERT_EQUAL(13, x->r[0]);
	sloth_rpop(x);
	sloth_rpop(x);

	x->ip = sloth_to_abs(x, 3 * sCELL);
	sloth__call(x, 19);
	TEST_ASSERT_EQUAL(19, x->ip);
	TEST_ASSERT_EQUAL(1, x->rp);
	TEST_ASSERT_EQUAL(sloth_to_abs(x, 3 * sCELL),
	                  x->r[0]);
	sloth_rpop(x);

	sloth__call(x, -1);
	TEST_ASSERT_EQUAL(-1, x->ip);
}

void
test_execute(void) {
	sloth_primitive(x, &my_primitive);

	my_var = 11;
	sloth__execute(x, -1);
	TEST_ASSERT_EQUAL(17, my_var);

	x->ip = -1;
	sloth__execute(x, sloth_to_abs(x, 3 * sCELL));
	TEST_ASSERT_EQUAL(0, x->rp);
	TEST_ASSERT_EQUAL(sloth_to_abs(x, 3 * sCELL), x->ip);
}

void
my_exit(X* x) {
	x->ip = -1;
}

void
test_inner(void) {
	sloth_set(x, 3 * sCELL,
	          sloth_primitive(x, my_primitive));
	sloth_set(x, 4 * sCELL, sloth_primitive(x, my_exit));
	x->ip = sloth_to_abs(x, 3 * sCELL);
	my_var = 11;
	sloth__inner(x);
	TEST_ASSERT_EQUAL(17, my_var);
	TEST_ASSERT_EQUAL(-1, x->ip);
}

void
test_eval(void) {
	sloth_set(x, 3 * sCELL,
	          sloth_primitive(x, my_primitive));
	sloth_set(x, 4 * sCELL, sloth_primitive(x, my_exit));

	x->ip = sloth_to_abs(x, 3 * sCELL);
	my_var = 11;
	sloth_eval(x, x->ip);
	TEST_ASSERT_EQUAL(17, my_var);
	TEST_ASSERT_EQUAL(-1, x->ip);

	my_var = 11;
	x->ip = -1;
	sloth_eval(x, x->ip);
	TEST_ASSERT_EQUAL(17, my_var);
}

void
my_debug(X* x) {
	(void)x;
	my_var = 23;
}

void
test_debug_inner(void) {
	sloth_set(x, 3 * sCELL,
	          sloth_primitive(x, my_primitive));
	sloth_set(x, 4 * sCELL, sloth_primitive(x, my_exit));
	sloth_primitive(x, &my_debug);
	my_var = 11;
	x->ip = sloth_to_abs(x, 4 * sCELL);
	sloth__debug_inner(x, -3);
	TEST_ASSERT_EQUAL(23, my_var);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(sloth_to_abs(x, 4 * sCELL),
	                  x->s[0]);
}

int pre_var = 11;
void
pre_xt(X* x) {
	(void)x;
	pre_var = 13;
}
int inner_var = 17;
void
inner_xt(X* x) {
	(void)x;
	inner_var = 19;
}
int post_var = 23;
void
post_xt(X* x) {
	(void)x;
	post_var = 27;
}

void
test_debug_(void) {
	sloth_primitive(x, my_exit);
	sloth_primitive(x, pre_xt);
	sloth_primitive(x, inner_xt);
	sloth_primitive(x, post_xt);

	sloth_push(x, -1);
	sloth_push(x, -2);
	sloth_push(x, -3);
	sloth_push(x, -4);

	sloth_debug_(x);

	TEST_ASSERT_EQUAL(13, pre_var);
	TEST_ASSERT_EQUAL(17, inner_var);
	TEST_ASSERT_EQUAL(27, post_var);

	sloth_set(x, 3 * sCELL, -1);

	pre_var = 11;
	inner_var = 17;
	post_var = 23;

	sloth_push(x, sloth_to_abs(x, 3 * sCELL));
	sloth_push(x, -2);
	sloth_push(x, -3);
	sloth_push(x, -4);

	sloth_debug_(x);

	TEST_ASSERT_EQUAL(13, pre_var);
	TEST_ASSERT_EQUAL(19, inner_var);
	TEST_ASSERT_EQUAL(27, post_var);
}

/* -- Exceptions ----------------------------------- */

void
throw_42_prim(X* x) {
	sloth_throw(x, 42);
}

void
test_catch_no_throw(void) {
	CELL p = sloth_primitive(x, my_primitive);
	CELL e = sloth_catch(x, p);
	TEST_ASSERT_EQUAL(0, x->sp);
	TEST_ASSERT_EQUAL(0, e);
	TEST_ASSERT_EQUAL(-1, x->jmpbuf_idx);
}

void
test_catch_throw(void) {
	CELL p = sloth_primitive(x, throw_42_prim);
	CELL e = sloth_catch(x, p);
	TEST_ASSERT_EQUAL(0, x->sp);
	TEST_ASSERT_EQUAL(42, e);
	TEST_ASSERT_EQUAL(-1, x->jmpbuf_idx);
}

void
test_catch_restores_stack(void) {
	CELL p, e;
	sloth_push(x, 1);
	sloth_push(x, 2);
	p = sloth_primitive(x, throw_42_prim);
	e = sloth_catch(x, p);
	TEST_ASSERT_EQUAL(2, x->sp);
	TEST_ASSERT_EQUAL(42, e);
	TEST_ASSERT_EQUAL(2, sloth_pop(x));
	TEST_ASSERT_EQUAL(1, sloth_pop(x));
	TEST_ASSERT_EQUAL(-1, x->jmpbuf_idx);
}

void
nested_throw_test_prim(X* x) {
	CELL p = sloth_primitive(x, throw_42_prim);
	sloth_push(x, sloth_catch(x, p));
}

void
test_nested_catch(void) {
	CELL p = sloth_primitive(x, nested_throw_test_prim);
	CELL e = sloth_catch(x, p);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, e);
	TEST_ASSERT_EQUAL(42, sloth_pop(x));
	TEST_ASSERT_EQUAL(-1, x->jmpbuf_idx);
}

void
test_catch_throw_prim(void) {
	CELL p = sloth_primitive(x, throw_42_prim);
	sloth_push(x, p);
	sloth_catch_(x);
	TEST_ASSERT_EQUAL(42, sloth_pop(x));

	sloth_push(x, 0); /* No error */
	sloth_throw_(x);
	TEST_ASSERT_EQUAL(0, x->sp);
}

void
test_throw_data_stack_underflow(void) {
	F prims[]
	    = {&sloth_dup_,      &sloth_drop_,
	       &sloth_over_,     &sloth_swap_,
	       &sloth_plus_,     &sloth_minus_,
	       &sloth_star_,     &sloth_two_slash_,
	       &sloth_equals_,   &sloth_less_than_,
	       &sloth_invert_,   &sloth_and_,
	       &sloth_l_shift_,  &sloth_r_shift_,
	       &sloth_u_m_star_, &sloth_u_m_slash_mod_};
	int i;
	for (i = 0; i < 16; i++) {
		CELL p = sloth_primitive(x, prims[i]);
		TEST_ASSERT_EQUAL(SLOTH_STACK_UNDERFLOW,
		                  sloth_catch(x, p));
		TEST_ASSERT_EQUAL(0, x->sp);
	}
}

void
test_throw_data_stack_overflow(void) {
	CELL p = sloth_primitive(x, &sloth_dup_);
	CELL i;
	for (i = 0; i < SLOTH_STACK_SIZE; i++)
		sloth_push(x, i);
	TEST_ASSERT_EQUAL(SLOTH_STACK_OVERFLOW,
	                  sloth_catch(x, p));
	TEST_ASSERT_EQUAL(SLOTH_STACK_SIZE, x->sp);
}

void
test_throw_return_stack_overflow(void) {
	CELL p = sloth_primitive(x, &sloth_to_r_);
	CELL i;
	for (i = 0; i < SLOTH_RETURN_STACK_SIZE; i++)
		sloth_rpush(x, i);
	TEST_ASSERT_EQUAL(SLOTH_RETURN_STACK_OVERFLOW,
	                  sloth_catch(x, p));
	TEST_ASSERT_EQUAL(SLOTH_RETURN_STACK_SIZE, x->rp);
}

void
test_throw_return_stack_underflow(void) {
	CELL p = sloth_primitive(x, &sloth_r_from_);
	TEST_ASSERT_EQUAL(SLOTH_RETURN_STACK_UNDERFLOW,
	                  sloth_catch(x, p));
	TEST_ASSERT_EQUAL(0, x->rp);
}

void
test_throw_division_by_zero(void) {
	CELL p = sloth_primitive(x, &sloth_u_m_slash_mod_);
	sloth_push(x, 0);
	sloth_push(x, 0);
	sloth_push(x, 0);
	TEST_ASSERT_EQUAL(SLOTH_DIVISION_BY_ZERO,
	                  sloth_catch(x, p));
	TEST_ASSERT_EQUAL(3, x->sp);
}

void
test_throw_tier1_data_stack_underflow(void) {
	F prims[]
	    = {&sloth_allot_,         &sloth_c_fetch_,
	       &sloth_c_store_,       &sloth_fetch_,
	       &sloth_store_,         &sloth_cells_,
	       &sloth_debug_,         &sloth_move_,
	       &sloth_find_,          &sloth_word_,
	       &sloth_compile_comma_, &sloth_create_name_,
	       &sloth_do_does_,       &sloth_evaluate_,
	       &sloth_execute_,       &sloth_environment_};
	int i;
	for (i = 0; i < 16; i++) {
		CELL p = sloth_primitive(x, prims[i]);
		TEST_ASSERT_EQUAL(SLOTH_STACK_UNDERFLOW,
		                  sloth_catch(x, p));
		TEST_ASSERT_EQUAL(0, x->sp);
	}
}

void
test_throw_tier1_data_stack_overflow(void) {
	F prims[] = {&sloth_here_,      &sloth_find_,
	             &sloth_source_,    &sloth_unused_,
	             &sloth_self_,      &sloth_dict_,
	             &sloth_save_input_};
	int j;
	for (j = 0; j < 7; j++) {
		CELL p = sloth_primitive(x, prims[j]);
		while (x->sp < SLOTH_STACK_SIZE) sloth_push(x, 0);
		TEST_ASSERT_EQUAL(SLOTH_STACK_OVERFLOW,
		                  sloth_catch(x, p));
		TEST_ASSERT_EQUAL(SLOTH_STACK_SIZE, x->sp);
	}
}

void
test_throw_tier1_compile_only(void) {
	F prims[] = {&sloth_colon_, &sloth_colon_no_name_};
	int i;
	for (i = 0; i < 2; i++) {
		CELL p = sloth_primitive(x, prims[i]);
		sloth_user_set(x, SLOTH_STATE, 1);
		TEST_ASSERT_EQUAL(SLOTH_COMPILER_NESTING,
		                  sloth_catch(x, p));
		sloth_user_set(x, SLOTH_STATE, 0);
	}
}

void
test_throw_header_zero_length_name(void) {
	CELL p = sloth_primitive(x, &sloth_create_name_);
	sloth_push(x, (CELL)(uCELL) "TEST");
	sloth_push(x, 0);
	TEST_ASSERT_EQUAL(SLOTH_ZERO_LENGTH_NAME,
	                  sloth_catch(x, p));
	TEST_ASSERT_EQUAL(2, x->sp);
}

/* -- Inner interpreter primitives ----------------- */

void
test_exit_(void) {
	/* Test rp > 0 */
	sloth_rpush(x, 100);
	sloth_exit_(x);
	TEST_ASSERT_EQUAL(100, x->ip);
	TEST_ASSERT_EQUAL(0, x->rp);

	/* Test rp == 0 */
	sloth_exit_(x);
	TEST_ASSERT_EQUAL(-1, x->ip);
}

void
test_lit_(void) {
	sloth_set(x, 3 * sCELL, 42);
	x->ip = sloth_to_abs(x, 3 * sCELL);
	sloth_lit_(x);
	TEST_ASSERT_EQUAL(42, sloth_pop(x));
	TEST_ASSERT_EQUAL(sloth_to_abs(x, 4 * sCELL), x->ip);
}

void
test_rip_(void) {
	CELL base_ip = sloth_to_abs(x, 3 * sCELL);
	sloth_set(x, 3 * sCELL, 10 * sCELL); /* offset */
	x->ip = base_ip;
	sloth_rip_(x);
	TEST_ASSERT_EQUAL(base_ip + 9 * sCELL, sloth_pop(x));
	TEST_ASSERT_EQUAL(base_ip + sCELL, x->ip);
}

void
test_branch_(void) {
	CELL base_ip = sloth_to_abs(x, 3 * sCELL);
	sloth_set(x, 3 * sCELL, 10 * sCELL); /* offset */
	x->ip = base_ip;
	sloth_branch_(x);
	TEST_ASSERT_EQUAL(base_ip + 10 * sCELL, x->ip);
}

void
test_zbranch_(void) {
	CELL base_ip = sloth_to_abs(x, 3 * sCELL);
	sloth_set(x, 3 * sCELL, 10 * sCELL);

	/* Case 0: TOS is 0 (should branch) */
	x->ip = base_ip;
	sloth_push(x, 0);
	sloth_zbranch_(x);
	TEST_ASSERT_EQUAL(base_ip + 10 * sCELL, x->ip);

	/* Case 1: TOS is NOT 0 (should NOT branch) */
	x->ip = base_ip;
	sloth_push(x, 1);
	sloth_zbranch_(x);
	TEST_ASSERT_EQUAL(base_ip + sCELL, x->ip);
}

/* -- Arithmetic and logical operations ------------ */

/* These words implement ANS Forth tests adapted to */
/* C */

#define SLOTH_MAXUINT      ((uCELL)~0)
#define SLOTH_MAXINT       (((uCELL)~0) >> 1)
#define SLOTH_MININT       (~(((uCELL)~0) >> 1))
#define SLOTH_MIDUINT      ((((uCELL)~0)) >> 1)
#define SLOTH_MIDUINTplus1 (~(((uCELL)~0) >> 1))

#define S0 0
#define S1 ((uCELL)~0)

#define MSB ((CELL) ~(((uCELL)~0) >> 1))

void
test_invert_(void) {
	sloth_push(x, 0);
	sloth_invert_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(-1, sloth_pop(x));

	sloth_push(x, -1);
	sloth_invert_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
}

void
test_and_(void) {
	sloth_push(x, 0);
	sloth_push(x, 0);
	sloth_and_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, 0);
	sloth_push(x, 1);
	sloth_and_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, 1);
	sloth_push(x, 0);
	sloth_and_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, 1);
	sloth_push(x, 1);
	sloth_and_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(1, sloth_pop(x));

	sloth_push(x, 0);
	sloth_invert_(x);
	sloth_push(x, 1);
	sloth_and_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(1, sloth_pop(x));

	sloth_push(x, 1);
	sloth_invert_(x);
	sloth_push(x, 1);
	sloth_and_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, S0);
	sloth_push(x, S0);
	sloth_and_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(S0, sloth_pop(x));

	sloth_push(x, S0);
	sloth_push(x, S1);
	sloth_and_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(S0, sloth_pop(x));

	sloth_push(x, S1);
	sloth_push(x, S0);
	sloth_and_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(S0, sloth_pop(x));

	sloth_push(x, S1);
	sloth_push(x, S1);
	sloth_and_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(S1, sloth_pop(x));
}

void
test_l_shift_(void) {
	sloth_push(x, 1);
	sloth_push(x, 0);
	sloth_l_shift_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(1, sloth_pop(x));

	sloth_push(x, 1);
	sloth_push(x, 1);
	sloth_l_shift_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(2, sloth_pop(x));

	sloth_push(x, 1);
	sloth_push(x, 2);
	sloth_l_shift_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(4, sloth_pop(x));

	sloth_push(x, 1);
	sloth_push(x, 0xF);
	sloth_l_shift_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0x8000, sloth_pop(x));

	sloth_push(x, S1);
	sloth_push(x, 1);
	sloth_l_shift_(x);
	sloth_push(x, sloth_pop(x) ^ 1);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(S1, sloth_pop(x));

	sloth_push(x, MSB);
	sloth_push(x, 1);
	sloth_l_shift_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
}

void
test_minus_(void) {
	sloth_push(x, 0);
	sloth_push(x, 5);
	sloth_minus_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(-5, sloth_pop(x));

	sloth_push(x, 5);
	sloth_push(x, 0);
	sloth_minus_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(5, sloth_pop(x));

	sloth_push(x, 0);
	sloth_push(x, -5);
	sloth_minus_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(5, sloth_pop(x));

	sloth_push(x, -5);
	sloth_push(x, 0);
	sloth_minus_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(-5, sloth_pop(x));

	sloth_push(x, 1);
	sloth_push(x, 2);
	sloth_minus_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(-1, sloth_pop(x));

	sloth_push(x, 1);
	sloth_push(x, -2);
	sloth_minus_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(3, sloth_pop(x));

	sloth_push(x, -1);
	sloth_push(x, 2);
	sloth_minus_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(-3, sloth_pop(x));

	sloth_push(x, -1);
	sloth_push(x, -2);
	sloth_minus_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(1, sloth_pop(x));

	sloth_push(x, 0);
	sloth_push(x, 1);
	sloth_minus_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(-1, sloth_pop(x));

	sloth_push(x, SLOTH_MIDUINTplus1);
	sloth_push(x, 1);
	sloth_minus_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(SLOTH_MIDUINT, sloth_pop(x));
}

void
test_plus_(void) {
	sloth_push(x, 0);
	sloth_push(x, 5);
	sloth_plus_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(5, sloth_pop(x));

	sloth_push(x, 5);
	sloth_push(x, 0);
	sloth_plus_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(5, sloth_pop(x));

	sloth_push(x, 0);
	sloth_push(x, -5);
	sloth_plus_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(-5, sloth_pop(x));

	sloth_push(x, -5);
	sloth_push(x, 0);
	sloth_plus_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(-5, sloth_pop(x));

	sloth_push(x, 1);
	sloth_push(x, 2);
	sloth_plus_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(3, sloth_pop(x));

	sloth_push(x, 1);
	sloth_push(x, -2);
	sloth_plus_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(-1, sloth_pop(x));

	sloth_push(x, -1);
	sloth_push(x, 2);
	sloth_plus_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(1, sloth_pop(x));

	sloth_push(x, -1);
	sloth_push(x, -2);
	sloth_plus_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(-3, sloth_pop(x));

	sloth_push(x, -1);
	sloth_push(x, 1);
	sloth_plus_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, SLOTH_MIDUINT);
	sloth_push(x, 1);
	sloth_plus_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(SLOTH_MIDUINTplus1, sloth_pop(x));
}

void
test_r_shift_(void) {
	sloth_push(x, 1);
	sloth_push(x, 0);
	sloth_r_shift_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(1, sloth_pop(x));

	sloth_push(x, 1);
	sloth_push(x, 1);
	sloth_r_shift_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, 2);
	sloth_push(x, 1);
	sloth_r_shift_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(1, sloth_pop(x));

	sloth_push(x, 4);
	sloth_push(x, 2);
	sloth_r_shift_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(1, sloth_pop(x));

	sloth_push(x, 0x8000);
	sloth_push(x, 0xF);
	sloth_r_shift_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(1, sloth_pop(x));

	sloth_push(x, MSB);
	sloth_push(x, 1);
	sloth_r_shift_(x);
	sloth_push(x, MSB);
	sloth_and_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, MSB);
	sloth_push(x, 1);
	sloth_r_shift_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(MSB, sloth_pop(x) * 2);
}

void
test_star_(void) {
	sloth_push(x, 0);
	sloth_push(x, 0);
	sloth_star_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, 0);
	sloth_push(x, 1);
	sloth_star_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, 1);
	sloth_push(x, 0);
	sloth_star_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, 1);
	sloth_push(x, 2);
	sloth_star_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(2, sloth_pop(x));

	sloth_push(x, 2);
	sloth_push(x, 1);
	sloth_star_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(2, sloth_pop(x));

	sloth_push(x, 3);
	sloth_push(x, 3);
	sloth_star_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(9, sloth_pop(x));

	sloth_push(x, -3);
	sloth_push(x, 3);
	sloth_star_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(-9, sloth_pop(x));

	sloth_push(x, 3);
	sloth_push(x, -3);
	sloth_star_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(-9, sloth_pop(x));

	sloth_push(x, -3);
	sloth_push(x, -3);
	sloth_star_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(9, sloth_pop(x));

	sloth_push(x, SLOTH_MIDUINTplus1);
	sloth_push(x, 1);
	sloth_r_shift_(x);
	sloth_push(x, 2);
	sloth_star_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(SLOTH_MIDUINTplus1, sloth_pop(x));

	sloth_push(x, SLOTH_MIDUINTplus1);
	sloth_push(x, 2);
	sloth_r_shift_(x);
	sloth_push(x, 4);
	sloth_star_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(SLOTH_MIDUINTplus1, sloth_pop(x));

	sloth_push(x, SLOTH_MIDUINTplus1);
	sloth_push(x, 1);
	sloth_r_shift_(x);
	sloth_push(x, SLOTH_MIDUINTplus1 | sloth_pop(x));
	sloth_push(x, 2);
	sloth_star_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(SLOTH_MIDUINTplus1, sloth_pop(x));
}

void
test_two_slash_(void) {
	sloth_push(x, S0);
	sloth_two_slash_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(S0, sloth_pop(x));

	sloth_push(x, 1);
	sloth_two_slash_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, 0x4000);
	sloth_two_slash_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0x2000, sloth_pop(x));

	sloth_push(x, S1);
	sloth_two_slash_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(S1, sloth_pop(x));

	sloth_push(x, S1 ^ 1);
	sloth_two_slash_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(S1, sloth_pop(x));

	sloth_push(x, MSB);
	sloth_two_slash_(x);
	sloth_push(x, MSB);
	sloth_and_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(MSB, sloth_pop(x));
}

void
test_u_m_star_(void) {
	sloth_push(x, 0);
	sloth_push(x, 0);
	sloth_u_m_star_(x);
	TEST_ASSERT_EQUAL(2, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, 0);
	sloth_push(x, 1);
	sloth_u_m_star_(x);
	TEST_ASSERT_EQUAL(2, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, 1);
	sloth_push(x, 0);
	sloth_u_m_star_(x);
	TEST_ASSERT_EQUAL(2, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, 1);
	sloth_push(x, 2);
	sloth_u_m_star_(x);
	TEST_ASSERT_EQUAL(2, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(2, sloth_pop(x));

	sloth_push(x, 2);
	sloth_push(x, 1);
	sloth_u_m_star_(x);
	TEST_ASSERT_EQUAL(2, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(2, sloth_pop(x));

	sloth_push(x, 3);
	sloth_push(x, 3);
	sloth_u_m_star_(x);
	TEST_ASSERT_EQUAL(2, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(9, sloth_pop(x));

	sloth_push(x, SLOTH_MIDUINTplus1 >> 1);
	sloth_push(x, 2);
	sloth_u_m_star_(x);
	TEST_ASSERT_EQUAL(2, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(SLOTH_MIDUINTplus1, sloth_pop(x));

	sloth_push(x, SLOTH_MIDUINTplus1);
	sloth_push(x, 2);
	sloth_u_m_star_(x);
	TEST_ASSERT_EQUAL(2, x->sp);
	TEST_ASSERT_EQUAL(1, sloth_pop(x));
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, SLOTH_MIDUINTplus1);
	sloth_push(x, 4);
	sloth_u_m_star_(x);
	TEST_ASSERT_EQUAL(2, x->sp);
	TEST_ASSERT_EQUAL(2, sloth_pop(x));
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, S1);
	sloth_push(x, 2);
	sloth_u_m_star_(x);
	TEST_ASSERT_EQUAL(2, x->sp);
	TEST_ASSERT_EQUAL(1, sloth_pop(x));
	TEST_ASSERT_EQUAL(S1 << 1, sloth_pop(x));

	sloth_push(x, SLOTH_MAXUINT);
	sloth_push(x, SLOTH_MAXUINT);
	sloth_u_m_star_(x);
	TEST_ASSERT_EQUAL(2, x->sp);
	TEST_ASSERT_EQUAL(~1, sloth_pop(x));
	TEST_ASSERT_EQUAL(1, sloth_pop(x));
}

void
test_u_m_slash_mod_(void) {
	sloth_push(x, 0);
	sloth_push(x, 0);
	sloth_push(x, 1);
	sloth_u_m_slash_mod_(x);
	TEST_ASSERT_EQUAL(2, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, 1);
	sloth_push(x, 0);
	sloth_push(x, 2);
	sloth_u_m_slash_mod_(x);
	TEST_ASSERT_EQUAL(2, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(1, sloth_pop(x));

	sloth_push(x, 3);
	sloth_push(x, 0);
	sloth_push(x, 2);
	sloth_u_m_slash_mod_(x);
	TEST_ASSERT_EQUAL(2, x->sp);
	TEST_ASSERT_EQUAL(1, sloth_pop(x));
	TEST_ASSERT_EQUAL(1, sloth_pop(x));

	sloth_push(x, SLOTH_MAXUINT);
	sloth_push(x, 2);
	sloth_u_m_star_(x);
	sloth_push(x, 2);
	sloth_u_m_slash_mod_(x);
	TEST_ASSERT_EQUAL(2, x->sp);
	TEST_ASSERT_EQUAL(SLOTH_MAXUINT, sloth_pop(x));
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, SLOTH_MAXUINT);
	sloth_push(x, 2);
	sloth_u_m_star_(x);
	sloth_push(x, SLOTH_MAXUINT);
	sloth_u_m_slash_mod_(x);
	TEST_ASSERT_EQUAL(2, x->sp);
	TEST_ASSERT_EQUAL(2, sloth_pop(x));
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, SLOTH_MAXUINT);
	sloth_push(x, SLOTH_MAXUINT);
	sloth_u_m_star_(x);
	sloth_push(x, SLOTH_MAXUINT);
	sloth_u_m_slash_mod_(x);
	TEST_ASSERT_EQUAL(2, x->sp);
	TEST_ASSERT_EQUAL(SLOTH_MAXUINT, sloth_pop(x));
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
}

/* -- Comparison operators ------------------------- */

void
test_equals_(void) {
	sloth_push(x, 0);
	sloth_push(x, 0);
	sloth_equals_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(-1, sloth_pop(x));

	sloth_push(x, 1);
	sloth_push(x, 1);
	sloth_equals_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(-1, sloth_pop(x));

	sloth_push(x, -1);
	sloth_push(x, -1);
	sloth_equals_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(-1, sloth_pop(x));

	sloth_push(x, 1);
	sloth_push(x, 0);
	sloth_equals_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, -1);
	sloth_push(x, 0);
	sloth_equals_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, 0);
	sloth_push(x, 1);
	sloth_equals_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, 0);
	sloth_push(x, -1);
	sloth_equals_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
}

void
test_less_than_(void) {
	sloth_push(x, 0);
	sloth_push(x, 1);
	sloth_less_than_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(-1, sloth_pop(x));

	sloth_push(x, 1);
	sloth_push(x, 2);
	sloth_less_than_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(-1, sloth_pop(x));

	sloth_push(x, -1);
	sloth_push(x, 0);
	sloth_less_than_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(-1, sloth_pop(x));

	sloth_push(x, -1);
	sloth_push(x, 1);
	sloth_less_than_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(-1, sloth_pop(x));

	sloth_push(x, SLOTH_MININT);
	sloth_push(x, 0);
	sloth_less_than_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(-1, sloth_pop(x));

	sloth_push(x, SLOTH_MININT);
	sloth_push(x, SLOTH_MAXINT);
	sloth_less_than_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(-1, sloth_pop(x));

	sloth_push(x, 0);
	sloth_push(x, SLOTH_MAXINT);
	sloth_less_than_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(-1, sloth_pop(x));

	sloth_push(x, 0);
	sloth_push(x, 0);
	sloth_less_than_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, 1);
	sloth_push(x, 1);
	sloth_less_than_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, 1);
	sloth_push(x, 0);
	sloth_less_than_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, 2);
	sloth_push(x, 1);
	sloth_less_than_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, 0);
	sloth_push(x, -1);
	sloth_less_than_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, 1);
	sloth_push(x, -1);
	sloth_less_than_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, 0);
	sloth_push(x, SLOTH_MININT);
	sloth_less_than_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, SLOTH_MAXINT);
	sloth_push(x, SLOTH_MININT);
	sloth_less_than_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, SLOTH_MAXINT);
	sloth_push(x, 0);
	sloth_less_than_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
}

/* -- Strings -------------------------------------- */

void
test_string_(void) {
	sloth_set(x, 100, 5);
	x->ip = sloth_to_abs(x, 100);
	sloth_string_(x);
	TEST_ASSERT_EQUAL(2, x->sp);
	TEST_ASSERT_EQUAL(5, sloth_pop(x));
	TEST_ASSERT_EQUAL(sloth_to_abs(x, 100 + sCELL),
	                  sloth_pop(x));
	TEST_ASSERT_EQUAL(sloth_aligned(sloth_to_abs(
	                      x, 100 + sCELL + 5 * suCHAR)),
	                  x->ip);
}

void
test_c_string_(void) {
	sloth_c_store(x, sloth_to_abs(x, 100), 5);
	x->ip = sloth_to_abs(x, 100);
	sloth_c_string_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(sloth_to_abs(x, 100),
	                  sloth_pop(x));
	TEST_ASSERT_EQUAL(
	    sloth_aligned(sloth_to_abs(x, 100 + 6 * suCHAR)),
	    x->ip);
}

void
do_test_move(X* x, CELL b, CELL a1, CELL a2, CELL u,
             CELL v1, CELL v2, CELL v3) {
	sloth_push(x, sloth_to_abs(x, a1));
	sloth_push(x, sloth_to_abs(x, a2));
	sloth_push(x, u);
	sloth_move_(x);
	TEST_ASSERT_EQUAL(0, x->sp);
	TEST_ASSERT_EQUAL(
	    v1, *((BYTE_*)(uCELL)sloth_to_abs(x, b + 0)));
	TEST_ASSERT_EQUAL(
	    v2, *((BYTE_*)(uCELL)sloth_to_abs(x, b + 1)));
	TEST_ASSERT_EQUAL(
	    v3, *((BYTE_*)(uCELL)sloth_to_abs(x, b + 2)));
}

void
test_move_(void) {
	/* Reuses the ANS Forth tests for MOVE */
	int fbuf = 100;
	int sbuf = 103;

	*((BYTE_*)x->d + fbuf + 0) = 20;
	*((BYTE_*)x->d + fbuf + 1) = 20;
	*((BYTE_*)x->d + fbuf + 2) = 20;

	*((BYTE_*)x->d + sbuf + 0) = 12;
	*((BYTE_*)x->d + sbuf + 1) = 34;
	*((BYTE_*)x->d + sbuf + 2) = 56;

	do_test_move(x, fbuf, fbuf, fbuf, 3, 20, 20, 20);
	do_test_move(x, fbuf, sbuf, fbuf, 0, 20, 20, 20);
	do_test_move(x, fbuf, sbuf, fbuf, 1, 12, 20, 20);
	do_test_move(x, fbuf, sbuf, fbuf, 3, 12, 34, 56);
	do_test_move(x, fbuf, fbuf, fbuf + 1, 2, 12, 12, 34);
	do_test_move(x, fbuf, fbuf + 1, fbuf, 2, 12, 34, 34);
}

void
test_environment_max(void) {
	uCELL all = (uCELL)-1;
	CELL maxn = (CELL)(all >> 1);
	CELL maxu = (CELL)all;

	sloth_push(x, 7); /* MAX-N */
	sloth_environment_(x);
	TEST_ASSERT_EQUAL(maxn, sloth_pop(x));

	sloth_push(x, 8); /* MAX-U */
	sloth_environment_(x);
	TEST_ASSERT_EQUAL(maxu, sloth_pop(x));

	sloth_push(x, 6); /* MAX-D, high cell on top */
	sloth_environment_(x);
	TEST_ASSERT_EQUAL(maxn, sloth_pop(x));
	TEST_ASSERT_EQUAL(maxu, sloth_pop(x));

	sloth_push(x, 9); /* MAX-UD, high cell on top */
	sloth_environment_(x);
	TEST_ASSERT_EQUAL(maxu, sloth_pop(x));
	TEST_ASSERT_EQUAL(maxu, sloth_pop(x));
}

/* -- Searching ------------------------------------ */

void
test_searching(void) {
	char name[] = "FIND-ME";
	CELL w, cstring;
	size_t i;

	w = sloth_header(x, (CELL)(uCELL)name,
	                 (CELL)strlen(name));
	sloth_set_xt(x, w, 123);

	TEST_ASSERT_TRUE(sloth__compare(
	    x, (CELL)(uCELL)name, strlen(name),
	    (CELL)(uCELL) "find-me", strlen("find-me")));
	TEST_ASSERT_FALSE(sloth__compare(
	    x, (CELL)(uCELL)name, strlen(name),
	    (CELL)(uCELL) "other", 5));

	TEST_ASSERT_EQUAL(
	    w, sloth__search_word(x, (CELL)(uCELL)name,
	                          strlen(name)));
	TEST_ASSERT_EQUAL(w, sloth_find_word(x, name));

	/* Test sloth_find_ (primitive) */
	cstring = sloth_here(x);
	sloth_c_comma(x, strlen(name));
	for (i = 0; i < strlen(name); i++)
		sloth_c_comma(x, name[i]);

	sloth_push(x, cstring);
	sloth_find_(x);
	TEST_ASSERT_EQUAL(-1,
	                  sloth_pop(x)); /* Not immediate */
	TEST_ASSERT_EQUAL(123, sloth_pop(x));

	sloth_immediate_(x);
	sloth_push(x, cstring);
	sloth_find_(x);
	TEST_ASSERT_EQUAL(1, sloth_pop(x)); /* Immediate */
	TEST_ASSERT_EQUAL(123, sloth_pop(x));
}

/* -- Compile and literal -------------------------- */

void
test_compile_and_literal(void) {
	CELL h;

	/* Create (LIT) to ensure it's correctly compiled */
	sloth_code(x, "(LIT)", 999);

	sloth_literal(x, 42);
	h = sloth_here(x);
	TEST_ASSERT_EQUAL(999,
	                  sloth_fetch(x, h - 2 * sCELL));
	TEST_ASSERT_EQUAL(42, sloth_fetch(x, h - sCELL));

	sloth_compile(x, 777);
	TEST_ASSERT_EQUAL(
	    777, sloth_fetch(x, sloth_here(x) - sCELL));
}

/* -- Quotations ----------------------------------- */

void
test_quotation_primitive(void) {
	sloth_set(x, 100, 3 * sCELL);
	x->ip = sloth_to_abs(x, 100);
	sloth_quotation_(x);
	TEST_ASSERT_EQUAL(sloth_to_abs(x, 100 + 4 * sCELL),
	                  x->ip);
	TEST_ASSERT_EQUAL(sloth_to_abs(x, 100 + sCELL),
	                  sloth_pop(x));
}

void
test_start_quotation_interpret_mode(void) {
	CELL here;

	sloth_code(x, "(QUOTATION)", 111);

	here = sloth_here(x);
	sloth_user_set(x, SLOTH_STATE, 0);
	sloth_start_quotation_(x);
	TEST_ASSERT_EQUAL(111, sloth_fetch(x, here));
	TEST_ASSERT_EQUAL(0, sloth_fetch(x, here + sCELL));
	TEST_ASSERT_EQUAL(-1,
	                  sloth_user_get(x, SLOTH_STATE));
	TEST_ASSERT_EQUAL(3, x->sp);
	TEST_ASSERT_EQUAL(here + sCELL, sloth_pop(x));
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(here + 2 * sCELL, sloth_pop(x));
}

void
test_start_nested_quotation_interpret_mode(void) {
	CELL here;

	sloth_code(x, "(QUOTATION)", 111);

	here = sloth_here(x);
	sloth_user_set(x, SLOTH_STATE, 0);
	sloth_start_quotation_(x);
	sloth_start_quotation_(x);
	TEST_ASSERT_EQUAL(111, sloth_fetch(x, here));
	TEST_ASSERT_EQUAL(0, sloth_fetch(x, here + sCELL));
	TEST_ASSERT_EQUAL(111,
	                  sloth_fetch(x, here + 2 * sCELL));
	TEST_ASSERT_EQUAL(0,
	                  sloth_fetch(x, here + 3 * sCELL));
	TEST_ASSERT_EQUAL(-2,
	                  sloth_user_get(x, SLOTH_STATE));
	TEST_ASSERT_EQUAL(5, x->sp);
	TEST_ASSERT_EQUAL(here + 3 * sCELL, sloth_pop(x));
	TEST_ASSERT_EQUAL(here + 2 * sCELL, sloth_pop(x));
	TEST_ASSERT_EQUAL(here + sCELL, sloth_pop(x));
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(here + 2 * sCELL, sloth_pop(x));
}

void
test_start_quotation_compile_mode(void) {
	CELL here;

	sloth_code(x, "(QUOTATION)", 111);

	here = sloth_here(x);
	sloth_user_set(x, SLOTH_STATE, 1);
	sloth_start_quotation_(x);
	TEST_ASSERT_EQUAL(111, sloth_fetch(x, here));
	TEST_ASSERT_EQUAL(0, sloth_fetch(x, here + sCELL));
	TEST_ASSERT_EQUAL(2, sloth_user_get(x, SLOTH_STATE));
	TEST_ASSERT_EQUAL(2, x->sp);
	TEST_ASSERT_EQUAL(here + sCELL, sloth_pop(x));
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
}

void
test_start_nested_quotation_compile_mode(void) {
	CELL here;

	sloth_code(x, "(QUOTATION)", 111);

	here = sloth_here(x);
	sloth_user_set(x, SLOTH_STATE, 1);
	sloth_start_quotation_(x);
	sloth_start_quotation_(x);
	TEST_ASSERT_EQUAL(111, sloth_fetch(x, here));
	TEST_ASSERT_EQUAL(0, sloth_fetch(x, here + sCELL));
	TEST_ASSERT_EQUAL(111,
	                  sloth_fetch(x, here + 2 * sCELL));
	TEST_ASSERT_EQUAL(0,
	                  sloth_fetch(x, here + 3 * sCELL));
	TEST_ASSERT_EQUAL(3, sloth_user_get(x, SLOTH_STATE));
	TEST_ASSERT_EQUAL(4, x->sp);
	TEST_ASSERT_EQUAL(here + 3 * sCELL, sloth_pop(x));
	TEST_ASSERT_EQUAL(here + 2 * sCELL, sloth_pop(x));
	TEST_ASSERT_EQUAL(here + sCELL, sloth_pop(x));
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
}

void
test_end_quotation_interpret_mode(void) {
	CELL here;

	sloth_code(x, "(QUOTATION)", 111);
	sloth_code(x, "EXIT", 222);

	here = sloth_here(x);
	sloth_user_set(x, SLOTH_STATE, 0);
	sloth_start_quotation_(x);
	sloth_end_quotation_(x);

	TEST_ASSERT_EQUAL(111, sloth_fetch(x, here));
	TEST_ASSERT_EQUAL(sCELL,
	                  sloth_fetch(x, here + sCELL));
	TEST_ASSERT_EQUAL(222,
	                  sloth_fetch(x, here + 2 * sCELL));
	TEST_ASSERT_EQUAL(0, sloth_user_get(x, SLOTH_STATE));
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(here + 2 * sCELL, sloth_pop(x));
}

void
test_end_nested_quotation_interpret_mode(void) {
	CELL here;

	sloth_code(x, "(QUOTATION)", 111);
	sloth_code(x, "EXIT", 222);

	here = sloth_here(x);
	sloth_user_set(x, SLOTH_STATE, 0);
	sloth_start_quotation_(x);
	sloth_start_quotation_(x);
	sloth_end_quotation_(x);

	TEST_ASSERT_EQUAL(111, sloth_fetch(x, here));
	TEST_ASSERT_EQUAL(sCELL,
	                  sloth_fetch(x, here + 3 * sCELL));
	TEST_ASSERT_EQUAL(222,
	                  sloth_fetch(x, here + 4 * sCELL));
	TEST_ASSERT_EQUAL(-1,
	                  sloth_user_get(x, SLOTH_STATE));
	TEST_ASSERT_EQUAL(3, x->sp);
	TEST_ASSERT_EQUAL(here + sCELL, sloth_pop(x));
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(here + 2 * sCELL, sloth_pop(x));
}

void
test_end_quotation_compile_mode(void) {
	CELL here;

	sloth_code(x, "(QUOTATION)", 111);
	sloth_code(x, "EXIT", 222);

	here = sloth_here(x);
	sloth_user_set(x, SLOTH_STATE, 1);
	sloth_start_quotation_(x);
	sloth_end_quotation_(x);

	TEST_ASSERT_EQUAL(111, sloth_fetch(x, here));
	TEST_ASSERT_EQUAL(sCELL,
	                  sloth_fetch(x, here + sCELL));
	TEST_ASSERT_EQUAL(222,
	                  sloth_fetch(x, here + 2 * sCELL));
	TEST_ASSERT_EQUAL(1, sloth_user_get(x, SLOTH_STATE));
	TEST_ASSERT_EQUAL(0, x->sp);
}

void
test_end_nested_quotation_compile_mode(void) {
	CELL here;

	sloth_code(x, "(QUOTATION)", 111);
	sloth_code(x, "EXIT", 222);

	here = sloth_here(x);
	sloth_user_set(x, SLOTH_STATE, 1);
	sloth_start_quotation_(x);
	sloth_start_quotation_(x);
	sloth_end_quotation_(x);
	sloth_end_quotation_(x);

	TEST_ASSERT_EQUAL(111, sloth_fetch(x, here));
	TEST_ASSERT_EQUAL(sCELL,
	                  sloth_fetch(x, here + 3 * sCELL));
	TEST_ASSERT_EQUAL(222,
	                  sloth_fetch(x, here + 4 * sCELL));
	TEST_ASSERT_EQUAL(1, sloth_user_get(x, SLOTH_STATE));
	TEST_ASSERT_EQUAL(0, x->sp);
}

/* -- User variable creation ----------------------- */

void
test_user_variable_creation(void) {
	sloth_code(x, "EXIT", 111);
	sloth_code(x, "(LIT)", 222);
	sloth_user_variable(x, "TEST-VAR", 8, 13);
	TEST_ASSERT_EQUAL(
	    111, sloth_fetch(x, sloth_here(x) - 1 * sCELL));
	TEST_ASSERT_EQUAL(
	    x->u + 8,
	    sloth_fetch(x, sloth_here(x) - 2 * sCELL));
	TEST_ASSERT_EQUAL(
	    222, sloth_fetch(x, sloth_here(x) - 3 * sCELL));
	TEST_ASSERT_EQUAL(13, sloth_fetch(x, x->u + 8));
}

/* -- Source code preprocessing, interpreting & */
/* auditing commands */

static int
write_temp_file(char* pathbuf, const char* content,
                size_t len);

/* Creates a named temporary file with content and */
/* opens it through the host backend. */
static SlothFid
test_open_temp(const char* content, uCELL len,
               const char* fam, char* path) {
	SlothFid id;
	TEST_ASSERT_EQUAL(
	    0, write_temp_file(path, content, (size_t)len));
	TEST_ASSERT_EQUAL(0,
	                  sloth_f_open(x, path, strlen(path),
	                               fam, 0, &id));
	return id;
}

void
test_file_position(void) {
	char path[MAX_PATH];
	SlothFid id;
	sloth_off_t pos;
	id = test_open_temp("abc", 3, "r+", path);
	TEST_ASSERT_EQUAL(SLOTH_F_OK,
	                  sloth_f_seek(x, id, 3));
	TEST_ASSERT_EQUAL(SLOTH_F_OK,
	                  sloth_f_tell(x, id, &pos));
	TEST_ASSERT_EQUAL(3, (int)pos);
	sloth_push(x, (CELL)id);
	sloth_file_position_(x);
	TEST_ASSERT_EQUAL(3, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(3, sloth_pop(x));
	TEST_ASSERT_EQUAL(SLOTH_F_OK, sloth_f_close(x, id));
	remove(path);
}

void
test_file_size(void) {
	char path[MAX_PATH];
	SlothFid id = test_open_temp("abc", 3, "rb", path);

	sloth_push(x, (CELL)id);
	sloth_file_size_(x);
	TEST_ASSERT_EQUAL(3, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(3, sloth_pop(x));

	TEST_ASSERT_EQUAL(SLOTH_F_OK, sloth_f_close(x, id));
	remove(path);
}

void
test_reposition_file(void) {
	char path[MAX_PATH];
	SlothFid id = test_open_temp("abc", 3, "r+", path);
	sloth_off_t pos;

	sloth_push(x, 1);
	sloth_push(x, 0);
	sloth_push(x, (CELL)id);
	sloth_reposition_file_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(SLOTH_F_OK,
	                  sloth_f_tell(x, id, &pos));
	TEST_ASSERT_EQUAL(1, (int)pos);

	TEST_ASSERT_EQUAL(SLOTH_F_OK, sloth_f_close(x, id));
	remove(path);
}

void
test_resize_file(void) {
	char path[MAX_PATH];
	SlothFid id = test_open_temp("abc", 3, "r+", path);

	sloth_push(x, 5);
	sloth_push(x, 0);
	sloth_push(x, (CELL)id);
	sloth_resize_file_(x);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, (CELL)id);
	sloth_file_size_(x);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(5, sloth_pop(x));

	sloth_push(x, 1);
	sloth_push(x, 0);
	sloth_push(x, (CELL)id);
	sloth_resize_file_(x);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	sloth_push(x, (CELL)id);
	sloth_file_size_(x);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(1, sloth_pop(x));

	TEST_ASSERT_EQUAL(SLOTH_F_OK, sloth_f_close(x, id));
	remove(path);
}

void
test_reposition_file_high_cell_rejected(void) {
	char path[MAX_PATH];
	SlothFid id = test_open_temp("abc", 3, "r+", path);

	sloth_push(x, 0);
	sloth_push(x, 1);
	sloth_push(x, (CELL)id);
	sloth_reposition_file_(x);
	TEST_ASSERT_NOT_EQUAL(0, sloth_pop(x));

	TEST_ASSERT_EQUAL(SLOTH_F_OK, sloth_f_close(x, id));
	remove(path);
}

void
test_read_line(void) {
	char buf[18];
	char path[MAX_PATH];
	SlothFid id = test_open_temp("abc", 3, "rb", path);

	/* Test read at end of file */
	TEST_ASSERT_EQUAL(SLOTH_F_OK,
	                  sloth_f_seek(x, id, 3));
	sloth_push(x, (CELL)(uCELL)buf);
	sloth_push(x, 16);
	sloth_push(x, (CELL)id);

	sloth_read_line_(x);

	TEST_ASSERT_EQUAL(3, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	/* Test correct read */
	TEST_ASSERT_EQUAL(SLOTH_F_OK,
	                  sloth_f_seek(x, id, 0));

	sloth_push(x, (CELL)(uCELL)buf);
	sloth_push(x, 16);
	sloth_push(x, (CELL)id);

	sloth_read_line_(x);

	TEST_ASSERT_EQUAL(3, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_NOT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(3, sloth_pop(x));
	TEST_ASSERT_EQUAL('a', buf[0 * suCHAR]);
	TEST_ASSERT_EQUAL('b', buf[1 * suCHAR]);
	TEST_ASSERT_EQUAL('c', buf[2 * suCHAR]);

	TEST_ASSERT_EQUAL(SLOTH_F_OK, sloth_f_close(x, id));
	remove(path);
}

void
my_accept(X* x) {
	sloth_push(x, 15);
}

void
test_refill(void) {
	CELL ibuf;

	sloth_user_set(x, SLOTH_SOURCE_ID, -1);
	sloth_refill_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));

	ibuf = sloth_user_get(x, SLOTH_IBUF);
	sloth_code(x, "ACCEPT",
	           sloth_primitive(x, &my_accept));
	sloth_user_set(x, SLOTH_SOURCE_ID, 0);
	sloth_refill_(x);
	TEST_ASSERT_EQUAL(ibuf,
	                  sloth_user_get(x, SLOTH_IBUF));
	TEST_ASSERT_EQUAL(15, sloth_user_get(x, SLOTH_ILEN));
	TEST_ASSERT_EQUAL(0, sloth_user_get(x, SLOTH_IPOS));
}

void
test_refill_file(void) {
	char ibuf[SLOTH_LINE_BUFFER_SIZE + 2];
	char path[MAX_PATH];
	SlothFid id
	    = test_open_temp("abc\ndefg", 8, "rb", path);

	sloth_user_set(x, SLOTH_IBUF, (CELL)(uCELL)ibuf);
	sloth_user_set(x, SLOTH_IPOS, 0);
	sloth_user_set(x, SLOTH_ILEN,
	               SLOTH_LINE_BUFFER_SIZE);

	sloth_user_set(x, SLOTH_SOURCE_ID, (CELL)id);

	sloth_refill_(x);

	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(-1, sloth_pop(x));

	TEST_ASSERT_EQUAL(0, sloth_user_get(x, SLOTH_IPOS));
	TEST_ASSERT_EQUAL(3, sloth_user_get(x, SLOTH_ILEN));
	TEST_ASSERT_EQUAL_STRING_LEN(
	    "abc", sloth_user_get(x, SLOTH_IBUF), 3);

	sloth_push(x, (CELL)id);
	sloth_file_position_(x);
	sloth_pop(x);
	sloth_pop(x);
	TEST_ASSERT_EQUAL(4, sloth_pop(x));

	sloth_refill_(x);
	TEST_ASSERT_EQUAL(-1, sloth_pop(x));

	TEST_ASSERT_EQUAL(0, sloth_user_get(x, SLOTH_IPOS));
	TEST_ASSERT_EQUAL(4, sloth_user_get(x, SLOTH_ILEN));
	TEST_ASSERT_EQUAL_STRING_LEN(
	    "defg", sloth_user_get(x, SLOTH_IBUF), 4);

	sloth_push(x, (CELL)id);
	sloth_file_position_(x);
	sloth_pop(x);
	sloth_pop(x);
	TEST_ASSERT_EQUAL(8, sloth_pop(x));

	TEST_ASSERT_EQUAL(SLOTH_F_OK, sloth_f_close(x, id));
	remove(path);
}

/* Two VMs keep independent file tables: ids do not */
/* collide and closing in one VM does not affect the */
/* other. */
void
test_file_tables_are_per_vm(void) {
	char path1[MAX_PATH];
	char path2[MAX_PATH];
	char buf1[4];
	char buf2[4];
	SlothFid id1, id2;
	X* x2;
	uCELL got;

	x2 = sloth_new();
	TEST_ASSERT_NOT_NULL(x2);

	id1 = test_open_temp("aaa", 3, "rb", path1);
	TEST_ASSERT_EQUAL(0,
	                  write_temp_file(path2, "bbb", 3));
	TEST_ASSERT_EQUAL(0, sloth_f_open(x2, path2,
	                                  strlen(path2),
	                                  "rb", 0, &id2));

	/* Each VM numbers its own files from 1. */
	TEST_ASSERT_EQUAL(1, (int)id1);
	TEST_ASSERT_EQUAL(1, (int)id2);

	/* Interleaved reads stay independent. */
	TEST_ASSERT_EQUAL(
	    SLOTH_F_OK, sloth_f_read(x, id1, buf1, 3, &got));
	TEST_ASSERT_EQUAL(3, (int)got);
	TEST_ASSERT_EQUAL_STRING_LEN("aaa", buf1, 3);
	TEST_ASSERT_EQUAL(
	    SLOTH_F_OK,
	    sloth_f_read(x2, id2, buf2, 3, &got));
	TEST_ASSERT_EQUAL(3, (int)got);
	TEST_ASSERT_EQUAL_STRING_LEN("bbb", buf2, 3);

	/* Closing in one VM does not affect the other. */
	TEST_ASSERT_EQUAL(SLOTH_F_OK, sloth_f_close(x, id1));
	TEST_ASSERT_EQUAL(SLOTH_F_OK,
	                  sloth_f_seek(x2, id2, 0));
	got = 0;
	TEST_ASSERT_EQUAL(
	    SLOTH_F_OK,
	    sloth_f_read(x2, id2, buf2, 3, &got));
	TEST_ASSERT_EQUAL(3, (int)got);
	TEST_ASSERT_EQUAL(SLOTH_F_OK,
	                  sloth_f_close(x2, id2));

	/* The closed slot is unusable in its own VM. */
	TEST_ASSERT_EQUAL(SLOTH_F_IO, sloth_f_close(x, id1));

	sloth_free(x2);
	remove(path1);
	remove(path2);
}

/* Portable temp file creation code */

/* Portable temp name helper. tmpnam is C89 but */
/* unsafe and makes the linker warn; use the OS */
/* unique-name API instead. */
#ifdef _WIN32
static int
make_temp_name(char* pathbuf) {
	char tmpdir[MAX_PATH];
	DWORD n = GetTempPathA(MAX_PATH, tmpdir);
	if (n == 0 || n >= MAX_PATH) return -1;
	if (GetTempFileNameA(tmpdir, "slt", 0, pathbuf) == 0)
		return -1;
	remove(
	    pathbuf); /* GetTempFileName creates the file */
	return 0;
}
#else
static int
make_temp_name(char* pathbuf) {
	int fd;
	strcpy(pathbuf, "/tmp/sloth-test-XXXXXX");
	fd = mkstemp(pathbuf);
	if (fd < 0) return -1;
	close(fd);
	remove(pathbuf);
	return 0;
}
#endif

static int
write_temp_file(char* pathbuf, const char* content,
                size_t len) {
	FILE* f;
	if (make_temp_name(pathbuf)) return -1;
	f = fopen(pathbuf, "wb");
	if (!f) return -1;
	fwrite(content, 1, len, f);
	fclose(f);
	return 0;
}

/* Portable temp directory helpers */

static void
join_path(char* buf, const char* dir,
          const char* name) {
	int dirlen = (int)strlen(dir);
	if (dirlen > 0 && dir[dirlen - 1] != '/'
	    && dir[dirlen - 1] != '\\') {
		memcpy(buf, dir, dirlen);
		buf[dirlen] = PATH_SEP;
		strcpy(buf + dirlen + 1, name);
	} else {
		memcpy(buf, dir, dirlen);
		strcpy(buf + dirlen, name);
	}
}

static int
make_temp_dir(char* pathbuf) {
	if (make_temp_name(pathbuf)) return -1;
	if (sloth_mkdir(pathbuf) != 0) return -1;
	return 0;
}

static int
write_temp_file_in(char* pathbuf, const char* dir,
                   const char* name,
                   const char* content, size_t len) {
	FILE* f;
	join_path(pathbuf, dir, name);
	f = fopen(pathbuf, "wb");
	if (!f) return -1;
	fwrite(content, 1, len, f);
	fclose(f);
	return 0;
}

static int
save_cwd(char* buf) {
	return sloth_getcwd(buf, MAX_PATH) ? 0 : -1;
}

static int
make_file_read_only(const char* path) {
#ifdef _WIN32
	return SetFileAttributesA(path,
	                          FILE_ATTRIBUTE_READONLY)
	           ? 0
	           : -1;
#else
	return chmod(path, 0444);
#endif
}

static int
make_file_writable(const char* path) {
#ifdef _WIN32
	return SetFileAttributesA(path,
	                          FILE_ATTRIBUTE_NORMAL)
	           ? 0
	           : -1;
#else
	return chmod(path, 0644);
#endif
}

int interpret_calls;

void
noop_interpret(X* x) {
	(void)x;
	interpret_calls++;
}

/* INTERPRET hook that includes a sibling file */
/* exactly once. */
static char nested_include_name[MAX_PATH];
static int nested_include_done;

void
nested_include_interpret(X* x) {
	interpret_calls++;
	if (!nested_include_done) {
		nested_include_done = 1;
		sloth_push(x, (CELL)(uCELL)nested_include_name);
		sloth_push(x, (CELL)strlen(nested_include_name));
		sloth_included_(x);
	}
}

void
test_included_absolute_path(void) {
	char tmppath[MAX_PATH];
	char path[256];
	CELL saved_incl, new_head;
	CELL ibuf, ipos, ilen, source, source_pos;

	/* Set PATH_START and PATH_END variables */
	sloth_user_set(x, SLOTH_PATH_START,
	               (CELL)(uCELL)path);
	sloth_user_set(x, SLOTH_PATH_END, (CELL)(uCELL)path);

	TEST_ASSERT_EQUAL(
	    0, write_temp_file(tmppath, "line one\nline two",
	                       17));

	sloth_user_set(x, SLOTH_INTERPRET,
	               sloth_primitive(x, &noop_interpret));
	interpret_calls = 0;

	saved_incl = sloth_user_get(x, SLOTH_INCLUDED_FILES);

	ibuf = sloth_user_get(x, SLOTH_IBUF);
	ipos = sloth_user_get(x, SLOTH_IPOS);
	ilen = sloth_user_get(x, SLOTH_ILEN);
	source = sloth_user_get(x, SLOTH_SOURCE_ID);
	source_pos = sloth_user_get(x, SLOTH_SOURCE_POS);

	sloth_push(x, (CELL)(uCELL)tmppath);
	sloth_push(x, strlen(tmppath));
	sloth_included_(x);

	TEST_ASSERT_EQUAL(0, x->sp);
	TEST_ASSERT_EQUAL(2, interpret_calls);

	TEST_ASSERT_EQUAL(
	    source_pos, sloth_user_get(x, SLOTH_SOURCE_POS));
	TEST_ASSERT_EQUAL(
	    source, sloth_user_get(x, SLOTH_SOURCE_ID));
	TEST_ASSERT_EQUAL(ilen,
	                  sloth_user_get(x, SLOTH_ILEN));
	TEST_ASSERT_EQUAL(ipos,
	                  sloth_user_get(x, SLOTH_IPOS));
	TEST_ASSERT_EQUAL(ibuf,
	                  sloth_user_get(x, SLOTH_IBUF));

	/* A new entry must have been prepended to */
	/* INCLUDED_FILES */
	new_head = sloth_user_get(x, SLOTH_INCLUDED_FILES);
	TEST_ASSERT_NOT_EQUAL(saved_incl, new_head);
	TEST_ASSERT_EQUAL(
	    saved_incl,
	    sloth_fetch(x, new_head)); /* link to prev */
	TEST_ASSERT_EQUAL(
	    (CELL)strlen(tmppath),
	    sloth_fetch(x, new_head + sCELL)); /* name len */
	TEST_ASSERT_EQUAL_MEMORY(
	    tmppath, (char*)(uCELL)(new_head + 2 * sCELL),
	    strlen(tmppath)); /* name */

	remove(tmppath);
}

void
test_included_file_not_found(void) {
	char path[256];
	char missing[] = "sloth_test_no_such_file.4th";
	CELL throw_prim;

	sloth_user_set(x, SLOTH_PATH_START,
	               (CELL)(uCELL)path);
	sloth_user_set(x, SLOTH_PATH_END, (CELL)(uCELL)path);

	throw_prim = sloth_primitive(x, &sloth_included_);
	sloth_push(x, (CELL)(uCELL)missing);
	sloth_push(x, (CELL)strlen(missing));
	sloth_push(x, throw_prim);
	sloth_catch_(x);
	TEST_ASSERT_EQUAL(-38, sloth_pop(x));
	/* After throwing, the stack is restored to the */
	/* depth previous to the catch. */
	TEST_ASSERT_EQUAL(2, x->sp);
}

void
test_included_relative_path(void) {
	char tmppath[MAX_PATH];
	char path[256];
	char *filename, *sep;
	size_t dirlen;

	sloth_user_set(x, SLOTH_INTERPRET,
	               sloth_primitive(x, &noop_interpret));
	sloth_user_set(x, SLOTH_ROOT_PATH_LENGTH, 0);
	interpret_calls = 0;

	TEST_ASSERT_EQUAL(
	    0, write_temp_file(tmppath, "line one\nline two",
	                       17));

	/* Split tmppath into directory and filename */
	sep = strrchr(tmppath, '/');
#ifdef _WIN32
	char* sep2 = strrchr(tmppath, '\\');
	if (sep2 > sep) sep = sep2;
#endif
	TEST_ASSERT_NOT_NULL(sep);
	filename = sep + 1;
	dirlen
	    = filename
	      - tmppath; /* includes the trailing separator */

	/* Simulate a previous include having set */
	/* PATH_START/PATH_END to the directory containing */
	/* our temp file */
	memcpy(path, tmppath, dirlen);
	sloth_user_set(x, SLOTH_PATH_START,
	               (CELL)(uCELL)path);
	sloth_user_set(x, SLOTH_PATH_END,
	               (CELL)(uCELL)(path + dirlen));

	/* Push only the filename (no directory) */
	sloth_push(x, (CELL)(uCELL)filename);
	sloth_push(x, (CELL)strlen(filename));
	sloth_included_(x);

	TEST_ASSERT_EQUAL(0, x->sp);
	TEST_ASSERT_EQUAL(2, interpret_calls);

	remove(tmppath);
}

void
test_included_root_path(void) {
	char tmppath[MAX_PATH];
	char path[MAX_PATH];
	char rootpath[MAX_PATH];
	char *filename, *sep;
	size_t dirlen;

	sloth_user_set(x, SLOTH_INTERPRET,
	               sloth_primitive(x, &noop_interpret));
	interpret_calls = 0;

	TEST_ASSERT_EQUAL(
	    0, write_temp_file(tmppath, "line one\nline two",
	                       17));

	/* Split tmppath into directory and filename */
	sep = strrchr(tmppath, '/');
#ifdef _WIN32
	char* sep2 = strrchr(tmppath, '\\');
	if (sep2 > sep) sep = sep2;
#endif
	TEST_ASSERT_NOT_NULL(sep);
	filename = sep + 1;
	dirlen
	    = filename
	      - tmppath; /* includes the trailing separator */

	/* PATH_START/PATH_END point to an empty path so */
	/* the first two strategies (absolute and */
	/* relative-to-previous) both fail */
	sloth_user_set(x, SLOTH_PATH_START,
	               (CELL)(uCELL)path);
	sloth_user_set(x, SLOTH_PATH_END, (CELL)(uCELL)path);

	/* Put the temp file's directory into SLOTH_PATHS */
	/* as the root */
	memcpy(rootpath, tmppath, dirlen);
	memcpy((char*)(x->u + SLOTH_PATHS), rootpath,
	       dirlen);
	sloth_user_set(x, SLOTH_ROOT_PATH_LENGTH,
	               (CELL)dirlen);

	/* Push only the filename (no directory) */
	sloth_push(x, (CELL)(uCELL)filename);
	sloth_push(x, (CELL)strlen(filename));
	sloth_included_(x);

	TEST_ASSERT_EQUAL(0, x->sp);
	TEST_ASSERT_EQUAL(2, interpret_calls);

	remove(tmppath);
}

void
refill_interpret(X* x) {
	sloth_refill_(x);
	sloth_pop(x);
	interpret_calls++;
}

void
test_included_and_refill(void) {
	char tmppath[MAX_PATH];
	char path[256];
	CELL saved_incl, new_head;
	CELL ibuf, ipos, ilen, source, source_pos;

	/* Set PATH_START and PATH_END variables */
	sloth_user_set(x, SLOTH_PATH_START,
	               (CELL)(uCELL)path);
	sloth_user_set(x, SLOTH_PATH_END, (CELL)(uCELL)path);

	TEST_ASSERT_EQUAL(
	    0,
	    write_temp_file(
	        tmppath,
	        "line one\nline two\nline three\nline four",
	        39));

	sloth_user_set(
	    x, SLOTH_INTERPRET,
	    sloth_primitive(x, &refill_interpret));
	interpret_calls = 0;

	saved_incl = sloth_user_get(x, SLOTH_INCLUDED_FILES);

	ibuf = sloth_user_get(x, SLOTH_IBUF);
	ipos = sloth_user_get(x, SLOTH_IPOS);
	ilen = sloth_user_get(x, SLOTH_ILEN);
	source = sloth_user_get(x, SLOTH_SOURCE_ID);
	source_pos = sloth_user_get(x, SLOTH_SOURCE_POS);

	sloth_push(x, (CELL)(uCELL)tmppath);
	sloth_push(x, strlen(tmppath));
	sloth_included_(x);

	TEST_ASSERT_EQUAL(0, x->sp);
	TEST_ASSERT_EQUAL(2, interpret_calls);

	TEST_ASSERT_EQUAL(
	    source_pos, sloth_user_get(x, SLOTH_SOURCE_POS));
	TEST_ASSERT_EQUAL(
	    source, sloth_user_get(x, SLOTH_SOURCE_ID));
	TEST_ASSERT_EQUAL(ilen,
	                  sloth_user_get(x, SLOTH_ILEN));
	TEST_ASSERT_EQUAL(ipos,
	                  sloth_user_get(x, SLOTH_IPOS));
	TEST_ASSERT_EQUAL(ibuf,
	                  sloth_user_get(x, SLOTH_IBUF));

	/* A new entry must have been prepended to */
	/* INCLUDED_FILES */
	new_head = sloth_user_get(x, SLOTH_INCLUDED_FILES);
	TEST_ASSERT_NOT_EQUAL(saved_incl, new_head);
	TEST_ASSERT_EQUAL(
	    saved_incl,
	    sloth_fetch(x, new_head)); /* link to prev */
	TEST_ASSERT_EQUAL(
	    (CELL)strlen(tmppath),
	    sloth_fetch(x, new_head + sCELL)); /* name len */
	TEST_ASSERT_EQUAL_MEMORY(
	    tmppath, (char*)(uCELL)(new_head + 2 * sCELL),
	    strlen(tmppath)); /* name */

	remove(tmppath);
}

/* A file opened by a name relative to the current */
/* directory. */
void
test_included_cwd_relative_path(void) {
	char dir[MAX_PATH];
	char cwd[MAX_PATH];
	char path[256];
	char filepath[MAX_PATH];

	TEST_ASSERT_EQUAL(0, make_temp_dir(dir));
	TEST_ASSERT_EQUAL(0, save_cwd(cwd));
	TEST_ASSERT_EQUAL(0, sloth_chdir(dir));
	TEST_ASSERT_EQUAL(
	    0,
	    write_temp_file_in(filepath, dir, "cwd_rel.4th",
	                       "line one\nline two", 17));

	path[0] = 0;
	sloth_user_set(x, SLOTH_PATH_START,
	               (CELL)(uCELL)path);
	sloth_user_set(x, SLOTH_PATH_END, (CELL)(uCELL)path);
	sloth_user_set(x, SLOTH_ROOT_PATH_LENGTH, 0);
	sloth_user_set(x, SLOTH_INTERPRET,
	               sloth_primitive(x, &noop_interpret));
	interpret_calls = 0;

	sloth_push(x, (CELL)(uCELL) "cwd_rel.4th");
	sloth_push(x, (CELL)strlen("cwd_rel.4th"));
	sloth_included_(x);

	TEST_ASSERT_EQUAL(0, x->sp);
	TEST_ASSERT_EQUAL(2, interpret_calls);

	sloth_chdir(cwd);
	remove(filepath);
	sloth_rmdir(dir);
}

/* A file that includes a sibling which can only be */
/* found relative to the directory of the first file */
/* (the current one from cwd). */
void
test_included_relative_to_last_on_cwd(void) {
	char dir[MAX_PATH];
	char sub[MAX_PATH];
	char cwd[MAX_PATH];
	char filepath[MAX_PATH];
	char path[256];

	TEST_ASSERT_EQUAL(0, make_temp_dir(dir));
	join_path(sub, dir, "sub");
	TEST_ASSERT_EQUAL(0, sloth_mkdir(sub));
	TEST_ASSERT_EQUAL(0, save_cwd(cwd));
	TEST_ASSERT_EQUAL(0, sloth_chdir(dir));
	TEST_ASSERT_EQUAL(0, write_temp_file_in(filepath,
	                                        sub, "a.4th",
	                                        "one", 3));
	TEST_ASSERT_EQUAL(0, write_temp_file_in(filepath,
	                                        sub, "b.4th",
	                                        "two", 3));

	strcpy(nested_include_name, "b.4th");
	nested_include_done = 0;
	interpret_calls = 0;

	path[0] = 0;
	sloth_user_set(x, SLOTH_PATH_START,
	               (CELL)(uCELL)path);
	sloth_user_set(x, SLOTH_PATH_END, (CELL)(uCELL)path);
	sloth_user_set(x, SLOTH_ROOT_PATH_LENGTH, 0);
	sloth_user_set(
	    x, SLOTH_INTERPRET,
	    sloth_primitive(x, &nested_include_interpret));

	/* Relative to cwd so the first file sets */
	/* PATH_START/END to sub/ */
	sloth_push(x, (CELL)(uCELL) "sub/a.4th");
	sloth_push(x, (CELL)strlen("sub/a.4th"));
	sloth_included_(x);

	TEST_ASSERT_EQUAL(0, x->sp);
	TEST_ASSERT_EQUAL(2, interpret_calls);
	TEST_ASSERT_EQUAL(1, nested_include_done);

	sloth_chdir(cwd);
	join_path(filepath, sub, "a.4th");
	remove(filepath);
	join_path(filepath, sub, "b.4th");
	remove(filepath);
	sloth_rmdir(sub);
	sloth_rmdir(dir);
}

/* A file included from ROOT_PATH that includes a */
/* sibling which is only reachable through ROOT_PATH */
/* again. */
void
test_included_nested_from_root_path(void) {
	char dir[MAX_PATH];
	char elsewhere[MAX_PATH];
	char cwd[MAX_PATH];
	char filepath[MAX_PATH];
	char path[256];
	int dirlen;
	char* root;

	TEST_ASSERT_EQUAL(0, make_temp_dir(dir));
	TEST_ASSERT_EQUAL(0, make_temp_dir(elsewhere));
	TEST_ASSERT_EQUAL(0, write_temp_file_in(filepath,
	                                        dir, "a.4th",
	                                        "one", 3));
	TEST_ASSERT_EQUAL(0, write_temp_file_in(filepath,
	                                        dir, "b.4th",
	                                        "two", 3));

	/* cwd has none of the files so only ROOT_PATH can */
	/* resolve them */
	TEST_ASSERT_EQUAL(0, save_cwd(cwd));
	TEST_ASSERT_EQUAL(0, sloth_chdir(elsewhere));

	strcpy(nested_include_name, "b.4th");
	nested_include_done = 0;
	interpret_calls = 0;

	path[0] = 0;
	sloth_user_set(x, SLOTH_PATH_START,
	               (CELL)(uCELL)path);
	sloth_user_set(x, SLOTH_PATH_END, (CELL)(uCELL)path);

	root = (char*)(x->u + SLOTH_PATHS);
	dirlen = (int)strlen(dir);
	memcpy(root, dir, dirlen);
	root[dirlen] = PATH_SEP;
	root[dirlen + 1] = 0;
	sloth_user_set(x, SLOTH_ROOT_PATH_LENGTH,
	               dirlen + 1);

	sloth_user_set(
	    x, SLOTH_INTERPRET,
	    sloth_primitive(x, &nested_include_interpret));

	sloth_push(x, (CELL)(uCELL) "a.4th");
	sloth_push(x, (CELL)strlen("a.4th"));
	sloth_included_(x);

	TEST_ASSERT_EQUAL(0, x->sp);
	TEST_ASSERT_EQUAL(2, interpret_calls);
	TEST_ASSERT_EQUAL(1, nested_include_done);

	sloth_chdir(cwd);
	join_path(filepath, dir, "a.4th");
	remove(filepath);
	join_path(filepath, dir, "b.4th");
	remove(filepath);
	sloth_rmdir(elsewhere);
	sloth_rmdir(dir);
}

/* Same as test_included_root_path but going through */
/* sloth_set_root_path */
void
test_included_with_set_root_path(void) {
	char dir[MAX_PATH];
	char fourth[MAX_PATH];
	char cwd[MAX_PATH];
	char filepath[MAX_PATH];

	TEST_ASSERT_EQUAL(0, make_temp_dir(dir));
	join_path(fourth, dir, "4th");
	TEST_ASSERT_EQUAL(0, sloth_mkdir(fourth));
	TEST_ASSERT_EQUAL(
	    0, write_temp_file_in(filepath, fourth,
	                          "root_rel.4th",
	                          "line one\nline two", 17));
	TEST_ASSERT_EQUAL(0, save_cwd(cwd));

	sloth_set_root_path(x, dir);

	sloth_user_set(x, SLOTH_INTERPRET,
	               sloth_primitive(x, &noop_interpret));
	interpret_calls = 0;

	sloth_push(x, (CELL)(uCELL) "root_rel.4th");
	sloth_push(x, (CELL)strlen("root_rel.4th"));
	sloth_included_(x);

	TEST_ASSERT_EQUAL(0, x->sp);
	TEST_ASSERT_EQUAL(2, interpret_calls);

	join_path(filepath, fourth, "root_rel.4th");
	remove(filepath);
	sloth_rmdir(fourth);
	sloth_rmdir(dir);
}

/* Opening from ROOT_PATH must not change */
/* PATH_START/PATH_END so the remembered directory */
/* keeps being the previous real one. */
/* Wrapper around the host backend include open, so */
/* the path search tests keep using a FILE*. */
static FILE*
test_open_included(X* x, const char* name, int len) {
	struct SlothFile f;
	if (sloth_f_host_open_include(x, name, (uCELL)len,
	                              &f)
	    != SLOTH_F_OK) {
		return 0;
	}
	return (FILE*)f.host;
}

void
test_open_included_file_root_does_not_update_path(
    void) {
	char dir[MAX_PATH];
	char elsewhere[MAX_PATH];
	char cwd[MAX_PATH];
	char filepath[MAX_PATH];
	char path[256];
	char name[] = "only_root.4th";
	int dirlen;
	char* root;
	FILE* f;
	CELL saved_start, saved_end;

	TEST_ASSERT_EQUAL(0, make_temp_dir(dir));
	TEST_ASSERT_EQUAL(0, make_temp_dir(elsewhere));
	TEST_ASSERT_EQUAL(
	    0,
	    write_temp_file_in(filepath, dir, name, "x", 1));

	TEST_ASSERT_EQUAL(0, save_cwd(cwd));
	TEST_ASSERT_EQUAL(0, sloth_chdir(elsewhere));

	path[0] = 0;
	sloth_user_set(x, SLOTH_PATH_START,
	               (CELL)(uCELL)path);
	sloth_user_set(x, SLOTH_PATH_END, (CELL)(uCELL)path);

	root = (char*)(x->u + SLOTH_PATHS);
	dirlen = (int)strlen(dir);
	memcpy(root, dir, dirlen);
	root[dirlen] = PATH_SEP;
	root[dirlen + 1] = 0;
	sloth_user_set(x, SLOTH_ROOT_PATH_LENGTH,
	               dirlen + 1);

	saved_start = sloth_user_get(x, SLOTH_PATH_START);
	saved_end = sloth_user_get(x, SLOTH_PATH_END);

	f = test_open_included(x, name, (int)strlen(name));
	TEST_ASSERT_NOT_NULL(f);
	fclose(f);
	TEST_ASSERT_EQUAL(
	    saved_start,
	    sloth_user_get(x, SLOTH_PATH_START));
	TEST_ASSERT_EQUAL(saved_end,
	                  sloth_user_get(x, SLOTH_PATH_END));

	sloth_chdir(cwd);
	join_path(filepath, dir, "only_root.4th");
	remove(filepath);
	sloth_rmdir(elsewhere);
	sloth_rmdir(dir);
}

/* Same as above but with a non-empty previous path */
/* stored in the path region. A root-path open must */
/* still not touch PATH_START / PATH_END, so the */
/* remembered directory is preserved. */
void
test_open_included_file_root_keeps_nonempty_previous_path(
    void) {
	char dir[MAX_PATH];
	char elsewhere[MAX_PATH];
	char cwd[MAX_PATH];
	char filepath[MAX_PATH];
	char name[] = "only_root2.4th";
	int dirlen, prevlen;
	char *root, *prev;
	FILE* f;
	CELL saved_start, saved_end;

	TEST_ASSERT_EQUAL(0, make_temp_dir(dir));
	TEST_ASSERT_EQUAL(0, make_temp_dir(elsewhere));
	TEST_ASSERT_EQUAL(
	    0,
	    write_temp_file_in(filepath, dir, name, "x", 1));

	TEST_ASSERT_EQUAL(0, save_cwd(cwd));
	TEST_ASSERT_EQUAL(0, sloth_chdir(elsewhere));

	/* Store the root path at the start of the region. */
	root = (char*)(x->u + SLOTH_PATHS);
	dirlen = (int)strlen(dir);
	memcpy(root, dir, dirlen);
	root[dirlen] = PATH_SEP;
	root[dirlen + 1] = 0;
	sloth_user_set(x, SLOTH_ROOT_PATH_LENGTH,
	               dirlen + 1);

	/* Store a non-empty previous directory right */
	/* after the root path, as sloth_set_root_path */
	/* would leave the cwd there. */
	prev = root + dirlen + 1;
	prevlen = (int)strlen(cwd);
	memcpy(prev, cwd, prevlen);
	prev[prevlen] = 0;
	sloth_user_set(x, SLOTH_PATH_START,
	               (CELL)(uCELL)prev);
	sloth_user_set(x, SLOTH_PATH_END,
	               (CELL)(uCELL)(prev + prevlen));

	saved_start = sloth_user_get(x, SLOTH_PATH_START);
	saved_end = sloth_user_get(x, SLOTH_PATH_END);

	f = test_open_included(x, name, (int)strlen(name));
	TEST_ASSERT_NOT_NULL(f);
	fclose(f);
	TEST_ASSERT_EQUAL(
	    saved_start,
	    sloth_user_get(x, SLOTH_PATH_START));
	TEST_ASSERT_EQUAL(saved_end,
	                  sloth_user_get(x, SLOTH_PATH_END));

	sloth_chdir(cwd);
	join_path(filepath, dir, "only_root2.4th");
	remove(filepath);
	sloth_rmdir(elsewhere);
	sloth_rmdir(dir);
}

/* sloth_set_root_path must leave "<dir>/4th/" in */
/* SLOTH_PATHS and remember the current directory */
/* right after it. */
void
test_set_root_path_places_paths(void) {
	char dir[MAX_PATH];
	char cwd[MAX_PATH];
	char* stored;
	CELL root_len, path_start, path_end;

	TEST_ASSERT_EQUAL(0, make_temp_dir(dir));
	TEST_ASSERT_EQUAL(0, save_cwd(cwd));

	sloth_set_root_path(x, dir);

	root_len = sloth_user_get(x, SLOTH_ROOT_PATH_LENGTH);
	TEST_ASSERT_EQUAL((CELL)strlen(dir) + 5, root_len);

	stored = (char*)(x->u + SLOTH_PATHS);
	TEST_ASSERT_EQUAL_STRING_LEN(dir, stored,
	                             strlen(dir));
	TEST_ASSERT_EQUAL_STRING_LEN(
	    "/4th/", stored + strlen(dir), 5);

	path_start = sloth_user_get(x, SLOTH_PATH_START);
	path_end = sloth_user_get(x, SLOTH_PATH_END);
	TEST_ASSERT_EQUAL(
	    (CELL)(x->u + SLOTH_PATHS + root_len),
	    path_start);
	TEST_ASSERT_EQUAL((CELL)strlen(cwd),
	                  path_end - path_start);
	TEST_ASSERT_EQUAL_MEMORY(
	    cwd, (char*)(uCELL)path_start, strlen(cwd));

	sloth_rmdir(dir);
}

/* A NULL root path must use the executable */
/* directory, as documented. */
void
test_set_root_path_null_uses_executable_dir(void) {
	CELL root_len;
	char* stored;

	sloth_user_set(x, SLOTH_ROOT_PATH_LENGTH, 0);
	sloth_set_root_path(x, 0);

	root_len = sloth_user_get(x, SLOTH_ROOT_PATH_LENGTH);
	TEST_ASSERT_TRUE(root_len > 5);
	stored = (char*)(x->u + SLOTH_PATHS);
	TEST_ASSERT_EQUAL_STRING_LEN(
	    "/4th/", stored + root_len - 5, 5);
	TEST_ASSERT_EQUAL(
	    (CELL)(x->u + SLOTH_PATHS + root_len),
	    sloth_user_get(x, SLOTH_PATH_START));
}

/* sloth_include() must set the root path itself */
/* instead of crashing. */
void
test_include_without_root_path(void) {
	sloth_bootstrap(x);

	TEST_ASSERT_EQUAL(
	    0, sloth_user_get(x, SLOTH_ROOT_PATH_LENGTH));
	TEST_ASSERT_NOT_EQUAL(
	    0, sloth_include(x, "sloth-no-such-file.4th"));
	TEST_ASSERT_NOT_EQUAL(
	    0, sloth_user_get(x, SLOTH_ROOT_PATH_LENGTH));
}

/* INCLUDED must open files read-only, as it only */
/* reads them. */
void
test_included_read_only_file(void) {
	char dir[MAX_PATH];
	char cwd[MAX_PATH];
	char path[256];
	char filepath[MAX_PATH];
	CELL throw_prim;

	TEST_ASSERT_EQUAL(0, make_temp_dir(dir));
	TEST_ASSERT_EQUAL(0, save_cwd(cwd));
	TEST_ASSERT_EQUAL(0, sloth_chdir(dir));
	TEST_ASSERT_EQUAL(
	    0, write_temp_file_in(filepath, dir, "ro.4th",
	                          "line one\nline two", 17));
	TEST_ASSERT_EQUAL(0, make_file_read_only(filepath));

	path[0] = 0;
	sloth_user_set(x, SLOTH_PATH_START,
	               (CELL)(uCELL)path);
	sloth_user_set(x, SLOTH_PATH_END, (CELL)(uCELL)path);
	sloth_user_set(x, SLOTH_ROOT_PATH_LENGTH, 0);
	sloth_user_set(x, SLOTH_INTERPRET,
	               sloth_primitive(x, &noop_interpret));
	interpret_calls = 0;

	throw_prim = sloth_primitive(x, &sloth_included_);
	sloth_push(x, (CELL)(uCELL) "ro.4th");
	sloth_push(x, (CELL)strlen("ro.4th"));
	sloth_push(x, throw_prim);
	sloth_catch_(x);

	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(0, x->sp);
	TEST_ASSERT_EQUAL(2, interpret_calls);

	TEST_ASSERT_EQUAL(0, make_file_writable(filepath));
	sloth_chdir(cwd);
	remove(filepath);
	sloth_rmdir(dir);
}

/* An include name that does not fit in the path */
/* region must be rejected instead of overflowing */
/* into the user variables. */
void
test_open_included_file_long_name_is_bounded(void) {
	char name[600];
	CELL sentinel = (CELL)0x5A5A5A5A;
	FILE* f;
	int i;

	for (i = 0; i < 599; i++) name[i] = 'a';
	name[599] = 0;

	/* PATH_START/PATH_END already point into */
	/* SLOTH_PATHS from init */
	sloth_user_set(x, SLOTH_ROOT_PATH_LENGTH, 0);
	sloth_user_set(x, SLOTH_INCLUDED_FILES, sentinel);

	f = test_open_included(x, name, 599);

	TEST_ASSERT_NULL(f);
	TEST_ASSERT_EQUAL(
	    sentinel,
	    sloth_user_get(x, SLOTH_INCLUDED_FILES));
}

/* A root path too long for the path region must */
/* leave root unset instead of overflowing into the */
/* user variables. */
void
test_set_root_path_long_path_is_bounded(void) {
	char root[1024];
	CELL sentinel = (CELL)0x12345678;
	int i;

	for (i = 0; i < 599; i++) root[i] = 'd';
	root[599] = 0;

	sloth_user_set(x, SLOTH_INCLUDED_FILES, sentinel);

	sloth_set_root_path(x, root);

	TEST_ASSERT_EQUAL(
	    sentinel,
	    sloth_user_get(x, SLOTH_INCLUDED_FILES));
	TEST_ASSERT_EQUAL(
	    0, sloth_user_get(x, SLOTH_ROOT_PATH_LENGTH));
}

/* Boundary: a root path that just fits is accepted, */
/* one byte more is rejected, and neither case */
/* touches the user variables. */
void
test_set_root_path_at_capacity(void) {
	char root[1024];
	char cwd[MAX_PATH];
	CELL sentinel = (CELL)0x0BADF00D;
	int l, cwd_len;

	TEST_ASSERT_EQUAL(0, save_cwd(cwd));
	cwd_len = (int)strlen(cwd);

	/* root + "/4th/" + NUL + cwd == SLOTH_PATHS_SIZE */
	/* (exact fit) */
	l = SLOTH_PATHS_SIZE - 6 - cwd_len;
	memset(root, 'd', l);
	root[l] = 0;
	sloth_user_set(x, SLOTH_INCLUDED_FILES, sentinel);
	sloth_set_root_path(x, root);

	TEST_ASSERT_EQUAL(
	    (CELL)l + 5,
	    sloth_user_get(x, SLOTH_ROOT_PATH_LENGTH));
	TEST_ASSERT_EQUAL(
	    sentinel,
	    sloth_user_get(x, SLOTH_INCLUDED_FILES));
	TEST_ASSERT_EQUAL_STRING_LEN(
	    "/4th/", (char*)(x->u + SLOTH_PATHS + l), 5);

	/* One more byte cannot fit */
	l = SLOTH_PATHS_SIZE - 4 - cwd_len;
	memset(root, 'd', l);
	root[l] = 0;
	sloth_user_set(x, SLOTH_ROOT_PATH_LENGTH, 12345);
	sloth_set_root_path(x, root);

	TEST_ASSERT_EQUAL(
	    0, sloth_user_get(x, SLOTH_ROOT_PATH_LENGTH));
	TEST_ASSERT_EQUAL(
	    sentinel,
	    sloth_user_get(x, SLOTH_INCLUDED_FILES));
}

/* -- Input/Output and parsing --------------------- */

void
test_emit(void) {
	emitted_char = 0;
	emitted_op = -1;
	sloth_push(x, 'Z');
	sloth_emit_(x);
	TEST_ASSERT_EQUAL(0, x->sp);
	TEST_ASSERT_EQUAL(SLOTH_IO_EMIT_WRITE, emitted_op);
	TEST_ASSERT_EQUAL('Z', emitted_char);
}

void
test_key_pushes_char_onto_stack(void) {
	mock_key_char = 'Q';
	sloth_key_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL('Q', sloth_pop(x));
	TEST_ASSERT_EQUAL(0, x->sp);
	TEST_ASSERT_EQUAL(SLOTH_IO_KEY_READ, mock_input_op);
}

void
test_key_handles_zero(void) {
	mock_key_char = 0;
	sloth_key_(x);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
}

void
test_key_handles_max_uchar(void) {
	mock_key_char = 255;
	sloth_key_(x);
	TEST_ASSERT_EQUAL(255, sloth_pop(x));
}

#ifndef SLOTH_WITHOUT_FACILITY_WORD_SET

void
test_key_question_(void) {
	mock_key_char = 0;
	sloth_key_question_(x);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(SLOTH_IO_KEY_AVAILABLE,
	                  mock_input_op);

	mock_key_char = 1;
	sloth_key_question_(x);
	TEST_ASSERT_EQUAL(-1, sloth_pop(x));
	TEST_ASSERT_EQUAL(SLOTH_IO_KEY_AVAILABLE,
	                  mock_input_op);
}

void
test_e_key_(void) {
	mock_key_char = SLOTH_KEY_F1;
	sloth_e_key_(x);
	TEST_ASSERT_EQUAL(SLOTH_KEY_F1, sloth_pop(x));
	TEST_ASSERT_EQUAL(SLOTH_IO_EKEY_READ, mock_input_op);
}

void
test_e_key_question_(void) {
	mock_key_char = 0;
	sloth_e_key_question_(x);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(SLOTH_IO_EKEY_AVAILABLE,
	                  mock_input_op);

	mock_key_char = 1;
	sloth_e_key_question_(x);
	TEST_ASSERT_EQUAL(-1, sloth_pop(x));
	TEST_ASSERT_EQUAL(SLOTH_IO_EKEY_AVAILABLE,
	                  mock_input_op);
}

void
test_emit_question_(void) {
	output_available = 0;
	sloth_emit_question_(x);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(SLOTH_IO_EMIT_AVAILABLE,
	                  emitted_op);

	output_available = 1;
	sloth_emit_question_(x);
	TEST_ASSERT_EQUAL(-1, sloth_pop(x));
	TEST_ASSERT_EQUAL(SLOTH_IO_EMIT_AVAILABLE,
	                  emitted_op);
}

typedef struct {
	void (*prim)(X*);
	const char* name;
} FacilityKey;

static const FacilityKey facility_keys[]
    = {{sloth_k_up_, "K-UP"},
       {sloth_k_down_, "K-DOWN"},
       {sloth_k_left_, "K-LEFT"},
       {sloth_k_right_, "K-RIGHT"},
       {sloth_k_home_, "K-HOME"},
       {sloth_k_end_, "K-END"},
       {sloth_k_prior_, "K-PRIOR"},
       {sloth_k_next_, "K-NEXT"},
       {sloth_k_insert_, "K-INSERT"},
       {sloth_k_delete_, "K-DELETE"},
       {sloth_k_f1_, "K-F1"},
       {sloth_k_f2_, "K-F2"},
       {sloth_k_f3_, "K-F3"},
       {sloth_k_f4_, "K-F4"},
       {sloth_k_f5_, "K-F5"},
       {sloth_k_f6_, "K-F6"},
       {sloth_k_f7_, "K-F7"},
       {sloth_k_f8_, "K-F8"},
       {sloth_k_f9_, "K-F9"},
       {sloth_k_f10_, "K-F10"},
       {sloth_k_f11_, "K-F11"},
       {sloth_k_f12_, "K-F12"}};

#define FACILITY_KEY_COUNT                            \
	(sizeof(facility_keys) / sizeof(facility_keys[0]))

static CELL
pop_facility_key(void (*prim)(X*)) {
	prim(x);
	return sloth_pop(x);
}

void
test_facility_k_constants_are_distinct(void) {
	size_t i, j;
	CELL a, b;
	for (i = 0; i < FACILITY_KEY_COUNT; i++) {
		a = pop_facility_key(facility_keys[i].prim);
		for (j = i + 1; j < FACILITY_KEY_COUNT; j++) {
			b = pop_facility_key(facility_keys[j].prim);
			TEST_ASSERT_TRUE_MESSAGE(a != b,
			                         facility_keys[i].name);
		}
	}
}

void
test_facility_e_key_to_f_key_recognises_keys(void) {
	size_t i;
	CELL key;
	for (i = 0; i < FACILITY_KEY_COUNT; i++) {
		key = pop_facility_key(facility_keys[i].prim);
		sloth_push(x, key);
		sloth_e_key_to_f_key_(x);
		TEST_ASSERT_EQUAL_MESSAGE(-1, sloth_pop(x),
		                          facility_keys[i].name);
		TEST_ASSERT_EQUAL_MESSAGE(key, sloth_pop(x),
		                          facility_keys[i].name);
	}
}

void
test_facility_e_key_to_f_key_preserves_modifiers(
    void) {
	CELL f1 = pop_facility_key(sloth_k_f1_);
	CELL shift = pop_facility_key(sloth_k_shift_mask_);
	CELL ctrl = pop_facility_key(sloth_k_ctrl_mask_);
	CELL alt = pop_facility_key(sloth_k_alt_mask_);
	CELL event = f1 | shift | ctrl | alt;
	sloth_push(x, event);
	sloth_e_key_to_f_key_(x);
	TEST_ASSERT_EQUAL(-1, sloth_pop(x));
	TEST_ASSERT_EQUAL(event, sloth_pop(x));
}

void
test_facility_e_key_to_f_key_rejects_non_keys(void) {
	CELL unknown = pop_facility_key(sloth_k_f12_) + 1;
	sloth_push(x, 'a');
	sloth_e_key_to_f_key_(x);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL('a', sloth_pop(x));
	sloth_push(x, unknown);
	sloth_e_key_to_f_key_(x);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(unknown, sloth_pop(x));
}

void
test_facility_e_key_to_char_(void) {
	CELL f1 = pop_facility_key(sloth_k_f1_);
	sloth_push(x, 'a');
	sloth_e_key_to_char_(x);
	TEST_ASSERT_EQUAL(-1, sloth_pop(x));
	TEST_ASSERT_EQUAL('a', sloth_pop(x));
	sloth_push(x, f1);
	sloth_e_key_to_char_(x);
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(f1, sloth_pop(x));
}

#endif

void
test_source_(void) {
	const char* ibuf = "TEST";
	sloth_user_set(x, SLOTH_IBUF, (CELL)(uCELL)ibuf);
	sloth_user_set(x, SLOTH_ILEN, 4);
	sloth_source_(x);
	TEST_ASSERT_EQUAL(2, x->sp);
	TEST_ASSERT_EQUAL(4, sloth_pop(x));
	TEST_ASSERT_EQUAL((CELL)(uCELL)ibuf, sloth_pop(x));
}

void
test_word_(void) {
	const char* ibuf = "Hello world";
	CELL addr;
	sloth_user_set(x, SLOTH_IBUF, (CELL)(uCELL)ibuf);
	sloth_user_set(x, SLOTH_IPOS, 0);
	sloth_user_set(x, SLOTH_ILEN, 11);
	sloth_push(x, ' ');
	sloth_word_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	addr = sloth_pop(x);
	TEST_ASSERT_EQUAL(5, sloth_c_fetch(x, addr));
	TEST_ASSERT_EQUAL(
	    'H', sloth_c_fetch(x, addr + 1 * suCHAR));
	TEST_ASSERT_EQUAL(
	    'e', sloth_c_fetch(x, addr + 2 * suCHAR));
	TEST_ASSERT_EQUAL(
	    'l', sloth_c_fetch(x, addr + 3 * suCHAR));
	TEST_ASSERT_EQUAL(
	    'l', sloth_c_fetch(x, addr + 4 * suCHAR));
	TEST_ASSERT_EQUAL(
	    'o', sloth_c_fetch(x, addr + 5 * suCHAR));

	sloth_push(x, ' ');
	sloth_word_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	addr = sloth_pop(x);
	TEST_ASSERT_EQUAL(5, sloth_c_fetch(x, addr));
	TEST_ASSERT_EQUAL(
	    'w', sloth_c_fetch(x, addr + 1 * suCHAR));
	TEST_ASSERT_EQUAL(
	    'o', sloth_c_fetch(x, addr + 2 * suCHAR));
	TEST_ASSERT_EQUAL(
	    'r', sloth_c_fetch(x, addr + 3 * suCHAR));
	TEST_ASSERT_EQUAL(
	    'l', sloth_c_fetch(x, addr + 4 * suCHAR));
	TEST_ASSERT_EQUAL(
	    'd', sloth_c_fetch(x, addr + 5 * suCHAR));

	sloth_push(x, ' ');
	sloth_word_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_c_fetch(x, sloth_pop(x)));
}

/* -- Outer interpreter ---------------------------- */

void
test_interpret_empty(void) {
	sloth_user_set(x, SLOTH_IBUF, 0);
	sloth_user_set(x, SLOTH_IPOS, 0);
	sloth_user_set(x, SLOTH_ILEN, 0);
	sloth_interpret_(x);
	TEST_ASSERT_EQUAL(0, x->sp);
}

void
test_interpret_character_literals_interpret_mode(
    void) {
	const char* ibuf = "'a' 'b'";
	sloth_user_set(x, SLOTH_IBUF, (CELL)(uCELL)ibuf);
	sloth_user_set(x, SLOTH_IPOS, 0);
	sloth_user_set(x, SLOTH_ILEN, 7);
	sloth_interpret_(x);
	TEST_ASSERT_EQUAL(2, x->sp);
	TEST_ASSERT_EQUAL('b', sloth_pop(x));
	TEST_ASSERT_EQUAL('a', sloth_pop(x));
}

void
test_interpret_character_literals_compile_mode(void) {
	const char* ibuf = "'a' 'b'";
	CELL here;
	sloth_user_set(x, SLOTH_IBUF, (CELL)(uCELL)ibuf);
	sloth_user_set(x, SLOTH_IPOS, 0);
	sloth_user_set(x, SLOTH_ILEN, 7);
	sloth_user_set(x, SLOTH_STATE, 1);
	sloth_code(x, "(LIT)", -2);
	here = sloth_here(x);
	sloth_interpret_(x);
	TEST_ASSERT_EQUAL(0, x->sp);
	TEST_ASSERT_EQUAL('a', sloth_fetch(x, here + sCELL));
	TEST_ASSERT_EQUAL('b',
	                  sloth_fetch(x, here + 3 * sCELL));
}

void
test_interpret_number_literals_interpret_mode(void) {
	const char* ibuf = "1 0 37 -560";
	sloth_user_set(x, SLOTH_BASE, 10);
	sloth_user_set(x, SLOTH_IBUF, (CELL)(uCELL)ibuf);
	sloth_user_set(x, SLOTH_IPOS, 0);
	sloth_user_set(x, SLOTH_ILEN, 11);
	sloth_interpret_(x);
	TEST_ASSERT_EQUAL(4, x->sp);
	TEST_ASSERT_EQUAL(-560, sloth_pop(x));
	TEST_ASSERT_EQUAL(37, sloth_pop(x));
	TEST_ASSERT_EQUAL(0, sloth_pop(x));
	TEST_ASSERT_EQUAL(1, sloth_pop(x));

	ibuf = "%1111 #15 $f";
	sloth_user_set(x, SLOTH_IBUF, (CELL)(uCELL)ibuf);
	sloth_user_set(x, SLOTH_IPOS, 0);
	sloth_user_set(x, SLOTH_ILEN, 12);
	sloth_interpret_(x);
	TEST_ASSERT_EQUAL(3, x->sp);
	TEST_ASSERT_EQUAL(15, sloth_pop(x));
	TEST_ASSERT_EQUAL(15, sloth_pop(x));
	TEST_ASSERT_EQUAL(15, sloth_pop(x));

	if (CELL_BITS >= 32) {
		ibuf = "$ffffffff $80000000 $bff00000";
		sloth_user_set(x, SLOTH_IBUF, (CELL)(uCELL)ibuf);
		sloth_user_set(x, SLOTH_IPOS, 0);
		sloth_user_set(x, SLOTH_ILEN, 29);
		sloth_interpret_(x);
		TEST_ASSERT_EQUAL(3, x->sp);
		TEST_ASSERT_EQUAL((CELL)(uCELL)0xbff00000,
		                  sloth_pop(x));
		TEST_ASSERT_EQUAL((CELL)(uCELL)0x80000000,
		                  sloth_pop(x));
		TEST_ASSERT_EQUAL((CELL)(uCELL)0xffffffff,
		                  sloth_pop(x));
	}
}

void
test_interpret_number_literals_compile_mode(void) {
	const char* ibuf = "1 0 37 -560";
	CELL here;
	sloth_user_set(x, SLOTH_BASE, 10);
	sloth_user_set(x, SLOTH_IBUF, (CELL)(uCELL)ibuf);
	sloth_user_set(x, SLOTH_IPOS, 0);
	sloth_user_set(x, SLOTH_ILEN, 11);
	sloth_user_set(x, SLOTH_STATE, 1);
	sloth_code(x, "(LIT)", -2);
	here = sloth_here(x);
	sloth_interpret_(x);
	TEST_ASSERT_EQUAL(0, x->sp);
	TEST_ASSERT_EQUAL(1, sloth_fetch(x, here + sCELL));
	TEST_ASSERT_EQUAL(0,
	                  sloth_fetch(x, here + 3 * sCELL));
	TEST_ASSERT_EQUAL(37,
	                  sloth_fetch(x, here + 5 * sCELL));
	TEST_ASSERT_EQUAL(-560,
	                  sloth_fetch(x, here + 7 * sCELL));

	ibuf = "%1111 #15 $f";
	sloth_user_set(x, SLOTH_IBUF, (CELL)(uCELL)ibuf);
	sloth_user_set(x, SLOTH_IPOS, 0);
	sloth_user_set(x, SLOTH_ILEN, 12);
	sloth_user_set(x, SLOTH_STATE, 1);
	sloth_code(x, "(LIT)", -2);
	here = sloth_here(x);
	sloth_interpret_(x);
	TEST_ASSERT_EQUAL(0, x->sp);
	TEST_ASSERT_EQUAL(15, sloth_fetch(x, here + sCELL));
	TEST_ASSERT_EQUAL(15,
	                  sloth_fetch(x, here + 3 * sCELL));
	TEST_ASSERT_EQUAL(15,
	                  sloth_fetch(x, here + 5 * sCELL));
}

/* TODO Tests for floating point literals */

/* Reads ibuf (length len) in interpret mode and */
/* checks that it left a double number (low, high) */
/* on the stack, in that order. */
static void
assert_interpret_double(const char* ibuf, int len,
                        CELL low, CELL high) {
	sloth_user_set(x, SLOTH_IBUF, (CELL)(uCELL)ibuf);
	sloth_user_set(x, SLOTH_IPOS, 0);
	sloth_user_set(x, SLOTH_ILEN, len);
	sloth_interpret_(x);
	TEST_ASSERT_EQUAL(2, x->sp);
	TEST_ASSERT_EQUAL(high, sloth_pop(x));
	TEST_ASSERT_EQUAL(low, sloth_pop(x));
}

void
test_interpret_double_literals_interpret_mode(void) {
	sloth_user_set(x, SLOTH_BASE, 10);

	assert_interpret_double("1.", 2, 1, 0);
	assert_interpret_double("-2.", 3, -2, -1);

	TEST_ASSERT_EQUAL(10, sloth_user_get(x, SLOTH_BASE));
}

void
test_interpret_prefixed_double_literals(void) {
	sloth_user_set(x, SLOTH_BASE, 10);

	assert_interpret_double("#12346789.", 10, 12346789,
	                        0);
	assert_interpret_double("#-12346789.", 11, -12346789,
	                        -1);
	assert_interpret_double("$12aBcDeF.", 10, 0x12aBcDeF,
	                        0);
	assert_interpret_double("$-12AbCdEf.", 11,
	                        -0x12AbCdEf, -1);
	assert_interpret_double("%10010110.", 10, 150, 0);
	assert_interpret_double("%-10010110.", 11, -150, -1);

	/* Any base prefix must not change BASE */
	TEST_ASSERT_EQUAL(10, sloth_user_get(x, SLOTH_BASE));
}

void
test_interpret_prefixed_double_literals_hex_base(
    void) {
	/* # always means decimal, even when BASE is hex */
	sloth_user_set(x, SLOTH_BASE, 16);
	assert_interpret_double("#12346789.", 10, 0xBC65A5,
	                        0);
	assert_interpret_double("#-12346789.", 11, -0xBC65A5,
	                        -1);

	TEST_ASSERT_EQUAL(16, sloth_user_get(x, SLOTH_BASE));
	sloth_user_set(x, SLOTH_BASE, 10);
}

void
test_interpret_double_literals_compile_mode(void) {
	const char* ibuf = "3. #15.";
	CELL here;
	sloth_user_set(x, SLOTH_BASE, 10);
	sloth_user_set(x, SLOTH_IBUF, (CELL)(uCELL)ibuf);
	sloth_user_set(x, SLOTH_IPOS, 0);
	sloth_user_set(x, SLOTH_ILEN, 7);
	sloth_user_set(x, SLOTH_STATE, 1);
	sloth_code(x, "(LIT)", -2);
	here = sloth_here(x);
	sloth_interpret_(x);
	TEST_ASSERT_EQUAL(0, x->sp);
	/* Two (LIT) pairs: 3. then #15. */
	TEST_ASSERT_EQUAL(3, sloth_fetch(x, here + sCELL));
	TEST_ASSERT_EQUAL(0,
	                  sloth_fetch(x, here + 3 * sCELL));
	TEST_ASSERT_EQUAL(15,
	                  sloth_fetch(x, here + 5 * sCELL));
	TEST_ASSERT_EQUAL(0,
	                  sloth_fetch(x, here + 7 * sCELL));
}

void
test_interpret_token_too_long_for_buffer(void) {
	char ibuf[200];
	CELL throw_prim;
	int i;

	for (i = 0; i < 199; i++) ibuf[i] = '9';
	ibuf[199] = 0;

	sloth_user_set(x, SLOTH_BASE, 10);
	sloth_user_set(x, SLOTH_IBUF, (CELL)(uCELL)ibuf);
	sloth_user_set(x, SLOTH_IPOS, 0);
	sloth_user_set(x, SLOTH_ILEN, 199);

	throw_prim = sloth_primitive(x, &sloth_interpret_);
	sloth_push(x, throw_prim);
	sloth_catch_(x);
	TEST_ASSERT_EQUAL(-13, sloth_pop(x));
}

CELL p1 = 0, p2 = 0;

void
primitive1(X* x) {
	(void)x;
	p1 = 1;
}
void
primitive2(X* x) {
	(void)x;
	p2 = 1;
}

void
test_interpret_(void) {
	const char* ibuf = "11 PRIM1 13 PRIM2";
	sloth_user_set(x, SLOTH_IBUF, (CELL)(uCELL)ibuf);
	sloth_user_set(x, SLOTH_IPOS, 0);
	sloth_user_set(x, SLOTH_ILEN, 17);
	sloth_code(x, "PRIM1",
	           sloth_primitive(x, &primitive1));
	sloth_code(x, "PRIM2",
	           sloth_primitive(x, &primitive2));
	sloth_interpret_(x);
	TEST_ASSERT_EQUAL(2, x->sp);
	TEST_ASSERT_EQUAL(13, sloth_pop(x));
	TEST_ASSERT_EQUAL(11, sloth_pop(x));
	TEST_ASSERT_EQUAL(1, p1);
	TEST_ASSERT_EQUAL(1, p2);
}

void
test_interpret_compile_mode(void) {
	const char* ibuf = "11 PRIM1 13 PRIM2";
	CELL here;
	sloth_user_set(x, SLOTH_BASE, 10);
	sloth_user_set(x, SLOTH_IBUF, (CELL)(uCELL)ibuf);
	sloth_user_set(x, SLOTH_IPOS, 0);
	sloth_user_set(x, SLOTH_ILEN, 17);
	sloth_user_set(x, SLOTH_STATE, 1);
	sloth_code(x, "EXIT", -1);
	sloth_code(x, "(LIT)", -2);
	sloth_code(x, "PRIM1", -3);
	sloth_code(x, "PRIM2", -4);
	here = sloth_here(x);
	sloth_interpret_(x);
	TEST_ASSERT_EQUAL(0, x->sp);
	TEST_ASSERT_EQUAL(-2,
	                  sloth_fetch(x, here + 0 * sCELL));
	TEST_ASSERT_EQUAL(11,
	                  sloth_fetch(x, here + 1 * sCELL));
	TEST_ASSERT_EQUAL(-3,
	                  sloth_fetch(x, here + 2 * sCELL));
	TEST_ASSERT_EQUAL(-2,
	                  sloth_fetch(x, here + 3 * sCELL));
	TEST_ASSERT_EQUAL(13,
	                  sloth_fetch(x, here + 4 * sCELL));
	TEST_ASSERT_EQUAL(-4,
	                  sloth_fetch(x, here + 5 * sCELL));
}

void
test_interpret_immediate_words_compile_mode(void) {
	const char* ibuf = "11 PRIM1 13 PRIM2";
	CELL here;
	sloth_user_set(x, SLOTH_IBUF, (CELL)(uCELL)ibuf);
	sloth_user_set(x, SLOTH_IPOS, 0);
	sloth_user_set(x, SLOTH_ILEN, 17);
	sloth_user_set(x, SLOTH_STATE, 1);
	sloth_code(x, "PRIM1",
	           sloth_primitive(x, &primitive1));
	sloth_immediate_(x);
	sloth_code(x, "(LIT)", -2);
	sloth_code(x, "PRIM2", -3);
	here = sloth_here(x);
	sloth_interpret_(x);
	TEST_ASSERT_EQUAL(0, x->sp);
	TEST_ASSERT_EQUAL(-2,
	                  sloth_fetch(x, here + 0 * sCELL));
	TEST_ASSERT_EQUAL(11,
	                  sloth_fetch(x, here + 1 * sCELL));
	TEST_ASSERT_EQUAL(-2,
	                  sloth_fetch(x, here + 2 * sCELL));
	TEST_ASSERT_EQUAL(13,
	                  sloth_fetch(x, here + 3 * sCELL));
	TEST_ASSERT_EQUAL(-3,
	                  sloth_fetch(x, here + 4 * sCELL));

	TEST_ASSERT_EQUAL(1, p1);
}

/* -- Defining words ------------------------------- */

void
test_colon_(void) {
	const char* name = "TEST";
	CELL here = sloth_here(x);
	sloth_user_set(x, SLOTH_IBUF, (CELL)(uCELL)name);
	sloth_user_set(x, SLOTH_IPOS, 0);
	sloth_user_set(x, SLOTH_ILEN, 11);
	sloth_colon_(x);
	TEST_ASSERT_EQUAL(0, x->sp);
	TEST_ASSERT_EQUAL(here, sloth_get_latest(x));
	TEST_ASSERT_EQUAL(sloth_here(x),
	                  sloth_user_get(x, SLOTH_LATESTXT));
	TEST_ASSERT_EQUAL(
	    SLOTH_HIDDEN,
	    sloth_get_flags(x, sloth_get_latest(x)));
	TEST_ASSERT_EQUAL(1, sloth_user_get(x, SLOTH_STATE));
}

void
test_colon_no_name_(void) {
	sloth_colon_no_name_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(sloth_here(x),
	                  sloth_user_get(x, SLOTH_LATESTXT));
	TEST_ASSERT_EQUAL(1, sloth_user_get(x, SLOTH_STATE));
}

void
test_semicolon_(void) {
	const char* name = "TEST";
	sloth_user_set(x, SLOTH_IBUF, (CELL)(uCELL)name);
	sloth_user_set(x, SLOTH_IPOS, 0);
	sloth_user_set(x, SLOTH_ILEN, 11);
	sloth_colon_(x);
	sloth_code(x, "EXIT", -1);
	sloth_semicolon_(x);
	TEST_ASSERT_EQUAL(0, x->sp);
	TEST_ASSERT_EQUAL(0, sloth_user_get(x, SLOTH_STATE));
}

void
test_recurse_(void) {
	CELL here = sloth_here(x);
	sloth_user_set(x, SLOTH_LATESTXT, 1111);
	sloth_recurse_(x);
	TEST_ASSERT_EQUAL(1111, sloth_fetch(x, here));
}

void
test_immediate_(void) {
	char name[] = "IMM-WORD";
	CELL w = sloth_header(x, (CELL)(uCELL)name,
	                      (CELL)strlen(name));
	TEST_ASSERT_FALSE(
	    sloth_has_flag(x, w, SLOTH_IMMEDIATE));
	sloth_immediate_(x);
	TEST_ASSERT_TRUE(
	    sloth_has_flag(x, w, SLOTH_IMMEDIATE));
}

CELL postpone_p1;
void
postpone_primitive1(X* x) {
	(void)x;
	postpone_p1 = 1;
}

void
test_postpone_(void) {
	const char* ibuf = ": TEST IMM-WORD ;";
	const char* ibuf2 = ": TEST POSTPONE IMM-WORD ;";
	const char* ibuf3 = "TEST";
	sloth_user_set(x, SLOTH_IBUF, (CELL)(uCELL)ibuf);
	sloth_user_set(x, SLOTH_IPOS, 0);
	sloth_user_set(x, SLOTH_ILEN, 17);
	postpone_p1 = 0;
	sloth_code(x, "EXIT",
	           sloth_primitive(x, &sloth_exit_));
	sloth_code(x, "(LIT)",
	           sloth_primitive(x, &sloth_lit_));
	sloth_code(x, "(RIP)",
	           sloth_primitive(x, &sloth_rip_));
	sloth_code(x, ":",
	           sloth_primitive(x, &sloth_colon_));
	sloth_code(x, ";",
	           sloth_primitive(x, &sloth_semicolon_));
	sloth_immediate_(x);
	sloth_code(
	    x, "COMPILE,",
	    sloth_primitive(x, &sloth_compile_comma_));
	sloth_code(x, "POSTPONE",
	           sloth_primitive(x, &sloth_postpone_));
	sloth_immediate_(x);
	sloth_code(x, "IMM-WORD",
	           sloth_primitive(x, &postpone_primitive1));
	sloth_immediate_(x);
	sloth_interpret_(x);
	TEST_ASSERT_EQUAL(0, x->sp);
	TEST_ASSERT_EQUAL(1, postpone_p1);

	/* Test that IMM-WORD is not executed when */
	/* POSTPONEd */
	sloth_user_set(x, SLOTH_IBUF, (CELL)(uCELL)ibuf2);
	sloth_user_set(x, SLOTH_IPOS, 0);
	sloth_user_set(x, SLOTH_ILEN, 26);
	postpone_p1 = 0;
	sloth_interpret_(x);
	TEST_ASSERT_EQUAL(0, x->sp);
	TEST_ASSERT_EQUAL(0, postpone_p1);

	/* Test that IMM-WORD was compiled when POSTPONEd */
	sloth_user_set(x, SLOTH_IBUF, (CELL)(uCELL)ibuf3);
	sloth_user_set(x, SLOTH_IPOS, 0);
	sloth_user_set(x, SLOTH_ILEN, 4);
	sloth_interpret_(x);
	TEST_ASSERT_EQUAL(0, x->sp);
	TEST_ASSERT_EQUAL(1, postpone_p1);
}

void
test_compile_comma_(void) {
	CELL here = sloth_here(x);
	sloth_push(x, 123);
	sloth_compile_comma_(x);
	TEST_ASSERT_EQUAL(0, x->sp);
	TEST_ASSERT_EQUAL(123, sloth_fetch(x, here));
}

void
test_create_(void) {
	const char* name = "TEST";
	CELL here, xt;
	sloth_user_set(x, SLOTH_IBUF, (CELL)(uCELL)name);
	sloth_user_set(x, SLOTH_IPOS, 0);
	sloth_user_set(x, SLOTH_ILEN, 4);
	sloth_code(x, "(RIP)", -2);
	sloth_code(x, "EXIT", -1);
	here = sloth_here(x);
	sloth_create_(x);
	TEST_ASSERT_EQUAL(0, x->sp);
	xt = sloth_fetch(x, here + sCELL);
	TEST_ASSERT_EQUAL(-2, sloth_fetch(x, xt));
	TEST_ASSERT_EQUAL(4 * sCELL,
	                  sloth_fetch(x, xt + sCELL));
	TEST_ASSERT_EQUAL(-1,
	                  sloth_fetch(x, xt + 2 * sCELL));
	TEST_ASSERT_EQUAL(-1,
	                  sloth_fetch(x, xt + 3 * sCELL));
}

void
test_do_does_(void) {
	const char* name = "TEST";
	CELL here, xt;
	sloth_user_set(x, SLOTH_IBUF, (CELL)(uCELL)name);
	sloth_user_set(x, SLOTH_IPOS, 0);
	sloth_user_set(x, SLOTH_ILEN, 4);
	sloth_code(x, "(RIP)", -2);
	sloth_code(x, "EXIT", -1);
	here = sloth_here(x);
	sloth_create_(x);
	xt = sloth_fetch(x, here + sCELL);
	TEST_ASSERT_EQUAL(-1,
	                  sloth_fetch(x, xt + 2 * sCELL));
	sloth_push(x, 13);
	sloth_do_does_(x);
	TEST_ASSERT_EQUAL(13,
	                  sloth_fetch(x, xt + 2 * sCELL));
}

void
test_does_(void) {
	CELL here;
	sloth_code(x, "(LIT)", -3);
	sloth_code(x, "(DOES)", -2);
	sloth_code(x, "EXIT", -1);
	here = sloth_here(x);
	sloth_does_(x);
	TEST_ASSERT_EQUAL(0, x->sp);
	TEST_ASSERT_EQUAL(-3, sloth_fetch(x, here));
	TEST_ASSERT_EQUAL(here + 4 * sCELL,
	                  sloth_fetch(x, here + sCELL));
	TEST_ASSERT_EQUAL(-2,
	                  sloth_fetch(x, here + 2 * sCELL));
	TEST_ASSERT_EQUAL(-1,
	                  sloth_fetch(x, here + 3 * sCELL));
}

void
test_evaluate_(void) {
	const char* buf = "11 12 +";
	sloth_push(x, (CELL)(uCELL)buf);
	sloth_push(x, 7);
	sloth_code(x, "+", sloth_primitive(x, &sloth_plus_));
	sloth_user_set(
	    x, SLOTH_INTERPRET,
	    sloth_primitive(x, &sloth_interpret_));
	sloth_evaluate_(x);
	TEST_ASSERT_EQUAL(1, x->sp);
	TEST_ASSERT_EQUAL(23, sloth_pop(x));
}

CELL p0;

void
primitive0(X* x) {
	(void)x;
	p0 = 1;
}

void
test_execute_(void) {
	p0 = 0;
	sloth_push(x, sloth_primitive(x, &primitive0));
	sloth_execute_(x);
	TEST_ASSERT_EQUAL(0, x->sp);
	TEST_ASSERT_EQUAL(1, p0);
}

/* -- Bootstrapping -------------------------------- */

void
test_bootstrap(void) {
	sloth_bootstrap(x);

	TEST_ASSERT_NOT_EQUAL(0, sloth_find_word(x, "EXIT"));
	TEST_ASSERT_NOT_EQUAL(0, sloth_find_word(x, "DUP"));
	TEST_ASSERT_NOT_EQUAL(0, sloth_find_word(x, "@"));
}

void
test_bootstrap_user_area(void) {
	sloth_bootstrap(x);

	TEST_ASSERT_EQUAL(sloth_to_abs(x, SLOTH_FORTH_WL),
	                  sloth_user_get(x, SLOTH_CURRENT));
	TEST_ASSERT_EQUAL(2, sloth_user_get(x, SLOTH_ORDER));
	TEST_ASSERT_EQUAL(
	    0, sloth_user_get(x, SLOTH_LOCALS_WORDLIST));
	TEST_ASSERT_EQUAL(sloth_to_abs(x, SLOTH_FORTH_WL),
	                  sloth_user_get(x, SLOTH_CONTEXT));
	TEST_ASSERT_EQUAL(
	    sloth_to_abs(x, SLOTH_INTERNAL_WL),
	    sloth_user_get(x, SLOTH_CONTEXT + sCELL));
	TEST_ASSERT_EQUAL(10, sloth_user_get(x, SLOTH_BASE));
	TEST_ASSERT_EQUAL(0, sloth_user_get(x, SLOTH_STATE));
	TEST_ASSERT_EQUAL(0, sloth_user_get(x, SLOTH_IBUF));
	TEST_ASSERT_EQUAL(0, sloth_user_get(x, SLOTH_IPOS));
	TEST_ASSERT_EQUAL(0, sloth_user_get(x, SLOTH_ILEN));
	TEST_ASSERT_EQUAL(
	    0, sloth_user_get(x, SLOTH_SOURCE_ID));
	TEST_ASSERT_EQUAL(
	    0, sloth_user_get(x, SLOTH_SOURCE_POS));
	TEST_ASSERT_EQUAL(0,
	                  sloth_user_get(x, SLOTH_LATESTXT));
	TEST_ASSERT_NOT_EQUAL(
	    0, sloth_user_get(x, SLOTH_INTERPRET));
	TEST_ASSERT_EQUAL(
	    0, sloth_user_get(x, SLOTH_ROOT_PATH_LENGTH));
	TEST_ASSERT_EQUAL(
	    x->u + SLOTH_PATHS,
	    sloth_user_get(x, SLOTH_PATH_START));
	TEST_ASSERT_EQUAL(x->u + SLOTH_PATHS,
	                  sloth_user_get(x, SLOTH_PATH_END));
	TEST_ASSERT_EQUAL(0, sloth_user_get(x, SLOTH_PATHS));
	TEST_ASSERT_EQUAL(
	    0, sloth_user_get(x, SLOTH_INCLUDED_FILES));
}

int
main(void) {
	UNITY_BEGIN();
	/* Sloth VM tests */
	RUN_TEST(test_context_init);
	RUN_TEST(test_new);
	RUN_TEST(test_shared_primitives);
	RUN_TEST(test_data_stack);
	RUN_TEST(test_over_);
	RUN_TEST(test_return_stack);
	RUN_TEST(test_memory);
	RUN_TEST(test_allot_);
	RUN_TEST(test_here_);
	RUN_TEST(test_compilation);
	/* Headers */
	RUN_TEST(test_get_set_latest);
	RUN_TEST(test_get_link);
	RUN_TEST(test_get_set_xt);
	RUN_TEST(test_get_set_flags);
	RUN_TEST(test_has_set_unset_flag);
	RUN_TEST(test_headers);
	RUN_TEST(test_name_and_len);
	/* Primitive and word creation */
	RUN_TEST(test_primitive_and_word_creation);
	/* Inner interpreter */
	RUN_TEST(test_op);
	RUN_TEST(test_do_prim);
	RUN_TEST(test_call);
	RUN_TEST(test_execute);
	RUN_TEST(test_inner);
	RUN_TEST(test_eval);
	RUN_TEST(test_debug_inner);
	RUN_TEST(test_debug_);
	/* Exceptions */
	RUN_TEST(test_catch_no_throw);
	RUN_TEST(test_catch_throw);
	RUN_TEST(test_catch_restores_stack);
	RUN_TEST(test_nested_catch);
	RUN_TEST(test_catch_throw_prim);
	RUN_TEST(test_throw_data_stack_underflow);
	RUN_TEST(test_throw_data_stack_overflow);
	RUN_TEST(test_throw_return_stack_overflow);
	RUN_TEST(test_throw_return_stack_underflow);
	RUN_TEST(test_throw_division_by_zero);
	RUN_TEST(test_throw_tier1_data_stack_underflow);
	RUN_TEST(test_throw_tier1_data_stack_overflow);
	RUN_TEST(test_throw_tier1_compile_only);
	RUN_TEST(test_throw_header_zero_length_name);
	/* Inner interpreter primitives */
	RUN_TEST(test_exit_);
	RUN_TEST(test_lit_);
	RUN_TEST(test_rip_);
	RUN_TEST(test_branch_);
	RUN_TEST(test_zbranch_);
	/* Arithmetic and logical operations */
	RUN_TEST(test_invert_);
	RUN_TEST(test_and_);
	RUN_TEST(test_l_shift_);
	RUN_TEST(test_minus_);
	RUN_TEST(test_plus_);
	RUN_TEST(test_r_shift_);
	RUN_TEST(test_star_);
	RUN_TEST(test_two_slash_);
	RUN_TEST(test_u_m_star_);
	RUN_TEST(test_u_m_slash_mod_);
	/* Comparison operators */
	RUN_TEST(test_equals_);
	RUN_TEST(test_less_than_);
	/* Strings */
	RUN_TEST(test_string_);
	RUN_TEST(test_c_string_);
	RUN_TEST(test_move_);
	RUN_TEST(test_environment_max);
	/* Searching */
	RUN_TEST(test_searching);
	/* Compile and literal */
	RUN_TEST(test_compile_and_literal);
	/* Quotations */
	RUN_TEST(test_quotation_primitive);
	RUN_TEST(test_start_quotation_interpret_mode);
	RUN_TEST(test_start_nested_quotation_interpret_mode);
	RUN_TEST(test_start_quotation_compile_mode);
	RUN_TEST(test_start_nested_quotation_compile_mode);
	RUN_TEST(test_end_quotation_interpret_mode);
	RUN_TEST(test_end_nested_quotation_interpret_mode);
	RUN_TEST(test_end_quotation_compile_mode);
	RUN_TEST(test_end_nested_quotation_compile_mode);
	/* User variable creation */
	RUN_TEST(test_user_variable_creation);
	/* Source code preprocessing, interpreting & */
	/* auditing commands */
	RUN_TEST(test_file_position);
	RUN_TEST(test_file_size);
	RUN_TEST(test_reposition_file);
	RUN_TEST(test_resize_file);
	if (CELL_BITS >= 64) {
		RUN_TEST(test_reposition_file_high_cell_rejected);
	}
	RUN_TEST(test_read_line);
	RUN_TEST(test_refill);
	RUN_TEST(test_refill_file);
	RUN_TEST(test_file_tables_are_per_vm);
	/* TODO Test save_input_and_path and */
	/* restore_input_and_path */
	RUN_TEST(test_included_absolute_path);
	RUN_TEST(test_included_file_not_found);
	RUN_TEST(test_included_relative_path);
	RUN_TEST(test_included_root_path);
	RUN_TEST(test_included_and_refill);
	RUN_TEST(test_included_cwd_relative_path);
	RUN_TEST(test_included_relative_to_last_on_cwd);
	RUN_TEST(test_included_nested_from_root_path);
	RUN_TEST(test_included_with_set_root_path);
	RUN_TEST(
	    test_open_included_file_root_does_not_update_path);
	RUN_TEST(
	    test_open_included_file_root_keeps_nonempty_previous_path);
	RUN_TEST(test_set_root_path_places_paths);
	RUN_TEST(
	    test_set_root_path_null_uses_executable_dir);
	RUN_TEST(test_include_without_root_path);
	RUN_TEST(test_included_read_only_file);
	RUN_TEST(
	    test_open_included_file_long_name_is_bounded);
	RUN_TEST(test_set_root_path_long_path_is_bounded);
	RUN_TEST(test_set_root_path_at_capacity);
	/* Input/output and parsing */
	RUN_TEST(test_emit);
	RUN_TEST(test_key_pushes_char_onto_stack);
	RUN_TEST(test_key_handles_zero);
	RUN_TEST(test_key_handles_max_uchar);
#ifndef SLOTH_WITHOUT_FACILITY_WORD_SET
	RUN_TEST(test_key_question_);
	RUN_TEST(test_e_key_);
	RUN_TEST(test_e_key_question_);
	RUN_TEST(test_emit_question_);
	RUN_TEST(test_facility_k_constants_are_distinct);
	RUN_TEST(
	    test_facility_e_key_to_f_key_recognises_keys);
	RUN_TEST(
	    test_facility_e_key_to_f_key_preserves_modifiers);
	RUN_TEST(
	    test_facility_e_key_to_f_key_rejects_non_keys);
	RUN_TEST(test_facility_e_key_to_char_);
#endif
	RUN_TEST(test_source_);
	RUN_TEST(test_word_);
	/* Defining words */
	RUN_TEST(test_colon_);
	RUN_TEST(test_colon_no_name_);
	RUN_TEST(test_semicolon_);
	RUN_TEST(test_recurse_);
	RUN_TEST(test_immediate_);
	RUN_TEST(test_postpone_);
	RUN_TEST(test_compile_comma_);
	RUN_TEST(test_create_);
	RUN_TEST(test_do_does_);
	RUN_TEST(test_does_);
	RUN_TEST(test_evaluate_);
	RUN_TEST(test_execute_);
	/* Outer interpreter */
	RUN_TEST(test_interpret_empty);
	RUN_TEST(
	    test_interpret_character_literals_interpret_mode);
	RUN_TEST(
	    test_interpret_character_literals_compile_mode);
	RUN_TEST(
	    test_interpret_number_literals_interpret_mode);
	RUN_TEST(
	    test_interpret_number_literals_compile_mode);
	RUN_TEST(
	    test_interpret_double_literals_interpret_mode);
	RUN_TEST(test_interpret_prefixed_double_literals);
	RUN_TEST(
	    test_interpret_prefixed_double_literals_hex_base);
	RUN_TEST(
	    test_interpret_double_literals_compile_mode);
	RUN_TEST(test_interpret_token_too_long_for_buffer);
	RUN_TEST(test_interpret_);
	RUN_TEST(test_interpret_compile_mode);
	RUN_TEST(
	    test_interpret_immediate_words_compile_mode);
	/* Bootstrap */
	RUN_TEST(test_bootstrap);
	RUN_TEST(test_bootstrap_user_area);
	return UNITY_END();
}
