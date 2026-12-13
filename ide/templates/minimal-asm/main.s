; Minimal minstart.o CLI program: opens dos.library, prints a message and exits.
	include	exec/types.i
	include	dos/dos.i
	include	lvo/exec_lib.i
	include	lvo/dos_lib.i
	xdef	_main
	xref	_SysBase

_main:
	movem.l	d2-d7/a2-a6,-(sp)

	move.l	_SysBase,a6
	lea	dosName(pc),a1
	moveq	#36,d0
	jsr	_LVOOpenLibrary(a6)
	tst.l	d0
	beq.s	.fail
	move.l	d0,a6

	jsr	_LVOOutput(a6)
	move.l	d0,d1
	lea	message(pc),a0
	move.l	a0,d2
	moveq	#msgEnd-message,d3
	jsr	_LVOWrite(a6)

	move.l	a6,a1
	move.l	_SysBase,a6
	jsr	_LVOCloseLibrary(a6)
	moveq	#0,d0
	bra.s	.done
.fail:
	moveq	#20,d0
.done:
	movem.l	(sp)+,d2-d7/a2-a6
	rts

dosName:
	dc.b	"dos.library", 0
message:
	dc.b	"Hello, Amiga!", 10
msgEnd:
	even
