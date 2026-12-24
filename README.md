# Lightweight C Compiler Front-End

A modular C compiler front-end written from scratch in C11 featuring lexical analysis (tokenization), recursive-descent syntax validation, and Abstract Syntax Tree (AST) construction.

## Architecture
- **Lexer (`src/lexer.h`, `src/lexer.c`)**: Scans raw source text into typed tokens with line/column tracking, supporting keywords (`int`, `return`, `if`, `else`, `while`), identifiers, integer literals, arithmetic/relational operators, and single-line/block comments.
- **Parser & AST (`src/parser.h`, `src/parser.c`)**: Recursive-descent parser enforcing operator precedence (`==`, `<`, `+`, `*`, unary) with panic-mode error synchronization and structured AST output.
- **CLI Driver (`src/main.c`)**: Runs full lexing and syntax validation with optional `--tokens` and `--ast` flags.

## Build & Run
```bash
gcc -Wall -Wextra -std=c11 src/main.c src/lexer.c src/parser.c -o c_compiler
./c_compiler examples/sample.c --tokens --ast
```

## Tech Stack
- C (C11), GCC / MinGW
