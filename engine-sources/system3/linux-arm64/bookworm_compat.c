// SPDX-License-Identifier: GPL-2.0-or-later
// Keep the ARM64 build compatible with Bookworm when using a newer host toolchain.
#include <stdarg.h>
#include <stdlib.h>
extern int old_vsscanf(const char *, const char *, va_list);
extern long old_strtol(const char *, char **, int);
extern double old_fmod(double, double);
extern float old_fmodf(float, float);
__asm__(".symver old_vsscanf,__isoc99_vsscanf@GLIBC_2.17");
__asm__(".symver old_strtol,strtol@GLIBC_2.17");
__asm__(".symver old_fmod,fmod@GLIBC_2.17");
__asm__(".symver old_fmodf,fmodf@GLIBC_2.17");
int __wrap___isoc23_sscanf(const char *s, const char *fmt, ...) {
    va_list args; va_start(args, fmt);
    int result = old_vsscanf(s, fmt, args);
    va_end(args); return result;
}
long __wrap___isoc23_strtol(const char *s, char **end, int base) { return old_strtol(s,end,base); }
double __wrap_fmod(double x, double y) { return old_fmod(x,y); }
float __wrap_fmodf(float x, float y) { return old_fmodf(x,y); }
