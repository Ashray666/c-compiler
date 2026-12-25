/* What the web page draws: the tokens, the tree, the mistakes and the instructions, as JSON. */
#include "json.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char *data;
    int count;
    int capacity;
} Text;

static void add(Text *t, const char *format, ...) {
    char part[256];
    va_list args;
    va_start(args, format);
    vsnprintf(part, sizeof(part), format, args);
    va_end(args);
    for (const char *c = part;; c++) {
        t->data = grow(t->data, &t->capacity, t->count, 1);
        t->data[t->count] = *c;
        if (!*c) return; /* keep the 0 at the end, but write over it next time */
        t->count++;
    }
}

static void add_string(Text *t, const char *s) {
    add(t, "\"");
    for (; *s; s++) add(t, *s == '"' || *s == '\\' ? "\\%c" : (unsigned char)*s < 32 ? " " : "%c", *s);
    add(t, "\"");
}

static void add_node(Text *t, const ASTNode *node) {
    if (!node) {
        add(t, "null");
        return;
    }
    add(t, "{\"kind\":\"%s\",\"token\":%d,\"children\":[", node_kind_name(node->kind), node->index);
    for (int i = 0; i < node->child_count; i++) {
        if (i) add(t, ",");
        add_node(t, node->children[i]);
    }
    const ASTNode *rest[] = {node->left, node->right, node->extra};
    for (int i = 0, any = node->child_count; i < 3; i++) {
        if (!rest[i]) continue;
        if (any++) add(t, ",");
        add_node(t, rest[i]);
    }
    add(t, "]}");
}

char *to_json(const TokenList *tokens, const ASTNode *ast, const Program *program, const Diagnostics *diags) {
    Text t = {NULL, 0, 0};
    add(&t, "{\"tokens\":[");
    for (int i = 0; i < tokens->count; i++) {
        const Token *k = &tokens->data[i];
        add(&t, "%s{\"type\":\"%s\",\"text\":", i ? "," : "", token_type_name(k->type));
        add_string(&t, k->lexeme);
        add(&t, ",\"line\":%d,\"col\":%d,\"at\":%d,\"length\":%d}", k->line, k->col, k->offset, k->length);
    }
    add(&t, "],\"errors\":[");
    for (int i = 0; i < diags->count; i++) {
        add(&t, "%s{\"line\":%d,\"col\":%d,\"message\":", i ? "," : "", diags->data[i].line, diags->data[i].col);
        add_string(&t, diags->data[i].message);
        add(&t, "}");
    }
    add(&t, "],\"tree\":");
    add_node(&t, ast);
    add(&t, ",\"functions\":[");
    for (int f = 0; program && f < program->count; f++) {
        const Function *fn = &program->functions[f];
        add(&t, "%s{\"name\":", f ? "," : "");
        add_string(&t, fn->name ? fn->name : "");
        add(&t, ",\"params\":%d,\"slots\":%d,\"written\":%s,\"code\":[", fn->params, fn->slots, fn->written ? "true" : "false");
        for (int i = 0; i < fn->count; i++) add(&t, "%s[\"%s\",%d,%d]", i ? "," : "", op_name(fn->code[i].op), fn->code[i].arg, fn->code[i].index);
        add(&t, "]}");
    }
    add(&t, "]}");
    return t.data;
}
