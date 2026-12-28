#ifndef SLOTH_FILE_LAYER_H
#define SLOTH_FILE_LAYER_H

#include "sloth.h"

/* Internal file layer.  All file access in the C */
/* platform goes through this API: the FILE word */
/* set, INCLUDED/REQUIRE, REFILL, FILE-POSITION */
/* and RESTORE-INPUT.  A build can have several */
/* backends (host filesystem, embedded image); */
/* they are tried in a fixed order. */

/* Operation causes.  The layer never returns an */
/* ior: each FILE word maps a cause to the ior */
/* reserved for that word in Forth 2012 9.3.1. */
enum {
	SLOTH_F_OK = 0,
	SLOTH_F_NOTFOUND,
	SLOTH_F_READONLY,
	SLOTH_F_BADPOS,
	SLOTH_F_BUSY,
	SLOTH_F_IO,
	SLOTH_F_EOF,
	SLOTH_F_UNSUPPORTED
};

/* Backends. */
#define SLOTH_F_BACKEND_HOST 1
#define SLOTH_F_BACKEND_ROM  2
#define SLOTH_F_BACKEND_USER 3

/* A host can register one extra backend per VM */
/* (sloth_f_set_backend).  It is tried before the */
/* ROM and host backends on open and include, and */
/* SLOTH_F_NOTFOUND falls through to them.  Any */
/* callback may be NULL, meaning the operation */
/* returns SLOTH_F_IO.  The backend object belongs */
/* to the host and must outlive its registration */
/* and every open file of the backend; its ctx is */
/* passed back unchanged.  No state is global. */
typedef struct SlothFileBackend {
	void* ctx;
	i32 (*open)(void* ctx, const char* name, uCELL len,
	            const char* fam, int create,
	            struct SlothFile* f);
	i32 (*open_include)(void* ctx, const char* name,
	                    uCELL len, struct SlothFile* f);
	i32 (*close)(void* ctx, struct SlothFile* f);
	i32 (*read)(void* ctx, struct SlothFile* f,
	            void* buf, uCELL n, uCELL* got);
	i32 (*read_line)(void* ctx, struct SlothFile* f,
	                 char* buf, uCELL max, uCELL* len);
	i32 (*seek)(void* ctx, struct SlothFile* f,
	            sloth_off_t pos);
	i32 (*tell)(void* ctx, struct SlothFile* f,
	            sloth_off_t* pos);
	i32 (*size)(void* ctx, struct SlothFile* f,
	            sloth_off_t* size);
	i32 (*write)(void* ctx, struct SlothFile* f,
	             const void* buf, uCELL n, uCELL* put);
	i32 (*flush)(void* ctx, struct SlothFile* f);
	i32 (*resize)(void* ctx, struct SlothFile* f,
	              sloth_off_t size);
} SlothFileBackend;

/* Open modes as the ANS FILE words pass them. */
#define SLOTH_F_READ  1
#define SLOTH_F_WRITE 2

/* A file identifier is positive while open and is */
/* scoped to one VM. */
typedef i32 SlothFid;

/* One open file.  The backend owns the fields */
/* it uses; host is a FILE* in file_host.c and */
/* entry/pos are used by the embedded image. */
struct SlothFile {
	u8 used;
	u8 backend;
	u8 seekable;
	u8 mode;
	void* host;
	uCELL pos;
	uCELL entry;
};

/* Host backend (file_host.c).  Each function */
/* returns a cause. */
i32
sloth_f_host_open(const char* name, uCELL len,
                  const char* fam, int create,
                  struct SlothFile* f);
i32
sloth_f_host_open_include(X* x, const char* name,
                          uCELL len,
                          struct SlothFile* f);
i32
sloth_f_host_close(struct SlothFile* f);
i32
sloth_f_host_read(struct SlothFile* f, void* buf,
                  uCELL n, uCELL* got);
i32
sloth_f_host_write(struct SlothFile* f,
                   const void* buf, uCELL n,
                   uCELL* put);
i32
sloth_f_host_read_line(struct SlothFile* f, char* buf,
                       uCELL max, uCELL* len);
