/* The command: reads a file, runs the steps in order, and writes what was asked for. */
#include "check.h"
#include "json.h"
#include "wasm.h"
#include "x86.h"
#include <stdlib.h>
#include <string.h>

static const char *USAGE =
    "Usage: c_compiler <file.c> [options]\n"
    "  --tokens        print the tokens\n"
    "  --ast           print the syntax tree (this is what you get without options)\n"
    "  --code          print the stack instructions\n"
    "  --json          print all of it as JSON\n"
    "  --asm <file.s>  write x86-64 assembly. To run it: gcc file.s -o program\n"
    "  --wasm <file>   write a WebAssembly file\n";

static char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    char *text = NULL;
    int count = 0, capacity = 0, c;
    if (!f) {
        fprintf(stderr, "Can't open %s\n", path);
        return NULL;
    }
    while ((c = fgetc(f)) != EOF) {
        if (c == 0) c = 1; /* a 0 would end the text early. This one is reported by the lexer */
        text = grow(text, &capacity, count, 1);
        text[count++] = (char)c;
    }
    int failed = ferror(f);
    fclose(f);
    if (failed) {
        fprintf(stderr, "Can't read %s\n", path);
        free(text);
        return NULL;
    }
    text = grow(text, &capacity, count, 1);
    text[count] = '\0';
    return text;
}

static FILE *open_output(const char *path) {
    FILE *f = fopen(path, "wb");
    if (!f) fprintf(stderr, "Can't write %s\n", path);
    return f;
}

int main(int argc, char **argv) {
    int tokens_wanted = 0, ast_wanted = argc == 2, code_wanted = 0, json_wanted = 0;
    const char *path = NULL, *asm_path = NULL, *wasm_path = NULL;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--tokens") == 0) tokens_wanted = 1;
        else if (strcmp(argv[i], "--ast") == 0) ast_wanted = 1;
        else if (strcmp(argv[i], "--code") == 0) code_wanted = 1;
        else if (strcmp(argv[i], "--json") == 0) json_wanted = 1;
        else if (strcmp(argv[i], "--asm") == 0 && i + 1 < argc) asm_path = argv[++i];
        else if (strcmp(argv[i], "--wasm") == 0 && i + 1 < argc) wasm_path = argv[++i];
        else if (!path && argv[i][0] != '-') path = argv[i];
        else path = NULL, i = argc;
    }
    if (!path) {
        fputs(USAGE, stderr);
        return 2;
    }
    char *source = read_file(path);
    if (!source) return 2;

    Diagnostics diags = {NULL, 0, 0};
    TokenList tokens = {NULL, 0, 0};
    ASTNode *ast = NULL;
    Program program = {NULL, 0};

    /* Each step runs only if the one before it found nothing wrong */
    tokenize(source, &tokens, &diags);
    if (diags.count == 0) ast = parse_program(&tokens, &diags);
    if (diags.count == 0) check_program(ast, &diags);
    if (diags.count == 0) program = generate(ast);

    int status = diags.count ? 1 : 0;
    for (int i = 0; i < diags.count; i++) fprintf(stderr, "%s:%d:%d: error: %s\n", path, diags.data[i].line, diags.data[i].col, diags.data[i].message);

    if (tokens_wanted) {
        for (int i = 0; i < tokens.count; i++) printf("%3d:%-3d %-10s %s\n", tokens.data[i].line, tokens.data[i].col, token_type_name(tokens.data[i].type), tokens.data[i].type == TOK_EOF ? "" : tokens.data[i].lexeme);
    }
    if (json_wanted) {
        char *json = to_json(&tokens, ast, &program, &diags);
        puts(json);
        free(json);
    }
    if (status == 0) {
        if (ast_wanted) print_ast(ast, 0);
        if (code_wanted) print_code(&program);
        if (asm_path) {
#ifdef _WIN32
            int windows = 1;
#else
            int windows = 0;
#endif
            FILE *f = open_output(asm_path);
            if (f) write_x86(f, &program, windows);
            if (!f || fclose(f) != 0) status = 2;
        }
        if (wasm_path) {
            Bytes bytes = write_wasm(&program);
            FILE *f = open_output(wasm_path);
            if (!f || fwrite(bytes.data, 1, (size_t)bytes.count, f) != (size_t)bytes.count) status = 2;
            if (f && fclose(f) != 0) status = 2;
            free(bytes.data);
        }
    }

    free_program(&program);
    free_ast(ast);
    free_token_list(&tokens);
    free_diagnostics(&diags);
    free(source);
    return status;
}
