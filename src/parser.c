#include "parser.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    const TokenList *tokens;
    size_t pos;
    int errors;
} Parser;

static ASTNode *new_node(NodeKind kind, const char *text) {
    ASTNode *n = (ASTNode *)calloc(1, sizeof(ASTNode));
    if (!n) {
        fprintf(stderr, "Fatal: out of memory in parser\n");
        exit(1);
    }
    n->kind = kind;
    if (text) {
        snprintf(n->text, sizeof(n->text), "%s", text);
    }
    return n;
}

static void add_child(ASTNode *parent, ASTNode *child) {
    if (!child) return;
    ASTNode **next = (ASTNode **)realloc(
        parent->children, (parent->child_count + 1) * sizeof(ASTNode *)
    );
    if (!next) {
        fprintf(stderr, "Fatal: out of memory adding AST child\n");
        exit(1);
    }
    parent->children = next;
    parent->children[parent->child_count++] = child;
}

static Token peek(const Parser *p) {
    return p->tokens->data[p->pos];
}

static Token advance(Parser *p) {
    Token current = p->tokens->data[p->pos];
    if (current.type != TOK_EOF) {
        p->pos++;
    }
    return current;
}

static int check(const Parser *p, TokenType type) {
    return peek(p).type == type;
}

static int match(Parser *p, TokenType type) {
    if (check(p, type)) {
        advance(p);
        return 1;
    }
    return 0;
}

static int expect(Parser *p, TokenType type, const char *msg) {
    if (match(p, type)) return 1;
    Token t = peek(p);
    fprintf(stderr, "[Syntax Error] Line %d, Col %d: %s (got '%s')\n",
            t.line, t.col, msg, t.lexeme);
    p->errors++;
    return 0;
}

static void synchronize_stmt(Parser *p) {
    while (!check(p, TOK_EOF)) {
        if (check(p, TOK_SEMI)) {
            advance(p);
            return;
        }
        if (check(p, TOK_RBRACE)) {
            return;
        }
        advance(p);
    }
}

static ASTNode *parse_expr(Parser *p);
static ASTNode *parse_statement(Parser *p);
static ASTNode *parse_block(Parser *p);

static ASTNode *parse_primary(Parser *p) {
    Token t = peek(p);
    if (match(p, TOK_NUMBER)) {
        return new_node(NODE_NUMBER, t.lexeme);
    }
    if (match(p, TOK_IDENT)) {
        return new_node(NODE_IDENT, t.lexeme);
    }
    if (match(p, TOK_LPAREN)) {
        ASTNode *inner = parse_expr(p);
        expect(p, TOK_RPAREN, "Expected ')' after expression");
        return inner;
    }
    fprintf(stderr, "[Syntax Error] Line %d, Col %d: Expected expression (got '%s')\n",
            t.line, t.col, t.lexeme);
    p->errors++;
    return NULL;
}

static ASTNode *parse_unary(Parser *p) {
    if (check(p, TOK_MINUS) || check(p, TOK_PLUS)) {
        Token op = advance(p);
        ASTNode *node = new_node(NODE_UNARY, op.lexeme);
        node->left = parse_unary(p);
        return node;
    }
    return parse_primary(p);
}

static ASTNode *parse_multiplicative(Parser *p) {
    ASTNode *left = parse_unary(p);
    while (check(p, TOK_STAR) || check(p, TOK_SLASH)) {
        Token op = advance(p);
        ASTNode *bin = new_node(NODE_BINARY, op.lexeme);
        bin->left = left;
        bin->right = parse_unary(p);
        left = bin;
    }
    return left;
}

static ASTNode *parse_additive(Parser *p) {
    ASTNode *left = parse_multiplicative(p);
    while (check(p, TOK_PLUS) || check(p, TOK_MINUS)) {
        Token op = advance(p);
        ASTNode *bin = new_node(NODE_BINARY, op.lexeme);
        bin->left = left;
        bin->right = parse_multiplicative(p);
        left = bin;
    }
    return left;
}

static ASTNode *parse_comparison(Parser *p) {
    ASTNode *left = parse_additive(p);
    while (check(p, TOK_LT) || check(p, TOK_LTE) || check(p, TOK_GT) || check(p, TOK_GTE)) {
        Token op = advance(p);
        ASTNode *bin = new_node(NODE_BINARY, op.lexeme);
        bin->left = left;
        bin->right = parse_additive(p);
        left = bin;
    }
    return left;
}

static ASTNode *parse_expr(Parser *p) {
    ASTNode *left = parse_comparison(p);
    while (check(p, TOK_EQ) || check(p, TOK_NEQ)) {
        Token op = advance(p);
        ASTNode *bin = new_node(NODE_BINARY, op.lexeme);
        bin->left = left;
        bin->right = parse_comparison(p);
        left = bin;
    }
    return left;
}

