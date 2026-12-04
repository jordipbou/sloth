#!/bin/sh
# Runs every Sloth test on Windows from WSL, through powershell.exe.
# It runs every suite even if one fails and reports at the end.
# Every step has a timeout so a stalled git clone or build is
# reported instead of looking like a hang. Set
# SLOTH_WINDOWS_STEP_TIMEOUT to an integer to override all step
# timeouts (useful to exercise the reporting).
#
# The C build lives on a Windows path because the Windows tools do not
# handle //wsl.localhost paths well as build directories; the source is
# read through the wsl.localhost UNC path. Set SLOTH_WINDOWS_BUILD_DIR
# and SLOTH_WINDOWS_JAVA_BUILD_DIR to choose the build directories; the
# Rom-only and C++ directories default to <build>-romonly and <build>-cpp.
#
# Java cannot run from a UNC working directory (Gradle refuses it),
# so platforms/java, 4th/ and forth2012-test-suite/ are copied to
# SLOTH_WINDOWS_JAVA_BUILD_DIR and run there.
#
# See README.md "Testing".

set -u

here=$(cd "$(dirname "$0")" && pwd)
cd "$here"

src=$(wslpath -w "$here")
build=${SLOTH_WINDOWS_BUILD_DIR:?set SLOTH_WINDOWS_BUILD_DIR to a Windows build directory}
romonly=${SLOTH_WINDOWS_ROMONLY_BUILD_DIR:-${build}-romonly}
cpp=${SLOTH_WINDOWS_CPP_BUILD_DIR:-${build}-cpp}
build32=${SLOTH_WINDOWS_BUILD32_DIR:-${build}-32}
cpp32=${SLOTH_WINDOWS_CPP32_BUILD_DIR:-${build}-32-cpp}
jbuild=${SLOTH_WINDOWS_JAVA_BUILD_DIR:?set SLOTH_WINDOWS_JAVA_BUILD_DIR to a Windows Java build directory}

fail=0
failed=''

# Run a PowerShell snippet with a timeout. The snippet is written to a
# temporary script and started as a child of powershell.exe, so that on
# timeout taskkill /T can kill the whole Windows process tree (cmake,
# ninja, git, gradle) instead of leaving it holding the build tree.
run() {
	step=$1
	limit=$2
	snippet=$3
	limit=${SLOTH_WINDOWS_STEP_TIMEOUT:-$limit}
	stepfile=$(mktemp "${TMPDIR:-/tmp}/sloth-step-XXXXXX.ps1")
	printf '%s\n' "$snippet" > "$stepfile"
	printf 'if ($LASTEXITCODE) { exit $LASTEXITCODE }\n' >> "$stepfile"
	wstep=$(wslpath -w "$stepfile")
	printf '== %s (timeout %ss) ==\n' "$step" "$limit"
	start=$(date +%s)
	powershell.exe -NoProfile -Command "\$psi = New-Object System.Diagnostics.ProcessStartInfo; \$psi.FileName = 'powershell.exe'; \$psi.Arguments = '-NoProfile -ExecutionPolicy Bypass -File $wstep'; \$psi.UseShellExecute = \$false; \$p = [System.Diagnostics.Process]::Start(\$psi); if (-not \$p.WaitForExit(${limit}000)) { & taskkill /T /F /PID \$p.Id | Out-Null; exit 124 }; exit \$p.ExitCode"
	rc=$?
	rm -f "$stepfile"
	elapsed=$(( $(date +%s) - start ))
	if [ "$rc" -eq 124 ]; then
		printf 'TIMEOUT %s after %ss\n' "$step" "$limit" >&2
		fail=1
		failed="${failed:+$failed
}$step (timed out after ${limit}s)"
	elif [ "$rc" -ne 0 ]; then
		printf 'FAILED %s (exit %s) after %ss\n' "$step" "$rc" "$elapsed" >&2
		fail=1
		failed="${failed:+$failed
}$step (exit $rc)"
	else
		printf '== %s ok (%ss) ==\n' "$step" "$elapsed"
	fi
}

