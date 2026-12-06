
LIFE    START 0

. ==========================================
. INITIALIZATION
. ==========================================

INIT    LDA   WIDTH
        MUL   HEIGHT
        STA   CELLS

. Clear BUFFER_A (one byte per cell)

        LDT   CELLS
        CLEAR X
        LDA   #0

INITLP  +STCH BUFFER_A,X
        TIXR  T
        JLT   INITLP

. ==========================================
. INITIALIZE GLIDER
. ==========================================

. Cell (1,0)

        LDA   #1
        RMO   A,X
        LDA   #1
        +STCH BUFFER_A,X

. Cell (2,1)

        LDA   WIDTH
        ADD   #2
        RMO   A,X
        LDA   #1
        +STCH BUFFER_A,X

. Cell (0,2)

        LDA   WIDTH
        MUL   TWO
        RMO   A,X
        LDA   #1
        +STCH BUFFER_A,X

. Cell (1,2)

        LDA   WIDTH
        MUL   TWO
        ADD   #1
        RMO   A,X
        LDA   #1
        +STCH BUFFER_A,X

. Cell (2,2)

        LDA   WIDTH
        MUL   TWO
        ADD   #2
        RMO   A,X
        LDA   #1
        +STCH BUFFER_A,X

        LDA   #0
        STA   SRCSEL

. Log startup

        LDA   #MSG_START
        STA   MSGPTR
        JSUB  PUTS

. Display initial glider before first generation

        J     COPYDISP


. ==========================================
. GENERATION
. SRCSEL = 0: A -> B
. SRCSEL = 1: B -> A
. ==========================================

GEN     LDA   #0
        STA   ROW
        STA   IDX

ROWLP   LDA   ROW
        COMP  HEIGHT
        JEQ   GENEND
        JGT   GENEND

        LDA   #0
        STA   COL


. ==========================================
. CELL LOOP
. ==========================================

CELLLP  LDA   IDX
        RMO   A,X
        JSUB  READCELL
        STA   CUR

        LDA   #0
        STA   NEIGH


. ==========================================
. CALCULATE ROW BOUNDARIES
. ==========================================

        LDA   ROW
        COMP  #0
        JEQ   RLOW

        SUB   #1
        J     RLOWDONE

RLOW    LDA   ROW

RLOWDONE
        STA   NROW

        LDA   ROW
        ADD   #1
        COMP  HEIGHT
        JLT   RHIGH

        LDA   HEIGHT
        SUB   #1

RHIGH   STA   NREND


. ==========================================
. CALCULATE COLUMN BOUNDARIES
. ==========================================

        LDA   COL
        COMP  #0
        JEQ   CLOW

        SUB   #1
        J     CLOWDONE

CLOW    LDA   COL

CLOWDONE
        STA   NCOL

        LDA   COL
        ADD   #1
        COMP  WIDTH
        JLT   CHIGH

        LDA   WIDTH
        SUB   #1

CHIGH   STA   NCEND


. ==========================================
. NEIGHBOR ROW LOOP
. ==========================================

NROWLP  LDA   NROW
        COMP  NREND
        JGT   CALCEND

. Reset first neighbor column

        LDA   COL
        COMP  #0
        JEQ   NCINIT

        SUB   #1
        J     NCINITDONE

NCINIT  LDA   COL

NCINITDONE
        STA   NCOL


. ==========================================
. NEIGHBOR COLUMN LOOP
. ==========================================

NCOLLP  LDA   NCOL
        COMP  NCEND
        JGT   NEXTROW

. Skip current cell

        LDA   NROW
        COMP  ROW
        JEQ   AAA1

        J     CHECKNB

AAA1    LDA   NCOL
        COMP  COL
        JEQ   SKIPNB


. Calculate index = NROW * WIDTH + NCOL

CHECKNB LDA   NROW
        MUL   WIDTH
        ADD   NCOL
        RMO   A,X

        JSUB  READCELL

        COMP  #1
        JEQ   AAA2

        J     SKIPNB

AAA2    LDA   NEIGH
        ADD   #1
        STA   NEIGH


SKIPNB  LDA   NCOL
        ADD   #1
        STA   NCOL

        J     NCOLLP


. ==========================================
. NEXT NEIGHBOR ROW
. ==========================================

NEXTROW LDA   NROW
        ADD   #1
        STA   NROW

        J     NROWLP


. ==========================================
. APPLY GAME OF LIFE RULES
. ==========================================

CALCEND
        LDA   CUR
        COMP  #1
        JEQ   AAA3

        J     DEAD

. Alive: survives with 2 or 3 neighbors

AAA3    LDA   NEIGH
        COMP  #2
        JEQ   MAKEONE

        COMP  #3
        JEQ   MAKEONE

        J     MAKEZERO

. Dead: becomes alive with 3 neighbors

DEAD    LDA   NEIGH
        COMP  #3
        JEQ   MAKEONE


MAKEZERO
        LDA   #0
        J     WRITEVAL

MAKEONE LDA   #1


WRITEVAL
        STA   NEWVAL


. ==========================================
. WRITE DESTINATION BUFFER
. ==========================================

        LDA   IDX
        RMO   A,X

        LDA   SRCSEL
        COMP  #0
        JEQ   WRITEB

. SRCSEL = 1: write to BUFFER_A

        LDA   NEWVAL
        +STCH BUFFER_A,X

        J     WRITEDONE

. SRCSEL = 0: write to BUFFER_B

WRITEB  LDA   NEWVAL
        +STCH BUFFER_B,X