static ASTNode *parse_statement(Parser *p) {
    if (check(p, TOK_LBRACE)) {
        return parse_block(p);
    }

    if (match(p, TOK_INT)) {
        Token name = peek(p);
        if (!expect(p, TOK_IDENT, "Expected variable name after 'int'")) {
            synchronize_stmt(p);
            return NULL;
        }
        ASTNode *decl = new_node(NODE_VAR_DECL, name.lexeme);
        if (match(p, TOK_ASSIGN)) {
            decl->left = parse_expr(p);
        }
        if (!expect(p, TOK_SEMI, "Expected ';' after variable declaration")) {
            synchronize_stmt(p);
        }
        return decl;
    }

    if (match(p, TOK_RETURN)) {
        ASTNode *ret = new_node(NODE_RETURN, "return");
        ret->left = parse_expr(p);
        if (!expect(p, TOK_SEMI, "Expected ';' after return statement")) {
            synchronize_stmt(p);
        }
        return ret;
    }

    if (match(p, TOK_IF)) {
        ASTNode *if_node = new_node(NODE_IF, "if");
        expect(p, TOK_LPAREN, "Expected '(' after 'if'");
        if_node->left = parse_expr(p);
        expect(p, TOK_RPAREN, "Expected ')' after if condition");
        if_node->right = parse_statement(p);
        if (match(p, TOK_ELSE)) {
            if_node->extra = parse_statement(p);
        }
        return if_node;
    }

    if (match(p, TOK_WHILE)) {
        ASTNode *w_node = new_node(NODE_WHILE, "while");
        expect(p, TOK_LPAREN, "Expected '(' after 'while'");
        w_node->left = parse_expr(p);
        expect(p, TOK_RPAREN, "Expected ')' after while condition");
        w_node->right = parse_statement(p);
        return w_node;
    }

    if (check(p, TOK_IDENT)) {
        Token name = advance(p);
        ASTNode *assign = new_node(NODE_ASSIGN, name.lexeme);
        if (!expect(p, TOK_ASSIGN, "Expected '=' in assignment")) {
            synchronize_stmt(p);
            free_ast(assign);
            return NULL;
        }
        assign->left = parse_expr(p);
        if (!expect(p, TOK_SEMI, "Expected ';' after assignment")) {
            synchronize_stmt(p);
        }
        return assign;
    }

    Token bad = peek(p);
    fprintf(stderr, "[Syntax Error] Line %d, Col %d: Unexpected token '%s'\n",
            bad.line, bad.col, bad.lexeme);
    p->errors++;
    advance(p);
    synchronize_stmt(p);
    return NULL;
}

static ASTNode *parse_block(Parser *p) {
    if (!expect(p, TOK_LBRACE, "Expected '{' to start block")) {
        return NULL;
    }
    ASTNode *block = new_node(NODE_BLOCK, "{}");
    while (!check(p, TOK_RBRACE) && !check(p, TOK_EOF)) {
        ASTNode *stmt = parse_statement(p);
        add_child(block, stmt);
    }
    expect(p, TOK_RBRACE, "Expected '}' to close block");
    return block;
}

static ASTNode *parse_function(Parser *p) {
    if (!expect(p, TOK_INT, "Expected return type 'int' for function")) {
        return NULL;
    }
    Token name = peek(p);
    if (!expect(p, TOK_IDENT, "Expected function name")) {
        return NULL;
    }
    ASTNode *fn = new_node(NODE_FUNCTION, name.lexeme);
    expect(p, TOK_LPAREN, "Expected '(' after function name");

    if (!check(p, TOK_RPAREN)) {
        do {
            if (!expect(p, TOK_INT, "Expected 'int' for parameter type")) break;
            Token param_tok = peek(p);
            if (!expect(p, TOK_IDENT, "Expected parameter name")) break;
            add_child(fn, new_node(NODE_PARAM, param_tok.lexeme));
        } while (match(p, TOK_COMMA));
    }

    expect(p, TOK_RPAREN, "Expected ')' after parameter list");
    fn->left = parse_block(p);
    return fn;
}

ASTNode *parse_program(const TokenList *tokens, int *error_count) {
    Parser p = {tokens, 0, 0};
    ASTNode *program = new_node(NODE_PROGRAM, "program");

    while (!check(&p, TOK_EOF)) {
        size_t before = p.pos;
        ASTNode *fn = parse_function(&p);
        add_child(program, fn);
        if (p.pos == before) {
            advance(&p);
        }
    }

    *error_count = p.errors;
    return program;
}

static const char *node_kind_name(NodeKind kind) {
    switch (kind) {
        case NODE_PROGRAM: return "Program";
        case NODE_FUNCTION: return "Function";
        case NODE_PARAM: return "Param";
        case NODE_BLOCK: return "Block";
        case NODE_VAR_DECL: return "VarDecl";
        case NODE_ASSIGN: return "Assign";
        case NODE_RETURN: return "Return";
        case NODE_IF: return "If";
        case NODE_WHILE: return "While";
        case NODE_BINARY: return "BinaryOp";
        case NODE_UNARY: return "UnaryOp";
        case NODE_NUMBER: return "Number";
        case NODE_IDENT: return "Ident";
        default: return "Node";
    }
}

void print_ast(const ASTNode *node, int indent) {
    if (!node) return;
    for (int i = 0; i < indent; i++) {
        printf("  ");
    }
    printf("%s(%s)\n", node_kind_name(node->kind), node->text);
    for (size_t i = 0; i < node->child_count; i++) {
        print_ast(node->children[i], indent + 1);
    }
    print_ast(node->left, indent + 1);
    print_ast(node->right, indent + 1);
    print_ast(node->extra, indent + 1);
}

void free_ast(ASTNode *node) {
    if (!node) return;
    for (size_t i = 0; i < node->child_count; i++) {
        free_ast(node->children[i]);
    }
    free(node->children);
    free_ast(node->left);
    free_ast(node->right);
    free_ast(node->extra);
    free(node);
}
