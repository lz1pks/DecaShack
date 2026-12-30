/* DecaShack: Windows C runtimes have no stpcpy() */
#ifdef _WIN32
#include <string.h>
static inline char* deca_stpcpy(char* d, const char* s) { size_t n = strlen(s); memcpy(d, s, n + 1); return d + n; }
#define stpcpy deca_stpcpy
#endif
