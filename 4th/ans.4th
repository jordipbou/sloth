REFILL For now, we can only use REFILL for comments.
DROP

REFILL -- Basic conditional compilation -------------------
DROP

CREATE (?DEFFOUND) 0 HERE ! 1 CELLS ALLOT

: ?: 
	32 WORD FIND 
	SWAP DROP 
	0 = 
	DUP
	1 +
	SOURCE SWAP DROP 
	>R DUP R> SWAP
	UM* DROP
	SWAP 1 SWAP 
	INVERT 1 + +
	+ 
	>IN !
	(?DEFFOUND) !
;

: ?\ (?DEFFOUND) @ INVERT 2 + >IN ! ; IMMEDIATE

?: \ SOURCE >IN ! DROP ; IMMEDIATE

\ End of line comments can be used now.

?: [UNDEFINED] \ ( "<sapces>name ..." -- flag )
?\		32 WORD FIND SWAP DROP 0 =
?\ ; IMMEDIATE

?: [DEFINED] \ ( "<spaces>name ..." -- flag )
?\		32 WORD FIND SWAP DROP 0 = INVERT
?\ ; IMMEDIATE

\ == Welcome to SLOTH v1.0 ANS Forth implementation ==

\ Following the ANS Forth standard, all words are defined
\ and used in upper case. 

\ First an explanation of conditional compilation as 
\ defined above:

\ ?: parses the next name and looks it up. Stores the
\ result in (?DEFFOUND) and rewrites >IN to ignore the
\ line or just ignore the first character.

\ ?\ sets >IN to 2 if (?DEFFOUND) is false and sets
\ >IN to 1 if (?DEFFOUND) is true.

\ ?\ allows extending ?: single-line conditional
\ compilation into multi-line conditional
\ compilation.

\ -- ANS and non-ANS required host primitives -------------

\ The required words to bootstrap this 2012 ANS Forth
\ implementation are:

\ TODO

\ Some of that words are not ANS and are platform dependent
\ so in order to use this file based only on ANS words the
\ next words need to be implemented also:

\ GET-CURRENT SET-CURRENT

\ and this words will not be required anymore:

\ (CURRENT)

\ -- Compilation wordlist ---------------------------------

\ Defining GET-CURRENT and SET-CURRENT here allows changing
\ between FORTH-WORDLIST and INTERNAL-WORDLIST from the
\ beginning and not overpopulate FORTH-WORDLIST.

?: GET-CURRENT (CURRENT) @ ; \ ( -- wid ) KERNEL
?: SET-CURRENT (CURRENT) ! ; \ ( wid -- ) KERNEL

FORTH-WORDLIST SET-CURRENT

\ -- Basic stack shuffling --------------------------------

?: OVER	>R DUP R> SWAP ; \ ( x1 x2 -- x1 x2 x1 )
?: ROT	>R SWAP R> SWAP ; \ ( x1 x2 x3 -- x2 x3 x1 )
?: R@	R> R> DUP SWAP >R SWAP >R ; \ ( -- x ) ( R: x -- x )
?: NIP	SWAP DROP ; \ ( x1 x2 -- x2 )

\ -- Basic arithmetic --------------------------------------

?: -	INVERT 1 + + ; \ ( n1 | u1 n2 | u2 -- n3 | u3 )
?: *	UM* DROP ; \ ( n1 | u1 n2 | u2 -- n3 | u3 )
?: 1+	1 + ; \ ( n1 | u1 -- n2 | u2 )
?: 1-	1 - ; \ ( n1 | u1 -- n2 | u2 )
?: 2*	2 * ; \ ( x1 -- x2 )
?: 2/	\ ( x1 -- x2 )
?\		DUP 1 RSHIFT SWAP -1 1 RSHIFT INVERT AND + ;

\ -- Bit\Logic --------------------------------------------

?: NEGATE	INVERT 1+ ; \ ( n1 -- n2 )
?: OR	INVERT SWAP INVERT AND INVERT ; \ ( x1 x2 -- x3 )
?: XOR \ ( x1 x2 -- x3 ) 
?\		OVER OVER INVERT AND >R SWAP INVERT AND R> OR ;

\ -- Compilation ------------------------------------------

