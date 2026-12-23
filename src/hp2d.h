/* HD64461 constants from Linux hitfb.c / asm/hd64461.h and NetBSD
 * hd64461videoreg.h. See CREDITS.md. No LCD power/clock writes. */
#ifndef HP2D_H
#define HP2D_H
#include <stdint.h>
#define LCDREG(off) (*(volatile uint16_t*)(uintptr_t)(0xb0001000u+(off)))
#define VRAM ((volatile uint8_t*)(uintptr_t)0xb2000000u)
#define BAR 0x00
#define LOR 0x02
#define CCR 0x04
#define LDR3 0x1e
#define VLINES 0x1a
#define GRDOR 0x40
#define GRSCR 0x42
#define GRCFGR 0x44
#define SSH 0x54
#define SSL 0x56
#define DSH 0x58
#define DSL 0x5a
#define DWR 0x5c
#define DHR 0x5e
#define ROP 0x68
#define MDR 0x6a
extern int SetKMode(int);
static inline int hp_layout(void){return (LCDREG(BAR)&0x3fff)==0 && (LCDREG(LOR)&0x7ff)==640 && (LCDREG(LDR3)&15)==4 && (LCDREG(VLINES)&0x3ff)==239;}
static inline int hp_layout16(void){return (LCDREG(BAR)&0x3fff)==0 && (LCDREG(LOR)&0x7ff)==1280 && (LCDREG(LDR3)&15)==8 && (LCDREG(VLINES)&0x3ff)==239;}
#endif
