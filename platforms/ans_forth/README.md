# ANS Forth host target

This target runs the shared Sloth Forth layer — `4th/ans.4th` and the files it
includes — on an ANS Forth host instead of the Sloth VM. It is not a new VM
port; it tests that the layer depends only on ANS Forth (plus the accepted
extensions), by loading it on a restricted host word list and then running the
Forth 2012 suite.

## Host: the kernel wordlist

`kernel.fs` builds one wordlist, `kernel`, fills it with the host words listed
in that file, and then makes it the only wordlist in the search order. Nothing
is vendored: `kernel.fs` is the whole environment.

The primitive-import technique is adapted from the
[Minimal Forth Workbench](https://github.com/uho/minimal) by Ulrich Hoffmann
(MIT); the copyright and permission notice is kept in the header of `kernel.fs`.

## How isolation works

`4th/ans.4th` uses its `?:` mechanism to keep any word the kernel provides and to
define the rest in Forth. A reference to a host word outside `kernel` fails at
load time, which is the isolation check.

The kernel provides the low-level host words and the control structures
(`IF`/`THEN`/`ELSE`/`BEGIN`/`WHILE`/`REPEAT`/`UNTIL`/`AGAIN`/`AHEAD`). It does
**not** provide the loop words (`DO`, `?DO`, `LOOP`, `+LOOP`, `I`, `J`,
`LEAVE`, `UNLOOP`), so `ans.4th`'s own loop implementation is compiled.

## Files

- `kernel.fs` — builds the `kernel` wordlist, lists the host primitives and
  restricts the search order to it.
- `ans_forth.fs` — loads `../../4th/ans.4th` (which includes `tools.4th`,
  `strings.4th`, `locals.4th` and `double.4th`) and then
  `../../forth2012-test-suite/src/runtests.fth`.

## Status: unproven

The kernel is now self-contained. Everything up to `4th/ans.4th:532` loads; with
the loops left to the layer, the load then stops in the layer's loop
implementation:

```
4th/ans.4th:532:16: error: Undefined word
?: DO POSTPONE >>>[:<<< OVER (LATESTXT) ! ['] NOOP ; IMMEDIATE
```

Because `DO` is not in the kernel, `?: DO` compiles the quoting-based loop set,
which currently needs Sloth's quotation words `[:`/`;]` and `(LATESTXT)`. Making
that implementation portable — or deciding to use a host loop set — is the next
task.

Gforth is the reference host. Other ANS Forth hosts (SwiftForth, iForth, …) are
aspirational and untested.

## Testing

```
./run-tests-ans-forth.sh
```

The script skips when `gforth` is not on `PATH`. `run-tests.sh` runs it too, but
while the target is unproven a failure is reported and not counted against the
suite.
