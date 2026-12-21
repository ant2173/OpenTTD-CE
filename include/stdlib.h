#ifndef CE_STDLIB_H
#define CE_STDLIB_H
#include <stddef.h>
#include <stdint.h>
void *malloc(size_t), *calloc(size_t,size_t), *realloc(void*,size_t);
void free(void*);
void abort(void) __attribute__((noreturn));
void exit(int) __attribute__((noreturn));
int atoi(const char*), abs(int);
long atol(const char*),labs(long),strtol(const char*,char**,int);
unsigned long strtoul(const char*,char**,int);
double atof(const char*),strtod(const char*,char**);
char *getenv(const char*);
void qsort(void*,size_t,size_t,int(*)(const void*,const void*));
#define alloca(n) __builtin_alloca(n)
#endif
