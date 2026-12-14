#include "sloth.h"
#include "file.h"

#include <stdio.h>
#include <stdlib.h>

#ifndef SLOTH_PSIZE
#define SLOTH_PSIZE 256
#endif

#ifndef SLOTH_DICTIONARY_SIZE
#define SLOTH_DICTIONARY_SIZE 262144
#endif

#ifndef SLOTH_USER_AREA_SIZE
#define SLOTH_USER_AREA_SIZE 1024
#endif

static i32
arm_input(X* x, int op) {
	(void)x;
	switch (op) {
	case SLOTH_IO_KEY_READ:
		return SLOTH_RETURN_KEY;
	case SLOTH_IO_KEY_AVAILABLE:
		return 0;
	case SLOTH_IO_EKEY_READ:
		return 0;
	case SLOTH_IO_EKEY_AVAILABLE:
		return 0;
	default:
		return 0;
	}
}

static i32
arm_output(X* x, int op, u8 c) {
	(void)x;
	switch (op) {
	case SLOTH_IO_EMIT_WRITE:
		putchar((int)c);
		return 1;
	case SLOTH_IO_EMIT_AVAILABLE:
		return 1;
	default:
		return 0;
	}
}

int
main(void) {
	X* x;
	CELL e;

	x = sloth_create(SLOTH_PSIZE, SLOTH_DICTIONARY_SIZE,
	                 SLOTH_USER_AREA_SIZE);
	if (!x) {
		printf("SLOTH-ARM-NO-VM\n");
		exit(1);
	}

	sloth_bootstrap(x);
	sloth_bootstrap_file_word_set(x);
	sloth_set_input(x, arm_input);
	sloth_set_output(x, arm_output);
	sloth_set_root_path(x, "/");

	e = sloth_include(x, "ans.4th");
	if (e) {
		printf("SLOTH-ARM-ANS-FAILED %ld\n", (long)e);
		sloth_free(x);
		exit(1);
	}

	sloth_evaluate(x, ": ARM-TEST 2 3 + . ; ARM-TEST CR");

	printf("SLOTH-ARM-OK\n");
	sloth_free(x);
	exit(0);
}