WRITEDONE


. ==========================================
. NEXT CELL
. ==========================================

        LDA   IDX
        ADD   #1
        STA   IDX

        LDA   COL
        ADD   #1
        STA   COL

        COMP  WIDTH
        JLT   CELLLP


. ==========================================
. NEXT ROW
. ==========================================

        LDA   ROW
        ADD   #1
        STA   ROW

        J     ROWLP


. ==========================================
. GENERATION COMPLETE
. ==========================================

GENEND
        LDA   #MSG_STEP
        STA   MSGPTR
        JSUB  PUTS

        LDA   SRCSEL
        COMP  #0
        JEQ   TOGGLE1

        LDA   #0
        STA   SRCSEL

        J     COPYDISP

TOGGLE1
        LDA   #1
        STA   SRCSEL


. ==========================================
. COPY VALID BUFFER TO RGB888 FRAMEBUFFER
.
. Each pixel:
.   Byte 0 = Red
.   Byte 1 = Green
.   Byte 2 = Blue
.
. Alive = RGB(255,255,255)
. Dead  = RGB(0,0,0)
. ==========================================

COPYDISP
        LDA   #MSG_COPY_START
        STA   MSGPTR
        JSUB  PUTS

        LDA   #0
        STA   IDX


. ==========================================
. FRAMEBUFFER CELL LOOP
. ==========================================

COPYLP
. Read source cell

        LDA   IDX
        RMO   A,X

        JSUB  READCELL
        STA   CUR


. Calculate framebuffer offset:
. offset = IDX * 3

        LDA   IDX
        MUL   THREE
        RMO   A,X


. Determine pixel color

        LDA   CUR
        COMP  #1
        JEQ   PIXON

. Dead cell = black

        LDA   #0
        STA   PIXVAL

        J     PIXWRITE


. Alive cell = white

PIXON   LDA   #255
        STA   PIXVAL


. ==========================================
. WRITE RGB888 PIXEL
. ==========================================

PIXWRITE

. Red

        LDA   PIXVAL
        +STCH DISPLAY,X

        LDA   #1
        ADDR  A,X

. Green

        LDA   PIXVAL
        +STCH DISPLAY,X

        LDA   #1
        ADDR  A,X

. Blue

        LDA   PIXVAL
        +STCH DISPLAY,X


. ==========================================
. NEXT FRAMEBUFFER PIXEL
. ==========================================

        LDA   IDX
        ADD   #1
        STA   IDX

        COMP  CELLS
        JLT   COPYLP


. ==========================================
. FRAMEBUFFER COPY COMPLETE
. ==========================================

        LDA   #MSG_COPY_DONE
        STA   MSGPTR
        JSUB  PUTS

        J     GEN


. ==========================================
. READCELL
.
. Input:
.   X = cell index
.
. Output:
.   A = cell value (0 or 1)
.
. Preserves:
.   X
. ==========================================

READCELL
        LDA   SRCSEL
        COMP  #0
        JEQ   READ_A

        CLEAR A
        +LDCH BUFFER_B,X

        RSUB

READ_A  CLEAR A
        +LDCH BUFFER_A,X

        RSUB


. ==========================================
. PUTS
.
. Print null-terminated string to device 1.
.
. Input:
.   MSGPTR = address of string
.
. Preserves:
.   X
.
. Uses:
.   A, X
. ==========================================

PUTS
        STX   SAVEX

        LDX   MSGPTR

PUTLOOP
        CLEAR A
        LDCH  0,X

        COMP  #0
        JEQ   PUTDONE


. Wait until device is ready

PUTWAIT TD    #1
        JEQ   PUTWAIT


. Write character

        WD    #1


. Advance string pointer

        LDA   #1
        ADDR  A,X

        J     PUTLOOP


PUTDONE
        LDX   SAVEX

        RSUB


. ==========================================
. VARIABLES
. ==========================================

WIDTH       WORD  64
HEIGHT      WORD  64

CELLS       WORD  0

TWO         WORD  2
THREE       WORD  3

SRCSEL      WORD  0

ROW         WORD  0
COL         WORD  0
IDX         WORD  0

NROW        WORD  0
NREND       WORD  0
NCOL        WORD  0
NCEND       WORD  0

NEIGH       WORD  0
CUR         WORD  0
NEWVAL      WORD  0

PIXVAL      WORD  0

MSGPTR      WORD  0
SAVEX       WORD  0


. ==========================================
. LOG MESSAGES
. ==========================================

MSG_START
        BYTE  C'GAME OF LIFE STARTED'
        BYTE  X'0A'
        BYTE  X'00'

MSG_STEP
        BYTE  C'GENERATION FINISHED'
        BYTE  X'0A'
        BYTE  X'00'

MSG_COPY_START
        BYTE  C'COPYING TO FRAMEBUFFER'
        BYTE  X'0A'
        BYTE  X'00'

MSG_COPY_DONE
        BYTE  C'FRAMEBUFFER COPY COMPLETE'
        BYTE  X'0A'
        BYTE  X'00'


. ==========================================
. MEMORY ALLOCATION
.
. Addresses are DECIMAL.
.
. Simulation buffers:
.   4096 bytes each
.
. RGB888 framebuffer:
.   4096 * 3 = 12288 bytes
. ==========================================

        ORG   16384

BUFFER_A
        RESB  4096

        ORG   20480

BUFFER_B
        RESB  4096

        ORG   24576

DISPLAY
        RESB  12288


        END   INIT

