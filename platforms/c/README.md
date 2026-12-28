# Sloth in C

Portable C89 + C++ source-compatible implementation for MCUs, desktop, server and use as a C/C++ scripting language. It uses real native pointers and direct memory access for the [continuous address space](../../README.md#memory-model).

The portable core is ISO C89 and must compile as C++ (C++11+). Features that cannot be expressed in both are optional or isolated in the platform layer; a better implementation may be added when it makes sense, but it must be optional or conditional on the compiler/target.

## Compatibility and layers

The portable core uses only C89 headers and integer types: `i8`/`u8`/`i16`/`u16`/`i32`/`u32` from `sloth.h`, `CELL` as `ptrdiff_t` and `uCELL` as `size_t`. `<stdint.h>` is not included.

The Core, Core Ext, Exception, Double, Locals, Memory-Allocation, Programming-Tools, Search-Order, String and Floating word sets are C89. File and Facility are platform layers: File uses the file layer, backed by the host filesystem or an embedded image; Facility's keyboard/time words use the host input/output hooks and the platform sleep. `X@`/`X!` are optional and are registered only when `CELL_BITS == 64`, so they appear on 64-bit cells and are absent on 32/16-bit cells.

The desktop build defines `SLOTH_DESKTOP` and supplies the POSIX/Windows host layer. A bare-metal build omits it, includes only C89 headers, and must install `sloth_set_input`/`sloth_set_output` and pass an explicit root path to `sloth_set_root_path`.

Each `sloth_create()`/`sloth_new()` returns an independent VM, and several instances can coexist and run concurrently in one process. All mutable state must belong to the instance: do not introduce file-scope or global mutable state, and keep shared data immutable. `X` stays small because hundreds or thousands of processes may exist, so per-instance data that is not always needed is kept out of `X` or allocated lazily.

The C implementation uses [CMake] to provide a cross-platform build system.

## Prerequisites

* **CMake 3.17+**
* **A C89-compatible C compiler** (GCC, Clang, MSVC) and a C++11+ compiler for the C++ build
* **Ninja** (recommended)

## Recommended: Ninja Multi-Config

Ninja Multi-Config provides the same build workflow on Linux, Windows, and macOS.

From the repository root:

```sh
cmake -S platforms/c -B build -G "Ninja Multi-Config"
```

Then select the configuration when building:

```sh
cmake --build build --config Release
```

or:

```sh
cmake --build build --config Debug
```

Debug and Release builds can coexist in the same build directory.

## Configuration behavior

The `Debug` and `Release` configurations use different locations for the Forth scripts.

In **Debug** mode, `ROOT_PATH` points to the root of the Sloth repository. The interpreter therefore uses the scripts directly from the source tree. This means that changes to the scripts can be tested without rebuilding Sloth.

In **Release** mode, `ROOT_PATH` points to the build directory. The `4th/` directory from the source tree is copied there as part of the build.

This means a Release build is self-contained:

```text
build/
└── Release/
    ├── sloth
    └── 4th/
```

while a Debug build uses:

```text
sloth/
├── 4th/
├── platforms/
│   └── c/
│       └── ...
```

## Using another generator

CMake supports many different generators. You can use whichever generator is appropriate for your platform or development environment.

For example, Visual Studio:

```powershell
cmake -S platforms/c -B build -G "Visual Studio 16 2019"
cmake --build build --config Release
```

Xcode:

```sh
cmake -S platforms/c -B build -G Xcode
cmake --build build --config Release
```

Ordinary Ninja:

```sh
cmake -S platforms/c -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Unix Makefiles:

```sh
cmake -S platforms/c -B build -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

The difference is that **Ninja Multi-Config, Visual Studio and Xcode are multi-config generators**, while ordinary Ninja and Unix Makefiles are **single-config generators**.

With a multi-config generator, select the configuration when building:

```sh
cmake --build build --config Release
```

With a single-config generator, select it when configuring:

```sh
cmake -S platforms/c -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
```

## Running the REPL

On Linux and macOS:

```sh
./build/Release/sloth
```

On Windows:

```powershell
.\build\Release\sloth.exe
```

For single-config generators, the executable is normally located directly under `build`:

```sh
./build/sloth
```

## Building from WSL

When building the Windows version from a WSL checkout, use the `wsl.localhost` UNC path when invoking CMake from Windows.

For example, if the repository is at `\\wsl.localhost\<distro>\<path>\sloth`, open PowerShell in its `platforms\c` directory and configure with a Windows build directory:

```powershell
cd \\wsl.localhost\<distro>\<path>\sloth\platforms\c
cmake -S . -B <build-dir> -G "Ninja Multi-Config"
cmake --build <build-dir> --config Release
```

**Do not use the older `\\wsl$\...` path when generating Ninja build files.** The `$` character is interpreted by Ninja and can result in a `bad $-escape` error.

## Build options

Options are passed as `-D<flag>=ON` during configuration:

| Option                          | Description                    |
| ------------------------------- | ------------------------------ |
| `SLOTH_WITHOUT_FLOATING_POINT`  | Disable floating point support |
| `SLOTH_WITHOUT_MEMORY_WORD_SET` | Disable the MEMORY word set    |
| `SLOTH_BUILD_CPP`               | Build the C++ targets          |
| `SLOTH_NO_HOST_FILES`           | No host files; Rom image only  |
| `SLOTH_ROM_FILES`               | Files embedded in the Rom image (`name=path;...`) |
| `SLOTH_ROM_TESTS`               | Embed the test scripts in the image |

Example:

```sh
cmake -S platforms/c -B build -G "Ninja Multi-Config" \
    -DSLOTH_WITHOUT_FLOATING_POINT=ON
```

### Rom configuration

The `Rom` configuration embeds the files listed in `SLOTH_ROM_FILES` in the
executable. `INCLUDED`/`REQUIRE` and the FILE word set resolve names from the
image first; a name that is not in the image still opens from the host. The
`Debug` and `Release` configurations compile no image. With
`-DSLOTH_NO_HOST_FILES=ON` the host backend is removed, so the image is the
only file source; that configuration needs an image, and
`-DSLOTH_ROM_TESTS=ON` also embeds the self-checking test scripts so CTest can
run them without host files.

### C++ build

`-DSLOTH_BUILD_CPP=ON` compiles `sloth.c`, `repl.c` and the enabled word sets as C++11 and registers `cpp_link` and `sloth_cpp_forth` with CTest. The C90 targets are still built; the option is off by default so a C-only build does not require a C++ compiler.

### Dictionary size

`sloth_new()` allocates the Forth dictionary. Its default is 262144 bytes
(256 KiB). A program that keeps a large amount of data in the dictionary - for
example an interpreter with a dictionary-resident heap - can set
`SLOTH_DICTIONARY_SIZE` (in bytes) at configure time:

```sh
cmake -S platforms/c -B build -G "Ninja Multi-Config" \
    -DSLOTH_DICTIONARY_SIZE=16777216
```

The value is compiled into `sloth_new()`. The C API `sloth_create(psize, dsize,
usize)` (all sizes are `size_t`) still lets an embedder choose the size explicitly, and a project that
adds Sloth as a CMake subproject can set the `SLOTH_DICTIONARY_SIZE` cache
variable before `FetchContent_MakeAvailable`. Leave it unset to keep the 256 KiB
default.

### Primitive set

`sloth_create()`/`sloth_new()` give each VM its own primitive table. To share one immutable table across many VMs, build it once and freeze it:

```c
sloth_P* p = sloth_primitives_new(capacity);
X* seed = sloth_create_with_primitives(p, dsize, usize);
sloth_bootstrap(seed);
/* ... the word-set bootstraps, then any host primitives ... */
sloth_primitives_seal(p);
/* later VMs: create with p and run the same bootstrap calls */
sloth_primitives_free(p);
```

The host owns the capacity and must run the same registration sequence on every VM that shares the set. After sealing it is read-only and no primitives can be added. `sloth_free()` frees only a set the VM owns; shared sets are freed with `sloth_primitives_free()`.

[CMake]: https://cmake.org/

## Testing

The C tests can be run directly with CTest:

```sh
cmake -S platforms/c -B build -G "Ninja Multi-Config"
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

`ctest` registers `sloth_unit`, `sloth_unit_fp`, `sloth_forth`, `c89_core`, `sloth_marker` (the MARKER cases) and `sloth_rom` (the image backend cases, only run in the `Rom` configuration). `sloth_forth` runs `sloth --test` (the Forth 2012 suite and the floating point suite) and checks the reported failures against a baseline: `1` for the default build (the `-0.4999E FROUND` difference) and `0` without the floating point word set. The interactive Core ACCEPT test is run with a non-TTY stdin by `platforms/c/check_forth_tests.cmake`, so its `KEY` returns the return key and the test passes without touching the console. The baseline checker is `platforms/c/check_forth_tests.cmake`. `c89_core` fails if a C99 header or fixed-width type appears in `platforms/c`.

With `-DSLOTH_BUILD_CPP=ON`, CTest also registers `cpp_link` (a C++ translation unit that includes the public headers and links the C library) and `sloth_cpp_forth` (the Forth suite on the C++ build of the sources).

The repository-wide test scripts are described in the [main README](../../README.md#testing); they build and run the C++ mode as well.

### cc65/sim6502 target

The 16-bit-cell reference target is built with cc65 for `sim6502` and run with `sim65`. Install cc65 and put `cl65` and `sim65` on `PATH`:

```sh
./cc65-build.sh
sim65 build-cc65/sloth16
```

It uses `SLOTH_WITHOUT_FLOATING_POINT`, `SLOTH_NO_FILE_WORDS` (`REQUIRE` stays), `SLOTH_NO_USER_FILE_BACKEND` (no host-registered file backend), `SLOTH_NO_MEMORY_ACCESS_WORDS` (`ALLOCATE`/`FREE`/`RESIZE` stay; the non-ANS `B@`/`W@`/`L@`/`X@` words do not), a 160-slot primitive table, a 30,720-byte dictionary, a 448-byte user area, a 192-byte line buffer and the 1 KB C stack from `platforms/c/sim6502-cc65.cfg`. Run `sim65` from the repository root; the root path is `.`. The full `ans.4th` boots with 17,564 bytes used and 13,156 free.

Run the Forth 2012 Core/Core-Ext suite with:

```sh
./run-tests-16.sh
```

The suite is fed over stdin; sim65's argument buffer is short, so use `-s` (default dictionary) or `-m` (small dictionary for allocation tests) rather than a long path. The harness runs the Core/Core-Ext suite, then Exception, Locals, Double, Tools, Search-Order, String and Memory-Allocation each in its own VM run with a minimal preamble (stacking them exhausts the 16-bit dictionary). Memory-Allocation uses `-m` so the heap has room for `ALLOCATE`. All pass with 0 failures; the core suite leaves 1,275 bytes of dictionary free.

### 32-bit ARM Cortex-M3 (QEMU)

The 32-bit MCU reference target is built for QEMU's `mps2-an385` board (Cortex-M3) with `arm-none-eabi-gcc` and run with `qemu-system-arm`:

```sh
./arm-build.sh
qemu-system-arm -M mps2-an385 -cpu cortex-m3 -nographic -semihosting-config enable=on,target=native -kernel build-arm/sloth-arm.elf
```

`arm-build.sh` embeds `ans.4th` and its dependencies in a ROM image, disables floating point and the ANS FILE word set, and uses the in-image file backend. The target boots `ans.4th`, runs the Forth smoke test `2 3 + .`, and prints `SLOTH-ARM-OK`; the full word-set suite is a follow-up.

Run the target and its smoke test with:

```sh
./run-tests-arm.sh
```

It needs `arm-none-eabi-gcc`, `cmake` and `qemu-system-arm` on `PATH`.

### Known failures

- `-0.4999E FROUND` differs from the reference suite on the C implementation; it is counted in the `sloth_forth` baseline. The Java and JavaScript implementations round half to even and pass it, so their `--test` baselines are `0`.
