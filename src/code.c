/* Step 4: the tree into stack instructions. A node's children go first and leave their values on
   the stack, then the node itself uses them. 2 + 3 * 4 becomes: const 2, const 3, const 4, mul, add. */
#include "code.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void emit(Function *fn, const ASTNode *from, Op op, int arg) {
    fn->code = grow(fn->code, &fn->capacity, fn->count, sizeof(Instruction));
    fn->code[fn->count++] = (Instruction){op, arg, from->index};
}

static Op binary_op(TokenType type) {
    switch (type) {
        case TOK_PLUS: return OP_ADD;
        case TOK_MINUS: return OP_SUB;
        case TOK_STAR: return OP_MUL;
        case TOK_SLASH: return OP_DIV;
        case TOK_PERCENT: return OP_REM;
        case TOK_EQ: return OP_EQ;
        case TOK_NEQ: return OP_NE;
        case TOK_LT: return OP_LT;
        case TOK_GT: return OP_GT;
        case TOK_LTE: return OP_LE;
        default: return OP_GE;
    }
}

static void gen_expr(Function *fn, const ASTNode *node) {
    TokenType type = node->token.type;
    switch (node->kind) {
        case NODE_NUMBER:
            emit(fn, node, OP_CONST, node->token.value);
            break;
        case NODE_IDENT:
            emit(fn, node, OP_GET, node->slot);
            break;
        case NODE_CALL:
            for (int i = 0; i < node->child_count; i++) gen_expr(fn, node->children[i]);
            emit(fn, node, OP_CALL, node->slot);
            break;
        case NODE_UNARY:
            if (type == TOK_MINUS) emit(fn, node, OP_CONST, 0); /* -x is 0 - x */
            gen_expr(fn, node->left);
            if (type == TOK_MINUS) emit(fn, node, OP_SUB, 0);
            if (type == TOK_NOT) emit(fn, node, OP_EQZ, 0);
            break;
        default:
            gen_expr(fn, node->left);
            if (type == TOK_AND || type == TOK_OR) {
                /* The right side runs only if the left side hasn't settled it */
                emit(fn, node, OP_IF, 1);
                if (type == TOK_OR) {
                    emit(fn, node, OP_CONST, 1);
                    emit(fn, node, OP_ELSE, 0);
                }
                gen_expr(fn, node->right);
                emit(fn, node, OP_CONST, 0);
                emit(fn, node, OP_NE, 0);
                if (type == TOK_AND) {
                    emit(fn, node, OP_ELSE, 0);
                    emit(fn, node, OP_CONST, 0);
                }
                emit(fn, node, OP_END, 0);
            } else {
                gen_expr(fn, node->right);
                emit(fn, node, binary_op(type), 0);
            }
    }
}

static void gen_statement(Function *fn, const ASTNode *node) {
    if (!node) return;
    switch (node->kind) {
        case NODE_BLOCK:
            for (int i = 0; i < node->child_count; i++) gen_statement(fn, node->children[i]);
            break;
        case NODE_VAR_DECL:
        case NODE_ASSIGN:
            if (!node->left) break;
            gen_expr(fn, node->left);
            emit(fn, node, OP_SET, node->slot);
            break;
        case NODE_RETURN:
            gen_expr(fn, node->left);
            emit(fn, node, OP_RETURN, 0);
            break;
        case NODE_CALL_STMT:
            gen_expr(fn, node->left);
            emit(fn, node, OP_DROP, 0);
            break;
        case NODE_IF:
            gen_expr(fn, node->left);
            emit(fn, node, OP_IF, 0);
            gen_statement(fn, node->right);
            if (node->extra) {
                emit(fn, node, OP_ELSE, 0);
                gen_statement(fn, node->extra);
            }
            emit(fn, node, OP_END, 0);
            break;
        default: /* while: leave the block when the condition is 0, otherwise go round again */
            emit(fn, node, OP_BLOCK, 0);
            emit(fn, node, OP_LOOP, 0);
            gen_expr(fn, node->left);
            emit(fn, node, OP_EQZ, 0);
            emit(fn, node, OP_BR_IF, 1);
            gen_statement(fn, node->right);
            emit(fn, node, OP_BR, 0);
            emit(fn, node, OP_END, 0);
            emit(fn, node, OP_END, 0);
    }
}

Program generate(const ASTNode *program) {
    Program out = {calloc((size_t)program->child_count + 1, sizeof(Function)), program->child_count};
    if (!out.functions) {
        fprintf(stderr, "Out of memory\n");
        exit(1);
    }
    for (int i = 0; i < program->child_count; i++) {
        const ASTNode *node = program->children[i];
        Function *fn = &out.functions[node->slot]; /* a declaration and the function itself share one slot */
        fn->name = node->token.lexeme;
        fn->params = node->child_count;
        if (!node->left) continue;
        fn->written = 1;
        fn->slots = node->left->slot;
        gen_statement(fn, node->left);
        emit(fn, node, OP_CONST, 0); /* what a function gives back if it has no return */
        emit(fn, node, OP_RETURN, 0);
    }
    return out;
}

const char *op_name(Op op) {
    static const char *NAMES[] = {"const", "get", "set", "add", "sub", "mul", "div", "rem", "eq", "ne", "lt", "gt", "le", "ge", "eqz", "call", "drop", "return", "if", "else", "block", "loop", "br", "br_if", "end"};
    return NAMES[op];
}

int op_has_arg(Op op) {
    return op == OP_CONST || op == OP_GET || op == OP_SET || op == OP_CALL || op == OP_BR || op == OP_BR_IF;
}

void print_code(const Program *program) {
    for (int f = 0; f < program->count; f++) {
        const Function *fn = &program->functions[f];
        if (!fn->written) continue;
        printf("%s: %d parameter%s, %d variable%s\n", fn->name, fn->params, fn->params == 1 ? "" : "s", fn->slots - fn->params, fn->slots - fn->params == 1 ? "" : "s");
        int indent = 1;
        for (int i = 0; i < fn->count; i++) {
            Instruction in = fn->code[i];
            if (in.op == OP_END || in.op == OP_ELSE) indent--;
            printf("%*s%s", indent * 2, "", op_name(in.op));
            if (in.op == OP_CALL) printf(" %s", program->functions[in.arg].name);
            else if (op_has_arg(in.op)) printf(" %d", in.arg);
            printf("\n");
            if (in.op == OP_IF || in.op == OP_ELSE || in.op == OP_BLOCK || in.op == OP_LOOP) indent++;
        }
    }
}

void free_program(Program *program) {
    for (int i = 0; i < program->count; i++) free(program->functions[i].code);
    free(program->functions);
}
