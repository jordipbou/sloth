#include "sloth.h"
#include "file.h"
#include "memory.h"

#ifndef SLOTH_PSIZE
#define SLOTH_PSIZE 256
#endif

#ifndef SLOTH_DICTIONARY_SIZE
#define SLOTH_DICTIONARY_SIZE 32768
#endif

#ifndef SLOTH_USER_AREA_SIZE
#define SLOTH_USER_AREA_SIZE 1024
#endif

#ifndef SLOTH_SMALL_DICTIONARY_SIZE
#define SLOTH_SMALL_DICTIONARY_SIZE 24576
#endif

#ifndef SLOTH_CC65_ROOT
#define SLOTH_CC65_ROOT "."
#endif

#ifndef SLOTH_ANS
#define SLOTH_ANS "ans.4th"
#endif

int
main(int argc, char** argv) {
	X* x;
	CELL e;
	uCELL here, used;

	if (argc > 1 && strcmp(argv[1], "-m") == 0) {
		x = sloth_create(SLOTH_PSIZE,
		                 SLOTH_SMALL_DICTIONARY_SIZE,
		                 SLOTH_USER_AREA_SIZE);
	} else {
		x = sloth_create(SLOTH_PSIZE,
		                 SLOTH_DICTIONARY_SIZE,
		                 SLOTH_USER_AREA_SIZE);
	}
	sloth_bootstrap(x);
	sloth_bootstrap_file_word_set(x);
	sloth_bootstrap_memory_word_set(x);
	sloth_set_root_path(x, SLOTH_CC65_ROOT);

	e = sloth_include(x, SLOTH_ANS);
	if (e) {
		printf("ans.4th: %ld\n", (long)e);
		sloth_free(x);
		return 1;
	}

	if (argc > 1
	    && (strcmp(argv[1], "-s") == 0
	        || strcmp(argv[1], "-m") == 0)) {
		sloth_interpret_stdin(x);
	} else if (argc > 1) {
		if (sloth_include_path(x, argv[1])) {
			printf("%s: open failed\n", argv[1]);
			sloth_free(x);
			return 1;
		}
	}

	here = (uCELL)sloth_get(x, SLOTH_HERE);
	used = here - x->d;
	printf("sizeof(X)=%u cell_bits=%u cell_size=%u "
	       "dict=%u used=%u free=%u\n",
	       (unsigned)sizeof(X), (unsigned)CELL_BITS,
	       (unsigned)sizeof(CELL), (unsigned)x->dz,
	       (unsigned)used, (unsigned)(x->dz - used));
	sloth_free(x);
	return 0;
}
