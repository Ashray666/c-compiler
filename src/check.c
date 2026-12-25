/* Step 3: does it mean anything? Every name has to be declared before it's used, once, and called
   with the right number of arguments. Each variable gets a numbered slot, so that later steps
   never look at names again. A function's slot is its number in the program. */
#include "check.h"
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *name;
    int slot;
    int depth; /* how many blocks deep it was declared */
} Variable;

typedef struct {
    ASTNode *program;
    int functions; /* how many have been seen so far */
    Variable *vars; /* the variables in scope, innermost last */
    int count;
    int capacity;
    int slots; /* how many the current function has needed so far */
    int depth;
    Diagnostics *diags;
} Checker;

static void complain(Checker *c, const ASTNode *at, const char *format, const char *name) {
    report(c->diags, at->token.line, at->token.col, format, name);
}

static Variable *find_variable(Checker *c, const char *name) {
    for (int i = c->count - 1; i >= 0; i--) if (strcmp(c->vars[i].name, name) == 0) return &c->vars[i];
    return NULL;
}

/* The first function with this name, which is the one that calls refer to. */
static ASTNode *find_function(Checker *c, const char *name) {
    for (int i = 0; i < c->functions; i++) if (strcmp(c->program->children[i]->token.lexeme, name) == 0) return c->program->children[i];
    return NULL;
}

static void declare(Checker *c, ASTNode *node) {
    Variable *old = find_variable(c, node->token.lexeme);
    if (old && old->depth == c->depth) complain(c, node, "'%s' is already declared in this block", node->token.lexeme);
    node->slot = c->slots++;
    c->vars = grow(c->vars, &c->capacity, c->count, sizeof(Variable));
    c->vars[c->count++] = (Variable){node->token.lexeme, node->slot, c->depth};
}

static void use(Checker *c, ASTNode *node) {
    const char *name = node->token.lexeme;
    Variable *var = find_variable(c, name);
    if (var) node->slot = var->slot;
    else complain(c, node, find_function(c, name) ? "'%s' is a function. To call it, add ( )" : "'%s' isn't declared", name);
}

static void check_call(Checker *c, ASTNode *node) {
    const char *name = node->token.lexeme;
    ASTNode *fn = find_function(c, name);
    if (find_variable(c, name)) complain(c, node, "'%s' is a variable, so it can't be called", name);
    else if (!fn) complain(c, node, "'%s' isn't declared before this call", name);
    else if (fn->child_count != node->child_count) report(c->diags, node->token.line, node->token.col, "'%s' takes %d argument%s, not %d", name, fn->child_count, fn->child_count == 1 ? "" : "s", node->child_count);
    else node->slot = fn->slot;
}

static void check_node(Checker *c, ASTNode *node) {
    if (!node) return;
    int outer = c->count;
    if (node->kind == NODE_BLOCK) c->depth++;
    if (node->kind == NODE_VAR_DECL) declare(c, node); /* before its value, so int x = x; means itself, as in C */
    if (node->kind == NODE_ASSIGN || node->kind == NODE_IDENT) use(c, node);
    if (node->kind == NODE_CALL) check_call(c, node);

    for (int i = 0; i < node->child_count; i++) check_node(c, node->children[i]);
    check_node(c, node->left);
    check_node(c, node->right);
    check_node(c, node->extra);

    if (node->kind == NODE_BLOCK) {
        c->depth--;
        c->count = outer; /* what was declared inside ends here */
    }
}

static void check_function(Checker *c, ASTNode *fn, int number) {
    ASTNode *first = find_function(c, fn->token.lexeme);
    c->functions = number + 1; /* from here on it can be called, also by itself */
    fn->slot = first ? first->slot : number;
    if (first) {
        if (first->child_count != fn->child_count) complain(c, fn, "'%s' was declared with a different number of parameters", fn->token.lexeme);
        for (int i = 0; i < number; i++) {
            ASTNode *other = c->program->children[i];
            if (fn->left && other->left && strcmp(other->token.lexeme, fn->token.lexeme) == 0) complain(c, fn, "'%s' is already written above", fn->token.lexeme);
        }
    }
    if (fn->child_count > MAX_PARAMS) complain(c, fn, "'%s' has more than 6 parameters", fn->token.lexeme);
    if (!fn->left) return;

    /* The parameters and the body's own variables share one scope */
    c->count = c->slots = c->depth = 0;
    for (int i = 0; i < fn->child_count; i++) declare(c, fn->children[i]);
    for (int i = 0; i < fn->left->child_count; i++) check_node(c, fn->left->children[i]);
    fn->left->slot = c->slots;
}

/* putchar is the one function that may stay unwritten. The machine that runs the program has it. */
static int is_written(ASTNode *program, const char *name) {
    if (strcmp(name, "putchar") == 0) return 1;
    for (int i = 0; i < program->child_count; i++) if (program->children[i]->left && strcmp(program->children[i]->token.lexeme, name) == 0) return 1;
    return 0;
}

static void find_unwritten(Checker *c, const ASTNode *node) {
    if (!node) return;
    if (node->kind == NODE_CALL && find_function(c, node->token.lexeme) && !is_written(c->program, node->token.lexeme)) complain(c, node, "'%s' is declared but never written", node->token.lexeme);
    for (int i = 0; i < node->child_count; i++) find_unwritten(c, node->children[i]);
    find_unwritten(c, node->left);
    find_unwritten(c, node->right);
    find_unwritten(c, node->extra);
}

void check_program(ASTNode *program, Diagnostics *diags) {
    Checker c = {program, 0, NULL, 0, 0, 0, 0, diags};
    for (int i = 0; i < program->child_count; i++) check_function(&c, program->children[i], i);
    find_unwritten(&c, program);
    if (!is_written(program, "main")) report(diags, 1, 1, "There's no main function, so the program has nowhere to start");
    free(c.vars);
}
