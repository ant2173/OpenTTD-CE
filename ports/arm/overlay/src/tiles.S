.syntax unified
.arm
.text
.align 2
.global arm_tile
.type arm_tile,%function
/* r0 indices, r1 destination, r2 signed stride in words, r3 source
   stride in bytes, stack palette of [16-bit animation flags | RGB565].
   Return the union of palette flags. No reads from display memory. */
.macro four lo,hi,x
 ldrb \lo,[r0,#\x]
 ldrb r11,[r0,#(\x+1)]
 ldrb \hi,[r0,#(\x+2)]
 ldrb r12,[r0,#(\x+3)]
 ldr \lo,[r4,\lo,lsl #2]
 ldr r11,[r4,r11,lsl #2]
 ldr \hi,[r4,\hi,lsl #2]
 ldr r12,[r4,r12,lsl #2]
 orr r5,r5,\lo
 orr r5,r5,r11
 orr r5,r5,\hi
 orr r5,r5,r12
 and \lo,\lo,r6
 and \hi,\hi,r6
 orr \lo,\lo,r11,lsl #16
 orr \hi,\hi,r12,lsl #16
.endm
arm_tile:
 stmdb sp!,{r4-r11,lr}
 ldr r4,[sp,#36]
 mov r5,#0
 mvn r6,#0
 mov r6,r6,lsr #16
 mov lr,#8
 sub r2,r2,#16
1:
 .irp n,0,8,16,24
 four r7,r8,\n
 four r9,r10,(\n+4)
 stmia r1!,{r7-r10}
 .endr
 add r0,r0,r3
 add r1,r1,r2,lsl #2
 subs lr,lr,#1
 bne 1b
 mov r0,r5,lsr #16
 ldmia sp!,{r4-r11,pc}
.size arm_tile,.-arm_tile

/* Scroll copies: only for aligned RAM, callers handle the tail. */
.macro lines name,load,store
.global \name
.type \name,%function
\name:
 stmdb sp!,{r4-r10,lr}
1:
 \load r1!,{r3-r10}
 \store r0!,{r3-r10}
 subs r2,r2,#32
 bne 1b
 ldmia sp!,{r4-r10,pc}
.size \name,.-\name
.endm
lines arm_forward,ldmia,stmia
lines arm_backward,ldmdb,stmdb

.global arm_fill
.type arm_fill,%function
arm_fill:
 stmdb sp!,{r4-r8,lr}
 mov r3,r1
 mov r4,r1
 mov r5,r1
 mov r6,r1
 mov r7,r1
 mov r8,r1
 mov r12,r1
1:
 stmia r0!,{r1,r3-r8,r12}
 subs r2,r2,#32
 bne 1b
 ldmia sp!,{r4-r8,pc}
.size arm_fill,.-arm_fill

/* Zig 0.13 weak ARMv4 wrapper can recurse forever for struct copies.
   Use the port's alignment-safe memcpy with the same register arguments. */
.text
.align 2
.global __aeabi_memcpy
.global __aeabi_memcpy4
.global __aeabi_memcpy8
.type __aeabi_memcpy,%function
.type __aeabi_memcpy4,%function
.type __aeabi_memcpy8,%function
__aeabi_memcpy:
__aeabi_memcpy4:
__aeabi_memcpy8:
 b memcpy
