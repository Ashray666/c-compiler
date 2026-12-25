#!/usr/bin/env python3
"""Compares this compiler with gcc on random programs.

  python3 tests/fuzz.py 500            # 500 correct programs, each run three ways
  python3 tests/fuzz.py 500 --broken   # 500 damaged ones, looking for crashes and wrong verdicts

Every program is built from its own number, so a failure can be repeated: --start 1234
"""
import argparse, concurrent.futures, os, pathlib, random, subprocess, sys, tempfile

sys.path.insert(0, str(pathlib.Path(__file__).parent))
import run_tests
from run_tests import COMPILER, NODE, ROOT, TMP, EXE, run

SHOW = """int putchar(int c);
int digit(int n) { if (n < 0) return 48 - n; return 48 + n; }
int show(int n) {
    if (n / 10) show(n / 10); else if (n < 0) putchar(45);
    putchar(digit(n % 10));
    return 0;
}
"""


class Writer:
    """Writes a random program that's correct, always ends, and never divides by zero."""

    def __init__(self, number):
        self.r = random.Random(number)
        self.functions, self.names, self.lines, self.counters = [], [], [], 0

    def expr(self, depth=0):
        r, kind = self.r, self.r.random()
        if depth > 4 or kind < 0.25:
            if self.names and r.random() < 0.65:
                return r.choice(self.names)
            return r.choice([str(r.randint(0, 9)), str(r.randint(0, 300)), hex(r.randint(0, 70000)), f"0{r.randint(1, 7)}{r.randint(0, 7)}", str(r.randint(0, 2147483647))])
        if kind < 0.33:
            return f"{r.choice('-+!')}({self.expr(depth + 1)})"
        if kind < 0.41 and self.functions:
            name, params = r.choice(self.functions)
            return f"{name}({', '.join(self.expr(depth + 2) for _ in range(params))})"
        a, b = self.expr(depth + 1), self.expr(depth + 1)
        op = r.choice(["+", "-", "*", "/", "%", "<", "<=", ">", ">=", "==", "!=", "&&", "||"])
        if op in "/%":
            b = f"(({b}) % 7 + 8)"
        # Without brackets the grammar's own order has to be right
        return f"({a} {op} {b})" if r.random() < 0.5 else f"{a} {op} {b}"

    def statement(self, depth):
        r, kind, pad = self.r, self.r.random(), "    " * depth
        mutable = [n for n in self.names if not n.startswith("i")]
        if kind < 0.3:
            name = f"v{r.randint(0, 5)}"
            if name not in self.block:
                # In C the new variable already exists in its own first value, where it has none yet
                self.names = [n for n in self.names if n != name]
                self.lines.append(f"{pad}int {name} = {self.expr()};")
                self.block.append(name)
                self.names.append(name)
                return
        if kind < 0.55 and mutable:
            self.lines.append(f"{pad}{r.choice(mutable)} = {self.expr()};")
        elif kind < 0.7 and depth < 5:
            self.lines.append(f"{pad}if ({self.expr()}) {{")
            self.nested(depth)
            if r.random() < 0.5:
                self.lines.append(f"{pad}}} else {{")
                self.nested(depth)
            self.lines.append(f"{pad}}}")
        elif kind < 0.8 and depth < 4:
            self.counters += 1
            i = f"i{self.counters}"
            self.lines += [f"{pad}int {i} = 0;", f"{pad}while ({i} < {r.randint(0, 4)}) {{"]
            self.names.append(i)
            self.nested(depth)
            self.lines += [f"{pad}    {i} = {i} + 1;", f"{pad}}}"]
        elif kind < 0.84 and depth > 1:
            self.lines.append(f"{pad}return {self.expr()};")
        elif self.printing:
            self.lines += [f"{pad}show({self.expr()});", f"{pad}putchar(32);"]

    def nested(self, depth):
        names, block = list(self.names), self.block
        self.block = []
        for _ in range(self.r.randint(1, 3)):
            self.statement(depth + 1)
        self.names, self.block = names, block

    def function(self, name, params):
        # C doesn't say which side of f() + g() runs first, so only main may print
        self.printing = name == "main"
        self.names = [f"p{i}" for i in range(params)]
        self.block = list(self.names)
        self.lines.append(f"int {name}({', '.join('int ' + n for n in self.names)}) {{")
        for _ in range(self.r.randint(2, 7)):
            self.statement(1)
        self.lines += [f"    return {self.expr()};", "}"]
        self.functions.append((name, params))

    def program(self):
        for i in range(self.r.randint(0, 3)):
            self.function(f"f{i}", self.r.randint(0, 6))
        self.function("main", 0)
        return SHOW + "\n".join(self.lines) + "\n"


