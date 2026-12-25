#ifndef X86_H
#define X86_H

#include "code.h"
#include <stdio.h>

/* Assembly for gcc or clang to turn into a program, for Linux or Windows on x86-64. */
void write_x86(FILE *out, const Program *program, int windows);

#endif
