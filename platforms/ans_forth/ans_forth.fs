\ ANS Forth host target: load the shared Sloth Forth layer on top of the
\ Minimal Forth Workbench host surface, then run the Forth 2012 suite.
\
\ Run it with `run-tests-ans-forth.sh`; see README.md.

\ The path to ans.4th is pushed as a string to the data
\ stack because after including kernel.fs the INCLUDE
\ word will not exist and S" will not exist either.
S" ../../4th/ans.4th"

INCLUDE kernel.fs

INCLUDED

\ As ans.4th has been included now INCLUDE works again

\ The Forth 2012 test suite resolves its own files relative to runtests.fth.
INCLUDE ../../forth2012-test-suite/src/runtests.fth
