\ ANS Forth host surface for the shared Sloth layer.
\
\ Based on the Minimal Forth Workbench (uho/minimal, see minimal/README.md):
\ load the workbench and its add-on word sets, which leaves only the `minimal`
\ wordlist in the search order. The shared layer's `?:` mechanism keeps every
\ word the workbench already provides and defines the rest in Forth; a reference
\ to any host word outside `minimal` is therefore an isolation failure.

include minimal/minimal.fs

\ \ Add-ons from minimal/prelude.fs, loaded so the workbench exposes the standard
\ \ word sets the layer is allowed to use.
\ include minimal/stack.fs
\ include minimal/double.fs
\ include minimal/strings.fs
\ include minimal/arithmetic.fs
\ include minimal/control-structures.fs
\ include minimal/memory.fs
\ include minimal/compiling-words.fs
\ include minimal/defining-words.fs
\ include minimal/numeric-output.fs
\ include minimal/file-access.fs
\ include minimal/error-handling.fs
\ include minimal/interpretive-conditionals.fs

\ Words required for comments
primitive REFILL
primitive DROP
\ Words required for creating a variable
primitive CREATE
primitive HERE
primitive !
primitive CELLS
primitive ALLOT
\ Words required for ?: conditional compilation
primitive :
primitive WORD
primitive FIND
primitive SWAP
primitive =
primitive DUP
primitive +
primitive SOURCE
primitive >R
primitive R>
primitive UM*
primitive INVERT
primitive >IN
primitive ;
\ Words required for \ end of line comments.
primitive IMMEDIATE
\ Words required for [DEFINED] and [UNDEFINED]
primitive =

\ Required kernel words on non Sloth forths
primitive GET-CURRENT
primitive SET-CURRENT
GET-CURRENT CONSTANT FORTH-WORDLIST

\ The layer's default wordlist is the workbench's own wordlist.
primitive RECURSE
primitive LITERAL
primitive POSTPONE

\ Variables and constants
primitive DOES>

\ Control words
primitive AHEAD
primitive AGAIN
primitive IF
primitive UNTIL

\ Multi-line paren
primitive <

\ Search order
primitive WORDLIST
primitive GET-ORDER
primitive SET-ORDER

\ Controlling state
primitive STATE

\ Stack shuffling
primitive EXIT

\ More arithmetic operations
primitive UM/MOD
primitive THROW
