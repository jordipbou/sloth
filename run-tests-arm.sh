#!/bin/sh
# Runs the 32-bit ARM Cortex-M3 reference target under QEMU.
# Needs arm-none-eabi-gcc, cmake and qemu-system-arm on PATH.
set -u

here=$(cd "$(dirname "$0")" && pwd)
cd "$here"

if ! command -v qemu-system-arm >/dev/null 2>&1; then
	echo "qemu-system-arm not found; install QEMU and put it on PATH" >&2
	exit 1
fi

sh ./arm-build.sh || exit 1

out=$(timeout 60 qemu-system-arm \
	-M mps2-an385 \
	-cpu cortex-m3 \
	-nographic \
	-semihosting-config enable=on,target=native \
	-kernel build-arm/sloth-arm.elf 2>&1)
rc=$?

printf '%s\n' "$out"

if [ "$rc" -ne 0 ]; then
	echo "qemu-system-arm exited $rc" >&2
	exit 1
fi

if ! printf '%s\n' "$out" | grep -q 'SLOTH-ARM-OK'; then
	echo "ARM target did not reach SLOTH-ARM-OK" >&2
	exit 1
fi

if ! printf '%s\n' "$out" | grep -q '5'; then
	echo "ARM target did not run the Forth smoke test" >&2
	exit 1
fi

echo "All ARM tests passed."
