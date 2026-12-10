\ ANS Forth host target: load the shared Sloth Forth layer on top of the
\ Minimal Forth Workbench host surface, then run the Forth 2012 suite.
\
\ Run it with `run-tests-ans-forth.sh`; see README.md.

include kernel.fs

\ The shared layer. ans.4th includes tools.4th, strings.4th, locals.4th and
\ double.4th itself.
include ../../4th/ans.4th

\ The Forth 2012 test suite resolves its own files relative to runtests.fth.
include ../../forth2012-test-suite/src/runtests.fth
