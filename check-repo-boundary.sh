#!/bin/sh
# Fails if environment-specific content is committed to the Sloth repository.
# The rule is in the project notes under "Repository boundary".
set -u

here=$(cd "$(dirname "$0")" && pwd)
cd "$here"

pattern='nix-shell|NixOS|/home/jordi|~/hub|factory/sloth|C:/build|C:\\build'

# CI toolchain setup is project infrastructure; the personal environment
# rule applies to product docs and scripts, so the workflow is excluded.
git grep -n -I -E "$pattern" -- . ':!check-repo-boundary.sh' ':!.github/workflows/*'
status=$?
if [ "$status" -eq 0 ]; then
	echo "Environment-specific content found in the repository." >&2
	exit 1
fi
if [ "$status" -ne 1 ]; then
	echo "Repository boundary check could not run (git grep exit $status)." >&2
	exit 2
fi

echo "Repository boundary check passed."
