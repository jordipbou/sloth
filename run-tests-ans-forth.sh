#!/bin/sh
# Runs the shared Sloth Forth layer on the ANS Forth host target
# (platforms/ans_forth), built on the Minimal Forth Workbench, under Gforth.
# Skips when gforth is not on PATH. See README.md "Testing" and
# platforms/ans_forth/README.md.

set -u

here=$(cd "$(dirname "$0")" && pwd)
cd "$here"

if ! command -v gforth >/dev/null 2>&1; then
	echo "gforth not found on PATH; skipping ans_forth tests" >&2
	exit 0
fi

gforth platforms/ans_forth/ans_forth.fs -e bye
