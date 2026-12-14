# ANS Forth host target

This target runs the shared Sloth Forth layer — `4th/ans.4th` and the files it
includes — on an ANS Forth host instead of the Sloth VM. It is not a new VM
port; it tests that the layer depends only on ANS Forth and the host surface in
`kernel.fs`, by loading it on a restricted host word list and then running the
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
`LEAVE`, `UNLOOP`), so `ans.4th`'s own loop implementation is compiled. That
implementation is inline and needs no quotations, and `kernel.fs` does not
import `[:`/`;]`. `4th/quotations.4th` is not included; load it explicitly if
wanted (it needs `(LATESTXT)`, which this host does not provide).

## Files

- `kernel.fs` — builds the `kernel` wordlist, lists the host primitives and
  restricts the search order to it.
- `ans_forth.fs` — loads `../../4th/ans.4th` (which includes `tools.4th`,
  `strings.4th`, `locals.4th` and `double.4th`) and then
  `../../forth2012-test-suite/src/runtests.fth`.

## Status: unproven

The layer no longer needs quotations: the loop words are compiled inline in ANS
Forth and `locals.4th` carries its own stack, so `kernel.fs` does not import
`[:`/`;]`. The load does not finish yet; it currently stops in the loop support
(`?DO` used by `TYPE`, `4th/ans.4th:675`) with a stack underflow. Run
`./run-tests-ans-forth.sh` for the current error.

Gforth is the reference host. Other ANS Forth hosts (SwiftForth, iForth, …) are
aspirational and untested.

## Testing

```
./run-tests-ans-forth.sh
```

The script skips when `gforth` is not on `PATH`. `run-tests.sh` runs it too, but
while the target is unproven a failure is reported and not counted against the
suite.
