#ifndef _MSL_STDLIB_H
#define _MSL_STDLIB_H

#include <size_t.h>

#ifdef __cplusplus
namespace std {
extern "C" {
#endif

extern double atof(const char*);
extern int atoi(const char*);
extern unsigned long strtoul(const char*, char**, int);

extern void* calloc(size_t, size_t);
extern void free(void*);
extern void* malloc(size_t);
extern void* realloc(void*, size_t);

extern void exit(int);

extern int abs(int);

extern int rand(void);

extern void* bsearch(const void*, const void*, size_t, size_t, int (*)(const void*, const void*));
extern void qsort(void*, size_t, size_t, int (*)(const void*, const void*));

#ifdef __cplusplus
}
}

using std::atof;
using std::atoi;
using std::strtoul;
using std::calloc;
using std::free;
using std::malloc;
using std::realloc;
using std::exit;
using std::abs;
using std::rand;
using std::bsearch;
using std::qsort;
#endif

#endif
