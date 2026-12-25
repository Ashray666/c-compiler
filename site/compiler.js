// Loads the compiler, which is written in C and compiled to WebAssembly, and talks to it.
const text = new TextEncoder(), back = new TextDecoder();

export async function loadCompiler(bytes) {
  let memory;
  // The C library wants these for printing. The compiler prints only when it runs out of memory.
  const silent = {
    fd_write: (file, parts, count, written) => { const view = new DataView(memory.buffer); let total = 0; for (let i = 0; i < count; i++) total += view.getUint32(parts + i * 8 + 4, true); view.setUint32(written, total, true); return 0; },
    proc_exit: (code) => { throw new Error(`The compiler stopped with code ${code}`); },
  };
  const wasi_snapshot_preview1 = new Proxy(silent, { get: (known, name) => known[name] ?? (() => 8), has: () => true });
  const { instance } = await WebAssembly.instantiate(bytes, { wasi_snapshot_preview1 });
  const c = instance.exports; memory = c.memory; c._initialize?.();

  /** Gives { tokens, tree, errors, functions, module }. module is the finished program, or null. */
  return (source) => {
    const data = text.encode(source.replaceAll("\0", "\u0001")), input = c.allocate(data.length + 1);
    new Uint8Array(memory.buffer).set(data, input); new Uint8Array(memory.buffer)[input + data.length] = 0;
    const json = c.compile(input), all = new Uint8Array(memory.buffer), result = JSON.parse(back.decode(all.subarray(json, all.indexOf(0, json))));
    result.module = c.module_size() ? all.slice(c.module_data(), c.module_data() + c.module_size()) : null;
    c.release(json); c.release(input); return result;
  };
}
