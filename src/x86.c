/* Step 5b: the same stack instructions into x86-64 assembly. The processor has a stack of its own,
   so every value is simply pushed and popped. It's slow, but easy to follow and to get right.
   Variables live below %rbp, eight bytes apart. */
#include "x86.h"
#include <stdlib.h>

/* The registers that hold the first arguments of a call. The rest go on the stack. */
static const char *LINUX[] = {"%rdi", "%rsi", "%rdx", "%rcx", "%r8", "%r9"};
static const char *WINDOWS[] = {"%rcx", "%rdx", "%r8", "%r9"};

typedef struct {
    Op op;
    int label;
    int has_else;
    int pushed; /* how many values were on the stack where this started */
} Open;

static int slot_address(int slot) {
    return -8 * (slot + 1);
}

/* The arguments are on the stack already, the last one on top. */
static void call(FILE *out, const Function *fn, int pushed, int windows) {
    int registers = windows ? 4 : 6;
    int space = windows ? 48 : 0;             /* Windows wants room for its own use, then arguments 5 and 6 */
    if ((pushed * 8 + space) % 16) space += 8; /* a call needs the stack at a multiple of 16 */
    if (space) fprintf(out, "    subq $%d, %%rsp\n", space);
    for (int i = 0; i < fn->params; i++) {
        int from = space + 8 * (fn->params - 1 - i);
        if (i < registers) fprintf(out, "    movq %d(%%rsp), %s\n", from, windows ? WINDOWS[i] : LINUX[i]);
        else fprintf(out, "    movq %d(%%rsp), %%rax\n    movq %%rax, %d(%%rsp)\n", from, 32 + 8 * (i - registers));
    }
    fprintf(out, "    call %s\n", fn->name);
    if (space + 8 * fn->params) fprintf(out, "    addq $%d, %%rsp\n", space + 8 * fn->params);
    fprintf(out, "    pushq %%rax\n");
}

static void function(FILE *out, const Program *program, const Function *fn, int *labels, int windows) {
    int registers = windows ? 4 : 6, pushed = 0, depth = 0;
    Open *open = calloc((size_t)fn->count + 1, sizeof(Open));
    if (!open) exit(1);

    fprintf(out, "\n    .globl %s\n%s:\n    pushq %%rbp\n    movq %%rsp, %%rbp\n", fn->name, fn->name);
    if (fn->slots) fprintf(out, "    subq $%d, %%rsp\n", (fn->slots * 8 + 15) / 16 * 16);
    for (int i = 0; i < fn->params; i++) {
        if (i < registers) fprintf(out, "    movq %s, %d(%%rbp)\n", windows ? WINDOWS[i] : LINUX[i], slot_address(i));
        else fprintf(out, "    movq %d(%%rbp), %%rax\n    movq %%rax, %d(%%rbp)\n", 48 + 8 * (i - registers), slot_address(i));
    }

    for (int i = 0; i < fn->count; i++) {
        Instruction in = fn->code[i];
        const char *compare = NULL;
        switch (in.op) {
            case OP_CONST:
                fprintf(out, "    pushq $%d\n", in.arg);
                pushed++;
                break;
            case OP_GET:
                fprintf(out, "    pushq %d(%%rbp)\n", slot_address(in.arg));
                pushed++;
                break;
            case OP_SET:
                fprintf(out, "    popq %d(%%rbp)\n", slot_address(in.arg));
                pushed--;
                break;
            case OP_DROP:
                fprintf(out, "    popq %%rax\n");
                pushed--;
                break;
            case OP_ADD: case OP_SUB: case OP_MUL:
                fprintf(out, "    popq %%rcx\n    popq %%rax\n    %s %%ecx, %%eax\n    pushq %%rax\n", in.op == OP_ADD ? "addl" : in.op == OP_SUB ? "subl" : "imull");
                pushed--;
                break;
            case OP_DIV: case OP_REM: /* the answer is in %eax, and the remainder in %edx */
                fprintf(out, "    popq %%rcx\n    popq %%rax\n    cltd\n    idivl %%ecx\n    pushq %s\n", in.op == OP_DIV ? "%rax" : "%rdx");
                pushed--;
                break;
            case OP_EQ: compare = "sete"; break;
            case OP_NE: compare = "setne"; break;
            case OP_LT: compare = "setl"; break;
            case OP_GT: compare = "setg"; break;
            case OP_LE: compare = "setle"; break;
            case OP_GE: compare = "setge"; break;
            case OP_EQZ:
                fprintf(out, "    popq %%rax\n    testl %%eax, %%eax\n    sete %%al\n    movzbl %%al, %%eax\n    pushq %%rax\n");
                break;
            case OP_CALL:
                call(out, &program->functions[in.arg], pushed, windows);
                pushed += 1 - program->functions[in.arg].params;
                break;
            case OP_RETURN:
                fprintf(out, "    popq %%rax\n    leave\n    ret\n");
                pushed--;
                break;
            case OP_IF:
                fprintf(out, "    popq %%rax\n    testl %%eax, %%eax\n    je .Lelse%d\n", *labels);
                pushed--;
                open[depth++] = (Open){OP_IF, (*labels)++, 0, pushed};
                break;
            case OP_ELSE:
                fprintf(out, "    jmp .Lend%d\n.Lelse%d:\n", open[depth - 1].label, open[depth - 1].label);
                open[depth - 1].has_else = 1;
                pushed = open[depth - 1].pushed;
                break;
            case OP_BLOCK:
                open[depth++] = (Open){OP_BLOCK, (*labels)++, 0, pushed};
                break;
            case OP_LOOP:
                fprintf(out, ".Lloop%d:\n", *labels);
                open[depth++] = (Open){OP_LOOP, (*labels)++, 0, pushed};
                break;
            case OP_BR: case OP_BR_IF: {
                Open to = open[depth - 1 - in.arg];
                if (in.op == OP_BR_IF) {
                    fprintf(out, "    popq %%rax\n    testl %%eax, %%eax\n");
                    pushed--;
                }
                fprintf(out, "    %s .L%s%d\n", in.op == OP_BR ? "jmp" : "jne", to.op == OP_LOOP ? "loop" : "end", to.label);
                break;
            }
            case OP_END:
                depth--;
                if (open[depth].op == OP_IF && !open[depth].has_else) fprintf(out, ".Lelse%d:\n", open[depth].label);
                if (open[depth].op != OP_LOOP) fprintf(out, ".Lend%d:\n", open[depth].label);
                break;
        }
        if (compare) {
            fprintf(out, "    popq %%rcx\n    popq %%rax\n    cmpl %%ecx, %%eax\n    %s %%al\n    movzbl %%al, %%eax\n    pushq %%rax\n", compare);
            pushed--;
        }
    }
    free(open);
}

void write_x86(FILE *out, const Program *program, int windows) {
    int labels = 0;
    fprintf(out, "    .text\n");
    for (int i = 0; i < program->count; i++) if (program->functions[i].written) function(out, program, &program->functions[i], &labels, windows);
    if (!windows) fprintf(out, "\n    .section .note.GNU-stack,\"\",@progbits\n");
}
