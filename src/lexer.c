/* Step 1: text into tokens. `x = 10;` becomes  IDENT x, ASSIGN, NUMBER 10, SEMI. */
#include "lexer.h"
#include <ctype.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

/* Longest first, so that "<=" isn't read as "<" and "=". */
static const struct { const char *text; TokenType type; const char *name; } SYMBOLS[] = {
    {"==", TOK_EQ, "EQ"},         {"!=", TOK_NEQ, "NEQ"},     {"<=", TOK_LTE, "LTE"},
    {">=", TOK_GTE, "GTE"},       {"&&", TOK_AND, "AND"},     {"||", TOK_OR, "OR"},
    {"+", TOK_PLUS, "PLUS"},      {"-", TOK_MINUS, "MINUS"},  {"*", TOK_STAR, "STAR"},
    {"/", TOK_SLASH, "SLASH"},    {"%", TOK_PERCENT, "PERCENT"}, {"!", TOK_NOT, "NOT"},
    {"=", TOK_ASSIGN, "ASSIGN"},  {"<", TOK_LT, "LT"},        {">", TOK_GT, "GT"},
    {"(", TOK_LPAREN, "LPAREN"},  {")", TOK_RPAREN, "RPAREN"},
    {"{", TOK_LBRACE, "LBRACE"},  {"}", TOK_RBRACE, "RBRACE"},
    {";", TOK_SEMI, "SEMI"},      {",", TOK_COMMA, "COMMA"},
};
static const struct { const char *text; TokenType type; const char *name; } KEYWORDS[] = {
    {"int", TOK_INT, "KW_INT"},   {"return", TOK_RETURN, "KW_RETURN"}, {"if", TOK_IF, "KW_IF"},
    {"else", TOK_ELSE, "KW_ELSE"}, {"while", TOK_WHILE, "KW_WHILE"},
};
#define LENGTH(array) (int)(sizeof(array) / sizeof((array)[0]))

const char *token_type_name(TokenType type) {
    for (int i = 0; i < LENGTH(SYMBOLS); i++) if (SYMBOLS[i].type == type) return SYMBOLS[i].name;
    for (int i = 0; i < LENGTH(KEYWORDS); i++) if (KEYWORDS[i].type == type) return KEYWORDS[i].name;
    return type == TOK_IDENT ? "IDENT" : type == TOK_NUMBER ? "NUMBER" : "EOF";
}

static int is_name_char(char c) {
    return isalnum((unsigned char)c) || c == '_';
}

/* Decimal, octal (starts with 0) or hexadecimal (starts with 0x). */
static void read_number(Token *tok, const char *text, Diagnostics *diags) {
    int base = text[0] != '0' ? 10 : text[1] == 'x' || text[1] == 'X' ? 16 : 8;
    int start = base == 16 ? 2 : 0;
    long long value = 0;
    for (int i = start; i < tok->length; i++) {
        char c = (char)tolower((unsigned char)text[i]);
        int digit = isdigit((unsigned char)c) ? c - '0' : c >= 'a' && c <= 'z' ? c - 'a' + 10 : 99;
        if (digit >= base) {
            report(diags, tok->line, tok->col, "'%s' isn't a number%s", tok->lexeme, base == 8 ? ", because a number that starts with 0 is octal" : "");
            return;
        }
        if (value <= INT_MAX) value = value * base + digit;
    }
    if (tok->length == start) report(diags, tok->line, tok->col, "'%s' isn't a number", tok->lexeme);
    if (value > INT_MAX) report(diags, tok->line, tok->col, "%s is too big for an int. The largest is %d", tok->lexeme, INT_MAX);
    else tok->value = (int)value;
}

static void push_token(TokenList *list, Token tok) {
    list->data = grow(list->data, &list->capacity, list->count, sizeof(Token));
    list->data[list->count++] = tok;
}

void tokenize(const char *src, TokenList *out, Diagnostics *diags) {
    int i = 0, line = 1, line_start = 0;

    for (;;) {
        /* Skip spaces and comments */
        if (src[i] == '\n') {
            i++;
            line++;
            line_start = i;
            continue;
        }
        if (isspace((unsigned char)src[i])) {
            i++;
            continue;
        }
        if (src[i] == '/' && src[i + 1] == '/') {
            while (src[i] != '\0' && src[i] != '\n') i++;
            continue;
        }

        Token tok = {TOK_EOF, "end of file", 0, line, i - line_start + 1, i, 0};

        if (src[i] == '/' && src[i + 1] == '*') {
            i += 2;
            while (src[i] != '\0' && !(src[i] == '*' && src[i + 1] == '/')) {
                if (src[i] == '\n') {
                    line++;
                    line_start = i + 1;
                }
                i++;
            }
            if (src[i] != '\0') {
                i += 2;
                continue;
            }
            report(diags, tok.line, tok.col, "This comment is never closed with */");
            tok.line = line;
            tok.col = i - line_start + 1;
            tok.offset = i;
        }

        if (src[i] == '\0') {
            push_token(out, tok);
            return;
        }

        if (is_name_char(src[i])) {
            while (is_name_char(src[i + tok.length])) tok.length++;
            int kept = tok.length < 63 ? tok.length : 63;
            memcpy(tok.lexeme, src + i, (size_t)kept);
            tok.lexeme[kept] = '\0';
            if (isdigit((unsigned char)src[i])) {
                tok.type = TOK_NUMBER;
                read_number(&tok, src + i, diags);
            } else {
                tok.type = TOK_IDENT;
                for (int k = 0; k < LENGTH(KEYWORDS); k++) if (strcmp(tok.lexeme, KEYWORDS[k].text) == 0) tok.type = KEYWORDS[k].type;
                if (tok.length > 63) report(diags, tok.line, tok.col, "This name is longer than 63 characters");
            }
        } else if ((src[i] == '-' || src[i] == '+') && src[i + 1] == src[i]) {
            /* C reads these as one operator, so taking them for two minuses would change the meaning */
            report(diags, tok.line, tok.col, "%c%c isn't supported. Write x = x %c 1 instead", src[i], src[i], src[i]);
            i += 2;
            continue;
        } else {
            for (int k = 0; k < LENGTH(SYMBOLS) && tok.length == 0; k++) {
                if (strncmp(src + i, SYMBOLS[k].text, strlen(SYMBOLS[k].text)) == 0) {
                    tok.type = SYMBOLS[k].type;
                    tok.length = (int)strlen(SYMBOLS[k].text);
                    strcpy(tok.lexeme, SYMBOLS[k].text);
                }
            }
            if (tok.length == 0) {
                if (isprint((unsigned char)src[i])) report(diags, tok.line, tok.col, "'%c' doesn't belong here", src[i]);
                else report(diags, tok.line, tok.col, "Character number %d doesn't belong here", (unsigned char)src[i]);
                i++;
                while (((unsigned char)src[i] & 0xC0) == 0x80) i++; /* the rest of a UTF-8 character */
                continue;
            }
        }
        push_token(out, tok);
        i += tok.length;
    }
}

void free_token_list(TokenList *list) {
    free(list->data);
    list->data = NULL;
    list->count = list->capacity = 0;
}
