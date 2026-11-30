\ Self-checking MARKER tests for the Forth 2012 definition of MARKER.
\ Each case prints "ok N - name" or "not ok N - name";
\ platforms/c/check_marker_tests.cmake fails on any "not ok" or when
\ MARKER-TEST-DONE is missing, so a mid-file abort is not a pass.

VARIABLE (COUNT)
VARIABLE (FAILS)

: (REPORT) ( flag n c-addr u -- )
	2>R SWAP IF
		." ok "
	ELSE
		." not ok " 1 (FAILS) +!
	THEN
	. ." - " 2R> TYPE CR ;

: CHECK ( flag c-addr u -- )
	(COUNT) @ 1+ DUP (COUNT) ! ROT ROT (REPORT) ;

\ -- MARKER removes itself and the definitions after it

MARKER MA
: MA-WORD 1 ;
S" MA-WORD" FORTH-WORDLIST SEARCH-WORDLIST 0<> S" word defined before the marker is found" CHECK
MA
S" MA-WORD" FORTH-WORDLIST SEARCH-WORDLIST 0= S" MARKER removes later definitions" CHECK
S" MA" FORTH-WORDLIST SEARCH-WORDLIST 0= S" MARKER removes itself" CHECK

\ -- search order and CURRENT

MARKER MO
ALSO
#ORDER @ 3 = S" ALSO duplicates the search order" CHECK
MO
#ORDER @ 2 = S" MARKER restores the search order" CHECK

MARKER MC
WORDLIST SET-CURRENT
MC
GET-CURRENT FORTH-WORDLIST = S" MARKER restores CURRENT" CHECK

\ -- a wordlist that is neither CURRENT nor in the order at definition

WORDLIST CONSTANT (W3)
MARKER MW
(W3) SET-CURRENT
: W3-WORD 3 ;
FORTH-WORDLIST SET-CURRENT
MW
S" W3-WORD" (W3) SEARCH-WORDLIST 0= S" MARKER restores an unlisted wordlist head" CHECK
GET-CURRENT FORTH-WORDLIST = S" CURRENT restored after the switch" CHECK

\ -- nested markers

MARKER M1
: X1 1 ;
MARKER M2
: X2 2 ;
M2
S" X2" FORTH-WORDLIST SEARCH-WORDLIST 0= S" inner MARKER removes its definitions" CHECK
S" X1" FORTH-WORDLIST SEARCH-WORDLIST 0<> S" outer definition survives the inner MARKER" CHECK
M1
S" X1" FORTH-WORDLIST SEARCH-WORDLIST 0= S" outer MARKER removes its definitions" CHECK

CR (COUNT) @ . ." tests, " (FAILS) @ . ." failures" CR
." MARKER-TEST-DONE" CR
