#include "file.h"
#include "sloth_file.h"

/* Host filesystem backend for cc65/sim65.  sim65 */
/* implements the host open/read/write calls below */
/* stdio, so this is the portable part of */
/* file_host.c with small path buffers and no */
/* POSIX calls. */

#ifndef SLOTH_CC65_PATH_MAX
#define SLOTH_CC65_PATH_MAX 128
#endif

static i32
sloth_f_host_open_path(const char* path,
                       const char* fam, int create,
                       struct SlothFile* f) {
	FILE* fp;
	if (create) {
		fp = fopen(path, "wb");
		if (!fp) return SLOTH_F_IO;
		fclose(fp);
	}
	fp = fopen(path, fam);
	if (!fp) return SLOTH_F_NOTFOUND;
	f->host = fp;
	f->seekable = 0;
	f->mode = 0;
	if (fam[0] == 'r' || strchr(fam, '+')) {
		f->mode |= SLOTH_F_READ;
	}
	if (fam[0] == 'w' || strchr(fam, '+')) {
		f->mode |= SLOTH_F_WRITE;
	}
	return SLOTH_F_OK;
}

i32
sloth_f_host_open(const char* name, uCELL len,
                  const char* fam, int create,
                  struct SlothFile* f) {
	char buf[SLOTH_CC65_PATH_MAX];
	if (len >= (uCELL)sizeof(buf)) return SLOTH_F_IO;
	memcpy(buf, name, (size_t)len);
	buf[len] = 0;
	return sloth_f_host_open_path(buf, fam, create, f);
}

i32
sloth_f_host_open_include(X* x, const char* name,
                          uCELL len,
                          struct SlothFile* f) {
	i32 r;
	CELL root_len;
	int remember = 0;
	char* pathstart = (char*)(uCELL)sloth_user_get(
	    x, SLOTH_PATH_START);
	char* pathend = (char*)(uCELL)sloth_user_get(
	    x, SLOTH_PATH_END);
	CELL path_start_addr = (CELL)(x->u + SLOTH_PATHS);
	CELL path_end = (CELL)(x->u + SLOTH_INCLUDED_FILES);
	int in_region
	    = (CELL)(uCELL)pathend >= path_start_addr
	      && (CELL)(uCELL)pathend < path_end;

	r = SLOTH_F_NOTFOUND;

	if (!in_region
	    || (CELL)(uCELL)pathend + (CELL)len + 1
	           <= path_end) {
		strncpy(pathend, name, (size_t)len);
		*(pathend + len) = 0;
		r = sloth_f_host_open_path(pathend, "rb", 0, f);
		if (r == SLOTH_F_OK) {
			pathstart = pathend;
			pathend = pathend + len;
			remember = 1;
		}
	}

	if (r != SLOTH_F_OK) {
		r = sloth_f_host_open_path(pathstart, "rb", 0, f);
		if (r == SLOTH_F_OK) {
			pathend = pathend + len;
			remember = 1;
		} else {
			root_len
			    = sloth_user_get(x, SLOTH_ROOT_PATH_LENGTH);
			if (!in_region
			    || (CELL)(uCELL)pathend + root_len
			               + (CELL)len + 1
			           <= path_end) {
				strncpy(pathend, (char*)(x->u + SLOTH_PATHS),
				        (size_t)root_len);
				strncpy(pathend + root_len, name, (size_t)len);
				*(pathend + root_len + len) = 0;
				r = sloth_f_host_open_path(pathend, "rb", 0,
				                           f);
			}
		}
	}

	if (r == SLOTH_F_OK && remember) {
		while (pathend > pathstart) {
			if (*pathend == '/' || *pathend == '\\') {
				pathend++;
				break;
			}
			pathend--;
		}
		sloth_user_set(x, SLOTH_PATH_START,
		               (CELL)(uCELL)pathstart);
		sloth_user_set(x, SLOTH_PATH_END,
		               (CELL)(uCELL)pathend);
	}

	return r;
}

i32
sloth_f_host_close(struct SlothFile* f) {
	FILE* fp = (FILE*)f->host;
	f->host = 0;
	if (!fp) return SLOTH_F_IO;
	return fclose(fp) ? SLOTH_F_IO : SLOTH_F_OK;
}

i32
sloth_f_host_read(struct SlothFile* f, void* buf,
                  uCELL n, uCELL* got) {
	FILE* fp = (FILE*)f->host;
	size_t r;
	if (!fp) return SLOTH_F_IO;
	r = fread(buf, 1, (size_t)n, fp);
	*got = (uCELL)r;
	if (r < (size_t)n && ferror(fp)) return SLOTH_F_IO;
	return SLOTH_F_OK;
}

i32
sloth_f_host_write(struct SlothFile* f,
                   const void* buf, uCELL n,
                   uCELL* put) {
	FILE* fp = (FILE*)f->host;
	size_t r;
	if (!fp) return SLOTH_F_IO;
	r = fwrite(buf, 1, (size_t)n, fp);
	*put = (uCELL)r;
	if (r < (size_t)n) return SLOTH_F_IO;
	return SLOTH_F_OK;
}

i32
sloth_f_host_read_line(struct SlothFile* f, char* buf,
                       uCELL max, uCELL* len) {
	FILE* fp = (FILE*)f->host;
	if (!fp) return SLOTH_F_IO;
	if (fgets(buf, (int)max + 1, fp)) {
		*len = (uCELL)strlen(buf);
		return SLOTH_F_OK;
	}
	*len = 0;
	if (feof(fp)) return SLOTH_F_EOF;
	return SLOTH_F_IO;
}

/* sim65 does not provide lseek, so cc65's fseek/ftell */
/* cannot link.  Mark files non-seekable and leave the */
/* position words unsupported; INCLUDED only needs the */
/* saved line buffer, not seeking. */
i32
sloth_f_host_seek(struct SlothFile* f,
                  sloth_off_t pos) {
	(void)f;
	(void)pos;
	return SLOTH_F_UNSUPPORTED;
}

i32
sloth_f_host_tell(struct SlothFile* f,
                  sloth_off_t* pos) {
	(void)f;
	(void)pos;
	return SLOTH_F_UNSUPPORTED;
}

i32
sloth_f_host_size(struct SlothFile* f,
                  sloth_off_t* size) {
	(void)f;
	(void)size;
	return SLOTH_F_UNSUPPORTED;
}

i32
sloth_f_host_flush(struct SlothFile* f) {
	FILE* fp = (FILE*)f->host;
	if (!fp) return SLOTH_F_IO;
	return fflush(fp) ? SLOTH_F_IO : SLOTH_F_OK;
}

i32
sloth_f_host_resize(struct SlothFile* f,
                    sloth_off_t size) {
	(void)f;
	(void)size;
	return SLOTH_F_UNSUPPORTED;
}

i32
sloth_f_host_remove(const char* name, uCELL len) {
	(void)name;
	(void)len;
	return SLOTH_F_UNSUPPORTED;
}

i32
sloth_f_host_rename(const char* from, uCELL fl,
                    const char* to, uCELL tl) {
	(void)from;
	(void)fl;
	(void)to;
	(void)tl;
	return SLOTH_F_UNSUPPORTED;
}

i32
sloth_f_host_status(const char* name, uCELL len) {
	(void)name;
	(void)len;
	return SLOTH_F_UNSUPPORTED;
}

i32
sloth_f_host_stdin(struct SlothFile* f) {
	f->host = stdin;
	f->seekable = 0;
	f->mode = SLOTH_F_READ;
	return SLOTH_F_OK;
}
