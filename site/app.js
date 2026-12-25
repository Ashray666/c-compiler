// The page: the editor, the words, and where the scroll is. The room itself is in world.js.
import { loadCompiler } from "./compiler.js";
import { steps } from "./machine.js";

const $ = (id) => document.getElementById(id), root = document.documentElement, make = (tag, cls, text) => { const el = document.createElement(tag); if (cls) el.className = cls; if (text != null) el.textContent = text; return el; };
const clamp = (v, a = 0, b = 1) => Math.min(b, Math.max(a, v)), calm = matchMedia("(prefers-reduced-motion: reduce)");
const START = `int main() {
    return (2 + 3) * 4;
}`, EXAMPLE = `int main() {
    return (2 + 3) * 4 - 6 / 2;
}`;
const TRY = {
  sum: `int main() {
    int n = 10;
    int sum = 0;
    while (n > 0) {
        sum = sum + n;
        n = n - 1;
    }
    return sum;
}`,
  factorial: `int factorial(int n) {
    if (n < 2) return 1;
    return n * factorial(n - 1);
}
int main() {
    return factorial(5);
}`,
  primes: `int putchar(int c);
int print(int n) {
    if (n > 9) print(n / 10);
    return putchar(48 + n % 10);
}
int main() {
    int n = 2;
    while (n < 50) {
        int d = 2;
        while (n % d != 0) d = d + 1;
        if (d == n) { print(n); putchar(32); }
        n = n + 1;
    }
    return 0;
}`,
  mistake: `int main() {
    return (2 + 3 * 4 - 6 / 2;
}`,
};

const compile = await loadCompiler(await (await fetch("compiler.wasm")).arrayBuffer());
let world = null, now = null, shown = null, story = null, quiet = 0;

/* ---------- The editor ---------- */
const PAINT = { NUMBER: "n", IDENT: "v" };
function paint(source, result) {
  const out = []; let at = 0; const bad = result.errors.map((e) => source.split("\n").slice(0, e.line - 1).reduce((n, l) => n + l.length + 1, 0) + e.col - 1);
  result.tokens.forEach((t, i) => {
    if (t.at > at) out.push(make("b", "c", source.slice(at, t.at))); // spaces and comments
    if (t.type === "EOF") return;
    const b = make("b", `${PAINT[t.type] ?? (t.type.startsWith("KW") ? "k" : "")}${bad.includes(t.at) ? " bad" : ""}`, source.slice(t.at, t.at + t.length)); b.dataset.i = i; out.push(b); at = t.at + t.length;
  });
  if (at < source.length) out.push(source.slice(at)); $("paint").replaceChildren(...out, "\n");
  $("rows").textContent = source.split("\n").map((_, i) => i + 1).join("\n"); $("open").classList.toggle("much", source.split("\n").length > 5); $("code").rows = Math.min(Math.max(3, source.split("\n").length), Math.max(5, Math.floor((innerHeight * 0.39) / lineHeight()))); below();
}
const lineHeight = () => parseFloat(getComputedStyle($("code")).lineHeight);
/** Which token the typing mark is on, or just after */
function here() { const at = $("code").selectionStart, t = now.result.tokens; let i = t.findIndex((k) => k.type !== "EOF" && at > k.at && at <= k.at + k.length); if (i < 0) i = t.findIndex((k) => k.type !== "EOF" && at === k.at); return i; }
function line() { $("on").style.top = `${($("code").value.slice(0, $("code").selectionStart).split("\n").length - 1) * lineHeight() - $("code").scrollTop}px`; }
function below() { const c = $("code"); document.querySelector(".pad").classList.toggle("more", c.scrollHeight - c.clientHeight - c.scrollTop > 4); }
/** Lights one token, both in the program and in the room */
let lit = -1;
function light(i) { if (i === lit) return; lit = i; document.querySelectorAll(".lit").forEach((b) => b.classList.remove("lit")); document.querySelector(`#paint [data-i="${i}"]`)?.classList.add("lit"); world?.mark(shown === now.result ? i : -1); }
let runner = null, late = 0;
function run(module, done) {
  runner?.terminate(); clearTimeout(late); runner = new Worker("runner.js"); runner.onmessage = ({ data }) => { clearTimeout(late); done(data); };
  late = setTimeout(() => { runner.terminate(); done({ why: "It was still running after a second, so I stopped it", printed: "" }); }, 1000); runner.postMessage(module);
}
function say(...parts) { $("says").replaceChildren(...parts); }
function wrong(errors) { const p = make("p", "wrong", `Line ${errors[0].line}: ${errors[0].message}`); if (errors.length > 1) p.append(` (and ${errors.length - 1} more)`); return p; }
let turn = 0;
function edit(wait) {
  const source = $("code").value, result = compile(source), mine = ++turn; now = { source, result }; paint(source, result); lit = -1; line(); clearTimeout(quiet);
  if (result.errors.length) { runner?.terminate(); clearTimeout(late); quiet = setTimeout(() => { say(wrong(result.errors)); hang(); }, wait); } // half-typed code is always wrong, so don't drop everything at once
  else { hang(); run(result.module, (r) => { if (mine !== turn) return; const p = make("p"); if (r.why) { p.className = "wrong"; p.textContent = r.why; } else p.append("main returns", make("strong", "", String(r.value).replace("-", "−")));
      if (tooLong()) p.append(make("br"), "It’s too long to hang here, so that’s a short one."); say(...(r.printed ? [make("pre", "", r.printed)] : []), p); }); }
}
$("code").addEventListener("input", () => { edit(700); light(here()); });
$("code").addEventListener("scroll", () => { $("paint").scrollLeft = $("code").scrollLeft; $("paint").scrollTop = $("code").scrollTop; $("rows").style.translate = `0 ${-$("code").scrollTop}px`; line(); below(); });
document.addEventListener("selectionchange", () => { if (document.activeElement === $("code")) { line(); light(here()); } });
$("code").addEventListener("blur", () => light(-1));
$("code").addEventListener("keydown", (e) => { if (e.key === "Tab" && !e.shiftKey && !e.altKey && !e.ctrlKey && leave !== true) { e.preventDefault(); $("code").setRangeText("    ", $("code").selectionStart, $("code").selectionEnd, "end"); edit(700); } leave = e.key === "Escape"; });
let leave = false; // Escape, then Tab, moves on to the next thing on the page
$("tries").addEventListener("click", (e) => { const b = e.target.closest("button"); if (!b) return; finish(); $("code").value = TRY[b.dataset.try]; $("code").setSelectionRange(0, 0); $("code").scrollTop = 0; edit(0); const wrongAt = now.result.errors[0]?.line; if (wrongAt) { const at = $("code").value.split("\n").slice(0, wrongAt).join("\n").length; $("code").setSelectionRange(at, at); line(); } measure(); });

