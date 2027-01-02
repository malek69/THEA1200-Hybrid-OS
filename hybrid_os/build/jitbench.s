        .text
start:  movem.l %d2-%d7/%a2-%a6,-(%sp)
        movea.l 4.w,%a6
        lea     dosname(%pc),%a1
        moveq   #36,%d0
        jsr     -552(%a6)
        movea.l %d0,%a5
        move.l  #0x100000,%d0
        moveq   #4,%d1
        jsr     -198(%a6)
        movea.l %d0,%a4
        tst.l   %d0
        beq     out
        movea.l %a5,%a6
        lea     t0(%pc),%a0
        move.l  %a0,%d1
        jsr     -192(%a6)
        moveq   #0,%d6
        move.l  #300,%d7
outer:  movea.l %a4,%a0
        lea     0x80000(%a4),%a1
        move.w  #0x7fff,%d1
copy:   move.l  (%a0)+,%d0
        add.l   %d0,%d6
        addq.l  #1,%d0
        move.l  %d0,(%a1)+
        move.l  %d0,(%a1)+
        move.l  -4(%a0),%d2
        add.l   %d2,%d6
        dbra    %d1,copy
        movea.l %a4,%a2
        bsr     poke
        movea.l #0xdff180,%a2
        bsr     poke
        movea.l %a4,%a2
        bsr     peek
        movea.l #0xdff006,%a2
        bsr     peek
        movea.l #0xbfe001,%a2
        move.b  (%a2),%d0
        subq.l  #1,%d7
        bne     outer
        lea     t1(%pc),%a0
        move.l  %a0,%d1
        jsr     -192(%a6)
        lea     t0(%pc),%a0
        lea     t1(%pc),%a1
        move.l  4(%a1),%d5
        sub.l   4(%a0),%d5
        mulu.w  #3000,%d5
        add.l   8(%a1),%d5
        sub.l   8(%a0),%d5
        lea     text(%pc),%a0
        move.l  %d5,%d0
        bsr     hex
        move.b  #32,(%a0)+
        move.l  %d6,%d0
        bsr     hex
        move.b  #10,(%a0)+
        jsr     -60(%a6)
        move.l  %d0,%d1
        lea     text(%pc),%a0
        move.l  %a0,%d2
        moveq   #18,%d3
        jsr     -48(%a6)
        movea.l 4.w,%a6
        movea.l %a4,%a1
        move.l  #0x100000,%d0
        jsr     -210(%a6)
out:    movem.l (%sp)+,%d2-%d7/%a2-%a6
        moveq   #0,%d0
        rts
poke:   moveq   #15,%d1
pk1:    move.w  %d1,(%a2)
        dbra    %d1,pk1
        rts
peek:   moveq   #15,%d1
pk2:    move.w  (%a2),%d0
        dbra    %d1,pk2
        rts
hex:    moveq   #7,%d2
hx:     rol.l   #4,%d0
        move.b  %d0,%d3
        and.b   #15,%d3
        add.b   #48,%d3
        cmp.b   #58,%d3
        blt     h2
        addq.b  #7,%d3
h2:     move.b  %d3,(%a0)+
        dbra    %d2,hx
        rts
dosname: .asciz "dos.library"
        .balign 4
t0:     .long 0,0,0
t1:     .long 0,0,0
text:   .space 20
