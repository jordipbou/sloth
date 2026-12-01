#include "file.h"
#include "sloth_file.h"

/* Host backend stubs for a build that never opens host */
/* files.  The dispatcher still calls these; everything */
/* except stdin answers "not found" or a plain I/O */
/* error.  On a target the input/output hooks replace the */
/* console, so stdin is not used either. */

i32
sloth_f_host_open(const char* name, uCELL len,
                  const char* fam, int create,
                  struct SlothFile* f) {
	(void)name;
	(void)len;
	(void)fam;
	(void)create;
	(void)f;
	return SLOTH_F_NOTFOUND;
}

i32
sloth_f_host_open_include(X* x, const char* name, uCELL len,
                          struct SlothFile* f) {
	(void)x;
	(void)name;
	(void)len;
	(void)f;
	return SLOTH_F_NOTFOUND;
}

i32
sloth_f_host_close(struct SlothFile* f) {
	(void)f;
	return SLOTH_F_IO;
}

i32
sloth_f_host_read(struct SlothFile* f, void* buf, uCELL n,
                  uCELL* got) {
	(void)f;
	(void)buf;
	(void)n;
	*got = 0;
	return SLOTH_F_IO;
}

i32
sloth_f_host_write(struct SlothFile* f, const void* buf,
                   uCELL n, uCELL* put) {
	(void)f;
	(void)buf;
	(void)n;
	*put = 0;
	return SLOTH_F_IO;
}

i32
sloth_f_host_read_line(struct SlothFile* f, char* buf,
                       uCELL max, uCELL* len) {
	(void)f;
	(void)buf;
	(void)max;
	*len = 0;
	return SLOTH_F_IO;
}

i32
sloth_f_host_seek(struct SlothFile* f, sloth_off_t pos) {
	(void)f;
	(void)pos;
	return SLOTH_F_IO;
}

i32
sloth_f_host_tell(struct SlothFile* f, sloth_off_t* pos) {
	(void)f;
	(void)pos;
	return SLOTH_F_IO;
}

i32
sloth_f_host_size(struct SlothFile* f, sloth_off_t* size) {
	(void)f;
	(void)size;
	return SLOTH_F_IO;
}

i32
sloth_f_host_flush(struct SlothFile* f) {
	(void)f;
	return SLOTH_F_IO;
}

i32
sloth_f_host_resize(struct SlothFile* f, sloth_off_t size) {
	(void)f;
	(void)size;
	return SLOTH_F_IO;
}

i32
sloth_f_host_remove(const char* name, uCELL len) {
	(void)name;
	(void)len;
	return SLOTH_F_NOTFOUND;
}

i32
sloth_f_host_rename(const char* from, uCELL fl,
                    const char* to, uCELL tl) {
	(void)from;
	(void)fl;
	(void)to;
	(void)tl;
	return SLOTH_F_NOTFOUND;
}

i32
sloth_f_host_status(const char* name, uCELL len) {
	(void)name;
	(void)len;
	return SLOTH_F_NOTFOUND;
}

i32
sloth_f_host_stdin(struct SlothFile* f) {
	(void)f;
	return SLOTH_F_UNSUPPORTED;
}
