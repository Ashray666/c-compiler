#ifndef PARSER_H
#define PARSER_H

#include "lexer.h"

typedef enum {
    NODE_PROGRAM,   /* children: functions */
    NODE_FUNCTION,  /* children: parameters. left: body, or NULL for a declaration */
    NODE_PARAM,
    NODE_BLOCK,     /* children: statements */
    NODE_VAR_DECL,  /* left: first value, or NULL */
    NODE_ASSIGN,    /* left: new value */
    NODE_RETURN,    /* left: value */
    NODE_IF,        /* left: condition. right: then. extra: else, or NULL */
    NODE_WHILE,     /* left: condition. right: body */
    NODE_CALL_STMT, /* left: the call */
    NODE_BINARY,    /* left and right */
    NODE_UNARY,     /* left */
    NODE_CALL,      /* children: arguments */
    NODE_NUMBER,
    NODE_IDENT
} NodeKind;

typedef struct ASTNode {
    NodeKind kind;
    Token token; /* the name, operator or keyword that this node stands for */
    int index;   /* which token that is */
    int slot;    /* filled in by check.c: which variable or function a name means, or how many variables a function has */
    struct ASTNode *left;
    struct ASTNode *right;
    struct ASTNode *extra;
    struct ASTNode **children;
    int child_count;
    int child_capacity;
} ASTNode;

const char *node_kind_name(NodeKind kind);
ASTNode *parse_program(const TokenList *tokens, Diagnostics *diags);
void print_ast(const ASTNode *node, int indent);
void free_ast(ASTNode *node);

#endif
