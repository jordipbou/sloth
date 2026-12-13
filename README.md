# Sloth — cross-platform, multi-language virtual machine and ANS Forth implementation.

It provides a minimal foundation to bootstrap **ANS Forth** and test it on desktop, mobile, or embedded platforms.

It’s built on the idea that **Forth itself** — simple, extensible, and close to the machine (real or virtual) — should be available across **platforms** and **languages**. That’s why **Sloth** is also designed to be **embedded as a scripting language** within other applications.

## Key features

- **Cross-platform / cross-language** one shared Forth layer with host-side ports in portable C89 + C++ (C++11+), Java and JavaScript. See the [platform matrix](#platform-matrix).
- **Simple VM:** Dual-stack, linear memory, sign-tagged token threading virtual machine that can be understood by one programmer.
- **Minimal native implementation:** Only the VM and bootstrap are native; everything above them is Forth, shared by every platform.  
- **Embeddable:** Can be used as a scripting language and is designed to allow easy interoperation between host and Forth.
- **Concurrent VM instances:** several independent VMs can coexist and run concurrently in one process, with all per-VM state held in the instance.
- **Performance:** Words can be implemented on the host for performance-critical sections without the need to modify sloth code.

---

## Quick start

Each platform README documents its own build, run and test steps. From the repository root:

| Platform   | Run                                                                                                                       |
| ---------- | ------------------------------------------------------------------------------------------------------------------------- |
| C          | `cmake -S platforms/c -B build -G "Ninja Multi-Config" && cmake --build build --config Release && ./build/Release/sloth`   |
| Java       | `cd platforms/java && ./gradlew run`                                                                                       |
| JavaScript | `node platforms/js/src/repl.js`                                                                                            |
| bash (ref) | `bash platforms/bash/sloth.bash`                                                                                           |

---

## Layers

Sloth is three layers:

1. **VM** — the machine: two stacks (plus optional float stack), one linear dictionary, sign-tagged token threading, calls, returns and exceptions. It has no parser and no compiler; it only fetches tokens and calls primitives.
2. **Bootstrap** — the native words that turn the VM into a minimal Forth: the outer interpreter, the compiler and defining words, word lookup, and the rest of the kernel. It is written against the VM and gives the Forth layer a language to build on.
3. **Forth** — `4th/`: control structures, loops, strings, tools and everything else up to full ANS Forth, written only with the words the bootstrap provides.

The Forth layer is common to all VM+bootstrap implementations.
The current VM and bootstrap implementations all are derived from the C89 implementation because it's easier to maintain.

For the narrative walkthrough from VM to port, see [GUIDE.md](GUIDE.md); the
exact C reference is [platforms/c/IMPLEMENTATION.md](platforms/c/IMPLEMENTATION.md).

---

## Memory model

Every implementation exposes one continuous address space. C uses native pointers and direct memory access; Java, JavaScript and bash use blocks, with an address split into a block index and an offset inside the block.

---

## FAQ

**Why the name Sloth?**  
Sloths are beautiful animals. And I liked the play on words: **“SLOw forTH.”**  
Later, I also thought of **“Scripting Language Of The Hell/Heavens”** and it stuck.

**Why Forth?**  
These are interesting properties of some programming languages:

- **Interactive** like Lisp, Smalltalk, or Python  
- **Low-level** enough for microcontrollers (like C)  
- **Simple** enough to be implemented by a single developer  
- **No garbage collector** latency for realtime applications

Forth is the only language that fulfills all four.

---

## Layout

Each platform implements the Sloth VM and loads the Forth sources from `4th/` unchanged. Build, run and test instructions live in the platform's own README.

- `4th/` — the common Forth layer (`ans.4th`, `tools.4th`, ...), shared by every platform.
- [`platforms/c/`](platforms/c/README.md) — C89 + C++ VM and bootstrap for verified desktop/server targets, the cc65/sim6502 16-bit profile and the QEMU Cortex-M3 32-bit profile.
- [`platforms/java/`](platforms/java/README.md) — Java VM and bootstrap for the JVM; Android/WearOS are aspirational.
- [`platforms/js/`](platforms/js/README.md) — JavaScript VM and bootstrap for Node; browser and embedded JS are aspirational.
- [`platforms/bash/`](platforms/bash/README.md) — self-contained bash VM and bootstrap, educational reference only (not a target); experimental and slow.
- [`platforms/ans_forth/`](platforms/ans_forth/README.md) — ANS Forth host target: loads the shared Forth layer on the Minimal Forth Workbench (`uho/minimal`) under Gforth; unproven.

The [host/VM interaction API](platforms/host-api.md) describes the interface each VM and bootstrap implements. Platform status and evidence are in the [platform matrix](#platform-matrix).

---

## Platform matrix

The matrix is authoritative for platform status. A target is verified when a named suite runs on it or on a named simulator/reference runtime; unproven targets are aspirational direction, not claims of working support.

| Target | Implementation | Evidence | Status |
| --- | --- | --- | --- |
| Windows 64-bit desktop | [C/C++](platforms/c/README.md), [Java](platforms/java/README.md) | Windows CTest 6/6 and 8/8; JUnit and `--test` | verified |
| Windows 64-bit desktop | [JavaScript](platforms/js/README.md) | no Windows Node run; Linux Node only | unproven |
| Windows 32-bit desktop | [C/C++](platforms/c/README.md) | VS 2019 Win32; Debug/Release/Rom | verified |
| Linux 64-bit desktop/server | [C/C++](platforms/c/README.md), [Java](platforms/java/README.md), [JavaScript](platforms/js/README.md) | CTest; JUnit/`--test`; `node --test`/`--test` | verified |
| Linux 32-bit | [C/C++](platforms/c/README.md) | `run-tests-32.sh`, Debug/Release/Rom | verified |
| Android | [Java](platforms/java/README.md) | no Android module, manifest or instrumentation | unproven |
| Web | [JavaScript](platforms/js/README.md) | browser host + in-memory FS; full Forth 2012 suite via `run-tests-web.sh` | verified |
| 32-bit MCU | [C](platforms/c/README.md) | Cortex-M3 QEMU `mps2-an385`; boot + smoke via `run-tests-arm.sh` | verified on simulator (smoke) |
| 16-bit MCU | [C](platforms/c/README.md) (cc65/sim6502) | `run-tests-16.sh`, `sim65`; not hardware | verified on simulator |
| ANS Forth host | [minimal](platforms/ans_forth/README.md) | layer load + Forth 2012 suite on Gforth; load does not finish yet | unproven |
| macOS | [C](platforms/c/README.md) | mentioned in the C README; no run; not a target | unproven |

`bash` ([README](platforms/bash/README.md)) is an educational reference, not a target; it is not counted in the matrix.

The 32-bit MCU row is a boot + smoke check; the full word-set suite is a follow-up.

---

## Testing

Run the entry point for your target. Each builds and runs its suites and reports a single pass/fail:

| Goal | Command |
| --- | --- |
| Everything on Linux | `./run-tests.sh` |
| Windows (from WSL) | `./run-tests-windows.sh` (set `SLOTH_WINDOWS_BUILD_DIR` and `SLOTH_WINDOWS_JAVA_BUILD_DIR`) |
| 32-bit C build | `./run-tests-32.sh` (needs an i686 cross compiler, CMake and Ninja) |
| 16-bit cc65/sim6502 build | `./run-tests-16.sh` (needs cc65) |
| 32-bit MCU (QEMU) | `./run-tests-arm.sh` (needs arm-none-eabi-gcc, CMake and qemu-system-arm) |
| Web (headless browser) | `./run-tests-web.sh` (needs Playwright and Chromium) |
| ANS Forth host | `./run-tests-ans-forth.sh` (needs `gforth`; skipped when absent) |

`run-tests.sh` first runs `check-repo-boundary.sh` (the repository boundary), then the C unit tests and Forth 2012 suite through CTest (`c89_core`, the Rom and no-host configurations, and the C++ targets with `SLOTH_BUILD_CPP=ON`), then Java JUnit and `--test`, then JavaScript `node --test` and `--test` plus the C-vs-JS differential. It also runs `run-tests-ans-forth.sh` when `gforth` is on `PATH`; the `ans_forth` target is unproven (the shared layer does not finish loading on that host yet), so its failure is reported and not counted until it is verified. `SLOTH_TEST_BASH=1` adds the slow bash self-tests and the C-vs-bash differential. The `sloth_forth` baseline is 1 for the default build (the `-0.4999E FROUND` case) and 0 without floating point; Java and JavaScript are at 0.

For a single platform, its known failures and the exact suites it runs are documented in its README: [C](platforms/c/README.md#testing), [Java](platforms/java/README.md#testing), [JavaScript](platforms/js/README.md#testing), [bash](platforms/bash/README.md).

CI (`.github/workflows/ci.yml`) runs the verified targets and `check-platform-matrix.sh` on every push and pull request.

---

## License

MIT. See [LICENSE](LICENSE).
