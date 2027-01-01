#undef read
#undef fputs
#include <cstdio>
#include <unistd.h>
#include <string>
extern "C" ssize_t fake_read(int,void*,size_t); extern "C" int fake_puts(const char*,FILE*);
#define read fake_read
#define fputs fake_puts
