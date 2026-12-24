#ifndef LEXER_H
#define LEXER_H

#include <stddef.h>

typedef enum {
    TOK_EOF = 0,
    TOK_INT,
    TOK_RETURN,
    TOK_IF,
    TOK_ELSE,
    TOK_WHILE,
    TOK_IDENT,
    TOK_NUMBER,
    TOK_PLUS,
    TOK_MINUS,
    TOK_STAR,
    TOK_SLASH,
    TOK_ASSIGN,
    TOK_EQ,
    TOK_NEQ,
    TOK_LT,
    TOK_LTE,
    TOK_GT,
    TOK_GTE,
    TOK_LPAREN,
    TOK_RPAREN,
    TOK_LBRACE,
    TOK_RBRACE,
    TOK_SEMI,
    TOK_COMMA,
    TOK_UNKNOWN
} TokenType;

typedef struct {
    TokenType type;
    char lexeme[64];
    int line;
    int col;
} Token;

typedef struct {
    Token *data;
    size_t count;
    size_t capacity;
} TokenList;

const char *token_type_name(TokenType type);
int tokenize(const char *source, TokenList *out, int *error_count);
void free_token_list(TokenList *list);

#endif
