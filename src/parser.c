/* Step 2: tokens into a tree, by recursive descent. There's one function per rule of the
   grammar, and an operator that binds tighter is handled by a function further down:

   program    = function*
   function   = "int" name "(" ("int" name ("," "int" name)*)? ")" (block | ";")
   block      = "{" statement* "}"
   statement  = block | "int" name ("=" expr)? ";" | name "=" expr ";" | call ";" | "return" expr ";"
              | "if" "(" expr ")" statement ("else" statement)? | "while" "(" expr ")" statement
   expr       = and ("||" and)*
   and        = equality ("&&" equality)*
   equality   = comparison (("==" | "!=") comparison)*
   comparison = sum (("<" | "<=" | ">" | ">=") sum)*
   sum        = product (("+" | "-") product)*
   product    = unary (("*" | "/" | "%") unary)*
   unary      = ("-" | "+" | "!") unary | primary
   primary    = number | name | call | "(" expr ")"                                        */
#include "parser.h"
#include <stdio.h>
#include <stdlib.h>

/* Every step here is recursive, so a limit keeps strange input from overflowing the stack. */
#define MAX_DEPTH 200
#define MAX_OPERATORS 2000

typedef struct {
    const TokenList *tokens;
    int pos;
    int depth;
    int operators; /* in the current statement */
    int lost;      /* set by an error. No more are reported until the next statement */
    int stopped;   /* set when the input is too big to go on with */
    Diagnostics *diags;
} Parser;

static ASTNode *parse_expr(Parser *p);
static ASTNode *parse_statement(Parser *p);
static ASTNode *parse_block(Parser *p);

static Token *peek(const Parser *p) {
    return &p->tokens->data[p->pos];
}

static int check(const Parser *p, TokenType type) {
    return peek(p)->type == type;
}

static void advance(Parser *p) {
    if (!check(p, TOK_EOF)) p->pos++;
}

static int match(Parser *p, TokenType type) {
    if (!check(p, type)) return 0;
    advance(p);
    return 1;
}

static void error(Parser *p, const char *expected) {
    Token *t = peek(p);
    if (!p->lost && !p->stopped) report(p->diags, t->line, t->col, t->type == TOK_EOF ? "Expected %s, but the file ends here" : "Expected %s before '%s'", expected, t->lexeme);
    p->lost = 1;
}

static int expect(Parser *p, TokenType type, const char *expected) {
    if (match(p, type)) return 1;
    error(p, expected);
    return 0;
}

/* Give up on the whole file, by jumping to its end. */
static void stop(Parser *p, const char *format, int limit) {
    if (!p->stopped) report(p->diags, peek(p)->line, peek(p)->col, format, limit);
    p->stopped = p->lost = 1;
    p->pos = p->tokens->count - 1;
}

static int too_deep(Parser *p) {
    if (p->depth < MAX_DEPTH) return 0;
    stop(p, "This is nested more than %d levels deep", MAX_DEPTH);
    return 1;
}

/* A node for the token just ahead. */
static ASTNode *new_node(Parser *p, NodeKind kind) {
    ASTNode *n = calloc(1, sizeof(ASTNode));
    if (!n) {
        fprintf(stderr, "Out of memory\n");
        exit(1);
    }
    n->kind = kind;
    n->token = *peek(p);
    n->index = p->pos;
    return n;
}

static void add_child(ASTNode *parent, ASTNode *child) {
    if (!child) return;
    parent->children = grow(parent->children, &parent->child_capacity, parent->child_count, sizeof(ASTNode *));
    parent->children[parent->child_count++] = child;
}

/* ---------- Expressions ---------- */

static ASTNode *parse_call(Parser *p) {
    ASTNode *call = new_node(p, NODE_CALL);
    advance(p);
    expect(p, TOK_LPAREN, "'('");
    if (!check(p, TOK_RPAREN)) {
        do add_child(call, parse_expr(p)); while (match(p, TOK_COMMA));
    }
    expect(p, TOK_RPAREN, "')'");
    return call;
}

