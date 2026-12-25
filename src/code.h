#ifndef CODE_H
#define CODE_H

#include "parser.h"

/* Instructions for a stack machine: each takes its values off the stack and puts its answer back.
   They're WebAssembly's own instructions, so wasm.c only has to write them down. */
typedef enum {
    OP_CONST,  /* push arg */
    OP_GET,    /* push variable arg */
    OP_SET,    /* pop into variable arg */
    OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_REM,
    OP_EQ, OP_NE, OP_LT, OP_GT, OP_LE, OP_GE,
    OP_EQZ,    /* 1 if the top is 0, otherwise 0 */
    OP_CALL,   /* call function arg */
    OP_DROP,   /* throw the top away */
    OP_RETURN,
    OP_IF,     /* pop, and go on only if it isn't 0. arg is 1 if both sides leave a value */
    OP_ELSE,
    OP_BLOCK,  /* a branch to a block goes to its end... */
    OP_LOOP,   /* ...and a branch to a loop goes back to its start */
    OP_BR,     /* branch out of arg blocks */
    OP_BR_IF,  /* the same, if the top isn't 0 */
    OP_END
} Op;

typedef struct {
    Op op;
    int arg;
    int index; /* the token it came from */
} Instruction;

typedef struct {
    const char *name;
    int params;
    int slots;   /* parameters and variables together */
    int written; /* 0 for putchar, which the machine has */
    Instruction *code;
    int count;
    int capacity;
} Function;

typedef struct {
    Function *functions;
    int count;
} Program;

const char *op_name(Op op);
int op_has_arg(Op op);
Program generate(const ASTNode *program);
void print_code(const Program *program);
void free_program(Program *program);

#endif
