.text
.global _start
_start:
 mov.l stackptr,r15
 mov.l mainptr,r0
 jsr @r0
 nop
 mov r0,r5
 mov #1,r4
 mov #1,r3
 trapa #34
1: bra 1b
 nop
.align 2
stackptr: .long _stack_top
mainptr: .long _main
.section .bss.stack,"aw",@nobits
.balign 8
.space 65536
_stack_top:
