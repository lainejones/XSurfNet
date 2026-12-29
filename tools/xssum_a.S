| xssum - a sum of memory at the speed of a good checksum routine (32 bytes a
| pass with addx.l), for the comparison in xssum.c. GPL-3.0-only, see LICENSE.
|
| ULONG xs_memsum(const ULONG *buf, ULONG len)      len a multiple of 4

    .text
    .globl  _xs_memsum
_xs_memsum:
    movem.l d2-d4,-(sp)
    move.l  16(sp),a0
    move.l  20(sp),d1
    moveq   #0,d0
    moveq   #0,d4
    move.l  d1,d3
    lsr.l   #5,d3
    beq.s   .longs
    subq.w  #1,d3
    add.l   d4,d4
.blk:
    move.l  (a0)+,d2
    addx.l  d2,d0
    move.l  (a0)+,d2
    addx.l  d2,d0
    move.l  (a0)+,d2
    addx.l  d2,d0
    move.l  (a0)+,d2
    addx.l  d2,d0
    move.l  (a0)+,d2
    addx.l  d2,d0
    move.l  (a0)+,d2
    addx.l  d2,d0
    move.l  (a0)+,d2
    addx.l  d2,d0
    move.l  (a0)+,d2
    addx.l  d2,d0
    dbra    d3,.blk
    addx.l  d4,d0
    addx.l  d4,d0
.longs:
    move.w  d1,d3
    andi.w  #28,d3
    lsr.w   #2,d3
    beq.s   .done
    subq.w  #1,d3
    add.l   d4,d4
.lng:
    move.l  (a0)+,d2
    addx.l  d2,d0
    dbra    d3,.lng
    addx.l  d4,d0
    addx.l  d4,d0
.done:
    movem.l (sp)+,d2-d4
    rts
