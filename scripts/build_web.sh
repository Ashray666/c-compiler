#!/usr/bin/env bash
# Compiles the compiler to WebAssembly, for the web page. Needs: pip install ziglang==0.17.1
set -euo pipefail
cd "$(dirname "$0")/.."
sources=$(ls src/*.c | grep -v main.c)
python3 -m ziglang cc -target wasm32-wasi -mexec-model=reactor -Oz -s -std=c11 -Wall -Wextra -o site/compiler.wasm web/web.c $sources
ls -l site/compiler.wasm
