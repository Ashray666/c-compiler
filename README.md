# C compiler

A compiler for a small part of C, written from scratch in C11. It reads a program, checks it, and writes x86-64 assembly or WebAssembly.

[![tests](https://github.com/Ashray666/c-compiler/actions/workflows/tests.yml/badge.svg)](https://github.com/Ashray666/c-compiler/actions/workflows/tests.yml)

**[Try it live](https://c-compiler-taupe-two.vercel.app)**

[![The end of a one-line C program is typed, and its syntax tree grows as a hanging mobile. The mobile breaks up into a row of tokens, falls to the floor, and becomes instructions for a stack machine](docs/assets/demo.webp)](https://c-compiler-taupe-two.vercel.app)

The site runs this same compiler, compiled to WebAssembly. What hangs there is the syntax tree of the program you type.

## Build it

You need GCC, on Linux or on Windows (MinGW-w64). There are no libraries to install.

```bash
git clone https://github.com/Ashray666/c-compiler
cd c-compiler
gcc src/*.c -o c_compiler
```

## Compile a program

```console
$ ./c_compiler examples/primes.c --asm primes.s
$ gcc primes.s -o primes
$ ./primes
2 3 5 7 11 13 17 19 23 29 31 37 41 43 47
```

GCC only turns the assembly into a program here. The assembly itself comes from this compiler.

| Option | What you get |
|---|---|
| `--asm file.s` | x86-64 assembly for the system it was built on, Linux or Windows |
| `--wasm file.wasm` | A WebAssembly module |
| `--tokens` | The words it found |
| `--ast` | The syntax tree, which is also what you get with no options |
| `--code` | The instructions, before they become assembly or WebAssembly |
| `--json` | All of it as JSON |

A mistake is reported with its place, and the exit code is 1:

```console
$ ./c_compiler mistake.c
mistake.c:3:12: error: 'total' isn't declared
```

It carries on after a mistake, so you can see several at once.

## How it works

Each step is one file, and each only needs the step before it.

| Step | File | What it does |
|---|---|---|
| 1 | [`src/lexer.c`](src/lexer.c) | Cuts the text into tokens |
| 2 | [`src/parser.c`](src/parser.c) | Builds the syntax tree by recursive descent |
| 3 | [`src/check.c`](src/check.c) | Finds what is written correctly but means nothing, such as a variable that was never declared |
| 4 | [`src/code.c`](src/code.c) | Turns the tree into instructions for a stack machine |
| 5 | [`src/x86.c`](src/x86.c) | Writes the instructions as x86-64 assembly |
| | [`src/wasm.c`](src/wasm.c) | Writes them as the bytes of a WebAssembly module |

`(2 + 3) * 4` becomes these instructions. A number goes on top of the stack, and an operator takes the top two and puts its answer back:

```
const 2
const 3
add
const 4
mul
```

## What it knows

- `int`, as a 32-bit number that wraps around when it overflows
- Functions with up to six parameters, prototypes, and recursion
- `if`, `else`, `while`, `return` and blocks, with variables that belong to their block
- `+ - * / %`, `! && ||`, `== != < <= > >=`, and `=` as a statement
- Decimal, octal and hexadecimal numbers, and both kinds of comment
- `putchar`, the one function a program can call without defining it

It doesn't know `for`, `++`, pointers, arrays, strings, other types, or `#include`. It doesn't optimise, so its programs are correct but slow.

## How it's tested

```bash
python3 tests/run_tests.py            # 95 checks
python3 tests/fuzz.py 10000           # random programs
python3 tests/fuzz.py 2000 --broken   # damaged programs
node --test tests/site.test.mjs       # the compiler in the page
```

- **Every program in `tests/run`** is compiled both ways and run, and has to give the number and text written at its top. Every program in `tests/fail` has to be refused at the right place.
- **Random programs** are each run three ways: compiled by GCC, by this compiler for x86-64, and by this compiler for WebAssembly. In a run of 10,000, all three gave the same result every time.
- **Damaged programs** have pieces removed, repeated and swapped. In a run of 2,000 with memory checks on, none crashed the compiler, and it accepted none that GCC refused.

[GitHub Actions](https://github.com/Ashray666/c-compiler/actions) repeats this on every push, with fewer random programs, on Linux and Windows. The tests need Python 3 and Node.js 22 or newer.

## The site

It's plain HTML and JavaScript in [`site/`](site), with nothing to build. [`site/world.js`](site/world.js) draws the room with three.js, and works out where each arm of the mobile balances. To see it on your computer:

```bash
python3 -m http.server --directory site
```

Then open <http://localhost:8000>. After changing anything in `src/`, run `pip install ziglang==0.17.1` once and then `./scripts/build_web.sh` to compile it for the page again.

three.js has the MIT licence. Big Shoulders, Instrument Sans and IBM Plex Mono have the SIL Open Font License. Their texts are next to the files.
