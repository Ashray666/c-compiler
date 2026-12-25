#!/usr/bin/env python3
"""Compiles every program in tests/run and tests/fail and checks what happens.

  tests/run   has to compile. The program is then run twice, as x86-64 and as
              WebAssembly, and both have to give the expected exit code and output.
  tests/fail  has to be refused, with each error at the expected line and column.

Needs gcc, and node for the WebAssembly half.
"""
import ast, pathlib, platform, re, shutil, subprocess, sys, tempfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
TMP = pathlib.Path(tempfile.mkdtemp())
EXE = ".exe" if platform.system() == "Windows" else ""
COMPILER = TMP / f"c_compiler{EXE}"
NATIVE = platform.machine().lower() in ("x86_64", "amd64")
NODE = shutil.which("node")


def run(*command, **options):
    return subprocess.run([str(c) for c in command], capture_output=True, timeout=60, **options)


def build(*flags):
    built = run("gcc", "-Wall", "-Wextra", "-Werror", "-std=c11", *flags, *sorted((ROOT / "src").glob("*.c")), "-o", COMPILER)
    if built.returncode:
        sys.exit(built.stderr.decode())


def native(source):
    asm, exe = TMP / "out.s", TMP / f"out{EXE}"
    done = run(COMPILER, source, "--asm", asm)
    if done.returncode:
        return done.stderr.decode()
    linked = run("gcc", asm, "-o", exe)
    if linked.returncode:
        return linked.stderr.decode()
    ran = run(exe)
    return ran.returncode & 255, ran.stdout.decode().replace("\r\n", "\n")


def wasm(source):
    module = TMP / "out.wasm"
    done = run(COMPILER, source, "--wasm", module)
    if done.returncode:
        return done.stderr.decode()
    ran = run(NODE, ROOT / "tests" / "run_wasm.mjs", module)
    return (ran.returncode & 255, ran.stdout.decode()) if not ran.stderr else ran.stderr.decode()


def main():
    build()
    passed = failed = 0

    def check(name, got, want):
        nonlocal passed, failed
        if got == want:
            passed += 1
        else:
            failed += 1
            print(f"FAIL {name}\n  wanted {want!r}\n  got    {got!r}")

    for source in sorted((ROOT / "tests" / "run").glob("*.c")):
        text = source.read_text()
        prints = re.search(r"^// prints: (.*)$", text, re.M)
        want = int(re.search(r"// expect: (\d+)", text)[1]), ast.literal_eval(prints[1]) if prints else ""
        if NATIVE:
            check(f"{source.stem}, x86-64", native(source), want)
        if NODE:
            check(f"{source.stem}, WebAssembly", wasm(source), want)

    for source in sorted((ROOT / "tests" / "fail").glob("*.c")):
        places, _, word = re.search(r"// error: (.*)", source.read_text())[1].partition(" ")
        done = run(COMPILER, source)
        message = done.stderr.decode()
        got = ",".join(f"{a}:{b}" for a, b in re.findall(r"^\S*?:(\d+):(\d+): error:", message, re.M))
        check(source.stem, (done.returncode, got, word in message), (1, places, True))

    print(f"{passed} of {passed + failed} checks passed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
