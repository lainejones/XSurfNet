| XSurfNet - read from the card's data port and sum what is read, in one pass.
| GPL-3.0-only, see LICENSE.
|
| ULONG xs_readsum(volatile ULONG *port, UBYTE *buf, ULONG len, ULONG sum)
|
| Reads len bytes from the data port (16-bit straight mode, long moves) into
| buf and adds them to sum as the Internet checksum does: big-endian 16-bit
| words, one's complement, a last odd byte as a high byte. Returns the sum as
| 32 bits with the carries folded back in; the caller folds it to 16. buf must
| be even. Nothing is written past buf[len - 1]. A read that continues another
| passes that one's result as sum; the earlier length must then be even.
| The sum costs one addx.l per long: next to the two bus cycles of the read
| itself that is a few per cent (tools/xssum measures it).

    .text
    .globl  _xs_readsum
_xs_readsum:
    movem.l d2-d4,-(sp)
    move.l  16(sp),a1           | port
    move.l  20(sp),a0           | buf
    move.l  24(sp),d1           | len
    move.l  28(sp),d0           | sum so far
    moveq   #0,d4               | zero (for addx)
    move.l  d1,d3
    lsr.l   #5,d3               | 32-byte blocks
    beq.s   .longs
    subq.w  #1,d3
    add.l   d4,d4               | clear X
.blk:
    move.l  (a1),d2
    move.l  d2,(a0)+
    addx.l  d2,d0
    move.l  (a1),d2
    move.l  d2,(a0)+
    addx.l  d2,d0
    move.l  (a1),d2
    move.l  d2,(a0)+
    addx.l  d2,d0
    move.l  (a1),d2
    move.l  d2,(a0)+
    addx.l  d2,d0
    move.l  (a1),d2
    move.l  d2,(a0)+
    addx.l  d2,d0
    move.l  (a1),d2
    move.l  d2,(a0)+
    addx.l  d2,d0
    move.l  (a1),d2
    move.l  d2,(a0)+
    addx.l  d2,d0
    move.l  (a1),d2
    move.l  d2,(a0)+
    addx.l  d2,d0
    dbra    d3,.blk
    addx.l  d4,d0               | end-around carry (twice: the first can carry)
    addx.l  d4,d0
.longs:
    move.w  d1,d3
    andi.w  #28,d3
    lsr.w   #2,d3               | remaining longs (0..7)
    beq.s   .word
    subq.w  #1,d3
    add.l   d4,d4               | clear X
.lng:
    move.l  (a1),d2
    move.l  d2,(a0)+
    addx.l  d2,d0
    dbra    d3,.lng
    addx.l  d4,d0
    addx.l  d4,d0
.word:
    btst    #1,d1
    beq.s   .byte
    moveq   #0,d2
    move.w  (a1),d2
    move.w  d2,(a0)+
    add.l   d2,d0
    addx.l  d4,d0               | after a carry the sum is small: no second one
.byte:
    btst    #0,d1
    beq.s   .done
    moveq   #0,d2
    move.w  (a1),d2             | the chip moves a whole word; ours is the high byte
    clr.b   d2
    add.l   d2,d0
    addx.l  d4,d0
    lsr.w   #8,d2
    move.b  d2,(a0)
.done:
    movem.l (sp)+,d2-d4
    rts
