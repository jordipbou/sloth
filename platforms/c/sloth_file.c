#include "sloth_file.h"

#define SLOTH_MAX_OPEN_FILES 8

/* The table is per VM (x->files) and is allocated on */
/* the first use, so a VM that never opens a file pays */
/* only the pointer in X. */
static struct SlothFile*
sloth_f_get(X* x, SlothFid id) {
	if (!x->files) return 0;
	if (id <= 0 || id > SLOTH_MAX_OPEN_FILES) return 0;
	if (!x->files[id - 1].used) return 0;
	return &x->files[id - 1];
}

static i32
sloth_f_alloc(X* x, struct SlothFile** f,
              SlothFid* id) {
	int i;
	if (!x->files) {
		x->files = (struct SlothFile*)calloc(
		    SLOTH_MAX_OPEN_FILES,
		    sizeof(struct SlothFile));
		if (!x->files) return SLOTH_F_IO;
	}
	for (i = 0; i < SLOTH_MAX_OPEN_FILES; i++) {
		if (!x->files[i].used) {
			x->files[i].used = 1;
			x->files[i].backend = 0;
			x->files[i].seekable = 0;
			x->files[i].mode = 0;
			x->files[i].host = 0;
			x->files[i].pos = 0;
			x->files[i].entry = 0;
			*f = &x->files[i];
			*id = i + 1;
			return SLOTH_F_OK;
		}
	}
	return SLOTH_F_BUSY;
}

#ifndef SLOTH_NO_USER_FILE_BACKEND
void
sloth_f_set_backend(X* x,
                    const SlothFileBackend* backend) {
	x->file_backend = backend;
}
#endif

i32
sloth_f_open(X* x, const char* name, uCELL len,
             const char* fam, int create,
             SlothFid* id) {
	struct SlothFile* f;
	i32 r = sloth_f_alloc(x, &f, id);
	if (r != SLOTH_F_OK) return r;
#ifndef SLOTH_NO_USER_FILE_BACKEND
	if (x->file_backend && x->file_backend->open) {
		r = x->file_backend->open(x->file_backend->ctx,
		                          name, len, fam, create,
		                          f);
		if (r == SLOTH_F_OK) {
			f->backend = SLOTH_F_BACKEND_USER;
			return SLOTH_F_OK;
		}
		if (r != SLOTH_F_NOTFOUND) {
			f->used = 0;
			return r;
		}
	}
#endif
#ifdef SLOTH_ROM_IMAGE
	r = sloth_f_rom_open(name, len, fam, create, f);
	if (r == SLOTH_F_OK) {
		f->backend = SLOTH_F_BACKEND_ROM;
		return SLOTH_F_OK;
	}
	if (r != SLOTH_F_NOTFOUND) {
		f->used = 0;
		return r;
	}
#endif
	r = sloth_f_host_open(name, len, fam, create, f);
	if (r != SLOTH_F_OK) {
		f->used = 0;
		return r;
	}
	f->backend = SLOTH_F_BACKEND_HOST;
	return SLOTH_F_OK;
}

i32
sloth_f_include(X* x, const char* name, uCELL len,
                SlothFid* id) {
	struct SlothFile* f;
	i32 r = sloth_f_alloc(x, &f, id);
	if (r != SLOTH_F_OK) return r;
#ifndef SLOTH_NO_USER_FILE_BACKEND
	if (x->file_backend
	    && x->file_backend->open_include) {
		r = x->file_backend->open_include(
		    x->file_backend->ctx, name, len, f);
		if (r == SLOTH_F_OK) {
			f->backend = SLOTH_F_BACKEND_USER;
			return SLOTH_F_OK;
		}
		if (r != SLOTH_F_NOTFOUND) {
			f->used = 0;
			return r;
		}
	}
#endif
#ifdef SLOTH_ROM_IMAGE
	r = sloth_f_rom_open(name, len, "rb", 0, f);
	if (r == SLOTH_F_OK) {
		f->backend = SLOTH_F_BACKEND_ROM;
		return SLOTH_F_OK;
	}
	if (r != SLOTH_F_NOTFOUND) {
		f->used = 0;
		return r;
	}
#endif
	r = sloth_f_host_open_include(x, name, len, f);
	if (r != SLOTH_F_OK) {
		f->used = 0;
		return r;
	}
	f->backend = SLOTH_F_BACKEND_HOST;
	return SLOTH_F_OK;
}

i32
sloth_f_stdin(X* x, SlothFid* id) {
	struct SlothFile* f;
	i32 r = sloth_f_alloc(x, &f, id);
	if (r != SLOTH_F_OK) return r;
	r = sloth_f_host_stdin(f);
	if (r != SLOTH_F_OK) {
		f->used = 0;
		return r;
	}
	f->backend = SLOTH_F_BACKEND_HOST;
	return SLOTH_F_OK;
}

