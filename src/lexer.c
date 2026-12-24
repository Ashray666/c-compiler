#include "lexer.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void push_token(TokenList *list, Token tok) {
    if (list->count >= list->capacity) {
        size_t new_cap = list->capacity == 0 ? 64 : list->capacity * 2;
        Token *resized = (Token *)realloc(list->data, new_cap * sizeof(Token));
        if (!resized) {
            fprintf(stderr, "Fatal: out of memory in lexer\n");
            exit(1);
        }
        list->data = resized;
        list->capacity = new_cap;
    }
    list->data[list->count++] = tok;
}

static TokenType keyword_or_ident(const char *s) {
    if (strcmp(s, "int") == 0) return TOK_INT;
    if (strcmp(s, "return") == 0) return TOK_RETURN;
    if (strcmp(s, "if") == 0) return TOK_IF;
    if (strcmp(s, "else") == 0) return TOK_ELSE;
    if (strcmp(s, "while") == 0) return TOK_WHILE;
    return TOK_IDENT;
}

const char *token_type_name(TokenType type) {
    switch (type) {
        case TOK_EOF: return "EOF";
        case TOK_INT: return "KW_INT";
        case TOK_RETURN: return "KW_RETURN";
        case TOK_IF: return "KW_IF";
        case TOK_ELSE: return "KW_ELSE";
        case TOK_WHILE: return "KW_WHILE";
        case TOK_IDENT: return "IDENT";
        case TOK_NUMBER: return "NUMBER";
        case TOK_PLUS: return "PLUS";
        case TOK_MINUS: return "MINUS";
        case TOK_STAR: return "STAR";
        case TOK_SLASH: return "SLASH";
        case TOK_ASSIGN: return "ASSIGN";
        case TOK_EQ: return "EQ";
        case TOK_NEQ: return "NEQ";
        case TOK_LT: return "LT";
        case TOK_LTE: return "LTE";
        case TOK_GT: return "GT";
        case TOK_GTE: return "GTE";
        case TOK_LPAREN: return "LPAREN";
        case TOK_RPAREN: return "RPAREN";
        case TOK_LBRACE: return "LBRACE";
        case TOK_RBRACE: return "RBRACE";
        case TOK_SEMI: return "SEMI";
        case TOK_COMMA: return "COMMA";
        default: return "UNKNOWN";
    }
}

int tokenize(const char *src, TokenList *out, int *error_count) {
    out->data = NULL;
    out->count = 0;
    out->capacity = 0;
    *error_count = 0;

    int line = 1;
    int col = 1;
    size_t i = 0;

    while (src[i] != '\0') {
        char c = src[i];

        if (c == ' ' || c == '\t' || c == '\r') {
            i++;
            col++;
            continue;
        }
        if (c == '\n') {
            i++;
            line++;
            col = 1;
            continue;
        }

        if (c == '/' && src[i + 1] == '/') {
            while (src[i] != '\0' && src[i] != '\n') {
                i++;
                col++;
            }
            continue;
        }

        if (c == '/' && src[i + 1] == '*') {
            i += 2;
            col += 2;
            while (src[i] != '\0' && !(src[i] == '*' && src[i + 1] == '/')) {
                if (src[i] == '\n') {
                    line++;
                    col = 1;
                } else {
                    col++;
                }
                i++;
            }
            if (src[i] == '\0') {
                fprintf(stderr, "[Lexer Error] Line %d: Unterminated block comment\n", line);
                (*error_count)++;
                break;
            }
            i += 2;
            col += 2;
            continue;
        }

        if (isalpha((unsigned char)c) || c == '_') {
            Token tok = {TOK_IDENT, {0}, line, col};
            size_t len = 0;
            while (isalnum((unsigned char)src[i]) || src[i] == '_') {
                if (len < sizeof(tok.lexeme) - 1) {
                    tok.lexeme[len++] = src[i];
                }
                i++;
                col++;
            }
            tok.lexeme[len] = '\0';
            tok.type = keyword_or_ident(tok.lexeme);
            push_token(out, tok);
            continue;
        }

        if (isdigit((unsigned char)c)) {
            Token tok = {TOK_NUMBER, {0}, line, col};
            size_t len = 0;
            while (isdigit((unsigned char)src[i])) {
                if (len < sizeof(tok.lexeme) - 1) {
                    tok.lexeme[len++] = src[i];
                }
                i++;
                col++;
            }
            tok.lexeme[len] = '\0';
            push_token(out, tok);
            continue;
        }

        if (c == '=' && src[i + 1] == '=') {
            Token tok = {TOK_EQ, "==", line, col};
            push_token(out, tok);
            i += 2; col += 2;
            continue;
        }
        if (c == '!' && src[i + 1] == '=') {
            Token tok = {TOK_NEQ, "!=", line, col};
            push_token(out, tok);
            i += 2; col += 2;
            continue;
        }
        if (c == '<' && src[i + 1] == '=') {
            Token tok = {TOK_LTE, "<=", line, col};
            push_token(out, tok);
            i += 2; col += 2;
            continue;
        }
        if (c == '>' && src[i + 1] == '=') {
            Token tok = {TOK_GTE, ">=", line, col};
            push_token(out, tok);
            i += 2; col += 2;
            continue;
        }

        Token tok = {TOK_UNKNOWN, {c, '\0'}, line, col};
        switch (c) {
            case '+': tok.type = TOK_PLUS; break;
            case '-': tok.type = TOK_MINUS; break;
            case '*': tok.type = TOK_STAR; break;
            case '/': tok.type = TOK_SLASH; break;
            case '=': tok.type = TOK_ASSIGN; break;
            case '<': tok.type = TOK_LT; break;
            case '>': tok.type = TOK_GT; break;
            case '(': tok.type = TOK_LPAREN; break;
            case ')': tok.type = TOK_RPAREN; break;
            case '{': tok.type = TOK_LBRACE; break;
            case '}': tok.type = TOK_RBRACE; break;
            case ';': tok.type = TOK_SEMI; break;
            case ',': tok.type = TOK_COMMA; break;
            default:
                fprintf(stderr, "[Lexer Error] Line %d, Col %d: Unexpected character '%c'\n", line, col, c);
                (*error_count)++;
                break;
        }
        if (tok.type != TOK_UNKNOWN) {
            push_token(out, tok);
        }
        i++;
        col++;
    }

    Token eof_tok = {TOK_EOF, "EOF", line, col};
    push_token(out, eof_tok);
    return *error_count == 0 ? 0 : 1;
}

void free_token_list(TokenList *list) {
    free(list->data);
    list->data = NULL;
    list->count = 0;
    list->capacity = 0;
}
