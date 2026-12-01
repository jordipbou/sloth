#include "sloth_file.h"

#ifdef SLOTH_ROM_IMAGE

/* Embedded image backend.  The table and the */
/* bytes are generated at build time by */
/* gen_rom.cmake; see SLOTH_ROM_FILES. */

static const struct SlothRomEntry*
sloth_f_rom_find(const char* name, uCELL len) {
	uCELL i;
	for (i = 0; i < sloth_rom_count; i++) {
		const char* n = sloth_rom_table[i].name;
		if (strlen(n) == (size_t)len
		    && memcmp(n, name, (size_t)len) == 0) {
			return &sloth_rom_table[i];
		}
	}
	return 0;
}

static int
sloth_f_rom_writable(const char* fam) {
	return fam[0] == 'w' || strchr(fam, '+') != 0;
}

i32
sloth_f_rom_open(const char* name, uCELL len,
                 const char* fam, int create,
                 struct SlothFile* f) {
	const struct SlothRomEntry* e
	    = sloth_f_rom_find(name, len);
	if (!e) return SLOTH_F_NOTFOUND;
	if (create || sloth_f_rom_writable(fam)) {
		return SLOTH_F_READONLY;
	}
	f->entry = (uCELL)(e - sloth_rom_table);
	f->pos = 0;
	f->seekable = 1;
	f->mode = SLOTH_F_READ;
	return SLOTH_F_OK;
}

i32
sloth_f_rom_read(struct SlothFile* f, void* buf, uCELL n,
                 uCELL* got) {
	const struct SlothRomEntry* e
	    = &sloth_rom_table[f->entry];
	uCELL avail, k;
	if (f->pos > e->size) return SLOTH_F_IO;
	avail = e->size - f->pos;
	k = n < avail ? n : avail;
	memcpy(buf, sloth_rom_data + e->off + f->pos,
	       (size_t)k);
	f->pos += k;
	*got = k;
	return SLOTH_F_OK;
}

i32
sloth_f_rom_write(struct SlothFile* f, const void* buf,
                  uCELL n, uCELL* put) {
	(void)f;
	(void)buf;
	(void)n;
	*put = 0;
	return SLOTH_F_READONLY;
}

i32
sloth_f_rom_read_line(struct SlothFile* f, char* buf,
                      uCELL max, uCELL* len) {
	const struct SlothRomEntry* e
	    = &sloth_rom_table[f->entry];
	uCELL avail, i;
	if (f->pos >= e->size) {
		*len = 0;
		return SLOTH_F_EOF;
	}
	avail = e->size - f->pos;
	if (max > avail) max = avail;
	for (i = 0; i < max; i++) {
		buf[i] = (char)sloth_rom_data[e->off + f->pos
		                              + i];
		if (buf[i] == '\n') {
			i++;
			break;
		}
	}
	f->pos += i;
	*len = i;
	return SLOTH_F_OK;
}

i32
sloth_f_rom_seek(struct SlothFile* f, sloth_off_t pos) {
	const struct SlothRomEntry* e
	    = &sloth_rom_table[f->entry];
	if (pos < 0 || (uCELL)pos > e->size) {
		return SLOTH_F_BADPOS;
	}
	f->pos = (uCELL)pos;
	return SLOTH_F_OK;
}

i32
sloth_f_rom_tell(struct SlothFile* f, sloth_off_t* pos) {
	*pos = (sloth_off_t)f->pos;
	return SLOTH_F_OK;
}

i32
sloth_f_rom_size(struct SlothFile* f, sloth_off_t* size) {
	*size = (sloth_off_t)sloth_rom_table[f->entry].size;
	return SLOTH_F_OK;
}

i32
sloth_f_rom_flush(struct SlothFile* f) {
	(void)f;
	return SLOTH_F_OK;
}

i32
sloth_f_rom_resize(struct SlothFile* f, sloth_off_t size) {
	(void)f;
	(void)size;
	return SLOTH_F_READONLY;
}

i32
sloth_f_rom_remove(const char* name, uCELL len) {
	if (!sloth_f_rom_find(name, len)) {
		return SLOTH_F_NOTFOUND;
	}
	return SLOTH_F_READONLY;
}

i32
sloth_f_rom_rename(const char* from, uCELL fl,
                   const char* to, uCELL tl) {
	if (!sloth_f_rom_find(from, fl)
	    && !sloth_f_rom_find(to, tl)) {
		return SLOTH_F_NOTFOUND;
	}
	return SLOTH_F_READONLY;
}

i32
sloth_f_rom_status(const char* name, uCELL len) {
	if (!sloth_f_rom_find(name, len)) {
		return SLOTH_F_NOTFOUND;
	}
	return SLOTH_F_OK;
}

#endif