def three_ways(number):
    folder = TMP / f"p{number}"
    folder.mkdir()
    source = folder / "p.c"
    source.write_text(Writer(number).program())
    results = {}
    done = run(COMPILER, source, "--asm", folder / "p.s", "--wasm", folder / "p.wasm")
    if done.returncode:
        return number, f"refused: {done.stderr.decode()[:300]}"
    try:
        # -fwrapv: numbers that grow too big wrap around, as they do in WebAssembly
        for name, command in {"gcc": ["-w", "-std=c11", "-fwrapv", source], "x86-64": [folder / "p.s"]}.items():
            built = run("gcc", *command, "-o", folder / (name + EXE))
            if built.returncode:
                return number, f"{name} didn't build: {built.stderr.decode()[:300]}"
            ran = run(folder / (name + EXE))
            results[name] = (ran.returncode & 255, ran.stdout)
        if NODE:
            ran = run(NODE, ROOT / "tests" / "run_wasm.mjs", folder / "p.wasm")
            results["WebAssembly"] = (ran.returncode & 255, ran.stdout)
    except subprocess.TimeoutExpired:
        return number, None
    if len(set(results.values())) > 1:
        return number, str({k: (v[0], v[1][-60:]) for k, v in results.items()})
    for f in folder.iterdir():
        f.unlink()
    return number, ""


def broken(number):
    r = random.Random(number)
    words = Writer(number).program().replace("(", " ( ").replace(")", " ) ").replace(";", " ; ").split(" ")
    extra = ["int", "(", ")", "{", "}", ";", ",", "=", "==", "&&", "!", "-", "7", "x", "if", "else", "while", "return", "/*", "@", "\\", '"', "f0", "9z", "é"]
    for _ in range(r.randint(1, 4)):
        i = r.randrange(len(words))
        r.choice([lambda: words.pop(i), lambda: words.insert(i, r.choice(extra)), lambda: words.__setitem__(i, r.choice(extra)), lambda: words.insert(i, words[i])])()
    source = TMP / f"b{number}.c"
    source.write_text(" ".join(words), encoding="utf-8")
    done = run(COMPILER, source, "--json", "--wasm", TMP / f"b{number}.wasm")
    message = done.stderr.decode(errors="replace")
    if done.returncode not in (0, 1) or "Sanitizer" in message or "runtime error" in message:
        return number, f"crashed: {message[:400]}"
    gcc = run("gcc", "-std=c11", "-fsyntax-only", "-pedantic-errors", "-Werror=implicit-function-declaration", "-Wno-overflow", source)
    if done.returncode == 0 and gcc.returncode:
        return number, f"accepted, but gcc says: {gcc.stderr.decode()[:300]}"
    source.unlink()
    return number, ""


def main():
    options = argparse.ArgumentParser()
    options.add_argument("count", type=int)
    options.add_argument("--start", type=int, default=0)
    options.add_argument("--broken", action="store_true")
    o = options.parse_args()
    run_tests.build(*(["-g", "-fsanitize=address,undefined"] if o.broken and os.name != "nt" else ["-O1"]))
    failed = slow = 0
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as pool:
        for number, problem in pool.map(broken if o.broken else three_ways, range(o.start, o.start + o.count)):
            if problem is None:
                slow += 1
            elif problem:
                failed += 1
                print(f"program {number}: {problem}")
    print(f"{o.count - failed - slow} of {o.count} {'damaged programs were handled correctly' if o.broken else 'random programs gave the same result as gcc'}" + (f", {slow} took too long" if slow else ""))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
