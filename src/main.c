#include "lexer.h"
#include "parser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "Error: Could not open file '%s'\n", path);
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    rewind(f);

    char *buf = (char *)malloc((size_t)size + 1);
    if (!buf) {
        fclose(f);
        fprintf(stderr, "Error: Out of memory reading file\n");
        return NULL;
    }
    size_t read_bytes = fread(buf, 1, (size_t)size, f);
    buf[read_bytes] = '\0';
    fclose(f);
    return buf;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        printf("Usage: %s <source.c> [--tokens] [--ast]\n", argv[0]);
        return 1;
    }

    int show_tokens = 0;
    int show_ast = 0;
    for (int i = 2; i < argc; i++) {
        if (strcmp(argv[i], "--tokens") == 0) show_tokens = 1;
        if (strcmp(argv[i], "--ast") == 0) show_ast = 1;
    }
    if (!show_tokens && !show_ast) {
        show_ast = 1;
    }

    char *source = read_file(argv[1]);
    if (!source) return 1;

    TokenList tokens;
    int lex_errors = 0;
    tokenize(source, &tokens, &lex_errors);

    if (show_tokens) {
        printf("=== TOKENS (%zu) ===\n", tokens.count);
        for (size_t i = 0; i < tokens.count; i++) {
            Token t = tokens.data[i];
            printf("  L%d:C%d  %-10s  %s\n", t.line, t.col, token_type_name(t.type), t.lexeme);
        }
    }

    if (lex_errors > 0) {
        fprintf(stderr, "Lexing failed with %d error(s).\n", lex_errors);
        free_token_list(&tokens);
        free(source);
        return 1;
    }

    int parse_errors = 0;
    ASTNode *ast = parse_program(&tokens, &parse_errors);

    if (show_ast && parse_errors == 0) {
        printf("=== ABSTRACT SYNTAX TREE ===\n");
        print_ast(ast, 0);
    }

    int status = parse_errors == 0 ? 0 : 1;
    if (status == 0) {
        printf("\n[OK] Syntax validation succeeded (%zu tokens, 0 errors).\n", tokens.count);
    } else {
        fprintf(stderr, "\n[FAILED] Parsing finished with %d syntax error(s).\n", parse_errors);
    }

    free_ast(ast);
    free_token_list(&tokens);
    free(source);
    return status;
}
