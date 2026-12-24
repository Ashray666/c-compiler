#ifndef PARSER_H
#define PARSER_H

#include "lexer.h"

typedef enum {
    NODE_PROGRAM,
    NODE_FUNCTION,
    NODE_PARAM,
    NODE_BLOCK,
    NODE_VAR_DECL,
    NODE_ASSIGN,
    NODE_RETURN,
    NODE_IF,
    NODE_WHILE,
    NODE_BINARY,
    NODE_UNARY,
    NODE_NUMBER,
    NODE_IDENT
} NodeKind;

typedef struct ASTNode {
    NodeKind kind;
    char text[64];
    struct ASTNode *left;
    struct ASTNode *right;
    struct ASTNode *extra;
    struct ASTNode **children;
    size_t child_count;
} ASTNode;

ASTNode *parse_program(const TokenList *tokens, int *error_count);
void print_ast(const ASTNode *node, int indent);
void free_ast(ASTNode *node);

#endif
