# Sloth implementation guide

This is the narrative companion to [README.md](README.md) and
[platforms/c/IMPLEMENTATION.md](platforms/c/IMPLEMENTATION.md). README says
what Sloth is and which targets are verified; IMPLEMENTATION is the exact C
reference. This guide follows the path from the machine to the language:

VM → bootstrap → Forth → a port.

## The shape

Sloth is three layers:

1. **VM** — a dual-stack machine with one linear memory, cell-sized
   addresses, sign-tagged execution tokens, one cell per instruction, and
   exceptions. It has no parser and no compiler.
2. **Bootstrap** — native words that turn the VM into a minimal Forth: the
   outer interpreter, the compiler, defining words, wordlists, exceptions
   and the optional file, memory and facility word sets.
3. **Forth** — `4th/`, shared by the Sloth bootstraps: control structures,
   loops, strings, tools and everything up to the ANS Forth word sets.

The C bootstrap is the reference implementation because it is the easiest to
maintain. Java and JavaScript are ports of the same VM and bootstrap. The
Forth layer is shared by those ports; it is not a portable ANS Forth file for
unrelated systems.

The [platform matrix](README.md#platform-matrix) is authoritative for what is
verified. This guide describes the design, not a claim about a target.

## The VM

Every VM instance is one `X` object. All mutable state belongs to the
instance: stacks, instruction pointer, dictionary and user-area pointers,
open files, and the CATCH nesting. The primitive table is shared and
immutable; shared compiled code, if a host arranges it, must also be
immutable. This is what makes several VMs coexist and run concurrently in
one process.

The machine has:

- one linear dictionary block and a fixed user-area map;
- a data stack, a return stack and an optional float stack;
- cell-sized addresses and execution tokens;
- sign-tagged tokens: a negative token is a primitive index, a positive
  token is the address of a threaded secondary, and zero is invalid;
- an indirect, token-threaded inner interpreter: one cell per instruction,
  secondaries are direct addresses, primitives go through a function table.

Forth calls do not recurse on the C stack. A call pushes the instruction
pointer on the return stack and jumps; `EXIT` pops it. The C stack is used
only when a primitive re-enters the VM, for example `EXECUTE`, `EVALUATE`, or
an `INCLUDED` file. The inner loop ends when the frame that entered it
returns, which is what makes `sloth_eval` a synchronous host call.

Compiled code is machine-address threaded and is not relocatable or
persistable. There is no image save/load path.

The exact `X` layout, token encoding, instruction set and code pointers are
in [IMPLEMENTATION.md](platforms/c/IMPLEMENTATION.md), sections 1–6.

## The bootstrap

The bootstrap supplies the words the VM cannot know: the outer interpreter,
the compiler, word lookup, defining words, `CREATE`/`DOES>`, `STATE`,
`INTERPRET`, `CATCH`/`THROW`, and the optional word sets. Above that point,
control structures and loops are ordinary Forth.

The compiler is deliberately Forth-idiomatic: compile a token with `,`, patch
an inline cell with `!`. `:` creates a header and hides the word; `;` appends
`EXIT` and unhides it. `CREATE` emits a small threaded prologue; `DOES>`
patches that prologue at runtime. `POSTPONE`, `LITERAL`, `RECURSE` and
`:NONAME` are small words built from the same pieces.

`(INTERPRET)` is a user variable holding the interpreter xt, so `EVALUATE`
and `INCLUDED` can `CATCH` it and restore the input state. The source state
is the input buffer, `>IN`, `SOURCE-ID` and the file position. `REFILL`
branches on the source: terminal, `EVALUATE`, or a file.

The bootstrap then loads `4th/ans.4th`; from there `QUIT`, control structures
and the rest of the language are Forth. See IMPLEMENTATION sections 7–11.

## The Forth layer

`4th/ans.4th` is loaded after the bootstrap. It adds:

- `IF/ELSE/THEN`, `BEGIN/UNTIL/WHILE/REPEAT`, `DO/?DO/LOOP/+LOOP`, `LEAVE`, `I/J/K`;
- strings, `S"`, `C"`, `."`, `S\"`, number conversion and `COMPARE`;
- defining tools, markers, `VALUE`/`DEFER`, wordlist tools, `DUMP`, `TRACE:`;
- the optional floating-point and escaped-string layers.

Quotations `[: ... ;]` (Forth 200x) are in `4th/quotations.4th` but are not loaded
by default. `REQUIRE quotations.4th` (or `INCLUDE`) when you want them; the file
needs `(LATESTXT)` and defines nothing on a host without it.

The loop words are compiled inline into the current definition; no quotation is
involved, so `RECURSE` and `EXIT` refer to the enclosing word. Each loop keeps
`( limit index )` on a separate `(LOOP-STACK)`, not the return stack, which keeps
`I`/`J`/`K` usable in words called from the loop and avoids `RPICK`. `LEAVE`
compiles a forward branch that the matching `LOOP`/`+LOOP` resolves, and `CATCH`
restores the loop-stack pointer on an exception. See
[IMPLEMENTATION.md](platforms/c/IMPLEMENTATION.md) section 11 for the
implementation.

`4th/spp` and `4th/arrays.4th` are additional Forth files; they are not part of
the default load path.

### Conditional compilation

`ans.4th` uses a small Sloth-specific mechanism so one file can serve several
bootstraps:

- `?:` is a prefix. It parses the next name and checks whether it is already
  defined. If it is, the rest of the line is skipped; if not, the definition
  is interpreted.
- `?\` is the multi-line form. It is immediate and, when the name was already
  present, moves `>IN` past the rest of the line, so the following `?\` lines
  are skipped.
- `(?DEFFOUND)` carries the state between the two words.

The check is branchless. With `x` equal to 0 when the name exists and 1 when
it does not, and `ILEN` the input-buffer length, `(x * ILEN) + (1 - x)` is
`ILEN` when the name is missing and `1` when it is present; that value is
stored in `>IN`. The definitions are at the top of `4th/ans.4th`.

This is how a bootstrap can already provide a word (for example `NOOP` or
`TO`) and still load the shared file. It is also why the file contains
non-ANS words: `(TO!)`, `NAME>LINK` and friends are part of the Sloth
bootstrap contract. `INTERNAL-WORDLIST` is not one of them: the layer creates it
from the ANS `WORDLIST` word. A portable ANS-only file would be a separate
project; it is not this file.

## Porting

1. Choose the cell width and address model. The dictionary is one linear
   block; addresses are cell-sized. The C port uses native pointers; Java and
   JavaScript use blocks with a split index/offset address.
2. Implement `X` and the two stacks (plus the optional float stack), keeping
   all mutable state per instance and the primitive table immutable.
3. Implement the primitive table and the bootstrap: outer interpreter,
   compiler, wordlists, defining words, exceptions. Use the C bootstrap as a
   reference, not as a line-by-line specification.
4. Provide the host hooks: input and output first; files, terminal, current
   directory and sleep only if the target has them. A bare-metal target can
   leave the desktop layer out and install its own hooks.
5. Load `4th/ans.4th` unchanged. Provide the non-ANS words it expects, or let
   the conditional compilation keep the host's own implementation.
6. Run the target's suite, then record the evidence in the platform matrix.

The host interface is [platforms/host-api.md](platforms/host-api.md). Build and
test commands are in [README.md](README.md#testing) and each platform README.

## Reading order

1. [README.md](README.md) — scope, layers, platform matrix and testing.
2. This guide — the narrative path.
3. [IMPLEMENTATION.md](platforms/c/IMPLEMENTATION.md) — exact C structures,
   encodings and code pointers.
4. `4th/ans.4th` — start at the conditional-compilation definitions, then
   follow the word sets.
5. `platforms/c/sloth.c` and `sloth.h` — the reference VM and bootstrap.

## Known gaps

- `NAME>INTERPRET` returns the execution token for words that have undefined
  interpretation semantics; the standard's `0` case is not tested. The Forth
  2012 suite notes this explicitly.
- `ans.4th` is Sloth-only. A shared ANS Forth file and the claim around it
  remain open.
- The 32-bit MCU target has a boot + smoke check; the full word-set suite there
  is a follow-up.
