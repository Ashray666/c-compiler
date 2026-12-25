#ifndef WASM_H
#define WASM_H

#include "code.h"

typedef struct {
    unsigned char *data;
    int count;
    int capacity;
} Bytes;

/* The finished .wasm file. main is exported, and putchar is imported from "env". */
Bytes write_wasm(const Program *program);

#endif
