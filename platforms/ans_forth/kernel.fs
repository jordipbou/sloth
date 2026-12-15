\ Minimal host environment for the shared Sloth Forth layer.
\
\ Builds one wordlist (`kernel`) holding only the host words listed below, then
\ leaves only that wordlist in the search order. The layer's `?:` keeps the
\ words provided here and defines the rest in Forth; a reference to any host
\ word outside this wordlist is therefore an isolation failure.
\
\ The primitive-import technique is adapted from the Minimal Forth Workbench,
\ https://github.com/uho/minimal
\
\ The MIT License (MIT)
\ Copyright (c) 2015 Ulrich Hoffmann
\
\ Permission is hereby granted, free of charge, to any person obtaining a copy
\ of this software and associated documentation files (the "Software"), to deal
\ in the Software without restriction, including without limitation the rights
\ to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
\ copies of the Software, and to permit persons to whom the Software is
\ furnished to do so, subject to the following conditions:
\
\ The above copyright notice and this permission notice shall be included in all
\ copies or substantial portions of the Software.
\
\ THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
\ IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
\ FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
\ AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
\ LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
\ OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
\ SOFTWARE.

\ -- Build a wordlist whose entries alias host words ----------

: tick ( "<spaces>name" -- comp-xt exec-xt flag )
    STATE @ >R
    ] >IN @ >R  BL WORD FIND
    IF R> >IN !
        POSTPONE [  BL WORD FIND
    ELSE R> DROP
        DROP 0 0 FALSE
    THEN
    R> IF ] ELSE POSTPONE [ THEN ;

: immediate-alias ( comp-xt exec-xt "<spaces>name" -- )
    CREATE , , IMMEDIATE DOES> STATE @ IF CELL+ THEN @ EXECUTE ;

: non-immediate-alias ( comp-xt exec-xt "<spaces>name" -- )
    CREATE , , IMMEDIATE DOES> STATE @ IF CELL+ @ COMPILE, ELSE @ EXECUTE THEN ;

wordlist CONSTANT kernel

: primitive ( "<spaces>name" -- )
    get-order
        kernel 1 SET-ORDER
        >IN @ >R  tick  R> >IN !  NIP NIP
        0= IF
            forth-wordlist 1 SET-ORDER
            >IN @ >R  tick  R> >IN !  DUP 0= ABORT" primitive: ?"
            0< IF non-immediate-alias ELSE immediate-alias THEN
        ELSE
            CR BL WORD COUNT TYPE ."  is already defined."
        THEN
    SET-ORDER ;

kernel SET-CURRENT

\ -- Host primitives ----------------------------------------

\ primitive INCLUDE

\ Initial comments 
primitive REFILL
primitive DROP

\ Conditional compilation
primitive CREATE
primitive HERE
primitive !
primitive CELLS
primitive ALLOT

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
primitive DEPTH
primitive UM*
primitive INVERT
primitive >IN
primitive ;
primitive @
primitive IMMEDIATE

primitive GET-CURRENT
primitive SET-CURRENT

primitive RSHIFT
primitive AND
primitive C!
primitive CHARS
SYNONYM RECURSE RECURSE
primitive LITERAL
primitive POSTPONE
primitive DOES>

primitive AHEAD
primitive IF
primitive AGAIN
primitive UNTIL
primitive THEN
primitive ELSE
primitive BEGIN
primitive WHILE
primitive REPEAT

primitive <
primitive C@
primitive EXIT

primitive WORDLIST
primitive SEARCH-WORDLIST
primitive TRAVERSE-WORDLIST
primitive GET-ORDER
primitive SET-ORDER

primitive STATE

primitive UM/MOD

primitive THROW
primitive CATCH
primitive EXECUTE

primitive EMIT

primitive [:
primitive ;]

primitive ACCEPT
primitive BASE
primitive MARKER

primitive SLITERAL
primitive CLITERAL

primitive ENVIRONMENT?
primitive SEARCH-WORDLIST

primitive FALIGNED
primitive FLOATS
primitive SFALIGNED
primitive SFLOATS
primitive DFALIGNED
primitive DFLOATS
primitive FDEPTH
primitive F!
primitive F@
primitive D>F
primitive F>D
primitive PRECISION
primitive SET-PRECISION
primitive FSWAP
primitive F<

primitive QUIT

primitive SOURCE-ID

primitive SEE

primitive UNUSED

primitive EVALUATE

primitive (LOCAL)

primitive >BODY
primitive VALUE
primitive 2VALUE
primitive TO
primitive DEFER
primitive IS
primitive DEFER@
primitive DEFER!
primitive ACTION-OF

primitive INCLUDED

primitive LSHIFT
primitive MOVE

primitive :NONAME

primitive CS-PICK
primitive CS-ROLL

primitive COMPILE,

primitive SAVE-INPUT
primitive RESTORE-INPUT

\ File wordset
primitive R/O
primitive R/W
primitive W/O
primitive BIN
primitive CREATE-FILE
primitive OPEN-FILE
primitive CLOSE-FILE
primitive READ-LINE
primitive WRITE-LINE
primitive READ-FILE
primitive WRITE-FILE
primitive FLUSH-FILE
primitive FILE-SIZE
primitive FILE-POSITION
primitive REPOSITION-FILE
primitive RESIZE-FILE
primitive DELETE-FILE
primitive RENAME-FILE
primitive FILE-STATUS

\ Memory wordset
primitive ALLOCATE
primitive FREE
primitive RESIZE

primitive NAME>STRING
primitive NAME>COMPILE
primitive NAME>INTERPRET

\ \ Memory
\ primitive ,
\ primitive C,
\ primitive ALIGN
\ primitive ALIGNED
\ primitive CHAR+
\ primitive CELL+
\ primitive UNUSED
\ primitive MOVE
\ 
\ \ Arithmetic and logic
\ primitive LSHIFT
\ primitive UM/MOD
\ 
\ \ Compiling
\ primitive :NONAME
\ primitive COMPILE,
\ primitive [
\ primitive ]
\ primitive '
\ primitive [']
\ 
\ \ Defining
\ primitive >BODY
\ 
\ \ Input and parsing
\ primitive \
\ primitive EVALUATE
\ primitive PARSE
\ primitive PARSE-NAME
\ primitive SAVE-INPUT
\ primitive RESTORE-INPUT
\ primitive INCLUDED
\ 
\ \ Output and input device
\ primitive KEY
\ primitive KEY?
\ primitive EMIT
\ 
\ \ Exceptions and execution
\ primitive CATCH
\ primitive THROW
\ primitive EXECUTE
\ 
\ \ State and environment
\ primitive STATE
\ primitive BASE
\ primitive SOURCE-ID
\ 
\ \ Search order
\ primitive GET-ORDER
\ primitive SET-ORDER
\ primitive WORDLIST
\ 
\ \ Control structures (loops are left to the layer)
\ primitive THEN
\ primitive ELSE
\ primitive BEGIN
\ primitive WHILE
\ primitive REPEAT
\ 
\ \ Ending a session
\ primitive BYE

\ -- Install -------------------------------------------------
kernel CONSTANT FORTH-WORDLIST
kernel 1 SET-ORDER
