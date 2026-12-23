! hpc_openttd Stage10. SH-3 little endian, GNU ABI. Leaf functions.
! r4 aligned VRAM, r5 input, r6 LUT. r7 accumulates cycling flag.
! Use a byte lookup for each indexed pixel and one aligned store per four.
.macro getpixel dst
 mov.b @r5+,r0
 extu.b r0,r0
 shll2 r0
 mov.l @(r0,r6),\dst
.endm
.balign 4
.global _hp_tile32x8
_hp_tile32x8:
 mov.l r8,@-r15
 mov.l r9,@-r15
 mov #8,r8
 mov #38,r9
 shll2 r9
 shll2 r9
 mov #0,r7
1:
 mov #8,r3
2:
 getpixel r1
 getpixel r2
 or r1,r7
 or r2,r7
 extu.b r1,r1
 shll8 r2
 or r2,r1
 getpixel r2
 or r2,r7
 shll16 r2
 or r2,r1
 getpixel r0
 or r0,r7
 shll8 r0
 shll16 r0
 or r0,r1
 mov.l r1,@r4
 dt r3
 bf/s 2b
 add #4,r4
 add r9,r4
 dt r8
 bf/s 1b
 add r9,r5
 mov.l @r15+,r9
 mov.l @r15+,r8
 rts
 mov r7,r0

! SH-3 RGB565. Two packed pixels per aligned long store.
.global _hp_tile565
.balign 4
_hp_tile565:
 mov.l r8,@-r15
 mov.l r9,@-r15
 mov #8,r8
 mov #38,r9
 shll2 r9
 shll2 r9
 mov #0,r7
1:
 mov #16,r3
2:
 getpixel r1
 getpixel r2
 or r1,r7
 or r2,r7
 extu.w r1,r1
 shll16 r2
 or r2,r1
 mov.l r1,@r4
 dt r3
 bf/s 2b
 add #4,r4
 add r9,r4
 add r9,r4
 dt r8
 bf/s 1b
 add r9,r5
 mov.l @r15+,r9
 mov.l @r15+,r8
 rts
 mov r7,r0
