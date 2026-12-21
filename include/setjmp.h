#ifndef CE_SETJMP_H
#define CE_SETJMP_H
/* GCC's builtins use the frame address, return label and saved stack pointer;
 * longjmp builtin only permits 1. This preserves the C nonzero return rule. */
typedef void *jmp_buf[5];
#define setjmp(b) __builtin_setjmp(b)
#define longjmp(b,v) __builtin_longjmp(b,1)
#endif
