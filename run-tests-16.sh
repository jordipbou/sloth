#!/bin/sh
# Runs the Forth 2012 suite on the cc65/sim6502 target.
# Needs cc65 (cl65 and sim65) on PATH. See README.md "Testing".

set -u

here=$(cd "$(dirname "$0")" && pwd)
cd "$here"

if ! command -v cl65 >/dev/null 2>&1; then
	echo "cl65 not found; install cc65 and put cl65 on PATH" >&2
	exit 1
fi

if ! command -v sim65 >/dev/null 2>&1; then
	echo "sim65 not found; install cc65 and put sim65 on PATH" >&2
	exit 1
fi

fail=0
S=forth2012-test-suite/src

sh ./cc65-build.sh || exit 1

# The optional word-set tests need the tester harness and the
# constants core.fr defines, but running the whole core suite
# first leaves too little dictionary for them.  Keep a minimal
# preamble and run each optional file in its own VM.
head -n 106 "$S/core.fr" > build-cc65/core-defs.fth
printf "\nREPORT-ERRORS\nCR .( Forth tests completed ) CR CR\n" \
	> build-cc65/report.tail

count() {
	incorrect=$(grep -a -c "INCORRECT RESULT" "$1" || true)
	wrong=$(grep -a -c "WRONG NUMBER OF RESULTS" "$1" || true)
	echo $(( incorrect + wrong ))
}

run_suite() {
	name=$1
	suite=$2
	flag=${3:--s}
	out=build-cc65/$name.out
	timeout 3600 sim65 build-cc65/sloth16 "$flag" < "$suite" > "$out" 2>&1
	rc=$?
	if [ "$rc" -ne 0 ]; then
		echo "$name: sim65 exited $rc" >&2
		fail=1
	fi
	if ! grep -a -q "cell_bits=16 cell_size=2" "$out"; then
		echo "$name: CELL_BITS/sizeof(CELL) assertion failed" >&2
		fail=1
	fi
	if ! grep -a -q "Forth tests completed" "$out"; then
		echo "$name: suite did not complete" >&2
		fail=1
	fi
	n=$(count "$out")
	if [ "$n" -ne 0 ]; then
		echo "$name: $n failures" >&2
		fail=1
	else
		echo "$name: 0 failures"
	fi
}

suite=build-cc65/suite-core.fth
: > "$suite"
for f in prelimtest.fth tester.fr core.fr coreplustest.fth \
         utilities.fth errorreport.fth coreexttest.fth; do
	cat "$S/$f" >> "$suite" || fail=1
done
cat build-cc65/report.tail >> "$suite"
run_suite core "$suite" -s

for f in exceptiontest.fth localstest.fth doubletest.fth \
         toolstest.fth searchordertest.fth stringtest.fth \
         memorytest.fth; do
	name=${f%.fth}
	case $f in
	memorytest.fth) flag=-m ;; # needs heap, not dictionary
	*) flag=-s ;;
	esac
	suite=build-cc65/suite-$name.fth
	cat "$S/tester.fr" build-cc65/core-defs.fth \
	    "$S/utilities.fth" "$S/errorreport.fth" "$S/$f" \
	    > "$suite" || fail=1
	cat build-cc65/report.tail >> "$suite"
	run_suite "$name" "$suite" "$flag"
done

if [ "$fail" -ne 0 ]; then
	echo "Some 16-bit tests failed." >&2
	exit 1
fi

echo "All 16-bit tests passed."
