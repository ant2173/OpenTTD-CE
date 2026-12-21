#ifndef CE_ASSERT_H
#define CE_ASSERT_H
void ce_assert(const char*,const char*,int) __attribute__((noreturn));
#ifdef NDEBUG
#define assert(x) ((void)0)
#else
#define assert(x) ((x)?(void)0:ce_assert(#x,__FILE__,__LINE__))
#endif
#endif
