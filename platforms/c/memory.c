#include "memory.h"

/* -- Locals words --------------------------------- */

/* cc65's malloc returns odd addresses; the standard */
/* requires a cell-aligned address, so store the malloc */
/* pointer and the requested size in two cells just */
/* before the aligned address. */
#define SLOTH_ALLOC_HEADER (2 * sCELL)

#ifndef SLOTH_MAX_ALLOCATION
#define SLOTH_MAX_ALLOCATION ((uCELL) - 1)
#endif

static uCELL
sloth_alloc_aligned(uCELL p) {
	return (p + SLOTH_ALLOC_HEADER + (uCELL)sCELL - 1)
	       & ~((uCELL)sCELL - 1);
}

static int
sloth_alloc_fits(uCELL n) {
	return n <= SLOTH_MAX_ALLOCATION
	       && n <= ((uCELL)-1)
	                   - (SLOTH_ALLOC_HEADER
	                      + (uCELL)sCELL - 1);
}

void
sloth_allocate_(X* x) {
	uCELL n, p, a;
	if (!sloth__check_data_stack(x, 1, 1)) return;
	n = (uCELL)sloth_pop(x);
	if (!sloth_alloc_fits(n)) {
		sloth_push(x, 0);
		sloth_push(x, -59);
		return;
	}
	p = (uCELL)malloc(n + SLOTH_ALLOC_HEADER
	                  + (uCELL)sCELL - 1);
	if (!p) {
		sloth_push(x, 0);
		sloth_push(x, -59);
		return;
	}
	a = sloth_alloc_aligned(p);
	((CELL*)(uCELL)a)[-2] = (CELL)p;
	((CELL*)(uCELL)a)[-1] = (CELL)n;
	sloth_push(x, (CELL)a);
	sloth_push(x, 0);
}

void
sloth_free_(X* x) {
	CELL a;
	if (!sloth__check_data_stack(x, 1, 1)) return;
	a = sloth_pop(x);
	free((void*)(uCELL)((CELL*)(uCELL)a)[-2]);
	sloth_push(x, 0);
}

void
sloth_resize_(X* x) {
	uCELL n, p, np, na, old, off;
	CELL a;
	if (!sloth__check_data_stack(x, 2, 1)) return;
	n = (uCELL)sloth_pop(x);
	a = sloth_pop(x);
	p = (uCELL)((CELL*)(uCELL)a)[-2];
	old = (uCELL)((CELL*)(uCELL)a)[-1];
	if (!sloth_alloc_fits(n)) {
		sloth_push(x, a);
		sloth_push(x, -61);
		return;
	}
	np = (uCELL)realloc((void*)p, n + SLOTH_ALLOC_HEADER
	                                  + (uCELL)sCELL
	                                  - 1);
	if (!np) {
		sloth_push(x, a);
		sloth_push(x, -61);
		return;
	}
	na = sloth_alloc_aligned(np);
	off = (uCELL)a - p;
	if (na != np + off) {
		memmove((void*)(uCELL)na, (void*)(uCELL)(np + off),
		        (size_t)(old < n ? old : n));
	}
	((CELL*)(uCELL)na)[-2] = (CELL)np;
	((CELL*)(uCELL)na)[-1] = (CELL)n;
	sloth_push(x, (CELL)na);
	sloth_push(x, 0);
}

/* -- Special memory access words proposal --------- */

#ifndef SLOTH_NO_MEMORY_ACCESS_WORDS

void
sloth_b_fetch_(X* x) {
	CELL a;
	if (!sloth__check_data_stack(x, 1, 1)) return;
	a = sloth_pop(x);
	sloth_push(x, (CELL) * ((BYTE_*)(uCELL)a));
}
void
sloth_b_store_(X* x) {
	CELL a;
	BYTE_ v;
	if (!sloth__check_data_stack(x, 2, 0)) return;
	a = sloth_pop(x);
	v = (BYTE_)sloth_pop(x);
	*((BYTE_*)(uCELL)a) = v;
}

void
sloth_w_fetch_(X* x) {
	CELL a;
	if (!sloth__check_data_stack(x, 1, 1)) return;
	a = sloth_pop(x);
	sloth_push(x, (CELL) * ((i16*)(uCELL)a));
}
void
sloth_w_store_(X* x) {
	CELL a;
	i16 v;
	if (!sloth__check_data_stack(x, 2, 0)) return;
	a = sloth_pop(x);
	v = (i16)sloth_pop(x);
	*((i16*)(uCELL)a) = v;
}

void
sloth_l_fetch_(X* x) {
	CELL a;
	if (!sloth__check_data_stack(x, 1, 1)) return;
	a = sloth_pop(x);
	sloth_push(x, (CELL) * ((i32*)(uCELL)a));
}
void
sloth_l_store_(X* x) {
	CELL a;
	i32 v;
	if (!sloth__check_data_stack(x, 2, 0)) return;
	a = sloth_pop(x);
	v = (i32)sloth_pop(x);
	*((i32*)(uCELL)a) = v;
}

void
sloth_x_fetch_(X* x) {
	CELL a;
	uCELL v;
	if (!sloth__check_data_stack(x, 1, 1)) return;
	a = sloth_pop(x);
	memcpy(&v, (void*)(uCELL)a, sizeof(v));
	sloth_push(x, (CELL)v);
}
void
sloth_x_store_(X* x) {
	CELL a;
	uCELL v;
	if (!sloth__check_data_stack(x, 2, 0)) return;
	a = sloth_pop(x);
	v = (uCELL)sloth_pop(x);
	memcpy((void*)(uCELL)a, &v, sizeof(v));
}

#endif /* SLOTH_NO_MEMORY_ACCESS_WORDS */

/* == Bootstrapping ================================ */

void
sloth_bootstrap_memory_word_set(X* x) {

	/* -- Locals words -------------------------------- */

	sloth_code(x, "ALLOCATE",
	           sloth_primitive(x, &sloth_allocate_));
	sloth_code(x, "FREE",
	           sloth_primitive(x, &sloth_free_));
	sloth_code(x, "RESIZE",
	           sloth_primitive(x, &sloth_resize_));

#ifndef SLOTH_NO_MEMORY_ACCESS_WORDS

	/* -- Special memory proposal words --------------- */

	sloth_code(x, "B@",
	           sloth_primitive(x, &sloth_b_fetch_));
	sloth_code(x, "B!",
	           sloth_primitive(x, &sloth_b_store_));
	sloth_code(x, "W@",
	           sloth_primitive(x, &sloth_w_fetch_));
	sloth_code(x, "W!",
	           sloth_primitive(x, &sloth_w_store_));
	sloth_code(x, "L@",
	           sloth_primitive(x, &sloth_l_fetch_));
	sloth_code(x, "L!",
	           sloth_primitive(x, &sloth_l_store_));
	if (CELL_BITS == 64) {
		sloth_code(x, "X@",
		           sloth_primitive(x, &sloth_x_fetch_));
		sloth_code(x, "X!",
		           sloth_primitive(x, &sloth_x_store_));
	}

#endif /* SLOTH_NO_MEMORY_ACCESS_WORDS */
}
