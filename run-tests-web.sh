#!/bin/sh
# Runs the Forth 2012 suite in a headless Chromium browser.
# Needs Playwright: cd platforms/js && npm install && npx playwright install chromium.
set -u

here=$(cd "$(dirname "$0")" && pwd)
cd "$here"

if ! command -v node >/dev/null 2>&1; then
	echo "node not found; install Node and put it on PATH" >&2
	exit 1
fi

if ! command -v npx >/dev/null 2>&1; then
	echo "npx not found; install npm and put it on PATH" >&2
	exit 1
fi

if [ ! -d platforms/js/node_modules/@playwright/test ]; then
	echo "Playwright not installed; run: cd platforms/js && npm install && npx playwright install chromium" >&2
	exit 1
fi

if [ -z "${SLOTH_CHROMIUM_PATH:-}" ] && command -v chromium >/dev/null 2>&1; then
	SLOTH_CHROMIUM_PATH=$(command -v chromium)
	export SLOTH_CHROMIUM_PATH
fi

cd platforms/js
npx playwright test web/browser.spec.js --reporter=line
