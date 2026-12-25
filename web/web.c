/* The compiler as a library, for the web page. scripts/build_web.sh turns this and src/ into
   site/compiler.wasm, so the page runs the same code as the command. */
#include "../src/check.h"
#include "../src/json.h"
#include "../src/wasm.h"
#include <stdlib.h>

#define EXPORT(name) __attribute__((export_name(name)))

static Bytes module;

EXPORT("allocate") char *allocate(int size) {
    return malloc((size_t)size);
}

EXPORT("release") void release(void *memory) {
    free(memory);
}

/* Takes the source, gives back JSON. If there were no mistakes, the finished program is at module_data. */
EXPORT("compile") char *compile(const char *source) {
    Diagnostics diags = {NULL, 0, 0};
    TokenList tokens = {NULL, 0, 0};
    ASTNode *ast = NULL;
    Program program = {NULL, 0};
    free(module.data);
    module = (Bytes){NULL, 0, 0};

    tokenize(source, &tokens, &diags);
    if (diags.count == 0) ast = parse_program(&tokens, &diags);
    if (diags.count == 0) check_program(ast, &diags);
    if (diags.count == 0) {
        program = generate(ast);
        module = write_wasm(&program);
    }
    char *json = to_json(&tokens, ast, &program, &diags);
    free_program(&program);
    free_ast(ast);
    free_token_list(&tokens);
    free_diagnostics(&diags);
    return json;
}

EXPORT("module_data") unsigned char *module_data(void) {
    return module.data;
}

EXPORT("module_size") int module_size(void) {
    return module.count;
}