int
sloth_f_is_seekable(X* x, SlothFid id) {
	struct SlothFile* f = sloth_f_get(x, id);
	return f != 0 && f->seekable;
}

i32
sloth_f_close(X* x, SlothFid id) {
	struct SlothFile* f = sloth_f_get(x, id);
	i32 r;
	if (!f) return SLOTH_F_IO;
	switch (f->backend) {
	case SLOTH_F_BACKEND_HOST:
		r = sloth_f_host_close(f);
		break;
	case SLOTH_F_BACKEND_ROM:
#ifdef SLOTH_ROM_IMAGE
		r = SLOTH_F_OK;
#else
		r = SLOTH_F_IO;
#endif
		break;
#ifndef SLOTH_NO_USER_FILE_BACKEND
	case SLOTH_F_BACKEND_USER:
		r = (x->file_backend && x->file_backend->close)
		        ? x->file_backend->close(
		              x->file_backend->ctx, f)
		        : SLOTH_F_IO;
		break;
#endif
	default: r = SLOTH_F_IO;
	}
	f->used = 0;
	return r;
}

i32
sloth_f_read(X* x, SlothFid id, void* buf, uCELL n,
             uCELL* got) {
	struct SlothFile* f = sloth_f_get(x, id);
	if (!f) return SLOTH_F_IO;
	switch (f->backend) {
	case SLOTH_F_BACKEND_HOST:
		return sloth_f_host_read(f, buf, n, got);
	case SLOTH_F_BACKEND_ROM:
#ifdef SLOTH_ROM_IMAGE
		return sloth_f_rom_read(f, buf, n, got);
#else
		return SLOTH_F_IO;
#endif
#ifndef SLOTH_NO_USER_FILE_BACKEND
	case SLOTH_F_BACKEND_USER:
		return (x->file_backend && x->file_backend->read)
		           ? x->file_backend->read(
		                 x->file_backend->ctx, f, buf, n,
		                 got)
		           : SLOTH_F_IO;
#endif
	default: return SLOTH_F_IO;
	}
}

i32
sloth_f_write(X* x, SlothFid id, const void* buf,
              uCELL n, uCELL* put) {
	struct SlothFile* f = sloth_f_get(x, id);
	if (!f) return SLOTH_F_IO;
	switch (f->backend) {
	case SLOTH_F_BACKEND_HOST:
		return sloth_f_host_write(f, buf, n, put);
	case SLOTH_F_BACKEND_ROM:
#ifdef SLOTH_ROM_IMAGE
		return sloth_f_rom_write(f, buf, n, put);
#else
		return SLOTH_F_IO;
#endif
#ifndef SLOTH_NO_USER_FILE_BACKEND
	case SLOTH_F_BACKEND_USER:
		return (x->file_backend && x->file_backend->write)
		           ? x->file_backend->write(
		                 x->file_backend->ctx, f, buf, n,
		                 put)
		           : SLOTH_F_IO;
#endif
	default: return SLOTH_F_IO;
	}
}

i32
sloth_f_read_line(X* x, SlothFid id, char* buf,
                  uCELL max, uCELL* len) {
	struct SlothFile* f = sloth_f_get(x, id);
	if (!f) return SLOTH_F_IO;
	switch (f->backend) {
	case SLOTH_F_BACKEND_HOST:
		return sloth_f_host_read_line(f, buf, max, len);
	case SLOTH_F_BACKEND_ROM:
#ifdef SLOTH_ROM_IMAGE
		return sloth_f_rom_read_line(f, buf, max, len);
#else
		return SLOTH_F_IO;
#endif
#ifndef SLOTH_NO_USER_FILE_BACKEND
	case SLOTH_F_BACKEND_USER:
		return (x->file_backend
		        && x->file_backend->read_line)
		           ? x->file_backend->read_line(
		                 x->file_backend->ctx, f, buf, max,
		                 len)
		           : SLOTH_F_IO;
#endif
	default: return SLOTH_F_IO;
	}
}

i32
sloth_f_seek(X* x, SlothFid id, sloth_off_t pos) {
	struct SlothFile* f = sloth_f_get(x, id);
	if (!f) return SLOTH_F_IO;
	switch (f->backend) {
	case SLOTH_F_BACKEND_HOST:
		return sloth_f_host_seek(f, pos);
	case SLOTH_F_BACKEND_ROM:
#ifdef SLOTH_ROM_IMAGE
		return sloth_f_rom_seek(f, pos);
#else
		return SLOTH_F_IO;
#endif
#ifndef SLOTH_NO_USER_FILE_BACKEND
	case SLOTH_F_BACKEND_USER:
		return (x->file_backend && x->file_backend->seek)
		           ? x->file_backend->seek(
		                 x->file_backend->ctx, f, pos)
		           : SLOTH_F_IO;
#endif
	default: return SLOTH_F_IO;
	}
}

