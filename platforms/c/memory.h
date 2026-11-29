#ifndef SLOTH_MEMORY_H
#define SLOTH_MEMORY_H

#include "sloth.h"

#ifdef __cplusplus
extern "C" {
#endif

/* -- Locals words ------------------------------------- */

void sloth_allocate_(X* x);
void sloth_free_(X* x);
void sloth_resize_(X* x);

/* -- Special memory access words proposal ------------- */

void sloth_b_fetch_(X* x);
void sloth_b_store_(X* x);
void sloth_w_fetch_(X* x);
void sloth_w_store_(X* x);
void sloth_l_fetch_(X* x);
void sloth_l_store_(X* x);
void sloth_x_fetch_(X* x);
void sloth_x_store_(X* x);

/* == Bootstrapping ==================================== */

void sloth_bootstrap_memory_word_set(X* x);

#ifdef __cplusplus
}
#endif

#endif
