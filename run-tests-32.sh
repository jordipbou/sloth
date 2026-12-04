#!/bin/sh
# Runs the C Sloth tests with 32-bit cells (i686) on Linux.
# Needs an i686 cross compiler, CMake and Ninja on PATH, and an x86-64
# host with SSE2. See README.md "Testing".

set -u

here=$(cd "$(dirname "$0")" && pwd)
cd "$here"

if ! command -v i686-unknown-linux-gnu-gcc >/dev/null 2>&1; then
	echo "i686-unknown-linux-gnu-gcc not found; install an i686 cross compiler and put it on PATH" >&2
	exit 1
fi

if ! command -v i686-unknown-linux-gnu-g++ >/dev/null 2>&1; then
	echo "i686-unknown-linux-gnu-g++ not found; install an i686 cross compiler and put it on PATH" >&2
	exit 1
fi

if ! command -v cmake >/dev/null 2>&1; then
	echo "cmake not found; install CMake and put it on PATH" >&2
	exit 1
fi

if ! command -v ninja >/dev/null 2>&1; then
	echo "ninja not found; install Ninja and put it on PATH" >&2
	exit 1
fi

fail=0
mkdir -p build32
cat > build32/cellbits.c <<EOF
#include "sloth.h"
int main(void) { return CELL_BITS == 32 ? 0 : 1; }
EOF
i686-unknown-linux-gnu-gcc -I platforms/c build32/cellbits.c -o build32/cellbits || fail=1
./build32/cellbits || fail=1
cmake -S platforms/c -B build32 -G "Ninja Multi-Config" -DCMAKE_C_COMPILER=i686-unknown-linux-gnu-gcc -DCMAKE_CXX_COMPILER=i686-unknown-linux-gnu-g++ -DCMAKE_C_FLAGS="-msse2 -mfpmath=sse" -DCMAKE_CXX_FLAGS="-msse2 -mfpmath=sse" -DSLOTH_BUILD_CPP=ON || fail=1
cmake --build build32 --config Debug || fail=1
cmake --build build32 --config Release || fail=1
ctest --test-dir build32 -C Debug --output-on-failure || fail=1
ctest --test-dir build32 -C Release --output-on-failure || fail=1
cmake --build build32 --config Rom || fail=1
ctest --test-dir build32 -C Rom --output-on-failure || fail=1

if [ "$fail" -ne 0 ]; then
	echo "Some 32-bit tests failed." >&2
	exit 1
fi

echo "All 32-bit tests passed."