?: ,		HERE ! 1 CELLS ALLOT ; \ ( x -- )
?: C,		HERE C! 1 CHARS ALLOT ; \ ( char -- )
?: COMPILE,	, ; \ ( x -- ) KERNEL 
?: RECURSE	\ ( -- ) KERNEL
?\		(LATESTXT) @ COMPILE, ; IMMEDIATE
?: LITERAL \ ( C: x -- ) ( -- x) KERNEL
?\		POSTPONE (LIT) , ; IMMEDIATE
?: '		32 WORD FIND DROP ; \ ( "<spaces>name" -- xt )
?: ['] \ ( "<spaces>name" -- ) ( R: -- xt ) 
?\		' POSTPONE LITERAL 
?\ ; IMMEDIATE

\ -- Variables and constants ------------------------------

?: VARIABLE CREATE 0 , ; \ ( "<spaces>name" -- ) 
?: CONSTANT CREATE , DOES> @ ; \ ( x "<spaces>name" -- ) 
?: 2VARIABLE CREATE 0 , 0 , ; \ ( "<spaces>name" -- )
?: BUFFER: \ ( u "<spaces>name" -- ; -- a-addr ) 
?\		CREATE ALLOT ;
?: VALUE \ ( x "<spaces>name" -- )
?\		CREATE 1 , , DOES> 1 CELLS + @ ;

\ -- Control structures -----------------------------------

\ This words have a good balance between simplicity and
\ usefulness. Some more complicated words (like DO/LOOP)
\ are not implemented now.

?: AHEAD \ ( C: -- orig ) ( -- ) 
?\		POSTPONE (BRANCH) HERE 0 , ; IMMEDIATE
?: AGAIN \ ( C: dest -- ) ( -- ) 
?\		POSTPONE (BRANCH) HERE - , ; IMMEDIATE
?: IF \ ( C: -- orig ) ( x -- ) 
?\		POSTPONE (?BRANCH) HERE 0 , ; IMMEDIATE
?: UNTIL \ ( C: dest -- ) ( x -- ) 
?\		POSTPONE (?BRANCH) HERE - , ; IMMEDIATE
?: THEN \ ( C: -- orig ) ( -- ) 
?\		HERE OVER - SWAP ! ; IMMEDIATE
?: ELSE \ ( C: orig1 -- orig2 ) ( -- ) 
?\		POSTPONE AHEAD SWAP POSTPONE THEN ; IMMEDIATE
?: BEGIN \ ( C: -- dest ) ( -- ) 
?\		HERE ; IMMEDIATE
?: WHILE \ ( C: dest -- orig dest ) ( x -- ) 
?\		POSTPONE IF SWAP ; IMMEDIATE
?: REPEAT \ ( C: orig dest -- ) ( -- ) 
?\		POSTPONE AGAIN POSTPONE THEN ; IMMEDIATE

\ -- Multi-line paren -------------------------------------

?: ( \ ( "ccc<paren>" -- )
?\		BEGIN
?\			BEGIN
?\				SOURCE >IN @ SWAP < WHILE
?\				>IN @ DUP 1+ >IN !
?\				CHARS + C@ ')' = IF EXIT THEN
?\			REPEAT 
?\		DROP REFILL 0 = UNTIL
?\ ; IMMEDIATE

(
	Now we can use stack comments and 
	multi-line comments!
)

\ -- Conditional compilation of variables and constants ---

?: ?VARIABLE ( "<spaces>name" -- ) ?: ;

?: ?CONSTANT ( x "<spaces>name" -- ) 
?\		32 WORD FIND SWAP DROP
?\		IF DROP SOURCE >IN ! DROP
?\		ELSE 1 >IN !
?\		THEN
?\	;

\ -- Search order -----------------------------------------

\ A wordlist is implemented as [head(word)][next(wid)]
[UNDEFINED] WORDLIST (?DEFFOUND) !
?\ VARIABLE (WORDLISTS)	\ Linked list of wordlists
?\ : WORDLIST ( -- wid )
?\		HERE				\ wid - address of this wordlist
?\		0 ,					\ wordlist head initialization
?\		(WORDLISTS) @ ,		\ wordlist next initialization
?\		DUP (WORDLISTS) !	\ store this wordlist 
?\ ;

WORDLIST CONSTANT INTERNAL-WORDLIST

\ Implementation taken from the ANS Forth Standard 
\ reference implementation, rewritten with 
\ BEGIN/WHILE/REPEAT because DO/LOOP is defined later 
\ in this file.

?: GET-ORDER ( -- wid1 ... widn n )
?\		0
?\		BEGIN DUP #ORDER @ < WHILE
?\			DUP #ORDER @ SWAP - 1-
?\			CELLS CONTEXT + @
?\			SWAP 1+
?\		REPEAT DROP
?\		#ORDER @
?\ ;

?: SET-ORDER ( wid1 ... widn n -0 )
?\		DUP -1 = IF
?\			DROP INTERNAL-WORDLIST FORTH-WORDLIST 2
?\		THEN
?\		DUP #ORDER !
?\		BEGIN DUP WHILE
?\			#ORDER @ OVER - CELLS CONTEXT +
?\			ROT SWAP !
?\			1-
?\		REPEAT DROP
?\ ;

?: ALSO ( -- ) GET-ORDER OVER SWAP 1+ SET-ORDER ;

?: DEFINITIONS ( -- ) GET-ORDER OVER SET-CURRENT SET-ORDER ;
?: FORTH ( -- ) GET-ORDER NIP FORTH-WORDLIST SWAP SET-ORDER ;
?: ONLY ( -- ) -1 SET-ORDER ;
?: PREVIOUS ( -- ) GET-ORDER NIP 1- SET-ORDER ;

INTERNAL-WORDLIST FORTH-WORDLIST 2 SET-ORDER

\ -- Some constants ---------------------------------------

-1
?CONSTANT TRUE

0
?CONSTANT FALSE

\ -- Controlling state ------------------------------------

INTERNAL-WORDLIST SET-CURRENT

?VARIABLE (PREV-STATE)

FORTH-WORDLIST SET-CURRENT

?: [ ( -- ) STATE @ (PREV-STATE) ! 0 STATE ! ; IMMEDIATE
?: ] ( -- ) (PREV-STATE) @ STATE ! ; IMMEDIATE

\ ---------------------------------------------------------

\ Now that we have conditional compilation and basic 
\ control structures, we can implement a lot of fundamental 
\ words.

\ -- Stack shuffling --------------------------------------

?: ?DUP	( x -- 0 | x x ) DUP IF DUP THEN ;
?: PICK ( u -- x)
?\		?DUP IF
?\			SWAP >R 1 - RECURSE R> SWAP
?\		ELSE
?\			DUP
?\		THEN
?\ ;

?: RDROP ( -- ) ( R: x -- ) 
?\		POSTPONE R> POSTPONE DROP ; IMMEDIATE

\ ?: RPICK ( n -- x ) ( R: xn ... x0 -- xn ... x0 )
\ ?\		DUP 0= IF DROP R> R@ SWAP >R EXIT THEN
\ ?\		>R R> ROT >R SWAP 1- RECURSE R> ROT >R 
\ ?\ ;

\ Not ANS
?: -ROT ( x1 x2 x3 -- x3 x1 x2 ) ROT ROT ;
?: TUCK ( x1 x2 -- x2 x1 x2 ) >R R@ SWAP R> ;
?: ROLL ( xu xu-1 ... x0 u -- xu-1 ... x0 xu ) 
?\		DUP IF 
?\			SWAP >R 1 - RECURSE R> SWAP EXIT 
?\		THEN DROP 
?\ ;

?: 2DROP ( x1 x2 -- ) DROP DROP ;
?: 2DUP ( x1 x2 -- x1 x2 x1 x2 ) OVER OVER ;
?: 2SWAP ( x1 x2 x3 x4 -- x3 x4 x1 x2 ) >R -ROT R> -ROT ;
?: 2OVER ( x1 x2 x3 x4 -- x1 x2 x3 x4 x1 x2 ) 
?\		>R >R 2DUP R> -ROT R> -ROT ;
\ Not ANS
?: 2NIP ( x1 x2 x3 x4 -- x3 x4 ) ROT DROP ROT DROP ;

?: 2>R ( x1 x2 -- ) ( R: -- x1 x2 ) 
?\		POSTPONE SWAP POSTPONE >R POSTPONE >R 
?\ ; IMMEDIATE

?: 2R@ ( -- x1 x2 ) ( R: x1 x2 -- x1 x2 ) 
?\		POSTPONE R> POSTPONE R> 
?\		POSTPONE SWAP POSTPONE 2DUP POSTPONE SWAP 
?\		POSTPONE >R POSTPONE >R 
?\ ; IMMEDIATE

?: 2R> ( -- x1 x2 ) ( R: x1 x2 -- ) 
?\		POSTPONE R> POSTPONE R> POSTPONE SWAP 
?\ ; IMMEDIATE

\ Not ANS
?: 2RDROP ( x1 x2 -- ) 
?\		POSTPONE R> POSTPONE R> 
?\		POSTPONE DROP POSTPONE DROP 
?\ ; IMMEDIATE

\ -- Comparisons ------------------------------------------

?: > ( n1 n2 -- flag ) SWAP < ;
\ Not ANS
?: <= ( n1 n2 -- flag ) > INVERT ;
\ Not ANS
?: >= ( n1 n2 -- flag ) < INVERT ;
?: 0= ( x -- flag ) IF 0 ELSE 0 INVERT THEN ;
?: 0> ( x -- flag ) 0 > ;
?: 0<> ( x -- flag ) 0= 0= ;
?: 0< ( x -- flag ) 0 < ;
\ Not ANS
?: NOT ( x1 -- x2 ) 0= ;
?: <> ( x1 x2 -- flag ) = INVERT ;
?: U< ( u1 u2 -- flag ) 
?\		2DUP XOR 0< IF SWAP DROP 0< ELSE - 0< THEN 
?\ ;
?: U> ( u1 u2 -- flag ) SWAP U< ;
?: WITHIN ( n1 | u1 n2 | u2 n3 | u3 -- flag ) 
?\		OVER - >R - R> U< 
?\ ; 

\ -- Platform definition ----------------------------------

\ ?: WIN64? ( -- flag ) -1 (ENVIRONMENT) 0 = ;
\ ?: WIN32? ( -- flag ) -1 (ENVIRONMENT) 1 = ;
\ ?: WINDOWS? ( -- flag ) 
\ ?\		-1 (ENVIRONMENT)
\ ?\		DUP 0 = SWAP 1 = OR
\ ?\ ;
\ ?: LINUX? ( -- flag ) -1 (ENVIRONMENT) 4 = ;

\ -- More arithmetic operations ---------------------------

?: ABS ( n -- u ) DUP 0 < IF INVERT 1+ THEN ;

?: MIN ( n1 n2 -- n3 ) 2DUP > IF SWAP THEN DROP ;
?: MAX ( n1 n2 -- n3 ) 2DUP < IF SWAP THEN DROP ;

\ Non ANS
\ ?: UMIN ( u1 u2 -- u3 ) 2DUP U< IF DROP ELSE NIP THEN ;

?: S>D ( n -- d ) DUP 0< ;
?: D>S ( d -- n ) DROP ;

\ D+, D-, DNEGATE and DABS belong to the DOUBLE wordset,
\ but they are somehow needed for numeric output of the
\ core wordset.
?: D+ ( d1|ud1 d2|ud2 -- d3|ud3 )
?\		>R >R SWAP R> DUP >R + DUP R> U< NEGATE ROT + R> + 
?\ ;
?: DNEGATE ( d1 -- d2 ) 
?\		INVERT SWAP INVERT 1 DUP ROT + DUP ROT U< NEGATE ROT + 
?\ ;
?: D- ( d1 d2 -- d3 ) DNEGATE D+ ;
?: DABS ( d -- ud ) DUP 0< IF DNEGATE THEN ;

?: M+ ( d1|ud1 n -- d2|ud2 ) S>D D+ ;

?: SM/REM ( d n1 -- n2 n3 )		\ CORE
\ Symmetric divide of double by single. Return remainder n2
\ and quotient n3.
?\		2DUP XOR >R OVER >R >R DUP 0< IF DNEGATE THEN
?\		R> ABS UM/MOD
?\		R> 0< IF SWAP NEGATE SWAP THEN
?\		R> 0< IF					\ negative quotient
?\		    NEGATE 0 OVER < 0= IF EXIT THEN
?\		    -11 THROW THEN          \ result out of range
?\		DUP 0< IF -11 THROW THEN	\ result out of range
?\ ;

\ Taken from ANS Forth Standard reference implementation
\ Floored divide of double by single. Return remainder n2
\ and quotient n3.
?: FM/MOD ( d n -- rem quot )
?\		DUP >R
?\		SM/REM
\ if the remainder is not zero and has a different sign 
\ than the divisor
?\		OVER DUP 0<> SWAP 0< R@ 0< XOR AND IF
?\			1- SWAP R> + SWAP
?\		ELSE
?\			RDROP
?\		THEN
?\ ;

?: M* ( n1 n2 -- sign )
?\		2DUP XOR >R
?\		ABS SWAP ABS UM*
?\		R> 0< IF DNEGATE THEN 
?\ ;

\ The set of division operators can be defined
\ in terms of SM/REM (symmetric division) or
\ FM/MOD (floored division). The standard allows
\ both. Sloth is based on symmetric division.
?: */MOD ( n1 n2 n3 -- n4 n5 ) >R M* R> SM/REM ;

?: / ( n1 n2 -- n3 ) 1 SWAP */MOD SWAP DROP ;
?: */ ( n1 n2 n3 -- n4 ) */MOD SWAP DROP ;
?: MOD ( n1 n2 -- n3 ) 1 SWAP */MOD DROP ;
?: /MOD	( n1 n2 -- n3 n4 ) 1 SWAP */MOD ;

\ -- Memory -----------------------------------------------

\ Not ANS
?: CELL ( -- u ) 1 CELLS ;

?: CELL+ ( a-addr1 -- a-addr2 ) 1 CELLS + ;
?: CHAR+ ( c-addr1 -- c-addr2 ) 1 CHARS + ;
\ Not ANS
?: CELL- ( a-addr1 -- a-addr2 ) 1 CELLS - ;
\ Not ANS
?: CHAR- ( c-addr1 -- c-addr2 ) 1 CHARS - ;

?: ALIGNED ( addr -- a-addr ) 
?\		CELL+ 1- 1 CELLS 1- INVERT AND 
?\ ;
?: ALIGN ( -- ) HERE ALIGNED HERE - ALLOT ;

\ Not ANS
?: 0! ( a-addr -- ) 0 SWAP ! ;
\ Not ANS
?: 1! ( a-addr -- ) 1 SWAP ! ;
?: +! ( n | u a-addr -- ) SWAP OVER @ + SWAP ! ;
\ Not ANS
?: 1+! ( a-addr -- ) DUP @ 1+ SWAP ! ;
\ Not ANS
?: 1-! ( a-addr -- ) DUP @ 1 - SWAP ! ;

?: 2! ( x1 x2 a-addr -- ) SWAP OVER ! CELL+ ! ;
?: 2@ ( a-addr -- x1 x2 ) DUP CELL+ @ SWAP @ ;

\ -- Deferred words ---------------------------------------

\ Kernel word -- header implementation dependent
?: >BODY ( xt -- a-addr ) 4 CELLS + ;

?: DEFER ( "<spaces>name" -- ) ( EX: i*x -- j*x )
?\		CREATE 1 , 0 , DOES> CELL+ @ EXECUTE ;

[UNDEFINED] TO (?DEFFOUND) !
\ SLOTH-only helper; `TO` is defined conditionally below.
\ Store into a VALUE/2VALUE/DEFER body. The first cell 
\ is the number of cells to store: 1 for VALUE/DEFER, 
\ 2 for 2VALUE.
?\ : (TO!) ( x1 [x2] a-addr -- ) 
?\		DUP @ 2 = IF CELL+ 2! ELSE CELL+ ! THEN 
?\ ;

?\ : TO
?\ ( i*x "<spaces>name" -- )
?\ ( C: "<spaces>name" -- )
?\		' >BODY
?\		STATE @ IF 
?\			POSTPONE LITERAL POSTPONE (TO!)
?\		ELSE 
?\			(TO!)
?\		THEN
?\ ; IMMEDIATE

?: IS 
?\ ( xt "<spaces>name" -- ) 
?\ ( C: "<spaces>name" -- )
?\		STATE @ IF
?\			POSTPONE TO
?\		ELSE
?\			['] TO EXECUTE
?\		THEN
?\	; IMMEDIATE

?: DEFER@	( xt1 -- xt2 ) >BODY CELL+ @ ;

?: DEFER!	( xt2 xt1 -- ) >BODY CELL+ ! ;

?: ACTION-OF 
?\ ( "<spaces>name" -- xt ) 
?\ ( C: "<spaces>name -- ) 
?\ ( RT: -- xt )
?\		STATE @ IF
?\			POSTPONE ['] POSTPONE DEFER@
?\		ELSE
?\			' DEFER@
?\		THEN
?\	; IMMEDIATE

\ -- Stack depth (needed to compile LEAVE) --------------

\ This implementation of DEPTH requires that SWAP throws an
\ exception if there are less than 2 items on the stack.
?: DEPTH ( -- +n )
?\		0 BEGIN
?\			['] SWAP CATCH 0= WHILE
?\			>R 1+
?\		REPEAT
?\		DUP 0= IF EXIT THEN
?\		DUP BEGIN
?\			?DUP WHILE
?\			1- R> -ROT
?\		REPEAT
?\	;

\ -- Forming definite loops -----------------------------

\ DO/?DO/I/J/K/LEAVE/UNLOOP/LOOP/+LOOP using only ANS
\ words. Everything is compiled inline into the current
\ definition, so RECURSE and EXIT refer to it.

\ Run time: each loop keeps ( limit index ) on its own loop
\ stack, so I J K also work in words called from the loop.
\ EXIT requires UNLOOP first.

\ Compile time: DO leaves a dest for LOOP. LEAVE compiles a
\ forward branch whose orig is moved to (LEAVES), to be
\ resolved by the matching LOOP. A 0 marks each new loop.

\ Assumption: the control-flow stack is the data stack. An
\ orig can have any size, DEPTH is used to measure it.

\ Here, a trick with the basic conditional compilation
\ is used. ?: sets a flag indicating if the word DO
\ has been defined previously or not. If it has been
\ defined, the rest of the line is discarded and all
\ the following ?\ words also discard the rest of their
\ own line.
\ But if DO has not been previously defined, ?: is
\ transformed to : and the following ?\ evaluate the
\ rest of their lines, until another ?: is found.

[UNDEFINED] DO (?DEFFOUND) !

?\ INTERNAL-WORDLIST SET-CURRENT

?\ CREATE (LEAVES) 128 CELLS ALLOT
?\ VARIABLE (LEAVES-DEPTH)
?\ 0 (LEAVES-DEPTH) !

?\ : (>LEAVES) ( x -- )
?\		(LEAVES) (LEAVES-DEPTH) @ CELLS + !
?\		1 (LEAVES-DEPTH) +! ;

?\ : (LEAVES>) ( -- x )
?\		-1 (LEAVES-DEPTH) +!
?\		(LEAVES) (LEAVES-DEPTH) @ CELLS + @ ;

\ Each entry is the cells of an orig followed by its size.
?\ : (SAVE-ORIG) ( orig n -- )
?\		DUP >R
?\		BEGIN DUP WHILE SWAP (>LEAVES) 1- REPEAT DROP
?\		R> (>LEAVES) ;

?\ : (RESOLVE-LEAVES) ( -- )
?\		BEGIN (LEAVES>) ?DUP WHILE
?\			BEGIN DUP WHILE (LEAVES>) SWAP 1- REPEAT DROP
?\			POSTPONE THEN
?\		REPEAT ;

?\ 128 CONSTANT (LOOP-CELLS)
?\ CREATE (LOOP-STACK) (LOOP-CELLS) CELLS ALLOT
?\ VARIABLE (LP)
?\ 0 (LP) !

?\ : (LTOP) ( -- a-addr ) (LOOP-STACK) (LP) @ CELLS + ;

?\ : (DO) ( limit index -- )
?\		(LP) @ (LOOP-CELLS) = IF -7 THROW THEN
?\		SWAP (LTOP) ! 1 (LP) +!
?\		(LTOP) ! 1 (LP) +! ;

?\ FORTH-WORDLIST SET-CURRENT

?\ : I ( -- n ) (LTOP) 1 CELLS - @ ;
?\ : J ( -- n ) (LTOP) 3 CELLS - @ ;
?\ : K ( -- n ) (LTOP) 5 CELLS - @ ;

?\ : UNLOOP ( -- ) -2 (LP) +! ;

\ THROW must also drop the loops it jumps out of
?\ : CATCH ( i*x xt -- j*x 0 | i*x n )
?\		(LP) @ >R CATCH R> (LP) ! ;

?\ INTERNAL-WORDLIST SET-CURRENT

\ Loop termination test taken from pForth (pf_inner.c,
\ case ID_PLUS_LOOP): the loop ends when the index crosses
\ the boundary between limit-1 and limit.
?\ : (+LOOP) ( n -- done? )
?\		I (LTOP) 2 CELLS - @ -	( n old )
?\		OVER (LTOP) 1 CELLS - +!
?\		2DUP + OVER XOR			( n old [n+old]^old )
?\		ROT ROT XOR AND 0< ;

?\ FORTH-WORDLIST SET-CURRENT

?\ : DO ( C: -- do-sys ) ( n1 n2 -- )
?\		0 (>LEAVES) POSTPONE (DO) POSTPONE BEGIN
?\ ; IMMEDIATE

?\ : LEAVE ( -- ) ( R: loop-sys -- )
?\		DEPTH >R POSTPONE AHEAD DEPTH R> - (SAVE-ORIG)
?\ ; IMMEDIATE

\ ?DO is DO followed by a LEAVE if index equals limit.
?\ : ?DO ( C: -- do-sys ) ( n1 n2 -- )
?\		0 (>LEAVES)
?\		POSTPONE 2DUP POSTPONE (DO)
?\		POSTPONE = POSTPONE IF POSTPONE LEAVE POSTPONE THEN
?\		POSTPONE BEGIN
?\ ; IMMEDIATE

?\ : +LOOP ( C: do-sys -- ) ( n -- )
?\		POSTPONE (+LOOP)
?\		POSTPONE UNTIL (RESOLVE-LEAVES) POSTPONE UNLOOP
?\ ; IMMEDIATE

?\ : LOOP ( C: do-sys -- ) ( -- )
?\		1 POSTPONE LITERAL POSTPONE +LOOP
?\ ; IMMEDIATE

\ -- Strings (from CORE wordset) --------------------------

32
?CONSTANT BL

?: CR ( -- ) 10 EMIT ;

?: SPACE ( -- ) BL EMIT ;

\ When implementing spaces, I've seen it as this:
\ begin dup while space 1- repeat drop
\ but that has the problem of doing infinite spaces
\ if, for some reason, n is negative.
?: SPACES ( n -- ) BEGIN DUP 0> WHILE SPACE 1- REPEAT DROP ;

?: COUNT ( c-addr1 -- c-addr2 u )
?\		DUP CHAR+ SWAP C@ 
?\ ;

?: BOUNDS ( c-addr1 u -- c-addr2 c-addr1 ) OVER + SWAP ;

[UNDEFINED] PAD (?DEFFOUND) !
?\ CREATE PAD 256 ALLOT

?: FILL ( c-addr u char -- ) 
?\		-ROT BEGIN 
?\			DUP 0> WHILE 
?\			>R 2DUP C! CHAR+ R> 1- 
?\		REPEAT 
?\		DROP DROP DROP 
?\ ;

?: ERASE ( c-addr n -- ) 1 CHARS / 0 FILL ;

?: BLANK ( c-addr u -- ) BL FILL ;

\ Implementation from ANS Forth standard comment
?: TYPE ( c-addr u -- ) 
?\		DUP 0> IF 
?\			0 ?DO COUNT EMIT LOOP DROP
?\		ELSE DROP DROP
?\		THEN ;

[UNDEFINED] ACCEPT (?DEFFOUND) !

?\ : (RETURN-KEY) ( -- n ) -2 (ENVIRONMENT) ;
?\ : (DELETE-KEY) ( -- n ) -3 (ENVIRONMENT) ;

?\ : ACCEPT ( c-addr +n1 -- +n2 )
?\		CHARS BOUNDS ( c-addr2 c-addr1 )
?\		2DUP - >R
?\		BEGIN ( c-addr2 c-addr1 )
?\			2DUP <> WHILE
?\			KEY DUP (RETURN-KEY) <> WHILE
?\			DUP (DELETE-KEY) = IF
?\				2DUP - R@ <> IF
?\					DROP
?\					8 EMIT 32 EMIT 8 EMIT
?\					CHAR-	
?\				THEN
?\			ELSE
?\				DUP 31 > IF
?\					DUP EMIT
?\					OVER C!
?\					CHAR+
?\				THEN
?\			THEN
?\		REPEAT 
?\			DROP ( drop key value ) 
?\			SPACE ( add one space for clarity )
?\		THEN
?\		- R> SWAP -
\ Ensure that ACCEPT returns the number of chars (not bytes)
?\		1 CHARS /
?\ ;

\ -- Numeric output ---------------------------------------

\ UD/MOD is needed by #, but I don't really know what it does.
?: UD/MOD	>R 0 R@ UM/MOD R> SWAP >R UM/MOD R> ;

\ This should be used with [UNDEFINED]

?VARIABLE HLD
?\ CREATE <HOLD 256 CHARS DUP ALLOT <HOLD + CONSTANT HOLD>
   
?: <# ( -- ) HOLD> HLD ! ;
?: HOLD	( c -- ) HLD @ 1 CHARS - DUP HLD ! C! ;

?: # ( d1 -- d2 ) 
?\		BASE @ UD/MOD ROT 9 OVER < IF 7 + THEN 48 + HOLD 
?\ ;
?: #S ( d1 -- d2 ) BEGIN # OVER OVER OR 0= UNTIL ;
?: #> ( d -- c-addr len ) DROP DROP HLD @ HOLD> OVER - 1 CHARS / ;

   
?: SIGN	( n -- ) 0 < IF 45 HOLD THEN ;
   
?: UD.R ( d n -- ) >R <# #S #> R> OVER - SPACES TYPE ;
?: UD.		0 UD.R SPACE ;
?: U.R ( u n -- ) 0 SWAP UD.R ;
?: U. ( u -- ) 0 UD. ;
?: D.R ( d n -- )
?\		>R SWAP OVER DABS 
?\		<# #S ROT SIGN #> 
?\		R> OVER - SPACES TYPE 
?\ ;
?: D.		0 D.R SPACE ;
?: .R ( n1 n2 -- ) >R DUP 0 < R> D.R ;
?: . ( n -- ) DUP 0 < D. ;
   
?: ? ( addr -- ) @ . ;

\ Taken from SwapForth that indicates taken from standard
?: HOLDS ( addr u -- )
\ ?\		BEGIN DUP WHILE 1- 2DUP + C@ HOLD REPEAT 2DROP
?\		BEGIN DUP WHILE 1- 2DUP CHARS + C@ HOLD REPEAT 2DROP
?\ ;

\ -- Definitions ------------------------------------------

1
?CONSTANT HIDDEN-FLAG

2
?CONSTANT IMMEDIATE-FLAG

\ Non ANS - PLATFORM DEPENDENT
?: NAME>LINK ( nt -- nt ) @ ;

\ Non ANS - PLATFORM DEPENDENT
?: NAME>XT ( nt -- xt ) CELL+ @ ;

\ PLATFORM DEPENDENT
?: NAME>INTERPRET ( nt -- xt | 0 )
	\ Returns the xt; the 0 case for undefined interpretation semantics
	\ is untested. See GUIDE.md, "Known gaps".
	NAME>XT
;
\ PLATFORM DEPENDENT
?: NAME>STRING ( nt -- c-addr u ) 2 CELLS + CHAR+ COUNT ;

\ Non ANS - PLATFORM DEPENDENT
?: NAME>FLAGS ( nt -- n ) 2 CELLS + C@ ;

\ Non ANS
?: HIDDEN? ( nt -- flag ) NAME>FLAGS HIDDEN-FLAG AND ;
\ Non ANS
?: IMMEDIATE? ( nt -- flag ) NAME>FLAGS IMMEDIATE-FLAG AND ;

\ -- Search order -----------------------------------------

?: ORDER ( -- )
?\		CR GET-ORDER DUP . 0 ?DO . LOOP CR
?\		GET-CURRENT . CR
?\ ;

\ -- Markers ----------------------------------------------

[UNDEFINED] MARKER (?DEFFOUND) !

\ MARKER creates a word that stores how to delete all
\ definitions created after it from dictionary,
\ including itself: HERE, the wordlist registry, each
\ wordlist head, CURRENT and the search order.

?\ VARIABLE (MARKER) \ HERE while defining, body while running
?\ VARIABLE (MARKER-NT) \ marker name token, to exclude it from its head

\ FORTH-WORDLIST has no link cell, so it is
\ the fixed prelude of the (head, wid) pair list.

?\ : (MARKER-PAIR) ( wid -- next )
?\		DUP @ DUP (MARKER-NT) @ = IF @ THEN , DUP , CELL+ @
?\ ;

?\ : (MARKER-PAIRS) ( -- m )
?\		0 (WORDLISTS) @
?\		BEGIN DUP WHILE CELL+ @ SWAP 1+ SWAP REPEAT
?\		DROP 1 +
?\ ;

?\ : (MARKER-STORE-PAIRS) ( -- )
?\		FORTH-WORDLIST (MARKER-PAIR) DROP
?\		(WORDLISTS) @ BEGIN DUP WHILE (MARKER-PAIR) REPEAT DROP
?\ ;

?\ : DO-MARKER ( a -- )
?\		(MARKER) !
?\		(MARKER) @ CELL+ @ (WORDLISTS) !
?\		(MARKER) @ 2 CELLS + @ SET-CURRENT
?\		(MARKER) @ 3 CELLS + @ DUP #ORDER !
?\		(MARKER) @ 4 CELLS + SWAP 0 ?DO
?\			DUP @ CONTEXT I CELLS + ! CELL+
?\		LOOP DROP
?\		(MARKER) @ 3 CELLS + @ 5 + CELLS (MARKER) @ +
?\		(MARKER) @ 3 CELLS + @ 4 + CELLS (MARKER) @ + @
?\		0 ?DO
?\			DUP @ OVER CELL+ @ ! 2 CELLS +
?\		LOOP DROP
?\		(MARKER) @ @ HERE - ALLOT
?\ ;

?\ : MARKER ( "<spaces>name" -- )
?\		HERE (MARKER) !
?\		CREATE
?\		(MARKER) @ ,
?\		(WORDLISTS) @ ,
?\		GET-CURRENT ,
?\		#ORDER @ DUP , 0 ?DO CONTEXT I CELLS + @ , LOOP
?\		GET-CURRENT @ (MARKER-NT) !
?\		(MARKER-PAIRS) ,
?\		(MARKER-STORE-PAIRS)
?\		DOES> DO-MARKER
?\ ;

\ -- CASE/OF/ENDOF ----------------------------------------

?: CS-PICK ( C: destu ... orig0 | dest0 -- destu ... orig0 | dest0 destu ) ( S: u -- ) 
?\		PICK ;

?: CS-ROLL ( C: origu | destu origu-1 | destu-1 ... orig0 | dest0 -- origu-1 | destu-1 ... orig0 | dest0 origu | destu ) ( S: u -- ) 
?\		ROLL ;

0 CONSTANT CASE IMMEDIATE
: OF ( #of -- orig #of+1 / x -- )
    1+ >R
    POSTPONE OVER POSTPONE =
    POSTPONE IF POSTPONE DROP
    R>
; IMMEDIATE
: ENDOF ( orig1 #of -- orig2 #of )
    >R POSTPONE AHEAD 1 CS-ROLL POSTPONE THEN R>
; IMMEDIATE
: ENDCASE ( orig1..orign #of -- )
    POSTPONE DROP 0 ?DO POSTPONE THEN LOOP
; IMMEDIATE

\ -- From string wordset (needed for /SOURCE and SLITERAL) -

\ Adapted from Minimal Forth to use CHARS instead of memory
\ units.
?: /STRING ( c-addr1 u1 n -- c-addr2 u2 )
?\		SWAP OVER - >R CHARS + R>
?\ ;

\ -- Parsing ----------------------------------------------

?: /SOURCE ( -- c-addr n )
?\		SOURCE >IN @ /STRING DUP 0< IF DROP 0 THEN 
?\ ; 

\ Here three words for parsing are implemented, resembling
\ numeric output.

?: <P ( -- c-addr n ) /SOURCE ;
?: *P ( -?- )
?\		>R BEGIN 
?\			/SOURCE NIP WHILE 
?\			/SOURCE DROP C@ R@ EXECUTE WHILE 
?\			>IN 1+! 
?\		REPEAT THEN 
?\		R> DROP 
?\ ;
?: P> ( -?- ) 
?\		/SOURCE NIP DUP >R - R> IF 
?\			>IN 1+! 
?\		THEN 
?\ ;

GET-CURRENT INTERNAL-WORDLIST SET-CURRENT

\ Character tests for *P
?: (IN-STRING?) ( char c -- char flag )
?\		OVER OVER 10 <> >R <> R> AND ;
?: (BLANK?) ( c -- flag ) BL <= ;
?: (NOT-BLANK?) ( c -- flag ) BL > ;

SET-CURRENT

?: PARSE ( char "ccc<char>" -- c-addr u )
?\		<P ROT ['] (IN-STRING?) *P DROP P> 
?\ ;

?: CHAR ( "<spaces>name" -- char ) BL PARSE DROP C@ ; 
?: [CHAR] ( "<spaces>name" -- char ) ( -- char )
?\		CHAR POSTPONE LITERAL 
?\ ; IMMEDIATE 

?: PARSE-NAME ( "<spaces>name<space>" -- c-addr u )
?\		['] (BLANK?) *P <P ['] (NOT-BLANK?) *P P> 
?\ ;

\ -- CMOVE from strings wordset (required by SLITERAL) ----

\ Implementation taken from SwapForth, but modified to
\ use CHARS <> 1
?: CMOVE ( c-addr1 c-addr2 u -- )
?\		CHARS BOUNDS ROT >R
?\		BEGIN
?\		    2DUP XOR
?\		WHILE
?\		    R@ C@ OVER C!
?\			R> CHAR+ >R
?\			CHAR+
?\		REPEAT
?\		R> DROP 2DROP
?\ ;

\ -- Combinators ------------------------------------------

\ Removes n from the data stack, executes xt and restores n
?: DIP ( n xt -- n ) SWAP >R EXECUTE R> ;

\ Applies xt1 to n1, then applies xt2 to n2
?: BI* ( n1 n2 xt1 xt2 -- ) ['] DIP DIP EXECUTE ;

\ Applies xt to n1 and then applies xt to n2
?: BI@ ( n1 n2 xt -- ) DUP BI* ;

\ -- Finding words ----------------------------------------

?: LETTER>UPPER ( char -- char )
?\		DUP 97 123 WITHIN IF
?\			32 -
?\		THEN
?\ ;

?: CASE-INSENSITIVE-= ( char char -- ) 
?\		['] LETTER>UPPER BI@ = 
?\ ;

?: CASE-INSENSITIVE-COMPARE ( c-addr1 u1 c-addr2 u2 -- flag )
?\		ROT OVER = IF
?\			CHARS BOUNDS ( c-addr1 c-addr2 c-addr2+u ) DO
?\				I C@ OVER C@ CASE-INSENSITIVE-= 0= IF
?\					DROP FALSE UNLOOP EXIT
?\				THEN
?\				CHAR+
?\			1 CHARS +LOOP
?\			DROP TRUE
?\		ELSE
?\			DROP DROP DROP FALSE
?\		THEN
?\ ;

?: WORDLIST-LATEST ( wid -- nt ) @ ;

?: FIND-NAME-IN ( c-addr u wid -- nt | 0 )
?\		?DUP 0= IF
?\			DROP DROP 0
?\		ELSE
?\			WORDLIST-LATEST >R BEGIN
?\				R@ WHILE
?\				R@ NAME>STRING
?\				2OVER CASE-INSENSITIVE-COMPARE IF
?\					DROP DROP R> EXIT
?\				THEN
?\				R> NAME>LINK >R
?\			REPEAT
?\			2DROP R>
?\		THEN
?\ ;

?: SEARCH-WORDLIST ( c-addr u wid -- 0 | xt 1 | xt -1 )
?\		FIND-NAME-IN DUP IF
?\			DUP NAME>XT SWAP
?\			IMMEDIATE? IF 1 ELSE -1 THEN
?\		THEN

?\ ;

?: TRAVERSE-WORDLIST ( i*x xt wid -- j*x )
?\		@ 2>R BEGIN ( R: xt latest )
?\			R@ WHILE
?\			2R@ SWAP EXECUTE IF
?\				R> NAME>LINK >R
?\			ELSE
?\				2R> 2DROP EXIT
?\			THEN
?\		REPEAT
?\		2R> 2DROP
?\ ;

\ -- ANS Forth conditional compilation --------------------

\ Implementation of [IF] [ELSE] [THEN] by ruv, as seen in:
\ https://forth-standard.org/standard/tools/BracketELSE

WORDLIST DUP 
CONSTANT BRACKET-FLOW-WL 
GET-CURRENT SWAP SET-CURRENT

?: [IF]		1+ ; \ ( level1 -- level2 )
?: [ELSE]	DUP 1 = IF 1- THEN ; \ ( level1 -- level2 )
?: [THEN]	1- ; \ ( level1 -- level2 )

SET-CURRENT

?: [ELSE] \ ( -- )
?\		1 BEGIN 
?\			BEGIN 
?\				PARSE-NAME DUP WHILE
?\				BRACKET-FLOW-WL SEARCH-WORDLIST IF 
?\					EXECUTE DUP 0= IF DROP EXIT THEN
?\				THEN
?\			REPEAT 
?\			2DROP REFILL 0= 
?\		UNTIL 
?\		DROP
?\ ; IMMEDIATE

?: [THEN]	; IMMEDIATE \ ( -- )

?: [IF]		0= IF POSTPONE [ELSE] THEN ; IMMEDIATE \ ( flag -- )

\ -- Stack visualization ----------------------------------

[UNDEFINED] .S [IF]
: .S ( -- )
	'<' EMIT DEPTH 0 0 D.R '>' EMIT SPACE
	DEPTH 0 > IF
		DEPTH 0 DO
			DEPTH 1- I - PICK .
		LOOP
	THEN
;
[THEN]

\ == String literals ======================================

INTERNAL-WORDLIST SET-CURRENT

[UNDEFINED] S" (?DEFFOUND) !
?\ CREATE (SBUF) 256 CHARS ALLOT
?\ VARIABLE (SBUF-POS)
?\ 0 (SBUF-POS) !
?\ 256 CONSTANT (SBUF-MAX-LENGTH)

FORTH-WORDLIST SET-CURRENT
 
\ SLITERAL and CLITERAL add a 0 to the end of the string
\ literal to make it more interoperable with the C 
\ implementation.
\ Zero end has to be checked always but if the literal
\ has it there's no need to copy to a temp buffer.

\ -- SLITERAL from strings wordset (required by S") -------

?: SLITERAL ( c-addr1 u -- ) ( -- c-addr2 u )
?\		POSTPONE (STRING) DUP ,
?\		HERE OVER CHARS ALLOT
?\		SWAP CMOVE
?\		0 C,	\ Zero ended string literal
?\		ALIGN
?\ ; IMMEDIATE

GET-CURRENT INTERNAL-WORDLIST SET-CURRENT

\ This is the equivalent of SLITERAL but for counted
\ strings
?: CLITERAL ( c-addr1 u -- ) ( -- c-addr2 )
?\		POSTPONE (CSTRING) DUP C,
?\		HERE OVER CHARS ALLOT
?\		SWAP CMOVE
?\		0 C,	\ Zero ended string literal
?\		ALIGN
?\ ; IMMEDIATE

SET-CURRENT

\ The following definitions will have an end-of-line
\ comment with a quote to not break syntax highlighting.

?: S" ( "ccc<quote>" -- ) ( -- c-addr u )	\ "
?\		34 PARSE STATE @ IF 
?\			POSTPONE SLITERAL 
?\		ELSE
\ Copy the string to the end of the string buffer if it
\ fits, if not copy to the beginning overwriting the content.
\ The buffer has enough space for two 80 characters strings, 
\ as required by the standard.
?\			(SBUF)
?\			OVER (SBUF-MAX-LENGTH) (SBUF-POS) @ - < IF
?\				(SBUF-POS) @ CHARS +
?\				OVER (SBUF-POS) @ + (SBUF-POS) !
?\			ELSE
?\				0 (SBUF-POS) !
?\			THEN
?\			OVER >R >R
?\			R@ SWAP CMOVE
?\			R> R>
?\		THEN 
?\ ; IMMEDIATE 

\ Compile-only; interpretation semantics are undefined in ANS.
?: C" ( "ccc<quote>" -- ) ( -- c-addr )		\ "
?\		34 PARSE POSTPONE CLITERAL
?\ ; IMMEDIATE

?: ." ( "ccc<quote>" -- ) ( -- ) \ "
?\		34 PARSE STATE @ IF 
?\			POSTPONE SLITERAL POSTPONE TYPE 
?\		ELSE 
?\			TYPE 
?\		THEN 
?\ ; IMMEDIATE 

?: .( ( "ccc<paren>" -- )
?\		')' PARSE TYPE
?\ ; IMMEDIATE

\ == Number conversion ====================================

\ DIGIT Taken from pFORTH
\ Convert a single character to a number in the given base.
?: DIGIT   ( char base -- n true | char false )
?\		>R
\ convert lower to upper
?\		DUP [CHAR] a < NOT
?\		IF
?\			[CHAR] a - [CHAR] A +
?\		THEN
?\		
?\		DUP DUP [CHAR] A 1- >
?\		IF [CHAR] A - [CHAR] 9 + 1+
?\		ELSE ( CHAR CHAR )
?\			DUP [CHAR] 9 >
?\			IF
?\				( BETWEEN 9 AND A IS BAD )
?\				DROP 0 ( TRIGGER ERROR BELOW )
?\			THEN
?\		THEN
?\		[CHAR] 0 -
?\		DUP R> <
?\		IF DUP 1+ 0>
?\			IF NIP TRUE
?\			ELSE DROP FALSE
?\			THEN
?\		ELSE DROP FALSE
?\		THEN
?\ ;

\ >NUMBER taken from pForth
?: >NUMBER ( ud1 c-addr1 u1 -- ud2 c-addr2 u2 , convert till bad char , CORE )
?\		>R
?\		BEGIN
?\			R@ 0>    \ ANY CHARACTERS LEFT?
?\			IF
?\				DUP C@ BASE @
?\				DIGIT ( UD1 C-ADDR , N TRUE | CHAR FALSE )
?\				IF
?\					TRUE
?\				ELSE
?\					DROP FALSE
?\				THEN
?\			ELSE
?\				FALSE
?\			THEN
?\		WHILE ( -- UD1 C-ADDR N  )
?\			SWAP >R  ( -- UD1LO UD1HI N  )
?\			SWAP  BASE @ ( -- UD1LO N UD1HI BASE  )
?\			UM* DROP ( -- UD1LO N UD1HI*BASELO  )
?\			ROT  BASE @ ( -- N UD1HI*BASELO UD1LO BASE )
?\			UM* ( -- N UD1HI*BASELO UD1LO*BASELLO UD1LO*BASELHI )
?\			D+  ( -- UD2 )
?\			R> CHAR+     \ INCREMENT CHAR*
?\			R> 1- >R  \ DECREMENT COUNT
?\		REPEAT
?\		R>
?\ ;

\ -- Facility -----------------------------------------------

\ Adapted from SwapForth

?: AT-XY ( u1 u2 ) \ cursor to column u1, row u2
?\		27 EMIT '[' EMIT	\ Control sequence introducer
?\		1+ 0 U.R
?\		';' EMIT
?\		1+ 0 U.R
?\		'H' EMIT
?\ ;

?: PAGE ( -- ) \ clear the screen (RIS)
?\		27 EMIT 99 EMIT
?\ ;

\ -- COMPARE from strings wordset (require by ENVIRONMENT?)

\ COMPARE implementation taken from SwapForth

GET-CURRENT INTERNAL-WORDLIST SET-CURRENT

?: COMPARE-SAME? ( c-addr1 c-addr2 u -- -1|0|1 )
?\		CHARS BOUNDS ?DO
?\			I C@ OVER C@ - ?DUP IF
?\				0> 2* 1+
?\				NIP UNLOOP EXIT
?\			THEN
?\			CHAR+
?\		1 CHARS +LOOP
?\		DROP 0
?\ ;

SET-CURRENT

?: COMPARE ( c-addr1 u1 c-addr2 u2 -- n )
?\		ROT 2DUP SWAP - >R          \ ca1 ca2 u2 u1  r: u1-u2
?\		MIN COMPARE-SAME? ?DUP
?\		IF R> DROP EXIT THEN
?\		R> DUP IF 0< 2* 1+ THEN 
?\ ;


\ -- Environment queries ----------------------------------

[UNDEFINED] ENVIRONMENT? [IF]
: ENVIRONMENT? ( c-addr u -- false | i*x true )
	2DUP S" /COUNTED-STRING" COMPARE 0= IF
		2DROP 0 (ENVIRONMENT) -1
	ELSE 2DUP S" /HOLD" COMPARE 0= IF
		2DROP 1 (ENVIRONMENT) -1
	ELSE 2DUP S" /PAD" COMPARE 0= IF
		2DROP 2 (ENVIRONMENT) -1
	ELSE 2DUP S" ADDRESS-UNIT-BITS" COMPARE 0= IF
		2DROP 3 (ENVIRONMENT) -1
	ELSE 2DUP S" FLOORED" COMPARE 0= IF
		2DROP 4 (ENVIRONMENT) -1
	ELSE 2DUP S" MAX-CHAR" COMPARE 0= IF
		2DROP 5 (ENVIRONMENT) -1
	ELSE 2DUP S" MAX-D" COMPARE 0= IF
		2DROP 6 (ENVIRONMENT) -1
	ELSE 2DUP S" MAX-N" COMPARE 0= IF
		2DROP 7 (ENVIRONMENT) -1
	ELSE 2DUP S" MAX-U" COMPARE 0= IF
		2DROP 8 (ENVIRONMENT) -1
	ELSE 2DUP S" MAX-UD" COMPARE 0= IF
		2DROP 9 (ENVIRONMENT) -1
	ELSE 2DUP S" RETURN-STACK-CELLS" COMPARE 0= IF
		2DROP 10 (ENVIRONMENT) -1
	ELSE 2DUP S" STACK-CELLS" COMPARE 0= IF
		2DROP 11 (ENVIRONMENT) -1
	ELSE 2DUP S" FLOATING-STACK" COMPARE 0= IF
		2DROP 12 (ENVIRONMENT) DUP -1 = IF DROP 0 ELSE -1 THEN
\ Obsolescent environmental queries
	ELSE 2DUP S" FLOATING" COMPARE 0= IF
		2DROP 100 (ENVIRONMENT) -1
\ Custom environmental queries
	ELSE 2DUP S" PLATFORM" COMPARE 0= IF
		2DROP -1 (ENVIRONMENT) -1
	ELSE
		2DROP FALSE
	THEN THEN THEN THEN THEN THEN THEN THEN THEN
	THEN THEN THEN THEN THEN THEN
;
[THEN]

\ -- Structures -------------------------------------------

\ Structure implementation taken from ANS Forth standard

?: BEGIN-STRUCTURE  ( "<spaces>name" -- addr 0 ) ( -- size )
?\		CREATE
?\			HERE 0 0 ,      \ mark stack, lay dummy
?\		DOES> @             \ -- rec-len
?\ ;

?: +FIELD  ( n <"name"> -- ; Exec: addr -- 'addr )
?\		CREATE OVER , +
?\		DOES> @ +
?\ ;

\ Cell field
?: FIELD: ( n1 "name" -- n2 ; addr1 -- addr2 )
?\		ALIGNED 1 CELLS +FIELD 
?\ ;

\ Char field
?: CFIELD: ( n1 "name" -- n2 ; addr1 -- addr2 )
\ CFIELD: is a character field; no alignment.
?\		1 CHARS +FIELD 
?\ ;

S" FLOATING-STACK" ENVIRONMENT? [IF] DROP

\ Floating point fields
?: FFIELD: ( n1 "name" -- n2 ; addr1 -- addr2 )
?\		FALIGNED 1 FLOATS +FIELD 
?\ ;
?: SFFIELD: ( n1 "name" -- n2 ; addr1 -- addr2 )
?\		SFALIGNED 1 SFLOATS +FIELD 
?\ ;
?: DFFIELD: ( n1 "name" -- n2 ; addr1 -- addr2 )
?\		DFALIGNED 1 DFLOATS +FIELD 
?\ ;

[THEN]

?: END-STRUCTURE ( addr n -- )
?\		SWAP !           \ set len 
?\ ;

\ \ -- THROW/CATCH ------------------------------------------
\ 
\ \ Although THROW and CATCH are primitive words, they only
\ \ store the stack pointer, the return stack pointer and
\ \ the instruction pointer.
\ 
\ \ All the buffer pointers and information depend on the
\ \ implementation (not as much on the low level context) so
\ \ here CATCH is rewritten reusing original CATCH but also
\ \ saving buffer information.
\ 
\ \ No optional definition (?:) used here.
\ : CATCH ( i*x xt -- j*x 0 | i*x n )
\ 	(IBUF) @ >R	>IN @ >R (ILEN) @ >R
\ 	(SOURCE-ID) @ >R (SOURCE-POS) @ >R
\ 	CATCH DUP IF
\ 		\ An exception has been thrown, restore input
\ 		R> (SOURCE-POS) ! R> (SOURCE-ID) !
\ 		R> (ILEN) ! R> >IN ! R> (IBUF) ! 
\ 	ELSE
\ 		\ No exception, just remove items from return stack
\ 		R> DROP R> DROP R> DROP R> DROP R> DROP
\ 	THEN
\ ;

\ -- QUIT -------------------------------------------------

\ Kernel word
[UNDEFINED] INTERPRET [DEFINED] (INTERPRET) AND [IF]
DEFER INTERPRET
(INTERPRET) @ IS INTERPRET
[THEN]

[UNDEFINED] QUIT [IF]

INTERNAL-WORDLIST SET-CURRENT

S" FLOATING-STACK" ENVIRONMENT? [IF] DROP
: PRINT-FDEPTH ( -- ) 
	FDEPTH 0 > IF SPACE ." f:" FDEPTH . THEN
;
[ELSE]
: PRINT-FDEPTH ( -- ) ;
[THEN]

FORTH-WORDLIST SET-CURRENT

\ Kernel word
: QUIT
		(EMPTY-RETURN-STACK)
		0 (SOURCE-ID) !		\ Set source to user input device
		POSTPONE [
		BEGIN
			REFILL
		WHILE
			['] INTERPRET CATCH
			CASE
				0 OF STATE @ 0= IF 
						."  OK" 
						DEPTH 0 > IF SPACE DEPTH . THEN
						PRINT-FDEPTH
					ELSE
						." Compiling"
					THEN CR 
				ENDOF
				POSTPONE [
				-1 OF ENDOF
				-2 OF ENDOF
				( default ) DUP ." Exception # " . CR
			ENDCASE
		REPEAT 
		BYE
;

[THEN]

\ -- Exceptions -------------------------------------------

?: ABORT ( i*x -- ) ( R: j*x -- ) -1 THROW ;

[UNDEFINED] ABORT" [IF] \ " for correct syntax highlighting

INTERNAL-WORDLIST SET-CURRENT

: (ABORT") ( n c-addr u -- )
	ROT 0= IF
		2DROP
	ELSE
		TYPE -2 THROW
	THEN
;

FORTH-WORDLIST SET-CURRENT

: ABORT"
	POSTPONE S"
	POSTPONE (ABORT")
; IMMEDIATE

[THEN]

\ -- Adjusting BASE ---------------------------------------

?: DECIMAL	10 BASE ! ; \ ( -- )
?: HEX		16 BASE ! ; \ ( -- )

\ -- S\" --------------------------------------------------

\ Implementation taken from 
\ http://www.forth200x.org/escaped-strings.html

DECIMAL

[UNDEFINED] S\" [IF] \ " comment added for syntax
\ S\" helper.
: c+!           \ c c-addr --
\ *G Add character C to the contents of address C-ADDR.
  tuck c@ + swap c!
;

: addchar       \ char string --
\ *G Add the character to the end of the counted string.
\ Modified adding CHARS to correctly manage the cases where
\ CHAR <> BYTE
  tuck count CHARS + c!
  1 swap c+!
;

: append        \ c-addr u $dest --
\ *G Add the string described by C-ADDR U to the counted string at
\ ** $DEST. The strings must not overlap.
  >r
\ Modified adding CHARS to correctly manage the cases where
\ CHAR <> BYTE
 tuck  r@ count CHARS +  swap cmove    \ add source to end
  r> c+!                                \ add length to count
;

: extract2H	\ c-addr len -- c-addr' len' u
\ *G Extract a two-digit hex number in the given base from the
\ ** start of the string, returning the remaining string
\ ** and the converted number.
  base @ >r  hex
  0 0 2over drop 2 >number 2drop drop
  >r  2 /string  r>
  r> base !
;

create EscapeTable      \ -- addr
\ *G Table of translations for \a..\z.
        7 c,	\ \a BEL (Alert)
        8 c,	\ \b BS  (Backspace)
   char c c,    \ \c
   char d c,    \ \d
       27 c,	\ \e ESC (Escape)
       12 c,	\ \f FF  (Form feed)
   char g c,    \ \g
   char h c,    \ \h
   char i c,    \ \i
   char j c,    \ \j
   char k c,    \ \k
       10 c,	\ \l LF  (Line feed)
   char m c,    \ \m
       10 c,    \ \n (Unices only)
   char o c,    \ \o
   char p c,    \ \p
   char " c,    \ \q "   (Double quote)
       13 c,	\ \r CR  (Carriage Return)
   char s c,    \ \s
        9 c,	\ \t HT  (horizontal tab}
   char u c,    \ \u
       11 c,	\ \v VT  (vertical tab)
   char w c,    \ \w
   char x c,    \ \x
   char y c,    \ \y
        0 c,	\ \z NUL (no character)

create CRLF$    \ -- addr ; CR/LF as counted string
	2 c,  13 c,  10 c,

: addEscape	\ c-addr len dest -- c-addr' len'
\ *G Add an escape sequence to the counted string at dest,
\ ** returning the remaining string.
  over 0=                               \ zero length check
  if  drop  exit  then
  >r                                    \ -- caddr len ; R: -- dest
  over c@ [char] x = if                 \ hex number?
    1 /string extract2H r> addchar  exit
  then
  over c@ [char] m = if                 \ CR/LF pair
    1 /string  13 r@ addchar  10 r> addchar  exit
  then
  over c@ [char] n = if                 \ CR/LF pair? (Windows/DOS only)
    1 /string  crlf$ count r> append  exit
  then
  over c@ [char] a [char] z 1+ within if
\ Modified adding CHARS to correctly manage the cases where
\ CHAR <> BYTE
    over c@ [char] a - CHARS EscapeTable + c@  r> addchar
  else
    over c@ r> addchar
  then
  1 /string
;

: parse\"	\ c-addr len dest -- c-addr' len'
\ *G Parses a string up to an unescaped '"', translating '\'
\ ** escapes to characters. The translated string is a
\ ** counted string at *\i{dest}.
\ ** The supported escapes (case sensitive) are:
\ *D \a      BEL          (alert)
\ *D \b      BS           (backspace)
\ *D \e      ESC (not in C99)
\ *D \f      FF           (form feed)
\ *D \l      LF (ASCII 10)
\ *D \m      CR/LF pair - for HTML etc.
\ *D \n      newline - CRLF for Windows/DOS, LF for Unices
\ *D \q      double-quote
\ *D \r      CR (ASCII 13)
\ *D \t      HT (tab)
\ *D \v      VT
\ *D \z      NUL (ASCII 0)
\ *D \"      double-quote
\ *D \xAB    Two char Hex numerical character value
\ *D \\      backslash itself
\ *D \       before any other character represents that character
  dup >r  0 swap c!                     \ zero destination
  begin                                 \ -- caddr len ; R: -- dest
    dup
   while
    over c@ [char] " <>                 \ check for terminator
   while
    over c@ [char] \ = if               \ deal with escapes
      1 /string r@ addEscape
    else                                \ normal character
      over c@ r@ addchar  1 /string
    then
  repeat then
  dup                                   \ step over terminating "
  if 1 /string  then
  r> drop
;

\ The tests on filetest.fth from forth2012-test-suite
\ require two different buffers for strings. Both S" and S\".
\ As originally here there was only one buffer, it did not 
\ pass the tests.
\ This has been modified to allow two buffers.

variable (CURRENT-POCKET) 0 (CURRENT-POCKET) !

create pocket  \ -- addr
\ *G A tempory buffer to hold processed string.
\    This would normally be an internal system buffer.

s" /COUNTED-STRING" environment? 0= [if] 256 [then]
\ Modified adding CHARS to correctly manage the cases where
\ CHAR <> BYTE
CHARS 1 chars + allot

create pocket2
s" /COUNTED-STRING" environment? 0= [if] 256 [then]
\ Modified adding CHARS to correctly manage the cases where
\ CHAR <> BYTE
CHARS 1 chars + allot

: CHANGE-POCKET ( -- )
	1 (CURRENT-POCKET) @ - (CURRENT-POCKET) !
;

: GET-POCKET ( u -- caddr )
	(CURRENT-POCKET) @ IF pocket2 ELSE pocket THEN
;

\ This word has been modified to deal with two different
\ string buffers.

: readEscaped
\ \ *G Parses an escaped string from the input stream according to
\ \ ** the rules of *\fo{parse\"} above, returning the address
\ \ ** of the translated counted string in *\fo{POCKET}.
	change-pocket
	source >in @ /string tuck		\ -- len caddr len
	get-pocket parse\" nip
	- >in +!
	get-pocket
;

: S\"           \ "string" -- caddr u
\ *G As *\fo{S"}, but translates escaped characters using
\ ** *\fo{parse\"} above.
  readEscaped count  state @
  if  postpone sliteral  then
; IMMEDIATE
[THEN]

\ == FLOATING POINT WORD SET ==============================

S" FLOATING-STACK" ENVIRONMENT? [IF] DROP

INTERNAL-WORDLIST SET-CURRENT
	
?: F, (	F: r -- ) HERE F! 1 FLOATS ALLOT ;
	
FORTH-WORDLIST SET-CURRENT
	
?: FVARIABLE ( "<spaces>name" -- ) CREATE 0E F, ;
?: FCONSTANT ( "<spaces>name" -- ) ( F: r -- ) CREATE F, DOES> F@ ;

?: S>F ( n -- ) ( F: -- r ) S>D D>F ;
?: F>S ( -- n ) ( F: r -- ) F>D D>S ;

[UNDEFINED] SET-PRECISION [IF]

: PRECISION ( -- n ) (PRECISION) @ ;

: SET-PRECISION ( u -- ) (PRECISION) ! ;

[THEN]

?: F> ( -- flag ) ( F: r1 r2 -- ) FSWAP F< ;
?: F0> ( -- flag ) ( F: r -- ) 0E F> ;

[THEN]

\	\ ** Non ANS code *****************************************
\	
\	?: NOOP ;
\	
\	\ -- Dataflow combinators ---------------------------------
\	
\	?: DIP ( n xt -- n ) SWAP >R EXECUTE R> ;
\	?: 2DIP ( n1 n2 xt -- n1 n2 ) -ROT 2>R EXECUTE 2R> ;
\	
\	?: KEEP ( n xt[ n -- i*x ] -- i*x n ) OVER >R EXECUTE R> ;
\	
\	[UNDEFINED] 2KEEP [IF]
\	: 2KEEP ( n1 n2 xt -- n1 n2 ) 
\		2 PICK 2 PICK 2>R EXECUTE 2R>
\	;
\	[THEN]
\	
\	\ -- Looping/Iterator combinators -------------------------
\	
\	INTERNAL-WORDLIST SET-CURRENT 
\	VARIABLE __TIMES-XT__
\	
\	FORTH-WORDLIST SET-CURRENT
\	\ Looping combinator
\	: TIMES ( n xt -- )
\		__TIMES-XT__ @ >R
\		__TIMES-XT__ !
\		0 ?DO
\			__TIMES-XT__ @ EXECUTE
\		LOOP
\		R> __TIMES-XT__ !
\	;
\	
\	[UNDEFINED] ITER [IF]
\	\ Cell based array iterator over items
\	: ITER ( addr u xt -- ) 
\		-ROT CELLS BOUNDS DO
\			>R I @ R@ EXECUTE R> CELL
\		+LOOP DROP 
\	;
\	[THEN]
\	
\	[UNDEFINED] ITER/ADDR [IF]
\	\ Cell based array iterator over items address
\	: ITER/ADDR	( addr u xt -- ) 
\		SWAP [: DUP >R KEEP CELL+ R> ;] TIMES 2DROP 
\	;
\	[THEN]
\	
\	[UNDEFINED] -ITER/ADDR [IF]
\	\ Cell based reverse array iterator over items address
\	: -ITER/ADDR ( addr u xt -- )
\		OVER 2>R 1- CELLS + 2R> 
\		[: DUP >R KEEP CELL- R> ;] TIMES 
\		2DROP 
\	;
\	[THEN]
\	
\	[UNDEFINED] ITER-UNTIL [IF]
\	\ Executes xt for each item of the array. 
\	\ If executing xt over some item returns true, 
\	\ leaves the loop and returns -1
\	\ else it ends the loop and returns 0
\	: ITER-UNTIL ( addr u xt -- ) 
\		-ROT CELLS BOUNDS ?DO 
\			I @	SWAP 
\			DUP >R EXECUTE R> 
\			SWAP ?DUP IF 
\				NIP UNLOOP EXIT 
\			THEN 
\			CELL 
\		+LOOP 
\		DROP 0
\	;
\	[THEN]
\	
\	\ -- Software stacks --------------------------------------
\	
\	\ Additional stacks
\	
\	[UNDEFINED] STACK: [IF]
\	
\	: STACK: ( u "name" -- ) 
\		CREATE DUP , 0 , CELLS ALLOT DOES> 2 CELLS + 
\	; 
\	
\	: >STACK ( x sid -- ) 
\		[: DUP CELL- @ CELLS + ! ;] KEEP CELL- 1+! 
\	;
\	
\	: STACK> ( sid -- x ) 
\		DUP CELL- 1-! DUP CELL- @ CELLS + @ 
\	;
\	
\	: @STACK ( u sid -- ) 
\		DUP CELL- @ ROT 1+ - CELLS + 
\	;
\	
\	: SET-STACK ( xn .. x1 n sid -- )
\		[: SWAP [: ! ;] ITER/ADDR ;] 2KEEP CELL- ! 
\	;
\	
\	: GET-STACK ( sid -- xn .. x1 n ) 
\		DUP CELL- @ [: [: @ ;] -ITER/ADDR ;] KEEP 
\	;
\	
\	: ITER-STACK-UNTIL ( xt sid -- flag ) 
\		DUP CELL- @ ROT ITER-UNTIL 
\	;
\	
\	[THEN]
\	
\	\ -- Recognizer based interpreter -------------------------
\	
\	[UNDEFINED] RECOGNIZE [IF]
\	
\	17 stack: (FORTH-RECOGNIZERS)
\	
\	: SET-RECOGNIZERS ( xtn ... xt1 n -- ) 
\		(FORTH-RECOGNIZERS) SET-STACK 
\	;
\	
\	: GET-RECOGNIZERS ( -- xtn ... xt1 n ) 
\		(FORTH-RECOGNIZERS) GET-STACK 
\	;
\	
\	: +RECOGNIZER ( xt -- ) 
\		(FORTH-RECOGNIZERS) >STACK 
\	;
\	
\	: -RECOGNIZER ( -- ) 
\		(FORTH-RECOGNIZERS) STACK> DROP 
\	;
\	
\	\ Taken from theforth.net/recognizers package
\	
\	: RECTYPE: ( xt-int xt-comp xt-post "<spaces>name" -- )
\		CREATE SWAP ROT , , , 
\	;
\	
\	\ Default recognizer (word not found)
\	:NONAME TYPE -13 THROW ; 
\	DUP 
\	DUP 
\	RECTYPE: RECTYPE-NULL
\	
\	: (RECOGNIZE) ( addr u xt -- addr len 0 | i*x rtok -1 )
\		2KEEP ROT DUP RECTYPE-NULL = IF DROP 0 ELSE NIP NIP -1 THEN 
\	;
\	
\	: RECOGNIZE ( addr u rid -- rtok | rnull ) 
\		['] (RECOGNIZE) ( addr u rid 'recognize )
\		SWAP ( addr u 'recognize rid )
\		ITER-STACK-UNTIL 0= IF 
\			RECTYPE-NULL 
\		THEN 
\	;
\	
\	\ WORD recognizer
\	
\	' EXECUTE ' COMPILE, ' POSTPONE RECTYPE: RECTYPE-WORD
\	' EXECUTE ' EXECUTE ' COMPILE, RECTYPE: RECTYPE-IMM
\	
\	: REC-FIND ( c-addr len -- xt addr1 | addr2 )
\	 	FIND-NAME ?DUP IF
\			DUP IMMEDIATE? IF
\				NAME>XT RECTYPE-IMM
\			ELSE
\				NAME>XT RECTYPE-WORD
\			THEN
\		ELSE
\			RECTYPE-NULL
\		THEN
\	;
\	
\	' REC-FIND +RECOGNIZER
\	
\	INCLUDE recognizers/2.1.0/rec-num.4th
\	
\	' REC-NUM +RECOGNIZER
\		
\	?: @EXECUTE @ ?dup if execute then ;
\	
\	\ Taken from SwiftForth
\	: RECOGNIZERS-BASED-INTERPRET
\		BEGIN \ ?STACK -- check stack?
\			PARSE-NAME DUP WHILE
\			(FORTH-RECOGNIZERS) RECOGNIZE
\			STATE @ CELLS + @EXECUTE
\		REPEAT 2DROP
\	;
\	
\	' RECOGNIZERS-BASED-INTERPRET IS INTERPRET
\	
\	[THEN]

\ Kernel word -- not used at all in this file but
\ part of CORE and FILE wordsets.
?: SOURCE-ID (SOURCE-ID) @ ; \ ( -- 0 | -1 | fileid )

: CREATE-NAME ( c-addr u -- )
		DUP >R
		S" CREATE " PAD SWAP CMOVE
		PAD 7 CHARS + SWAP CMOVE
		STATE @
		0 STATE !
		PAD R> 7 +
		EVALUATE
		STATE !
;

\ -- Including source code --------------------------------

VARIABLE (HOST-INCLUDED)
VARIABLE (INCLUDED-FILES)
VARIABLE (INCLUDED-NODE)
VARIABLE (INCLUDED-CADDR)
VARIABLE (INCLUDED-LEN)
0 (INCLUDED-FILES) !

' INCLUDED (HOST-INCLUDED) !

: (RECORD-INCLUDED) ( c-addr u -- node )
	ALIGN
	DUP >R
	HERE >R
	(INCLUDED-FILES) @ ,
	DUP ,
	HERE SWAP CMOVE
	R> DUP (INCLUDED-FILES) !
	R> ALLOT
	ALIGN
;

: (INCLUDED?) ( c-addr u -- flag )
	(INCLUDED-LEN) ! (INCLUDED-CADDR) !
	(INCLUDED-FILES) @ (INCLUDED-NODE) !
	BEGIN
		(INCLUDED-NODE) @ WHILE
			(INCLUDED-CADDR) @ (INCLUDED-LEN) @
			(INCLUDED-NODE) @ DUP CELL+ @
			OVER 2 CELLS +
			SWAP ROT DROP
			CASE-INSENSITIVE-COMPARE IF
				TRUE EXIT
			THEN
			(INCLUDED-NODE) @ @ (INCLUDED-NODE) !
	REPEAT
	FALSE
;

: INCLUDED ( i*x c-addr u -- j*x )
	2DUP (INCLUDED?) IF
		(HOST-INCLUDED) @ EXECUTE
	ELSE
		2DUP 2>R
		(HOST-INCLUDED) @ EXECUTE
		2R> (RECORD-INCLUDED) DROP
	THEN
;

: INCLUDE ( i*x "name" -- j*x ) PARSE-NAME INCLUDED ;
: REQUIRED ( i*x c-addr u -- j*x )
	2DUP (INCLUDED?) IF
		2DROP
	ELSE
		INCLUDED
	THEN
;
: REQUIRE ( i*x "name" -- j*x ) PARSE-NAME REQUIRED ;

INCLUDE tools.4th
INCLUDE strings.4th
INCLUDE locals.4th
INCLUDE double.4th
