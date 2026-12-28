#!/bin/sh
# Builds the cc65/sim6502 reference target.  Requires cl65 on PATH.
# Run the result with `sim65 build-cc65/sloth16 [file]`.  The root path
# is ".", so run sim65 from the repository root.

set -u

here=$(cd "$(dirname "$0")" && pwd)
cd "$here"

if ! command -v cl65 >/dev/null 2>&1; then
	echo "cl65 not found; install cc65 and put cl65 on PATH" >&2
	exit 1
fi

mkdir -p build-cc65

cl65 -t sim6502 -O \
	-DSLOTH_WITHOUT_FLOATING_POINT \
	-DSLOTH_NO_FILE_WORDS \
	-DSLOTH_NO_USER_FILE_BACKEND \
	-DSLOTH_MAX_ALLOCATION=32767 \
	-DSLOTH_NO_MEMORY_ACCESS_WORDS \
	-DSLOTH_SMALL_DICTIONARY_SIZE=24576u \
	-DSLOTH_PSIZE=160 \
	-DSLOTH_DICTIONARY_SIZE=30720u \
	-DSLOTH_USER_AREA_SIZE=448 \
	-DSLOTH_LINE_BUFFER_SIZE=192 \
	-DSLOTH_STACK_SIZE=64 \
	-DSLOTH_RETURN_STACK_SIZE=64 \
	--config platforms/c/sim6502-cc65.cfg \
	-I platforms/c \
	-m build-cc65/sloth16.map \
	-o build-cc65/sloth16 \
	platforms/c/sloth.c \
	platforms/c/sloth_file.c \
	platforms/c/file.c \
	platforms/c/memory.c \
	platforms/c/file_cc65.c \
	platforms/c/main_cc65.c \
	|| exit 1

echo "built build-cc65/sloth16"
