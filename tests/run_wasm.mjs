// Runs a compiled .wasm file: prints what it prints, and exits with what main returns.
import { readFileSync, writeSync } from "node:fs";

const { instance } = await WebAssembly.instantiate(readFileSync(process.argv[2]), {
  env: { putchar: (c) => { writeSync(1, String.fromCharCode(c & 255)); return c; } },
});
process.exitCode = instance.exports.main(1) & 255;
