#ifndef LEXER_H
#define LEXER_H

#include "diag.h"

typedef enum {
    TOK_EOF = 0,
    TOK_INT, TOK_RETURN, TOK_IF, TOK_ELSE, TOK_WHILE,
    TOK_IDENT, TOK_NUMBER,
    TOK_PLUS, TOK_MINUS, TOK_STAR, TOK_SLASH, TOK_PERCENT,
    TOK_NOT, TOK_AND, TOK_OR,
    TOK_ASSIGN, TOK_EQ, TOK_NEQ, TOK_LT, TOK_LTE, TOK_GT, TOK_GTE,
    TOK_LPAREN, TOK_RPAREN, TOK_LBRACE, TOK_RBRACE, TOK_SEMI, TOK_COMMA
} TokenType;

typedef struct {
    TokenType type;
    char lexeme[64];
    int value; /* what a number is worth */
    int line;
    int col;
    int offset; /* where it starts in the source, and how long it is */
    int length;
} Token;

typedef struct {
    Token *data;
    int count;
    int capacity;
} TokenList;

const char *token_type_name(TokenType type);
void tokenize(const char *source, TokenList *out, Diagnostics *diags);
void free_token_list(TokenList *list);

#endif
