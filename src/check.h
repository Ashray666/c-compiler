#ifndef CHECK_H
#define CHECK_H

#include "parser.h"

#define MAX_PARAMS 6

/* Finds mistakes that the grammar can't see, and fills in every node's slot. */
void check_program(ASTNode *program, Diagnostics *diags);

#endif
