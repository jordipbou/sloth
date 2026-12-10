# ANS Forth host target

This target runs the shared Sloth Forth layer — `4th/ans.4th` and the files it
includes — on an ANS Forth host instead of the Sloth VM. It is not a new VM
port; it tests that the layer depends only on ANS Forth (plus the accepted
extensions), by loading it on a restricted host word list and then running the
Forth 2012 suite.

## Host: the Minimal Forth Workbench

The host surface is the [Minimal Forth Workbench](https://github.com/uho/minimal)
by Ulrich Hoffmann (MIT). A verbatim copy is kept in [`minimal/`](minimal/),
taken from commit `0db6014472d7450e3750fabefaa116156ac6f708`; see
[`minimal/README.md`](minimal/README.md) and [`minimal/mit-license`](minimal/mit-license).

The workbench takes a selected set of words from the host (Gforth) into a
word list of its own and makes that word list the only one in the search order.
`kernel.fs` loads the workbench and the add-on word sets, so the only words the
layer can reach are the ones Minimal Forth provides.

## How isolation works

`4th/ans.4th` uses its `?:` mechanism to keep any word the host already defines
and to define the rest in Forth. On this host, the words Minimal Forth provides
(for example `IF`, `THEN`, `DO`, `LOOP`) stay the host's own; the layer fills in
the rest. A reference to a host word outside the workbench word list fails at
load time, which is the isolation check.

## Files

- `kernel.fs` — loads `minimal/minimal.fs` and the add-ons and leaves only the
  `minimal` word list in the search order.
- `ans_forth.fs` — loads `../../4th/ans.4th` (which includes `tools.4th`,
  `strings.4th`, `locals.4th` and `double.4th`) and then
  `../../forth2012-test-suite/src/runtests.fth`.
- `minimal/` — the vendored workbench.

## Status: unproven

The layer does not load unmodified yet, which is expected. The first gap is
`FIND`, at `4th/ans.4th:11`:

```
4th/ans.4th:11:10: error: Undefined word
	32 WORD >>>FIND<<<
```

`FIND` is an ANS word that the workbench does not provide. After the missing ANS
words are added to the kernel, the expected next gaps are the Sloth-internal
words the layer still calls (`(DICT)`, `(CURRENT)`, `(LATESTXT)`, and friends),
which are not ANS and are the real portability question. Extending the kernel or
adapting the layer is the follow-up task.

Gforth is the reference host. Other ANS Forth hosts (SwiftForth, iForth, …) are
aspirational and untested.

## Testing

```
./run-tests-ans-forth.sh
```

The script skips when `gforth` is not on `PATH`. `run-tests.sh` runs it too, but
while the target is unproven a failure is reported and not counted against the
suite.
