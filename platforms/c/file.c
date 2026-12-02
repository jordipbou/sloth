#include "file.h"
#include "sloth_file.h"

#define SLOTH_CODE(w, f)                              \
	sloth_code(x, w, sloth_primitive(x, &sloth_##f##_));

#ifndef SLOTH_NO_FILE_WORDS

/* -- File access methods -------------------------- */

const char SLOTH_READ_ONLY[] = "r";
const char SLOTH_READ_ONLY_BIN[] = "rb";
const char SLOTH_READ_WRITE[] = "r+";
const char SLOTH_READ_WRITE_BIN[] = "rb+";
const char SLOTH_WRITE_ONLY[] = "w";
const char SLOTH_WRITE_ONLY_BIN[] = "wb";

void
sloth_bin_(X* x) {
	char* fam;
	if (!sloth__check_data_stack(x, 1, 1)) return;
	fam = (char*)(uCELL)sloth_pop(x);
	if (fam == SLOTH_READ_ONLY) {
		sloth_push(x, (CELL)(uCELL)SLOTH_READ_ONLY_BIN);
	} else if (fam == SLOTH_READ_WRITE) {
		sloth_push(x, (CELL)(uCELL)SLOTH_READ_WRITE_BIN);
	} else if (fam == SLOTH_WRITE_ONLY) {
		sloth_push(x, (CELL)(uCELL)SLOTH_WRITE_ONLY_BIN);
	} else {
		sloth_throw(x, -12);
	}
}

void
sloth_r_slash_o_(X* x) {
	if (!sloth__check_data_stack(x, 0, 1)) return;
	sloth_push(x, (CELL)(uCELL)SLOTH_READ_ONLY);
}

void
sloth_r_slash_w_(X* x) {
	if (!sloth__check_data_stack(x, 0, 1)) return;
	sloth_push(x, (CELL)(uCELL)SLOTH_READ_WRITE);
}

void
sloth_w_slash_o_(X* x) {
	if (!sloth__check_data_stack(x, 0, 1)) return;
	sloth_push(x, (CELL)(uCELL)SLOTH_WRITE_ONLY);
}

/* -- File operations ------------------------------ */

void
sloth_create_file_(X* x) {
	char* fam;
	uCELL len;
	char* caddr;
	SlothFid id;
	i32 r;
	if (!sloth__check_data_stack(x, 3, 2)) return;
	fam = (char*)(uCELL)sloth_pop(x);
	len = (uCELL)sloth_pop(x);
	caddr = (char*)(uCELL)sloth_pop(x);
	r = sloth_f_open(x, caddr, len, fam, 1, &id);
	if (r == SLOTH_F_OK) {
		sloth_push(x, (CELL)id);
		sloth_push(x, 0);
	} else {
		sloth_push(x, 0);
		sloth_push(x, -63);
	}
}

void
sloth_open_file_(X* x) {
	char* fam;
	uCELL len;
	char* caddr;
	SlothFid id;
	i32 r;
	if (!sloth__check_data_stack(x, 3, 2)) return;
	fam = (char*)(uCELL)sloth_pop(x);
	len = (uCELL)sloth_pop(x);
	caddr = (char*)(uCELL)sloth_pop(x);
	r = sloth_f_open(x, caddr, len, fam, 0, &id);
	if (r == SLOTH_F_OK) {
		sloth_push(x, (CELL)id);
		sloth_push(x, 0);
	} else {
		sloth_push(x, 0);
		sloth_push(x, r == SLOTH_F_NOTFOUND ? -38 : -69);
	}
}

void
sloth_close_file_(X* x) {
	i32 r;
	if (!sloth__check_data_stack(x, 1, 1)) return;
	r = sloth_f_close(x, (SlothFid)sloth_pop(x));
	sloth_push(x, r == SLOTH_F_OK ? 0 : -62);
}

void
sloth_file_size_(X* x) {
	SlothFid id;
	sloth_off_t size;
	i32 r;
	if (!sloth__check_data_stack(x, 1, 3)) return;
	id = (SlothFid)sloth_pop(x);
	r = sloth_f_size(x, id, &size);
	if (r == SLOTH_F_OK) {
		sloth__push_off(x, size, 0);
	} else {
		sloth__push_off(x, 0, -66);
	}
}

void
sloth_reposition_file_(X* x) {
	SlothFid id;
	uCELL udh, udl;
	sloth_off_t offset;
	i32 r;
	if (!sloth__check_data_stack(x, 3, 1)) return;
	id = (SlothFid)sloth_pop(x);
	udh = (uCELL)sloth_pop(x);
	udl = (uCELL)sloth_pop(x);
	if (sloth__ud_to_off(udh, udl, &offset) != 0) {
		sloth_push(x, -36);
		return;
	}
	r = sloth_f_seek(x, id, offset);
	if (r == SLOTH_F_OK) {
		sloth_push(x, 0);
	} else if (r == SLOTH_F_BADPOS) {
		sloth_push(x, -36);
	} else {
		sloth_push(x, -73);
	}
}

void
sloth_flush_file_(X* x) {
	i32 r;
	if (!sloth__check_data_stack(x, 1, 1)) return;
	r = sloth_f_flush(x, (SlothFid)sloth_pop(x));
	sloth_push(x, r == SLOTH_F_OK ? 0 : -68);
}

void
sloth_resize_file_(X* x) {
	SlothFid id;
	uCELL udh, udl;
	sloth_off_t size;
	i32 r;
	if (!sloth__check_data_stack(x, 3, 1)) return;
	id = (SlothFid)sloth_pop(x);
	udh = (uCELL)sloth_pop(x);
	udl = (uCELL)sloth_pop(x);
	if (sloth__ud_to_off(udh, udl, &size) != 0) {
		sloth_push(x, -74);
		return;
	}
	r = sloth_f_resize(x, id, size);
	sloth_push(x, r == SLOTH_F_OK ? 0 : -74);
}

void
sloth_delete_file_(X* x) {
	uCELL len;
	char* caddr;
	i32 r;
	if (!sloth__check_data_stack(x, 2, 1)) return;
	len = (uCELL)sloth_pop(x);
	caddr = (char*)(uCELL)sloth_pop(x);
	r = sloth_f_remove(caddr, len);
	sloth_push(x, r == SLOTH_F_OK ? 0 : -64);
}

void
sloth_rename_file_(X* x) {
	uCELL u1, u2;
	char *caddr1, *caddr2;
	i32 r;
	if (!sloth__check_data_stack(x, 4, 1)) return;
	u2 = (uCELL)sloth_pop(x);
	caddr2 = (char*)(uCELL)sloth_pop(x);
	u1 = (uCELL)sloth_pop(x);
	caddr1 = (char*)(uCELL)sloth_pop(x);
	r = sloth_f_rename(caddr1, u1, caddr2, u2);
	sloth_push(x, r == SLOTH_F_OK ? 0 : -72);
}

void
sloth_file_status_(X* x) {
	uCELL len;
	char* caddr;
	i32 r;
	if (!sloth__check_data_stack(x, 2, 2)) return;
	len = (uCELL)sloth_pop(x);
	caddr = (char*)(uCELL)sloth_pop(x);
	r = sloth_f_status(caddr, len);
	/* A value with implementation-defined information */
	/* about the file has to be returned. As I don't */
	/* have any clue about what time of information is */
	/* expected I just return 0. */
	sloth_push(x, 0);
	if (r == SLOTH_F_OK) {
		sloth_push(x, 0);
	} else if (r == SLOTH_F_NOTFOUND) {
		sloth_push(x, -38);
	} else {
		sloth_push(x, -67);
	}
}

/* -- Read operations ------------------------------ */

void
sloth_read_file_(X* x) {
	SlothFid id;
	uCELL u1, got;
	char* caddr;
	i32 r;
	if (!sloth__check_data_stack(x, 3, 2)) return;
	id = (SlothFid)sloth_pop(x);
	u1 = (uCELL)sloth_pop(x);
	caddr = (char*)(uCELL)sloth_pop(x);
	got = 0;
	r = sloth_f_read(x, id, caddr, u1, &got);
	sloth_push(x, (CELL)got);
	sloth_push(x, r == SLOTH_F_OK ? 0 : -70);
}

/* -- Write operations ----------------------------- */

void
sloth_write_line_(X* x) {
	SlothFid id;
	uCELL len, put;
	char* caddr;
	i32 r;
	if (!sloth__check_data_stack(x, 3, 1)) return;
	id = (SlothFid)sloth_pop(x);
	len = (uCELL)sloth_pop(x);
	caddr = (char*)(uCELL)sloth_pop(x);
	put = 0;
	r = sloth_f_write(x, id, caddr, len, &put);
	if (r == SLOTH_F_OK) {
		r = sloth_f_write(x, id, "\n", 1, &put);
	}
	sloth_push(x, r == SLOTH_F_OK ? 0 : -76);
}

void
sloth_write_file_(X* x) {
	SlothFid id;
	uCELL len, put;
	char* caddr;
	i32 r;
	if (!sloth__check_data_stack(x, 3, 1)) return;
	id = (SlothFid)sloth_pop(x);
	len = (uCELL)sloth_pop(x);
	caddr = (char*)(uCELL)sloth_pop(x);
	put = 0;
	r = sloth_f_write(x, id, caddr, len, &put);
	sloth_push(x, r == SLOTH_F_OK ? 0 : -75);
}

#endif /* SLOTH_NO_FILE_WORDS */

/* -- Loading scripts ------------------------------ */

int
sloth__is_file_included(X* x, char* a1, uCELL u1) {
	/* TODO iterate from last included file to first */
	CELL name = sloth_user_get(x, SLOTH_INCLUDED_FILES);
	while (name != 0) {
		CELL u2 = sloth_fetch(x, name + sCELL);
		CELL a2 = name + 2 * sCELL;
		if (sloth__compare(x, (CELL)(uCELL)a1, u1, a2,
		                   u2)) {
			return 1;
		}
		name = sloth_fetch(x, name);
	}
	return 0;
}

void
sloth_required_(X* x) {
	uCELL u;
	char* caddr;
	if (!sloth__check_data_stack(x, 2, 0)) return;
	u = (uCELL)sloth_pop(x);
	caddr = (char*)(uCELL)sloth_pop(x);
	if (!sloth__is_file_included(x, caddr, u)) {
		sloth_push(x, (CELL)(uCELL)caddr);
		sloth_push(x, u);
		sloth_included_(x);
	}
}

void
sloth_require_(X* x) {
	CELL addr;
	sloth_push(x, 32);
	sloth_word_(x);
	addr = sloth_pop(x);
	sloth_push(x, addr + suCHAR);
	sloth_push(x, sloth_c_fetch(x, addr));
	sloth_required_(x);
}

/* == Bootstrapping ================================ */

void
sloth_bootstrap_file_word_set(X* x) {

#ifndef SLOTH_NO_FILE_WORDS

	/* -- File access methods ------------------------- */

	SLOTH_CODE("BIN", bin);
	SLOTH_CODE("R/O", r_slash_o);
	SLOTH_CODE("R/W", r_slash_w);
	SLOTH_CODE("W/O", w_slash_o);

	/* -- File operations ----------------------------- */

	SLOTH_CODE("CREATE-FILE", create_file);
	SLOTH_CODE("OPEN-FILE", open_file);
	SLOTH_CODE("CLOSE-FILE", close_file);
	SLOTH_CODE("FILE-SIZE", file_size);
	SLOTH_CODE("REPOSITION-FILE", reposition_file);
	SLOTH_CODE("FLUSH-FILE", flush_file);
	SLOTH_CODE("RESIZE-FILE", resize_file);
	SLOTH_CODE("DELETE-FILE", delete_file);
	SLOTH_CODE("RENAME-FILE", rename_file);
	SLOTH_CODE("FILE-STATUS", file_status);

	/* -- Read operations ----------------------------- */

	SLOTH_CODE("READ-FILE", read_file);

	/* -- Write operations ---------------------------- */

	SLOTH_CODE("WRITE-LINE", write_line);
	SLOTH_CODE("WRITE-FILE", write_file);

#endif /* SLOTH_NO_FILE_WORDS */

	/* -- Loading scripts ----------------------------- */

	SLOTH_CODE("REQUIRED", required);
	SLOTH_CODE("REQUIRE", require);
}