/* ---------- What hangs in the room: your program, or in the later chapters a short one if yours is long ---------- */
const example = compile(EXAMPLE), exampleSteps = steps(example.functions);
let lesson = { result: example, steps: exampleSteps };
function hang() {
  const mine = now.result.errors.length ? null : steps(now.result.functions), short = now.result.tokens.length <= 34; lesson = mine && short ? { result: now.result, steps: mine } : { result: example, steps: exampleSteps };
  $("list").replaceChildren(...lesson.steps.map((s) => make("li", "", s.text))); $("list").style.setProperty("--r", Math.ceil(lesson.steps.length / 2));
  $("flat").textContent = draw(lesson.result.tree, lesson.result.tokens); choose(story ?? 0, true);
}
const tooLong = () => now.result.tokens.length > 260; // more plates than a small laptop can move smoothly
function choose(s, force) {
  const want = s < 0.45 || (s > 4.6 && !now.result.errors.length) ? { result: tooLong() ? example : now.result, steps: null } : lesson; if (!world || (!force && shown === want.result)) return;
  if (shown === want.result) return; shown = want.result; world.setProgram(want.result, want.steps ?? (want.result === lesson.result ? lesson.steps : null));
}
function draw(node, tokens, before = "", last = true, top = true) {
  if (node.kind === "Block") return node.children.map((c, i) => draw(c, tokens, before, last && i === node.children.length - 1, top)).join("");
  if (node.kind === "Program") return node.children.map((c) => draw(c, tokens)).join("");
  const kids = node.children.flatMap((c) => (c.kind === "Block" || c.kind === "CallStmt" ? c.children : [c])); return `${top ? "" : before + (last ? "└─ " : "├─ ")}${tokens[node.token].text}\n${kids.map((c, i) => draw(c, tokens, top ? "" : before + (last ? "   " : "│  "), i === kids.length - 1, false)).join("")}`;
}

/* ---------- Real mistakes, with what the compiler really says ---------- */
$("wrongs").append(...[["return total;"], ["int x = 5 return x;"], ["int a = 1; int a = 2; return a;"], ["return add(2);", "int add(int a, int b) { return a + b; }"], ["int x = 09; return x;"]].map(([line, above = ""]) => {
  const source = `${above}int main() { ${line} }`, { errors, tokens } = compile(source), e = errors[0], from = source.indexOf(line), t = tokens.find((k) => k.at === e.col - 1), li = make("li"), code = make("code"), at = t.at - from;
  code.append(line.slice(0, at), make("b", "", line.slice(at, at + t.length)), line.slice(at + t.length)); li.append(code, make("span", "", e.message)); return li;
}));
$("copy").onclick = async () => { try { await navigator.clipboard.writeText($("cmds").textContent); $("copy").textContent = "Copied"; } catch { getSelection().selectAllChildren($("cmds")); $("copy").textContent = "Selected, press Ctrl+C"; } setTimeout(() => { $("copy").textContent = "Copy commands"; }, 2000); };

