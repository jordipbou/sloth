# Platforms

Each platform implements the Sloth VM and loads the Forth sources from `4th/` unchanged. Build, run and test instructions live in the platform's own README.

The matrix below is authoritative for platform status. Top-level documentation names only verified targets; aspirational targets stay here. A target is verified when a named suite runs on it, or on a named simulator/reference runtime with the target named.

## Platform matrix

| Target | Implementation | Evidence | Status |
| --- | --- | --- | --- |
| Windows 64-bit desktop | [C/C++](c/README.md), [Java](java/README.md) | Windows CTest 6/6 and 8/8; JUnit and `--test` | verified |
| Windows 64-bit desktop | [JavaScript](js/README.md) | no Windows Node run; Linux Node only | unproven |
| Windows 32-bit desktop | [C/C++](c/README.md) | no build or test | unproven |
| Linux 64-bit desktop/server | [C/C++](c/README.md), [Java](java/README.md), [JavaScript](js/README.md) | CTest; JUnit/`--test`; `node --test`/`--test` | verified |
| Linux 32-bit | [C/C++](c/README.md) | `run-tests-32.sh`, Debug/Release/Rom | verified |
| Android | [Java](java/README.md) | no Android module, manifest or instrumentation | unproven |
| Web | [JavaScript](js/README.md) | Node host only; no browser host or test | unproven |
| 32-bit MCU | [C](c/README.md) | no target | unproven |
| 16-bit MCU | [C](c/README.md) (cc65/sim6502) | `run-tests-16.sh`, `sim65`; not hardware | verified on simulator |
| macOS | [C](c/README.md) | mentioned in the C README; no run; not a target | unproven |

`bash` ([README](bash/README.md)) is an educational reference, not a target; it is not counted in the matrix.

## Memory model

Every implementation exposes one continuous address space. C uses native pointers and direct memory access; Java, JavaScript and bash use blocks, with an address split into a block index and an offset inside the block.

## Testing

- `run-tests.sh` — C unit tests and the Forth 2012 suite through CTest (`c89_core`, the Rom and no-host configurations, and the C++ targets with `SLOTH_BUILD_CPP=ON`), then Java JUnit and `--test`, then JavaScript `node --test` and `--test` plus the C-vs-JS differential.
- `run-tests-32.sh` — the 32-bit C build, including its C++ mode; needs an i686 cross compiler, CMake and Ninja on `PATH`.
- `run-tests-16.sh` — the cc65/sim6502 16-bit suite; needs cc65 (`cl65`, `sim65`) on `PATH`.
- `run-tests-windows.sh` — the Windows suite from WSL; set `SLOTH_WINDOWS_BUILD_DIR` and `SLOTH_WINDOWS_JAVA_BUILD_DIR` to Windows build directories.
- `SLOTH_TEST_BASH=1` — adds the slow bash self-tests and the C-vs-bash differential to `run-tests.sh`.

The `sloth_forth` baseline is 1 for the default build (the `-0.4999E FROUND` case) and 0 without floating point; Java and JavaScript are at 0. Each platform README has the full commands and known failures.

## Platform READMEs

- [C](c/README.md) — portable C89 + C++ host port for verified desktop/server targets and the cc65/sim6502 profile.
- [Java](java/README.md) — JVM host port; Android/WearOS are aspirational.
- [JavaScript](js/README.md) — Node host port; browser and embedded JS are aspirational.
- [bash](bash/README.md) — educational reference, not a target.

The [host/VM interaction API](host-api.md) describes the interface a platform implements to run Sloth and to interoperate with the host.
