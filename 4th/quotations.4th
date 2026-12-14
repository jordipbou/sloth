\ Quotations [: ;] (accepted by the Forth 200x committee)
\ They can't be written in ANS Forth: this file relies on
\ Sloth's (LATESTXT), and on an xt being a code address.

\ Inside a definition the body is compiled inline, jumped
\ over, and its address is left at run time. At interpret
\ level it's just a :NONAME definition.

[DEFINED] (LATESTXT) [IF]
[UNDEFINED] [: [IF]

: [: ( C: -- quotation-sys )
	STATE @ IF
		(LATESTXT) @
		POSTPONE AHEAD
		HERE DUP (LATESTXT) !
	ELSE
		(LATESTXT) @ :NONAME 0
	THEN
; IMMEDIATE

\ RECURSE inside a quotation calls the quotation
: ;] ( C: quotation-sys -- )
	?DUP IF
		>R
		POSTPONE EXIT
		POSTPONE THEN
		(LATESTXT) !
		R> POSTPONE LITERAL
	ELSE
		POSTPONE ;
		SWAP (LATESTXT) !
	THEN
; IMMEDIATE

[THEN]
[THEN]
