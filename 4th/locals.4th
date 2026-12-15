\ Portable {: ... :} on top of the standard word (LOCAL)

\ A host without (LOCAL) gets SLOTH's own implementation
[UNDEFINED] (LOCAL) [IF]
\ (LOCAL) and TO for SLOTH. Uses SLOTH internals: only for
\ hosts without (LOCAL). {: is defined in locals.4th.

\ The word LOCALS| has not been implemented as is obsolescent.

\ Transient memory is used to compile the code of locals
\ and free that memory on semicolon.

REQUIRE transient.4th

GET-CURRENT INTERNAL-WORDLIST SET-CURRENT

16 CONSTANT (MAX-LOCALS)
VARIABLE (LOCALS-USED) 0 (LOCALS-USED) !

\ The locals stack holds the locals of all active words, so
\ it's bigger than the maximum number of locals per word.
256 CONSTANT (LOCALS-STACK-SIZE)
CREATE (LOCALS-STACK) (LOCALS-STACK-SIZE) CELLS ALLOT
VARIABLE (LOCALS-DEPTH) 0 (LOCALS-DEPTH) !

: >L ( x -- ) ( L: -- x )
	(LOCALS-DEPTH) @ (LOCALS-STACK-SIZE) = IF -5 THROW THEN
	(LOCALS-STACK) (LOCALS-DEPTH) @ CELLS + !
	1 (LOCALS-DEPTH) +! ;
: L> ( -- ) ( L: x -- )
	(LOCALS-DEPTH) @ 0= IF -6 THROW THEN
	-1 (LOCALS-DEPTH) +! ;

\ Index 0 is the top of the locals stack
: (L-ADDR) ( n -- a-addr )
	(LOCALS-DEPTH) @ 1- SWAP - CELLS (LOCALS-STACK) + ;
: (L@) ( n -- x ) (L-ADDR) @ ;
: (L!) ( x n -- ) (L-ADDR) ! ;

\ (LOCAL-DOES>) is executed when a local is found without
\ a TO.
\ It compiles code to access the local stack at the index
\ that the defined local points to.

: (LOCAL-DOES>)
	@
	(LOCALS-USED) @ 1-
	SWAP -
	POSTPONE LITERAL
	POSTPONE (L@)
;

\ Lays down a new local, run thru ON-TRANSIENT
: (NEW-LOCAL) ( c-addr u -- ) CREATE-NAME (LOCALS-USED) @ , ;

SET-CURRENT

\ (LOCAL) creates a new local on transient memory with the
\ string passed as the name, sets its DOES> to (LOCAL-DOES>)
\ and sets the flag IMMEDIATE on the new created word to
\ allow the word to compile itself thru DOES>
\ The newly created local is added to the locals wordlist.

\ If 0 0 is passed on the stack (no more locals), then
\ this word compiles code to move from the data stack to
\ the locals stack.

: (LOCAL) ( c-addr u -- )
	?DUP 0<> IF
		GET-CURRENT >R (LOCALS-WORDLIST) @ SET-CURRENT
		['] (NEW-LOCAL) ON-TRANSIENT IMMEDIATE
		(LOCALS-USED) @ 1+ (LOCALS-USED) !
		['] (LOCAL-DOES>) (DOES)
		R> SET-CURRENT
	ELSE
		(LOCALS-USED) @ 0 ?DO
			POSTPONE >L
		LOOP
		DROP
	THEN
;

\ As locals here are implemented as a stack and not as values,
\ TO needs to be modified to work correctly with the locals
\ stack.

\ TO now searches for the word in the locals wordlist to
\ differentiate locals from non locals.
\ If its a local it compiles code to put data on the stack
\ at the index indicated by the value of the local.
\ If its not a local just duplicates original TO functionality,
\ although code is rewritten because now parsing has been done
\ before to check if the word is in locals wordlist.

: TO ( i*x "<spaces>name" -- )
	32 WORD DUP COUNT
	(LOCALS-WORDLIST) @ SEARCH-WORDLIST IF
		NIP >BODY @
		(LOCALS-USED) @ 1-
		SWAP -
		STATE @ IF
 			POSTPONE LITERAL
 			POSTPONE (L!)
 		ELSE
 			(L!)
		THEN
	ELSE
		FIND DROP >BODY
		STATE @ IF
			POSTPONE LITERAL POSTPONE (TO!)
		ELSE
			(TO!)
		THEN
	THEN
; IMMEDIATE

\ Implementation of ENVIRONMENT? as required by locals wordset

: ENVIRONMENT? ( c-addr u -- false | i*x true )
	2DUP S" #LOCALS" COMPARE 0= IF
		2DROP (MAX-LOCALS) -1
	ELSE
		ENVIRONMENT?
	THEN
;

\ : :NONAME DOES> and ; have to be rewritten to allow
\ the use of locals.

\ At start of a compilation with : :NONAME or DOES> ,
\ transient space is reserved for the locals-wordlist and
\ also to compile a new word for each local. A transient
\ marker is set.

\ That transient memory will be freed at the end of the
\ compilation, on ; or DOES> .

\ (COLON-TMARKER) is used to store the transient marker.

GET-CURRENT INTERNAL-WORDLIST SET-CURRENT

VARIABLE (COLON-TMARKER)

: ALLOT-LOCALS-WL ( -- )
	1 CELLS TALLOT DUP
	0 SWAP !
	(LOCALS-WORDLIST) !
;
: SET-TMARKER ( -- ) TMARK (COLON-TMARKER) ! ;

: FREE-LOCALS-WL ( -- ) 0 (LOCALS-WORDLIST) ! 0 (LOCALS-USED) ! ;
: RESET-TMARKER ( -- ) (COLON-TMARKER) @ TFREE ;

SET-CURRENT

: : ( -- TADDR ) SET-TMARKER ALLOT-LOCALS-WL : ;
: :NONAME ( -- TADDR ) SET-TMARKER ALLOT-LOCALS-WL :NONAME ;
: ; ( TADDR -- )
	(LOCALS-USED) @ 0 ?DO
		POSTPONE L>
	LOOP
	POSTPONE ;
	FREE-LOCALS-WL
	RESET-TMARKER
; IMMEDIATE

\ DOES> acts both as a ; and then a :
: DOES> ( TADDR1 -- TADDR2 )
	(LOCALS-USED) @ 0 ?DO POSTPONE L> LOOP
	FREE-LOCALS-WL
	RESET-TMARKER
	POSTPONE DOES>
	SET-TMARKER
	ALLOT-LOCALS-WL
; IMMEDIATE
[THEN]

\ A host with its own {: keeps it
[UNDEFINED] {: [IF]

: (:}?) ( c-addr u -- c-addr u flag )
	DUP 0= ABORT" {: without :}"
	2DUP S" :}" COMPARE 0= ;

\ Discard the outputs comment, up to and including :}
: (SKIP-OUTPUTS) ( c-addr u -- )
	BEGIN (:}?) 0= WHILE 2DROP PARSE-NAME REPEAT 2DROP ;

\ Each level of recursion holds one name and declares it on
\ the way back, so (LOCAL) gets the last name first, as
\ needed. flag is true after |
: (LOCAL-NAMES) ( flag "name ... :}" -- )
	PARSE-NAME
	(:}?) IF 2DROP DROP EXIT THEN
	2DUP S" --" COMPARE 0= IF (SKIP-OUTPUTS) DROP EXIT THEN
	2DUP S" |" COMPARE 0= IF 2DROP DROP -1 RECURSE EXIT THEN
	ROT DUP IF 0 POSTPONE LITERAL THEN
	RECURSE
	(LOCAL) ;

: {: ( "name ... :}" -- )
	0 (LOCAL-NAMES)  0 0 (LOCAL) ; IMMEDIATE

[THEN]


\  \ SLOTH Implementation of Locals wordset
\  
\  \ The word LOCALS| has not been implemented as is obsolescent.
\  
\  \ Transient memory is used to compile the code of locals
\  \ and free that memory on semicolon.
\  
\  REQUIRE transient.4th
\  
\  GET-CURRENT INTERNAL-WORDLIST SET-CURRENT
\  
\  16 CONSTANT (MAX-LOCALS)
\  VARIABLE (LOCALS-USED) 0 (LOCALS-USED) !
\  
\  \ The locals stack holds the locals of all active words, so
\  \ it's bigger than the maximum number of locals per word.
\  256 CONSTANT (LOCALS-STACK-SIZE)
\  CREATE (LOCALS-STACK) (LOCALS-STACK-SIZE) CELLS ALLOT
\  VARIABLE (LOCALS-DEPTH) 0 (LOCALS-DEPTH) !
\  
\  : >L ( x -- ) ( L: -- x )
\  	(LOCALS-DEPTH) @ (LOCALS-STACK-SIZE) = IF -5 THROW THEN
\  	(LOCALS-STACK) (LOCALS-DEPTH) @ CELLS + !
\  	1 (LOCALS-DEPTH) +! ;
\  : L> ( -- ) ( L: x -- )
\  	(LOCALS-DEPTH) @ 0= IF -6 THROW THEN
\  	-1 (LOCALS-DEPTH) +! ;
\  
\  \ Index 0 is the top of the locals stack
\  : (L-ADDR) ( n -- a-addr )
\  	(LOCALS-DEPTH) @ 1- SWAP - CELLS (LOCALS-STACK) + ;
\  : (L@) ( n -- x ) (L-ADDR) @ ;
\  : (L!) ( x n -- ) (L-ADDR) ! ;
\  
\  \ (LOCAL-DOES>) is executed when a local is found without
\  \ a TO.
\  \ It compiles code to access the local stack at the index
\  \ that the defined local points to.
\  
\  : (LOCAL-DOES>)
\  	@ 
\  	(LOCALS-USED) @ 1- 
\  	SWAP - 
\  	POSTPONE LITERAL
\  	POSTPONE (L@)
\  ;
\  
\  \ Lays down a new local, run thru ON-TRANSIENT
\  : (NEW-LOCAL) ( c-addr u -- ) CREATE-NAME (LOCALS-USED) @ , ;
\  
\  SET-CURRENT
\  
\  \ (LOCAL) creates a new local on transient memory with the
\  \ string passed as the name, sets its DOES> to (LOCAL-DOES>)
\  \ and sets the flag IMMEDIATE on the new created word to
\  \ allow the word to compile itself thru DOES>
\  \ The newly created local is added to the locals wordlist.
\  
\  \ If 0 0 is passed on the stack (no more locals), then
\  \ this word compiles code to move from the data stack to
\  \ the locals stack.
\  
\  : (LOCAL) ( c-addr u -- )
\  	?DUP 0<> IF
\  		GET-CURRENT >R (LOCALS-WORDLIST) @ SET-CURRENT
\  		['] (NEW-LOCAL) ON-TRANSIENT IMMEDIATE
\  		(LOCALS-USED) @ 1+ (LOCALS-USED) !
\  		['] (LOCAL-DOES>) (DOES)
\  		R> SET-CURRENT
\  	ELSE
\  		(LOCALS-USED) @ 0 ?DO
\  			POSTPONE >L
\  		LOOP
\  		DROP
\  	THEN
\  ;
\  
\  \ As locals here are implemented as a stack and not as values,
\  \ TO needs to be modified to work correctly with the locals
\  \ stack.
\  
\  \ TO now searches for the word in the locals wordlist to 
\  \ differentiate locals from non locals. 
\  \ If its a local it compiles code to put data on the stack
\  \ at the index indicated by the value of the local.
\  \ If its not a local just duplicates original TO functionality,
\  \ although code is rewritten because now parsing has been done
\  \ before to check if the word is in locals wordlist.
\  
\  : TO ( i*x "<spaces>name" -- )
\  	32 WORD DUP COUNT 
\  	(LOCALS-WORDLIST) @ SEARCH-WORDLIST IF
\  		NIP >BODY @
\  		(LOCALS-USED) @ 1-
\  		SWAP -
\  		STATE @ IF
\   			POSTPONE LITERAL
\   			POSTPONE (L!)
\   		ELSE
\   			(L!)
\  		THEN
\  	ELSE
\  		FIND DROP >BODY
\  		STATE @ IF
\  			POSTPONE LITERAL POSTPONE (TO!)
\  		ELSE
\  			(TO!)
\  		THEN
\  	THEN
\  ; IMMEDIATE
\  
\  GET-CURRENT INTERNAL-WORDLIST SET-CURRENT
\  
\  \ This is the reference implementation of {: as seen on:
\  \ https://forth-standard.org/standard/locals/bColon
\  
\  12345 CONSTANT undefined-value
\  
\  : match-or-end? ( c-addr1 u1 c-addr2 u2 -- f )
\     2 PICK 0= >R COMPARE 0= R> OR ;
\  
\  : scan-args
\     \ 0 c-addr1 u1 -- c-addr1 u1 ... c-addrn un n c-addrn+1 un+1
\     BEGIN
\       2DUP S" |" match-or-end? 0= WHILE
\       2DUP S" --" match-or-end? 0= WHILE
\       2DUP S" :}" match-or-end? 0= WHILE
\       ROT 1+ PARSE-NAME
\     AGAIN THEN THEN THEN ;
\  
\  : scan-locals
\     \ n c-addr1 u1 -- c-addr1 u1 ... c-addrn un n c-addrn+1 un+1
\     2DUP S" |" COMPARE 0= 0= IF
\       EXIT
\     THEN
\     2DROP PARSE-NAME
\     BEGIN
\       2DUP S" --" match-or-end? 0= WHILE
\       2DUP S" :}" match-or-end? 0= WHILE
\       ROT 1+ PARSE-NAME
\       POSTPONE undefined-value
\     AGAIN THEN THEN ;
\  
\  : scan-end ( c-addr1 u1 -- c-addr2 u2 )
\     BEGIN
\       2DUP S" :}" match-or-end? 0= WHILE
\       2DROP PARSE-NAME
\     REPEAT ;
\  
\  : define-locals ( c-addr1 u1 ... c-addrn un n -- )
\     0 ?DO
\       (LOCAL)
\     LOOP
\     0 0 (LOCAL) 
\  ;
\  
\  SET-CURRENT
\  
\  : {: ( -- )
\     0 PARSE-NAME
\     scan-args scan-locals scan-end
\     2DROP define-locals
\  ; IMMEDIATE
\  
\  \ Implementation of ENVIRONMENT? as required by locals wordset
\  
\  : ENVIRONMENT? ( c-addr u -- false | i*x true )
\  	2DUP S" #LOCALS" COMPARE 0= IF
\  		2DROP (MAX-LOCALS) -1
\  	ELSE
\  		ENVIRONMENT?
\  	THEN
\  ;
\  
\  \ : :NONAME DOES> and ; have to be rewritten to allow 
\  \ the use of locals.
\  
\  \ At start of a compilation with : :NONAME or DOES> ,
\  \ transient space is reserved for the locals-wordlist and
\  \ also to compile a new word for each local. A transient
\  \ marker is set.
\  
\  \ That transient memory will be freed at the end of the
\  \ compilation, on ; or DOES> .
\  
\  \ (COLON-TMARKER) is used to store the transient marker.
\  
\  GET-CURRENT INTERNAL-WORDLIST SET-CURRENT
\  
\  VARIABLE (COLON-TMARKER)
\  
\  : ALLOT-LOCALS-WL ( -- ) 
\  	1 CELLS TALLOT DUP
\  	0 SWAP !
\  	(LOCALS-WORDLIST) ! 
\  ;
\  : SET-TMARKER ( -- ) TMARK (COLON-TMARKER) ! ;
\  
\  : FREE-LOCALS-WL ( -- ) 0 (LOCALS-WORDLIST) ! 0 (LOCALS-USED) ! ;
\  : RESET-TMARKER ( -- ) (COLON-TMARKER) @ TFREE ;
\  
\  SET-CURRENT
\  
\  : : ( -- TADDR ) SET-TMARKER ALLOT-LOCALS-WL : ; 
\  : :NONAME ( -- TADDR ) SET-TMARKER ALLOT-LOCALS-WL :NONAME ;
\  : ; ( TADDR -- ) 
\  	(LOCALS-USED) @ 0 ?DO
\  		POSTPONE L>
\  	LOOP
\  	POSTPONE ; 
\  	FREE-LOCALS-WL 
\  	RESET-TMARKER 
\  ; IMMEDIATE
\  
\  \ DOES> acts both as a ; and then a :
\  : DOES> ( TADDR1 -- TADDR2 )
\  	(LOCALS-USED) @ 0 ?DO POSTPONE L> LOOP
\  	FREE-LOCALS-WL
\  	RESET-TMARKER
\  	POSTPONE DOES> 
\  	SET-TMARKER 
\  	ALLOT-LOCALS-WL
\  ; IMMEDIATE
