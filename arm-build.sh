#!/bin/sh
# Builds the 32-bit ARM Cortex-M3 reference target for QEMU's
# mps2-an385 board.  Requires arm-none-eabi-gcc, cmake and the
# QEMU ARM system emulator to run the result; see run-tests-arm.sh.
set -u

here=$(cd "$(dirname "$0")" && pwd)
cd "$here"

if ! command -v arm-none-eabi-gcc >/dev/null 2>&1; then
	echo "arm-none-eabi-gcc not found; install an ARM embedded toolchain and put it on PATH" >&2
	exit 1
fi

if ! command -v cmake >/dev/null 2>&1; then
	echo "cmake not found; install CMake and put it on PATH" >&2
	exit 1
fi

mkdir -p build-arm

cat > build-arm/rom-manifest.txt <<EOF
ans.4th=4th/ans.4th
tools.4th=4th/tools.4th
strings.4th=4th/strings.4th
locals.4th=4th/locals.4th
double.4th=4th/double.4th
transient.4th=4th/transient.4th
debug.4th=4th/debug.4th
theforth.net/stack/1.0.0/Stack.4th=4th/theforth.net/stack/1.0.0/Stack.4th
EOF

cmake -DMANIFEST=build-arm/rom-manifest.txt \
	-DOUT=build-arm/sloth_rom.c \
	-P platforms/c/gen_rom.cmake || exit 1

arm-none-eabi-gcc \
	-mcpu=cortex-m3 -mthumb -Os -std=gnu99 -Wall -Wextra \
	-ffunction-sections -fdata-sections \
	-DSLOTH_WITHOUT_FLOATING_POINT -DSLOTH_NO_FILE_WORDS \
	-DSLOTH_ROM_IMAGE \
	-Iplatforms/c -Ibuild-arm \
	-T platforms/c/mps2-an385.ld \
	--specs=rdimon.specs -nostartfiles \
	-Wl,--gc-sections \
	-Wl,-Map=build-arm/sloth-arm.map \
	platforms/c/startup_arm.c \
	platforms/c/main_arm.c \
	platforms/c/sloth.c \
	platforms/c/sloth_file.c \
	platforms/c/file.c \
	platforms/c/file_rom.c \
	platforms/c/file_none.c \
	build-arm/sloth_rom.c \
	-o build-arm/sloth-arm.elf \
	-lm || exit 1

echo "built build-arm/sloth-arm.elf"
