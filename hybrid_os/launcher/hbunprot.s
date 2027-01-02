| HBUnprot: przywraca prawa RWED plikom w katalogu glownym DH1: (obrazy TBL maja .exe bez prawa odczytu)
| dos.library: Lock -84, UnLock -90, Examine -102, ExNext -108, SetProtection -186,
| AllocDosObject -228, FreeDosObject -234; exec: CloseLibrary -414, OpenLibrary -552
        .text
start:  movem.l %d2-%d7/%a2-%a6,-(%sp)
        movea.l 4.w,%a6
        lea     dosname(%pc),%a1
        moveq   #36,%d0
        jsr     -552(%a6)
        tst.l   %d0
        beq     out
        movea.l %d0,%a6
        lea     dir(%pc),%a0
        move.l  %a0,%d1
        moveq   #-2,%d2
        jsr     -84(%a6)
        move.l  %d0,%d7
        beq     close
        moveq   #2,%d1
        moveq   #0,%d2
        jsr     -228(%a6)
        movea.l %d0,%a3
        tst.l   %d0
        beq     unlock
        movea.l %a6,%a4
        move.l  %d7,%d1
        jsr     -126(%a6)
        move.l  %d0,%d6
        move.l  %d7,%d1
        move.l  %a3,%d2
        jsr     -102(%a6)
        tst.l   %d0
        beq     back
next:   move.l  %d7,%d1
        move.l  %a3,%d2
        jsr     -108(%a6)
        tst.l   %d0
        beq     back
        lea     8(%a3),%a0
        move.l  %a0,%d1
        moveq   #-16,%d2
        and.l   116(%a3),%d2
        jsr     -186(%a6)
        bra     next
back:   move.l  %d6,%d1
        jsr     -126(%a6)
        moveq   #2,%d1
        move.l  %a3,%d2
        jsr     -234(%a6)
unlock: move.l  %d7,%d1
        jsr     -90(%a6)
close:  movea.l %a6,%a1
        movea.l 4.w,%a6
        jsr     -414(%a6)
out:    movem.l (%sp)+,%d2-%d7/%a2-%a6
        moveq   #0,%d0
        rts
dosname: .asciz "dos.library"
dir:     .asciz "DH1:"