static ASTNode *parse_primary(Parser *p) {
    ASTNode *node = NULL;
    if (check(p, TOK_IDENT) && p->tokens->data[p->pos + 1].type == TOK_LPAREN) {
        return parse_call(p);
    }
    if (check(p, TOK_NUMBER) || check(p, TOK_IDENT)) {
        node = new_node(p, check(p, TOK_NUMBER) ? NODE_NUMBER : NODE_IDENT);
        advance(p);
        return node;
    }
    if (match(p, TOK_LPAREN)) {
        node = parse_expr(p);
        expect(p, TOK_RPAREN, "')'");
        return node;
    }
    error(p, "a value");
    return NULL;
}

static ASTNode *parse_unary(Parser *p) {
    if (too_deep(p)) return NULL;
    p->depth++;
    ASTNode *node;
    if (check(p, TOK_MINUS) || check(p, TOK_PLUS) || check(p, TOK_NOT)) {
        node = new_node(p, NODE_UNARY);
        advance(p);
        node->left = parse_unary(p);
    } else {
        node = parse_primary(p);
    }
    p->depth--;
    return node;
}

/* The operators from loosest to tightest. All of them group from left to right. */
static const TokenType LEVELS[][5] = {
    {TOK_OR}, {TOK_AND}, {TOK_EQ, TOK_NEQ}, {TOK_LT, TOK_LTE, TOK_GT, TOK_GTE}, {TOK_PLUS, TOK_MINUS}, {TOK_STAR, TOK_SLASH, TOK_PERCENT},
};
#define LEVEL_COUNT (int)(sizeof(LEVELS) / sizeof(LEVELS[0]))

static int at_operator(const Parser *p, int level) {
    for (int i = 0; LEVELS[level][i]; i++) if (check(p, LEVELS[level][i])) return 1;
    return 0;
}

static ASTNode *parse_binary(Parser *p, int level) {
    if (level == LEVEL_COUNT) return parse_unary(p);
    ASTNode *left = parse_binary(p, level + 1);
    while (at_operator(p, level)) {
        ASTNode *node = new_node(p, NODE_BINARY);
        if (++p->operators > MAX_OPERATORS) stop(p, "This has more than %d operators. Split it up", MAX_OPERATORS);
        advance(p);
        node->left = left;
        node->right = parse_binary(p, level + 1);
        left = node;
    }
    return left;
}

static ASTNode *parse_expr(Parser *p) {
    return parse_binary(p, 0);
}

/* ---------- Statements ---------- */

/* After an error: skip to where the next statement probably starts. */
static void recover(Parser *p, int started_at) {
    p->lost = 0;
    if (p->pos == started_at && !check(p, TOK_RBRACE)) advance(p);
    while (!check(p, TOK_EOF) && !check(p, TOK_RBRACE) && !check(p, TOK_LBRACE)) {
        if (match(p, TOK_SEMI)) return;
        if (check(p, TOK_INT) || check(p, TOK_RETURN) || check(p, TOK_IF) || check(p, TOK_WHILE)) return;
        advance(p);
    }
}

static ASTNode *parse_body(Parser *p) {
    if (check(p, TOK_INT)) {
        if (!p->lost) report(p->diags, peek(p)->line, peek(p)->col, "A declaration can't stand alone here. Put it in { }");
        p->lost = 1;
        return NULL;
    }
    return parse_statement(p);
}

static ASTNode *parse_statement(Parser *p) {
    if (too_deep(p)) return NULL;
    p->depth++;
    p->operators = 0;
    ASTNode *node = NULL;

    if (check(p, TOK_LBRACE)) {
        node = parse_block(p);
    } else if (match(p, TOK_INT)) {
        node = new_node(p, NODE_VAR_DECL);
        if (expect(p, TOK_IDENT, "a variable name") && match(p, TOK_ASSIGN)) node->left = parse_expr(p);
        expect(p, TOK_SEMI, "';'");
    } else if (check(p, TOK_RETURN)) {
        node = new_node(p, NODE_RETURN);
        advance(p);
        node->left = parse_expr(p);
        expect(p, TOK_SEMI, "';'");
    } else if (check(p, TOK_IF)) {
        node = new_node(p, NODE_IF);
        advance(p);
        expect(p, TOK_LPAREN, "'('");
        node->left = parse_expr(p);
        expect(p, TOK_RPAREN, "')'");
        if (!p->lost) node->right = parse_body(p);
        if (!p->lost && match(p, TOK_ELSE)) node->extra = parse_body(p);
    } else if (check(p, TOK_WHILE)) {
        node = new_node(p, NODE_WHILE);
        advance(p);
        expect(p, TOK_LPAREN, "'('");
        node->left = parse_expr(p);
        expect(p, TOK_RPAREN, "')'");
        if (!p->lost) node->right = parse_body(p);
    } else if (check(p, TOK_IDENT) && p->tokens->data[p->pos + 1].type == TOK_LPAREN) {
        node = new_node(p, NODE_CALL_STMT);
        node->left = parse_call(p);
        expect(p, TOK_SEMI, "';'");
    } else if (check(p, TOK_IDENT)) {
        node = new_node(p, NODE_ASSIGN);
        advance(p);
        if (expect(p, TOK_ASSIGN, "'='")) node->left = parse_expr(p);
        expect(p, TOK_SEMI, "';'");
    } else {
        error(p, "a statement");
    }
    p->depth--;
    return node;
}

