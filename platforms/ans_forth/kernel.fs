\ ANS Forth host surface for the shared Sloth layer.
\
\ Based on the Minimal Forth Workbench (uho/minimal, see minimal/README.md):
\ load the workbench and its add-on word sets, which leaves only the `minimal`
\ wordlist in the search order. The shared layer's `?:` mechanism keeps every
\ word the workbench already provides and defines the rest in Forth; a reference
\ to any host word outside `minimal` is therefore an isolation failure.

include minimal/minimal.fs

\ Add-ons from minimal/prelude.fs, loaded so the workbench exposes the standard
\ word sets the layer is allowed to use.
include minimal/stack.fs
include minimal/double.fs
include minimal/strings.fs
include minimal/arithmetic.fs
include minimal/control-structures.fs
include minimal/memory.fs
include minimal/compiling-words.fs
include minimal/defining-words.fs
include minimal/numeric-output.fs
include minimal/file-access.fs
include minimal/error-handling.fs
include minimal/interpretive-conditionals.fs
