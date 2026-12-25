import assert from "node:assert/strict";
import { readFileSync, readdirSync } from "node:fs";
import test from "node:test";
import { loadCompiler } from "../site/compiler.js";

const compile = await loadCompiler(readFileSync(new URL("../site/compiler.wasm", import.meta.url)));
const folder = (name) => readdirSync(new URL(name, import.meta.url)).map((f) => [f, readFileSync(new URL(name + f, import.meta.url), "utf8")]);

test("the compiler in the page gives the expected result for every program in tests/run", async () => {
  for (const [name, source] of folder("run/")) {
    const { errors, module } = compile(source);
    assert.deepEqual(errors, [], name);
    const { instance } = await WebAssembly.instantiate(module, { env: { putchar: (c) => c } });
    assert.equal(instance.exports.main(1) & 255, Number(source.match(/expect: (\d+)/)[1]), name);
  }
});

test("it reports every mistake in tests/fail at the right place", () => {
  for (const [name, source] of folder("fail/")) {
    const { errors, module } = compile(source);
    assert.equal(errors.map((e) => `${e.line}:${e.col}`).join(","), source.match(/error: (\S+)/)[1], name);
    assert.equal(module, null, name);
  }
});

test("each token says where it is in the source", () => {
  const source = "int main() { return 10 + 0x1F; }";
  for (const t of compile(source).tokens.slice(0, -1)) assert.equal(source.slice(t.at, t.at + t.length), t.text);
});

test("hundreds of compilations don't use up the memory", () => {
  for (let i = 0; i < 3000; i++) compile("int main() { int x = 1; while (x < 9) { x = x + 1; } return x; }");
});
