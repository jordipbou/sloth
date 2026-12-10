#!/bin/sh
# Fails if the platform matrix in README.md disagrees with the
# verified target set or a test entry point is missing.
set -u

here=$(cd "$(dirname "$0")" && pwd)
cd "$here"

fail=0

check() {
	target=$1
	status=$2
	if ! grep -F -- "| $target |" README.md | grep -F -- "| $status |" >/dev/null; then
		printf 'platform matrix: %s is not %s\n' "$target" "$status" >&2
		fail=1
	fi
}

if ! grep -q '^## Platform matrix$' README.md; then
	echo "platform matrix: README.md has no Platform matrix section" >&2
	fail=1
fi

check "Windows 64-bit desktop | [C/C++](platforms/c/README.md), [Java](platforms/java/README.md)" "verified"
check "Windows 64-bit desktop | [JavaScript](platforms/js/README.md)" "unproven"
check "Windows 32-bit desktop | [C/C++](platforms/c/README.md)" "verified"
check "Linux 64-bit desktop/server | [C/C++](platforms/c/README.md), [Java](platforms/java/README.md), [JavaScript](platforms/js/README.md)" "verified"
check "Linux 32-bit | [C/C++](platforms/c/README.md)" "verified"
check "Android | [Java](platforms/java/README.md)" "unproven"
check "Web | [JavaScript](platforms/js/README.md)" "verified"
check "32-bit MCU | [C](platforms/c/README.md)" "verified on simulator (smoke)"
check "16-bit MCU | [C](platforms/c/README.md) (cc65/sim6502)" "verified on simulator"
check "ANS Forth host | [minimal](platforms/ans_forth/README.md)" "unproven"
check "macOS | [C](platforms/c/README.md)" "unproven"

for script in run-tests.sh run-tests-32.sh run-tests-16.sh run-tests-web.sh run-tests-arm.sh run-tests-windows.sh run-tests-ans-forth.sh; do
	if [ ! -x "$script" ]; then
		printf 'platform matrix: missing or non-executable %s\n' "$script" >&2
		fail=1
	fi
done

if [ "$fail" -ne 0 ]; then
	echo "Platform matrix check failed." >&2
	exit 1
fi

echo "Platform matrix check passed."
