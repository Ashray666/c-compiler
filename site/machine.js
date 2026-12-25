// Runs the compiler's stack instructions one at a time, for the drawing of the stack machine.
// The page's own answer comes from the finished WebAssembly file, not from here.
const MATH = {
  add: (a, b) => (a + b) | 0, sub: (a, b) => (a - b) | 0, mul: Math.imul, div: (a, b) => (a / b) | 0, rem: (a, b) => (a % b) | 0,
  eq: (a, b) => +(a === b), ne: (a, b) => +(a !== b), lt: (a, b) => +(a < b), gt: (a, b) => +(a > b), le: (a, b) => +(a <= b), ge: (a, b) => +(a >= b),
};

/**
 * Every step of main, or null if it's too long to draw, or uses a token more than once (as a loop does).
 * depth: which place on the stack its value takes. usedAt: the step that takes it off again.
 */
export function steps(functions, most = 16) {
  const main = functions.find((f) => f.name === "main" && f.written), slots = [], stack = [], out = [];
  if (!main) return null;
  for (const [op, arg, token] of main.code) {
    if (out.length === most || out.some((s) => s.token === token)) return null;
    const at = out.length, step = { op, arg, token, at, made: null, text: op }, pop = () => { const s = stack.pop(); s.usedAt = at; return s.value; };
    if (op === "const") { step.value = arg; step.text = `const ${arg}`; }
    else if (op === "get") { if (slots[arg] == null) return null; step.value = step.made = slots[arg]; step.text = `get ${arg}`; }
    else if (op === "set") { slots[arg] = pop(); step.text = `set ${arg}`; step.passes = true; step.depth = stack.length; out.push(step); continue; }
    else if (op === "eqz") step.value = step.made = +(pop() === 0);
    else if (MATH[op]) { const b = pop(), a = pop(); if ((op === "div" || op === "rem") && b === 0) return null; step.value = step.made = MATH[op](a, b); }
    else if (op === "return") { step.value = step.made = pop(); step.final = true; }
    else return null;
    step.depth = stack.length; stack.push(step); out.push(step);
    if (step.final) return out;
  }
  return null;
}