/* ---------- Where the scroll is in the story ---------- */
let stops = [];
function measure() {
  const vh = innerHeight, top = (id) => $(id).getBoundingClientRect().top + scrollY, end = (id) => top(id) + $(id).offsetHeight - vh;
  stops = [[0, 0], [Math.max(0, top("words") - vh * 0.25), 0], [top("words") + vh * 0.35, 1], [end("words"), 1], [top("tree") + vh * 0.2, 2], [end("tree"), 2], [top("sense") + vh * 0.2, 3], [end("sense"), 3], [top("machine"), 4], [end("machine"), 4], [top("proof") + vh * 0.05, 5], [Math.max(top("proof") + vh * 0.1, top("get") - vh * 0.85), 5], [top("get") - vh * 0.05, 6]];
}
function where() { const y = scrollY; let i = 0; while (i < stops.length - 2 && y > stops[i + 1][0]) i++; const [a, s] = stops[i], [b, t] = stops[i + 1]; return s + (t - s) * clamp((y - a) / Math.max(1, b - a)); }
function progress() { const el = $("machine"), top = el.getBoundingClientRect().top, vh = innerHeight; return clamp((-top - vh * 0.12) / (el.offsetHeight - vh * 1.4)) * (lesson.steps.length + 0.4); }

/* The first program starts short, and the end of it types itself, so that you see the two halves belong together */
let typing = 0; const mark = make("i", "caret");
function finish() { if (typing == null) return; clearTimeout(typing); typing = null; mark.remove(); if ($("code").value !== EXAMPLE && $("code").value !== START && EXAMPLE.startsWith($("code").value.slice(0, 32))) { $("code").value = EXAMPLE; edit(700); } }
function type(n) {
  const at = START.indexOf(";"), more = EXAMPLE.slice(at, EXAMPLE.indexOf(";")); $("code").value = START.slice(0, at) + more.slice(0, n) + START.slice(at); $("code").setSelectionRange(at + n, at + n); edit(2500);
  const after = [...$("paint").children].findLast((b) => b.dataset.i && now.result.tokens[b.dataset.i].at < at + n); after?.after(mark); typing = n < more.length ? setTimeout(type, n ? 130 : 2200, n + 1) : 0;
}
if (calm.matches) { $("code").value = EXAMPLE; typing = null; edit(0); } else type(0);
for (const e of ["pointerdown", "focus"]) $("code").addEventListener(e, finish); addEventListener("scroll", () => { if (scrollY > 40) finish(); }, { passive: true }); measure(); addEventListener("resize", measure); new ResizeObserver(measure).observe(document.body); document.fonts?.ready.then(measure);

try {
  await document.fonts?.load('700 40px "Big Shoulders"').catch(() => {});
  const canvas = $("room"), test = document.createElement("canvas").getContext("webgl2"); if (!test) throw new Error("no WebGL"); test.getExtension("WEBGL_lose_context")?.loseContext();
  const { createWorld } = await import("./world.js"); world = createWorld(canvas);
  let quality = 1, fine = true, last = 0, slow = 0.016, since = 0, count = 0, m = 0;
  const fit = () => { world.resize(innerWidth, Math.max(innerHeight, canvas.clientHeight), quality, parseFloat(getComputedStyle($("open")).minHeight) || innerHeight, fine); measure(); }; fit(); addEventListener("resize", fit); shown = null; choose(where(), true);
  const over = (x, y) => { for (const b of $("paint").querySelectorAll("[data-i]")) { const r = b.getBoundingClientRect(); if (x >= r.left && x <= r.right && y >= r.top && y <= r.bottom) return +b.dataset.i; } return document.activeElement === $("code") ? here() : -1; };
  addEventListener("pointermove", (e) => { const x = (e.clientX / innerWidth) * 2 - 1, y = 1 - (e.clientY / innerHeight) * 2; world.point(x, y); if (story < 0.3 && shown === now.result) light(e.target.closest?.(".pad") ? over(e.clientX, e.clientY) : world.pick(x, y)); }, { passive: true });
  const foot = document.querySelector("#words .foot"), frame = (t) => {
    const dt = Math.min(0.05, (t - last) / 1000 || 0.016); last = t; const to = where(); story = story == null || calm.matches ? to : story + (to - story) * (1 - Math.exp(-dt * 6)); if (Math.abs(to - story) < 0.0005) story = to;
    const mt = progress(); m = calm.matches ? Math.floor(mt) + 0.45 : m + (mt - m) * (1 - Math.exp(-dt * 8)); choose(story);
    world.update(calm.matches ? (count < 40 ? 0.05 : 0.004) : dt, story, m); world.render(); document.body.classList.toggle("dark", story > 4.55); foot.style.opacity = clamp((1.3 - story) * 5);
    if (story > 3.5 && story < 4.5) [...$("list").children].forEach((li, i) => li.classList.toggle("now", i === Math.floor(m) && m < lesson.steps.length));
    // Slower computers get coarser shadows, then a smaller picture, instead of a stutter
    since += dt; count++; if (since > 1.2) slow = slow * 0.95 + dt * 0.05; if (since > 2 && slow > 0.024 && quality > 0.5) { if (fine) fine = false; else quality -= 0.14; since = 0.6; slow = 0.016; fit(); }
    requestAnimationFrame(frame);
  };
  requestAnimationFrame(frame);
} catch { root.classList.add("flat"); }
