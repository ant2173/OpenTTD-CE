#ifndef CE_STDIO_H
#define CE_STDIO_H
#include <stddef.h>
#include <stdarg.h>
typedef struct CEFile FILE;
extern FILE *stdin, *stdout, *stderr;
#define EOF (-1)
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
FILE *fopen(const char*,const char*);
int fclose(FILE*), fseek(FILE*,long,int), feof(FILE*), ferror(FILE*), fflush(FILE*);
long ftell(FILE*);
void rewind(FILE*);
size_t fread(void*,size_t,size_t,FILE*), fwrite(const void*,size_t,size_t,FILE*);
int fgetc(FILE*), getc(FILE*), fputc(int,FILE*), putc(int,FILE*), puts(const char*), fputs(const char*,FILE*);
char *fgets(char*,int,FILE*);
int sscanf(const char*,const char*,...);
int printf(const char*,...), fprintf(FILE*,const char*,...), sprintf(char*,const char*,...), snprintf(char*,size_t,const char*,...), vsprintf(char*,const char*,va_list), vsnprintf(char*,size_t,const char*,va_list), vfprintf(FILE*,const char*,va_list);
int remove(const char*),rename(const char*,const char*);
#endif
