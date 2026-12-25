#ifndef JSON_H
#define JSON_H

#include "code.h"

/* Everything that the compiler knows about a program, for the web page. Free it with free(). */
char *to_json(const TokenList *tokens, const ASTNode *ast, const Program *program, const Diagnostics *diags);

#endif
