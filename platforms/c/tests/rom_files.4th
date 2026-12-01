\ Self-checking tests for the embedded image backend.
\ Each case prints "ok N - name" or "not ok N - name";
\ check_script_tests.cmake fails on any "not ok" or when
\ ROM-TEST-DONE is missing.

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

CREATE BUF 64 ALLOT
VARIABLE FID

\ A file in the image is proved by a position past its
\ end: the host backend allows it, the image one does
\ not.
: ROM-FILE? ( c-addr u -- flag )
	R/O OPEN-FILE
	0<> IF DROP FALSE EXIT THEN
	>R
	R@ FILE-SIZE DROP
	SWAP 1+ SWAP
	R@ REPOSITION-FILE
	-36 =
	R> CLOSE-FILE DROP
;

S" ans.4th" ROM-FILE? S" ans.4th is in the image" CHECK
S" tools.4th" ROM-FILE? S" tools.4th is in the image" CHECK
S" strings.4th" ROM-FILE? S" strings.4th is in the image" CHECK
S" locals.4th" ROM-FILE? S" locals.4th is in the image" CHECK
S" double.4th" ROM-FILE? S" double.4th is in the image" CHECK
S" transient.4th" ROM-FILE? S" transient.4th is in the image" CHECK
S" debug.4th" ROM-FILE? S" debug.4th is in the image" CHECK
S" theforth.net/stack/1.0.0/Stack.4th" ROM-FILE? S" the stack library is in the image" CHECK

\ Read and close an image file.
S" ans.4th" R/O OPEN-FILE ( fid ior )
DUP 0= S" ans.4th opens for reading" CHECK
DROP FID !
BUF 16 FID @ READ-FILE ( u2 ior )
0= SWAP 0> AND S" READ-FILE reads from the image" CHECK
FID @ CLOSE-FILE 0= S" a ROM file closes" CHECK

\ Image entries are read-only.
S" ans.4th" R/O OPEN-FILE DROP FID !
BUF 4 FID @ WRITE-FILE -75 = S" WRITE-FILE on a ROM file is refused" CHECK
BUF 4 FID @ WRITE-LINE -76 = S" WRITE-LINE on a ROM file is refused" CHECK
0 0 FID @ RESIZE-FILE -74 = S" RESIZE-FILE on a ROM file is refused" CHECK
FID @ CLOSE-FILE DROP

S" ans.4th" W/O OPEN-FILE NIP -69 = S" OPEN-FILE W/O on a ROM name is refused" CHECK
S" ans.4th" R/O CREATE-FILE NIP -63 = S" CREATE-FILE on a ROM name is refused" CHECK
S" ans.4th" DELETE-FILE -64 = S" DELETE-FILE on a ROM name is refused" CHECK
S" ans.4th" S" zzz.4th" RENAME-FILE -72 = S" RENAME-FILE on a ROM name is refused" CHECK

S" ans.4th" FILE-STATUS NIP 0= S" FILE-STATUS finds an image file" CHECK
S" nope.4th" FILE-STATUS NIP -38 = S" FILE-STATUS of a missing file is -38" CHECK
S" nope.4th" R/O OPEN-FILE NIP -38 = S" OPEN-FILE of a missing file is -38" CHECK

S" ans.4th" ROM-FILE? S" the image survives the failed delete" CHECK

CR (COUNT) @ . ." tests, " (FAILS) @ . ." failures" CR
." ROM-TEST-DONE" CR
