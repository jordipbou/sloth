#!/bin/sh
# Runs the Forth 2012 core suite on the cc65/sim6502 target.
# Needs nix-shell and the cc65 package.  See README "Testing".

set -u

here=$(cd "$(dirname "$0")" && pwd)
cd "$here"

if ! command -v nix-shell >/dev/null 2>&1; then
	echo "nix-shell not found; the cc65 toolchain needs it" >&2
	exit 1
fi

nix-shell -p cc65 --run '
set -u
fail=0

sh ./cc65-build.sh || exit 1

# Concatenate the word-set tests the 16-bit profile builds.
suite=build-cc65/suite-core.fth
: > "$suite"
for f in prelimtest.fth tester.fr core.fr coreplustest.fth \
         utilities.fth errorreport.fth coreexttest.fth; do
	cat "forth2012-test-suite/src/$f" >> "$suite" || fail=1
done
printf "\nREPORT-ERRORS\nCR .( Forth tests completed ) CR CR\n" >> "$suite"

out=build-cc65/suite-core.out
timeout 3600 sim65 build-cc65/sloth16 -s < "$suite" > "$out" 2>&1
rc=$?
if [ "$rc" -ne 0 ]; then
	echo "sim65 exited $rc" >&2
	fail=1
fi

if ! grep -a -q "cell_bits=16 cell_size=2" "$out"; then
	echo "CELL_BITS/sizeof(CELL) assertion failed" >&2
	fail=1
fi
if ! grep -a -q "Forth tests completed" "$out"; then
	echo "Forth suite did not complete" >&2
	fail=1
fi

incorrect=$(grep -a -c "INCORRECT RESULT" "$out" || true)
wrong=$(grep -a -c "WRONG NUMBER OF RESULTS" "$out" || true)
if [ "${incorrect:-0}" -ne 0 ] || [ "${wrong:-0}" -ne 0 ]; then
	echo "Forth suite: $incorrect incorrect, $wrong wrong" >&2
	fail=1
else
	echo "Forth suite: 0 failures"
fi

exit $fail
' || exit 1

echo "All 16-bit tests passed."
