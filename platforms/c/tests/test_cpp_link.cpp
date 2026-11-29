#include "sloth.h"
#include "sloth_io.h"
#include "file.h"
#include "memory.h"
#include "facility.h"

int main() {
	X* x = sloth_new();
	sloth_free(x);
	return 0;
}
