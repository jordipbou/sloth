#include "sloth_file.h"

#define SLOTH_MAX_OPEN_FILES 8

static struct SlothFile sloth_f_files[SLOTH_MAX_OPEN_FILES];

static struct SlothFile*
sloth_f_get(SlothFid id) {
	if (id <= 0 || id > SLOTH_MAX_OPEN_FILES) return 0;
	if (!sloth_f_files[id - 1].used) return 0;
	return &sloth_f_files[id - 1];
}

static i32
sloth_f_alloc(struct SlothFile** f, SlothFid* id) {
	int i;
	for (i = 0; i < SLOTH_MAX_OPEN_FILES; i++) {
		if (!sloth_f_files[i].used) {
			sloth_f_files[i].used = 1;
			sloth_f_files[i].backend = 0;
			sloth_f_files[i].seekable = 0;
			sloth_f_files[i].mode = 0;
			sloth_f_files[i].host = 0;
			sloth_f_files[i].pos = 0;
			sloth_f_files[i].entry = 0;
			*f = &sloth_f_files[i];
			*id = i + 1;
			return SLOTH_F_OK;
		}
	}
	return SLOTH_F_BUSY;
}

i32
sloth_f_open(const char* name, uCELL len, const char* fam,
             int create, SlothFid* id) {
	struct SlothFile* f;
	i32 r = sloth_f_alloc(&f, id);
	if (r != SLOTH_F_OK) return r;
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
	i32 r = sloth_f_alloc(&f, id);
	if (r != SLOTH_F_OK) return r;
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
sloth_f_stdin(SlothFid* id) {
	struct SlothFile* f;
	i32 r = sloth_f_alloc(&f, id);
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
sloth_f_is_seekable(SlothFid id) {
	struct SlothFile* f = sloth_f_get(id);
	return f != 0 && f->seekable;
}

i32
sloth_f_close(SlothFid id) {
	struct SlothFile* f = sloth_f_get(id);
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
	default: r = SLOTH_F_IO;
	}
	f->used = 0;
	return r;
}

i32
sloth_f_read(SlothFid id, void* buf, uCELL n, uCELL* got) {
	struct SlothFile* f = sloth_f_get(id);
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
	default: return SLOTH_F_IO;
	}
}

i32
sloth_f_write(SlothFid id, const void* buf, uCELL n,
              uCELL* put) {
	struct SlothFile* f = sloth_f_get(id);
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
	default: return SLOTH_F_IO;
	}
}

i32
sloth_f_read_line(SlothFid id, char* buf, uCELL max,
                  uCELL* len) {
	struct SlothFile* f = sloth_f_get(id);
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
	default: return SLOTH_F_IO;
	}
}

i32
sloth_f_seek(SlothFid id, sloth_off_t pos) {
	struct SlothFile* f = sloth_f_get(id);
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
	default: return SLOTH_F_IO;
	}
}

i32
sloth_f_tell(SlothFid id, sloth_off_t* pos) {
	struct SlothFile* f = sloth_f_get(id);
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
	default: return SLOTH_F_IO;
	}
}

i32
sloth_f_size(SlothFid id, sloth_off_t* size) {
	struct SlothFile* f = sloth_f_get(id);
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
	default: return SLOTH_F_IO;
	}
}

i32
sloth_f_flush(SlothFid id) {
	struct SlothFile* f = sloth_f_get(id);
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
	default: return SLOTH_F_IO;
	}
}

i32
sloth_f_resize(SlothFid id, sloth_off_t size) {
	struct SlothFile* f = sloth_f_get(id);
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
	default: return SLOTH_F_IO;
	}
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
sloth_f_rename(const char* from, uCELL fl, const char* to,
               uCELL tl) {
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