echo "== C =="
run "C: configure" 600 "cmake -S '$src/platforms/c' -B $build -G 'Ninja Multi-Config'"
run "C: build Debug" 900 "cmake --build $build --config Debug"
run "C: build Release" 900 "cmake --build $build --config Release"
run "C: ctest Debug" 300 "ctest --test-dir $build -C Debug --output-on-failure"
run "C: ctest Release" 300 "ctest --test-dir $build -C Release --output-on-failure"
run "C: build Rom" 900 "cmake --build $build --config Rom"
run "C: ctest Rom" 300 "ctest --test-dir $build -C Rom --output-on-failure"
run "C(no host): configure" 600 "cmake -S '$src/platforms/c' -B $romonly -G 'Ninja Multi-Config' -DSLOTH_NO_HOST_FILES=ON -DSLOTH_ROM_TESTS=ON"
run "C(no host): build Rom" 900 "cmake --build $romonly --config Rom"
run "C(no host): ctest Rom" 300 "ctest --test-dir $romonly -C Rom --output-on-failure"

echo "== C++ =="
run "C++: configure" 600 "cmake -S '$src/platforms/c' -B $cpp -G 'Ninja Multi-Config' -DSLOTH_BUILD_CPP=ON"
run "C++: build Debug" 900 "cmake --build $cpp --config Debug"
run "C++: build Release" 900 "cmake --build $cpp --config Release"
run "C++: ctest Debug" 300 "ctest --test-dir $cpp -C Debug --output-on-failure"
run "C++: ctest Release" 300 "ctest --test-dir $cpp -C Release --output-on-failure"

echo "== C (32-bit) =="
run "C32: configure" 900 "cmake -S '$src/platforms/c' -B $build32 -G 'Visual Studio 16 2019' -A Win32"
run "C32: build Debug" 1200 "cmake --build $build32 --config Debug"
run "C32: build Release" 1200 "cmake --build $build32 --config Release"
run "C32: ctest Debug" 300 "ctest --test-dir $build32 -C Debug --output-on-failure"
run "C32: ctest Release" 300 "ctest --test-dir $build32 -C Release --output-on-failure"
run "C32: build Rom" 1200 "cmake --build $build32 --config Rom"
run "C32: ctest Rom" 300 "ctest --test-dir $build32 -C Rom --output-on-failure"

echo "== C++ (32-bit) =="
run "C++32: configure" 900 "cmake -S '$src/platforms/c' -B $cpp32 -G 'Visual Studio 16 2019' -A Win32 -DSLOTH_BUILD_CPP=ON"
run "C++32: build Debug" 1200 "cmake --build $cpp32 --config Debug"
run "C++32: build Release" 1200 "cmake --build $cpp32 --config Release"
run "C++32: ctest Debug" 300 "ctest --test-dir $cpp32 -C Debug --output-on-failure"
run "C++32: ctest Release" 300 "ctest --test-dir $cpp32 -C Release --output-on-failure"

echo "== Java =="
if timeout 60 powershell.exe -NoProfile -Command "java -version" >/dev/null 2>&1; then
	# --no-daemon avoids the intermittent stall where the Gradle daemon
	# keeps the PowerShell wrapper alive after the Java build; 600 s is
	# enough for a cold single-use daemon.
	run "Java: tests" 600 "robocopy '$src\platforms\java' '$jbuild\platforms\java' /E /XD build .gradle /NFL /NDL /NJH /NJS /NP | Out-Null; robocopy '$src\4th' '$jbuild\4th' /E /NFL /NDL /NJH /NJS /NP | Out-Null; robocopy '$src\forth2012-test-suite' '$jbuild\forth2012-test-suite' /E /NFL /NDL /NJH /NJS /NP | Out-Null; Set-Location '$jbuild\platforms\java'; .\gradlew.bat --no-daemon test; \$t = \$LASTEXITCODE; .\gradlew.bat --no-daemon run --args=--test; \$r = \$LASTEXITCODE; if (\$t) { exit \$t } else { exit \$r }"
else
	echo "java not found on the Windows PATH; skipping Java tests" >&2
fi

echo "== JavaScript =="
# The C-vs-JavaScript differential check lives in run-tests.sh: it needs
# the Linux Debug binary, and line endings differ between the OSes.
if command -v node >/dev/null 2>&1; then
	if (cd platforms/js && timeout 600 node --test); then
		:
	else
		fail=1
		failed="${failed:+$failed
}JavaScript (node --test)"
	fi
else
	echo "node not found on PATH; skipping JavaScript tests" >&2
fi

if [ "$fail" -ne 0 ]; then
	printf 'Some tests failed:\n%s\n' "$failed"
	exit 1
fi

echo "All tests passed."
