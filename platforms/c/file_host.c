#include "file.h"
#include "sloth_file.h"

#if defined(WINDOWS)
#include <io.h>
#define F_OK   0
#define access _access
#else
#include <unistd.h>
#endif

/* Host filesystem backend.  This is the code */
/* that used to live in file.c and in the */
/* INCLUDED machinery in sloth.c. */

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
	f->seekable = 1;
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
	char buf[512];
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
	/* Whether the opened file came from the current */
	/* path (strategies 1 or 2). Only then the */
	/* remembered path must be updated. */
	int remember = 0;

	/* Variables for working with path, initialized to */
	/* reuse current path if possible. */
	char* pathstart = (char*)(uCELL)sloth_user_get(
	    x, SLOTH_PATH_START);
	char* pathend = (char*)(uCELL)sloth_user_get(
	    x, SLOTH_PATH_END);

	/* End of the continuous path region. Paths must */
	/* fit between SLOTH_PATHS (or the current path */
	/* position) and this limit. */
	CELL path_start_addr = (CELL)(x->u + SLOTH_PATHS);
	CELL path_end = (CELL)(x->u + SLOTH_INCLUDED_FILES);
	/* The bound only applies when the path is stored */
	/* in the path region. Tests and callers may use */
	/* an external buffer (e.g. on the stack), which */
	/* is left unchecked. */
	int in_region
	    = (CELL)(uCELL)pathend >= path_start_addr
	      && (CELL)(uCELL)pathend < path_end;

	r = SLOTH_F_NOTFOUND;

	/* Try to use it as absolute path filename or */
	/* relative to current directory (as has been */
	/* copied to the end of previous path). */
	if (!in_region
	    || (CELL)(uCELL)pathend + (CELL)len + 1
	           <= path_end) {
		/* Copy pathname/filename to end of current path */
		strncpy(pathend, name, (size_t)len);
		*(pathend + len) = 0;
		r = sloth_f_host_open_path(pathend, "rb", 0, f);
		if (r == SLOTH_F_OK) {
			/* Storing path as absolute or relative to cwd */
			pathstart = pathend;
			pathend = pathend + len;
			remember = 1;
		}
	}

	if (r != SLOTH_F_OK) {
		/* Trying as relative to previous path. */
		r = sloth_f_host_open_path(pathstart, "rb", 0, f);
		if (r == SLOTH_F_OK) {
			pathend = pathend + len;
			remember = 1;
		} else {
			/* Trying as relative to root path. */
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
				/* Opening a file from the root path must */
				/* not change pathstart or pathend as */
				/* everytime a file is opened it can be */
				/* checked against root, no need to remember */
				/* it and it's better to just remember */
				/* previous dirs. */
			}
		}
	}

	if (r == SLOTH_F_OK && remember) {
		/* Remove filename from path... */
		while (pathend > pathstart) {
			if (*pathend == '/' || *pathend == '\\') {
				pathend++;
				break;
			}
			pathend--;
		}
		/* ...and store for nested includes. */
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

i32
sloth_f_host_seek(struct SlothFile* f,
                  sloth_off_t pos) {
	FILE* fp = (FILE*)f->host;
	if (!fp) return SLOTH_F_IO;
	if (pos < 0) return SLOTH_F_BADPOS;
	return SLOTH_FSEEK(fp, pos, SEEK_SET) ? SLOTH_F_IO
	                                      : SLOTH_F_OK;
}

i32
sloth_f_host_tell(struct SlothFile* f,
                  sloth_off_t* pos) {
	FILE* fp = (FILE*)f->host;
	sloth_off_t p;
	if (!fp) return SLOTH_F_IO;
	p = SLOTH_FTELL(fp);
	if (p < 0) return SLOTH_F_IO;
	*pos = p;
	return SLOTH_F_OK;
}

i32
sloth_f_host_size(struct SlothFile* f,
                  sloth_off_t* size) {
	FILE* fp = (FILE*)f->host;
	sloth_off_t pos, end;
	if (!fp) return SLOTH_F_IO;
	pos = SLOTH_FTELL(fp);
	if (pos < 0 || SLOTH_FSEEK(fp, 0, SEEK_END) != 0) {
		return SLOTH_F_IO;
	}
	end = SLOTH_FTELL(fp);
	if (end < 0 || SLOTH_FSEEK(fp, pos, SEEK_SET) != 0) {
		return SLOTH_F_IO;
	}
	*size = end;
	return SLOTH_F_OK;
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
	FILE* fp = (FILE*)f->host;
	if (!fp) return SLOTH_F_IO;
	if (fflush(fp) != 0) return SLOTH_F_IO;
	return SLOTH_FTRUNCATE(fp, size) ? SLOTH_F_IO
	                                 : SLOTH_F_OK;
}

i32
sloth_f_host_remove(const char* name, uCELL len) {
	char buf[512];
	if (len >= (uCELL)sizeof(buf)) return SLOTH_F_IO;
	memcpy(buf, name, (size_t)len);
	buf[len] = 0;
	return remove(buf) ? SLOTH_F_IO : SLOTH_F_OK;
}

i32
sloth_f_host_rename(const char* from, uCELL fl,
                    const char* to, uCELL tl) {
	char buf1[512], buf2[512];
	if (fl >= (uCELL)sizeof(buf1)
	    || tl >= (uCELL)sizeof(buf2)) {
		return SLOTH_F_IO;
	}
	memcpy(buf1, from, (size_t)fl);
	buf1[fl] = 0;
	memcpy(buf2, to, (size_t)tl);
	buf2[tl] = 0;
	return rename(buf1, buf2) ? SLOTH_F_IO : SLOTH_F_OK;
}

i32
sloth_f_host_status(const char* name, uCELL len) {
	char buf[512];
	if (len >= (uCELL)sizeof(buf)) return SLOTH_F_IO;
	memcpy(buf, name, (size_t)len);
	buf[len] = 0;
	return !access(buf, F_OK) ? SLOTH_F_OK
	                          : SLOTH_F_NOTFOUND;
}

i32
sloth_f_host_stdin(struct SlothFile* f) {
	f->host = stdin;
	f->seekable = 0;
	f->mode = SLOTH_F_READ;
	return SLOTH_F_OK;
}
