# Sloth — cross-platform, multi-language virtual machine and ANS Forth implementation.

It provides a minimal foundation to bootstrap **ANS Forth** and test it on desktop, mobile, or embedded platforms.

It’s built on the idea that **Forth itself** — simple, extensible, and close to the machine (real or virtual) — should be available across **platforms** and **languages**. That’s why **Sloth** is also designed to be **embedded as a scripting language** within other applications.

## Key features

- **Cross-platform / cross-language** one shared Forth layer with host-side ports in portable C89 + C++ (C++11+), Java and JavaScript. See the [platform matrix](platforms/README.md#platform-matrix).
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

- `4th/` — the common Forth layer (`ans.4th`, `tools.4th`, ...), shared by every platform.
- [`platforms/c/`](platforms/c/README.md) — C89 + C++ VM and bootstrap for verified desktop/server targets and the cc65/sim6502 16-bit profile; 32-bit MCU is aspirational.
- [`platforms/java/`](platforms/java/README.md) — Java VM and bootstrap for the JVM; Android/WearOS are aspirational.
- [`platforms/js/`](platforms/js/README.md) — JavaScript VM and bootstrap for Node; browser and embedded JS are aspirational.
- [`platforms/bash/`](platforms/bash/README.md) — self-contained bash VM and bootstrap, educational reference only (not a target); experimental and slow.

The [host/VM interaction API](platforms/host-api.md) describes the interface each VM and bootstrap implements. Platform status and evidence are in the [platform matrix](platforms/README.md#platform-matrix).

---

## Testing

Run the entry point for your target. Each builds and runs its suites and reports a single pass/fail:

| Goal | Command |
| --- | --- |
| Everything on Linux | `./run-tests.sh` |
| Windows | See [Testing](platforms/README.md#testing) for the C/Java instructions and the WSL convenience runner. |
| 32-bit C build | `./run-tests-32.sh` (needs an i686 cross compiler, CMake and Ninja) |
| 16-bit cc65/sim6502 build | `./run-tests-16.sh` (needs cc65) |

For a single platform, its known failures and the exact suites it runs are documented in its README: [C](platforms/c/README.md#testing), [Java](platforms/java/README.md#testing), [JavaScript](platforms/js/README.md#testing), [bash](platforms/bash/README.md).
