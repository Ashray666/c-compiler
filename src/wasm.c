/* Step 5a: stack instructions into a WebAssembly file, byte by byte.
   The format is described at https://webassembly.github.io/spec/core/binary/ */
#include "wasm.h"
#include <stdlib.h>
#include <string.h>

static void byte(Bytes *out, int value) {
    out->data = grow(out->data, &out->capacity, out->count, 1);
    out->data[out->count++] = (unsigned char)value;
}

/* LEB128: seven bits at a time, and the eighth says that more follow. */
static void number(Bytes *out, unsigned value) {
    while (value >= 128) {
        byte(out, (int)(value & 127) | 128);
        value >>= 7;
    }
    byte(out, (int)value);
}

static void signed_number(Bytes *out, int value) {
    /* Stop when the rest is nothing but copies of the sign */
    while (value < -64 || value > 63) {
        byte(out, (value & 127) | 128);
        value >>= 7;
    }
    byte(out, value & 127);
}

static void name(Bytes *out, const char *text) {
    number(out, (unsigned)strlen(text));
    for (; *text; text++) byte(out, *text);
}

/* Sections and function bodies start with their own length, so they're built apart and then copied in. */
static void append(Bytes *out, Bytes *part) {
    number(out, (unsigned)part->count);
    for (int i = 0; i < part->count; i++) byte(out, part->data[i]);
    free(part->data);
    *part = (Bytes){NULL, 0, 0};
}

static void section(Bytes *out, int id, Bytes *body) {
    byte(out, id);
    append(out, body);
}

enum { I32 = 0x7f, NO_VALUE = 0x40 };

static void instruction(Bytes *out, Instruction in, const int *numbers) {
    static const unsigned char OPCODES[] = {
        [OP_CONST] = 0x41, [OP_GET] = 0x20, [OP_SET] = 0x21, [OP_ADD] = 0x6a, [OP_SUB] = 0x6b, [OP_MUL] = 0x6c, [OP_DIV] = 0x6d, [OP_REM] = 0x6f,
        [OP_EQ] = 0x46, [OP_NE] = 0x47, [OP_LT] = 0x48, [OP_GT] = 0x4a, [OP_LE] = 0x4c, [OP_GE] = 0x4e, [OP_EQZ] = 0x45,
        [OP_CALL] = 0x10, [OP_DROP] = 0x1a, [OP_RETURN] = 0x0f, [OP_IF] = 0x04, [OP_ELSE] = 0x05, [OP_BLOCK] = 0x02, [OP_LOOP] = 0x03,
        [OP_BR] = 0x0c, [OP_BR_IF] = 0x0d, [OP_END] = 0x0b,
    };
    byte(out, OPCODES[in.op]);
    if (in.op == OP_CONST) signed_number(out, in.arg);
    else if (in.op == OP_CALL) number(out, (unsigned)numbers[in.arg]);
    else if (op_has_arg(in.op)) number(out, (unsigned)in.arg);
    else if (in.op == OP_IF || in.op == OP_BLOCK || in.op == OP_LOOP) byte(out, in.op == OP_IF && in.arg ? I32 : NO_VALUE);
}

Bytes write_wasm(const Program *program) {
    static const unsigned char HEADER[] = {0, 'a', 's', 'm', 1, 0, 0, 0};
    Bytes out = {NULL, 0, 0}, body = {NULL, 0, 0}, part = {NULL, 0, 0};
    for (int i = 0; i < 8; i++) byte(&out, HEADER[i]);

    /* WebAssembly numbers imported functions first, then the program's own */
    int *numbers = calloc((size_t)program->count + 1, sizeof(int)), imports = 0, own = 0, main_number = 0;
    if (!numbers) exit(1);
    for (int i = 0; i < program->count; i++) if (program->functions[i].name && !program->functions[i].written) imports++;
    for (int i = 0, imported = 0; i < program->count; i++) {
        if (!program->functions[i].name) continue; /* an empty place, left by a function that was declared first */
        numbers[i] = program->functions[i].written ? imports + own++ : imported++;
        if (strcmp(program->functions[i].name, "main") == 0) main_number = numbers[i];
    }

    /* 1: types. Type n takes n ints and gives back one. There are at most 6 parameters. */
    number(&body, 7);
    for (int params = 0; params < 7; params++) {
        byte(&body, 0x60);
        number(&body, (unsigned)params);
        for (int i = 0; i < params; i++) byte(&body, I32);
        number(&body, 1);
        byte(&body, I32);
    }
    section(&out, 1, &body);

    /* 2: imports */
    if (imports > 0) {
        number(&body, (unsigned)imports);
        for (int i = 0; i < program->count; i++) {
            const Function *fn = &program->functions[i];
            if (!fn->name || fn->written) continue;
            name(&body, "env");
            name(&body, fn->name);
            byte(&body, 0);
            number(&body, (unsigned)fn->params);
        }
        section(&out, 2, &body);
    }

    /* 3: the type of each function */
    number(&body, (unsigned)own);
    for (int i = 0; i < program->count; i++) if (program->functions[i].written) number(&body, (unsigned)program->functions[i].params);
    section(&out, 3, &body);

    /* 7: exports */
    number(&body, 1);
    name(&body, "main");
    byte(&body, 0);
    number(&body, (unsigned)main_number);
    section(&out, 7, &body);

    /* 10: the code of each function */
    number(&body, (unsigned)own);
    for (int i = 0; i < program->count; i++) {
        const Function *fn = &program->functions[i];
        if (!fn->written) continue;
        number(&part, 1); /* one group of variables, all ints */
        number(&part, (unsigned)(fn->slots - fn->params));
        byte(&part, I32);
        for (int k = 0; k < fn->count; k++) instruction(&part, fn->code[k], numbers);
        byte(&part, 0x0b);
        append(&body, &part);
    }
    section(&out, 10, &body);

    free(numbers);
    return out;
}
