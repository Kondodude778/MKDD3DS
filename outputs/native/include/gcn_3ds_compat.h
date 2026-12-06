#pragma once
#include <setjmp.h>

/* devkitARM/newlib provides setjmp/longjmp but does not declare the POSIX
 * _setjmp/_longjmp spellings used by the desktop recompiler runtime. This
 * allows compilation only; GameCube context switching still needs a 3DS
 * runtime implementation and on-device validation. */
#define _setjmp(env) setjmp(env)
#define _longjmp(env,value) longjmp((env),(value))