i32
sloth_f_tell(X* x, SlothFid id, sloth_off_t* pos) {
	struct SlothFile* f = sloth_f_get(x, id);
	if (!f) return SLOTH_F_IO;
	switch (f->backend) {
	case SLOTH_F_BACKEND_HOST:
		return sloth_f_host_tell(f, pos);
	case SLOTH_F_BACKEND_ROM:
#ifdef SLOTH_ROM_IMAGE
		return sloth_f_rom_tell(f, pos);
#else
		return SLOTH_F_IO;
#endif
#ifndef SLOTH_NO_USER_FILE_BACKEND
	case SLOTH_F_BACKEND_USER:
		return (x->file_backend && x->file_backend->tell)
		           ? x->file_backend->tell(
		                 x->file_backend->ctx, f, pos)
		           : SLOTH_F_IO;
#endif
	default: return SLOTH_F_IO;
	}
}

i32
sloth_f_size(X* x, SlothFid id, sloth_off_t* size) {
	struct SlothFile* f = sloth_f_get(x, id);
	if (!f) return SLOTH_F_IO;
	switch (f->backend) {
	case SLOTH_F_BACKEND_HOST:
		return sloth_f_host_size(f, size);
	case SLOTH_F_BACKEND_ROM:
#ifdef SLOTH_ROM_IMAGE
		return sloth_f_rom_size(f, size);
#else
		return SLOTH_F_IO;
#endif
#ifndef SLOTH_NO_USER_FILE_BACKEND
	case SLOTH_F_BACKEND_USER:
		return (x->file_backend && x->file_backend->size)
		           ? x->file_backend->size(
		                 x->file_backend->ctx, f, size)
		           : SLOTH_F_IO;
#endif
	default: return SLOTH_F_IO;
	}
}

i32
sloth_f_flush(X* x, SlothFid id) {
	struct SlothFile* f = sloth_f_get(x, id);
	if (!f) return SLOTH_F_IO;
	switch (f->backend) {
	case SLOTH_F_BACKEND_HOST:
		return sloth_f_host_flush(f);
	case SLOTH_F_BACKEND_ROM:
#ifdef SLOTH_ROM_IMAGE
		return sloth_f_rom_flush(f);
#else
		return SLOTH_F_IO;
#endif
#ifndef SLOTH_NO_USER_FILE_BACKEND
	case SLOTH_F_BACKEND_USER:
		return (x->file_backend && x->file_backend->flush)
		           ? x->file_backend->flush(
		                 x->file_backend->ctx, f)
		           : SLOTH_F_IO;
#endif
	default: return SLOTH_F_IO;
	}
}

i32
sloth_f_resize(X* x, SlothFid id, sloth_off_t size) {
	struct SlothFile* f = sloth_f_get(x, id);
	if (!f) return SLOTH_F_IO;
	switch (f->backend) {
	case SLOTH_F_BACKEND_HOST:
		return sloth_f_host_resize(f, size);
	case SLOTH_F_BACKEND_ROM:
#ifdef SLOTH_ROM_IMAGE
		return sloth_f_rom_resize(f, size);
#else
		return SLOTH_F_IO;
#endif
#ifndef SLOTH_NO_USER_FILE_BACKEND
	case SLOTH_F_BACKEND_USER:
		return (x->file_backend && x->file_backend->resize)
		           ? x->file_backend->resize(
		                 x->file_backend->ctx, f, size)
		           : SLOTH_F_IO;
#endif
	default: return SLOTH_F_IO;
	}
}

void
sloth_f_free_all(X* x) {
	int i;
	if (!x->files) return;
	for (i = 0; i < SLOTH_MAX_OPEN_FILES; i++) {
		if (x->files[i].used) sloth_f_close(x, i + 1);
	}
	free(x->files);
	x->files = 0;
}

i32
sloth_f_remove(const char* name, uCELL len) {
#ifdef SLOTH_ROM_IMAGE
	{
		i32 r = sloth_f_rom_remove(name, len);
		if (r != SLOTH_F_NOTFOUND) return r;
	}
#endif
	return sloth_f_host_remove(name, len);
}

i32
sloth_f_rename(const char* from, uCELL fl,
               const char* to, uCELL tl) {
#ifdef SLOTH_ROM_IMAGE
	{
		i32 r = sloth_f_rom_rename(from, fl, to, tl);
		if (r != SLOTH_F_NOTFOUND) return r;
	}
#endif
	return sloth_f_host_rename(from, fl, to, tl);
}

i32
sloth_f_status(const char* name, uCELL len) {
#ifdef SLOTH_ROM_IMAGE
	{
		i32 r = sloth_f_rom_status(name, len);
		if (r != SLOTH_F_NOTFOUND) return r;
	}
#endif
	return sloth_f_host_status(name, len);
}