i32
sloth_f_host_seek(struct SlothFile* f,
                  sloth_off_t pos);
i32
sloth_f_host_tell(struct SlothFile* f,
                  sloth_off_t* pos);
i32
sloth_f_host_size(struct SlothFile* f,
                  sloth_off_t* size);
i32
sloth_f_host_flush(struct SlothFile* f);
i32
sloth_f_host_resize(struct SlothFile* f,
                    sloth_off_t size);
i32
sloth_f_host_remove(const char* name, uCELL len);
i32
sloth_f_host_rename(const char* from, uCELL fl,
                    const char* to, uCELL tl);
i32
sloth_f_host_status(const char* name, uCELL len);
i32
sloth_f_host_stdin(struct SlothFile* f);

#ifdef SLOTH_ROM_IMAGE
/* Embedded image backend (file_rom.c) and the */
/* generated table.  Only compiled in the Rom */
/* build configuration. */
struct SlothRomEntry {
	const char* name;
	uCELL off;
	uCELL size;
};

extern const struct SlothRomEntry sloth_rom_table[];
extern const uCELL sloth_rom_count;
extern const unsigned char sloth_rom_data[];

i32
sloth_f_rom_open(const char* name, uCELL len,
                 const char* fam, int create,
                 struct SlothFile* f);
i32
sloth_f_rom_read(struct SlothFile* f, void* buf,
                 uCELL n, uCELL* got);
i32
sloth_f_rom_write(struct SlothFile* f, const void* buf,
                  uCELL n, uCELL* put);
i32
sloth_f_rom_read_line(struct SlothFile* f, char* buf,
                      uCELL max, uCELL* len);
i32
sloth_f_rom_seek(struct SlothFile* f, sloth_off_t pos);
i32
sloth_f_rom_tell(struct SlothFile* f,
                 sloth_off_t* pos);
i32
sloth_f_rom_size(struct SlothFile* f,
                 sloth_off_t* size);
i32
sloth_f_rom_flush(struct SlothFile* f);
i32
sloth_f_rom_resize(struct SlothFile* f,
                   sloth_off_t size);
i32
sloth_f_rom_remove(const char* name, uCELL len);
i32
sloth_f_rom_rename(const char* from, uCELL fl,
                   const char* to, uCELL tl);
i32
sloth_f_rom_status(const char* name, uCELL len);
#endif

/* Dispatcher (sloth_file.c).  Handles are per VM */
/* through x->files; remove/rename/status are */
/* stateless and need no X. */
#ifndef SLOTH_NO_USER_FILE_BACKEND
void
sloth_f_set_backend(X* x,
                    const SlothFileBackend* backend);
#endif
i32
sloth_f_open(X* x, const char* name, uCELL len,
             const char* fam, int create,
             SlothFid* id);
i32
sloth_f_include(X* x, const char* name, uCELL len,
                SlothFid* id);
i32
sloth_f_stdin(X* x, SlothFid* id);
i32
sloth_f_close(X* x, SlothFid id);
i32
sloth_f_read(X* x, SlothFid id, void* buf, uCELL n,
             uCELL* got);
i32
sloth_f_write(X* x, SlothFid id, const void* buf,
              uCELL n, uCELL* put);
i32
sloth_f_read_line(X* x, SlothFid id, char* buf,
                  uCELL max, uCELL* len);
i32
sloth_f_seek(X* x, SlothFid id, sloth_off_t pos);
i32
sloth_f_tell(X* x, SlothFid id, sloth_off_t* pos);
i32
sloth_f_size(X* x, SlothFid id, sloth_off_t* size);
i32
sloth_f_flush(X* x, SlothFid id);
i32
sloth_f_resize(X* x, SlothFid id, sloth_off_t size);
i32
sloth_f_remove(const char* name, uCELL len);
i32
sloth_f_rename(const char* from, uCELL fl,
               const char* to, uCELL tl);
i32
sloth_f_status(const char* name, uCELL len);
int
sloth_f_is_seekable(X* x, SlothFid id);
void
sloth_f_free_all(X* x);

#endif