static ASTNode *parse_block(Parser *p) {
    ASTNode *block = new_node(p, NODE_BLOCK);
    if (!expect(p, TOK_LBRACE, "'{'")) return block;
    while (!check(p, TOK_RBRACE) && !check(p, TOK_EOF)) {
        int started_at = p->pos;
        add_child(block, parse_statement(p));
        if (p->lost) recover(p, started_at);
    }
    expect(p, TOK_RBRACE, "'}'");
    return block;
}

static ASTNode *parse_function(Parser *p) {
    if (!expect(p, TOK_INT, "a function that starts with 'int'")) return NULL;
    ASTNode *fn = new_node(p, NODE_FUNCTION);
    if (!expect(p, TOK_IDENT, "a function name")) return fn;
    expect(p, TOK_LPAREN, "'('");
    if (!check(p, TOK_RPAREN)) {
        do {
            expect(p, TOK_INT, "'int'");
            add_child(fn, new_node(p, NODE_PARAM));
            expect(p, TOK_IDENT, "a parameter name");
        } while (!p->lost && match(p, TOK_COMMA));
    }
    expect(p, TOK_RPAREN, "')'");
    if (!p->lost && !match(p, TOK_SEMI)) fn->left = parse_block(p);
    return fn;
}

ASTNode *parse_program(const TokenList *tokens, Diagnostics *diags) {
    Parser p = {tokens, 0, 0, 0, 0, 0, diags};
    ASTNode *program = new_node(&p, NODE_PROGRAM);

    while (!check(&p, TOK_EOF)) {
        int started_at = p.pos;
        add_child(program, parse_function(&p));
        if (!p.lost) continue;
        /* Skip the rest of this function, with its whole body */
        p.lost = 0;
        if (p.pos == started_at) advance(&p);
        for (int open = 0; !check(&p, TOK_EOF) && !(open == 0 && check(&p, TOK_INT)); advance(&p)) {
            if (check(&p, TOK_LBRACE)) open++;
            if (check(&p, TOK_RBRACE) && open > 0) open--;
        }
    }
    return program;
}

/* ---------- Printing and freeing ---------- */

const char *node_kind_name(NodeKind kind) {
    static const char *NAMES[] = {"Program", "Function", "Param", "Block", "VarDecl", "Assign", "Return", "If", "While", "CallStmt", "BinaryOp", "UnaryOp", "Call", "Number", "Ident"};
    return NAMES[kind];
}

void print_ast(const ASTNode *node, int indent) {
    if (!node) return;
    printf("%*s%s", indent * 2, "", node_kind_name(node->kind));
    if (node->kind != NODE_PROGRAM && node->kind != NODE_BLOCK && node->kind != NODE_RETURN && node->kind != NODE_IF && node->kind != NODE_WHILE && node->kind != NODE_CALL_STMT) printf(" %s", node->token.lexeme);
    printf("\n");
    for (int i = 0; i < node->child_count; i++) print_ast(node->children[i], indent + 1);
    print_ast(node->left, indent + 1);
    print_ast(node->right, indent + 1);
    print_ast(node->extra, indent + 1);
}

void free_ast(ASTNode *node) {
    if (!node) return;
    for (int i = 0; i < node->child_count; i++) free_ast(node->children[i]);
    free(node->children);
    free_ast(node->left);
    free_ast(node->right);
    free_ast(node->extra);
    free(node);
}
