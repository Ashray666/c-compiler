// The room behind the page. A program hangs in it as a mobile: one steel plate for each token, and
// one arm for each place where the syntax tree branches. Every arm hangs from its balance point.
//
// `story` follows the scroll: 0 hanging, 1 a row of tokens, 2 hanging again, 3 on the floor,
// 4 the stack machine, 5 evening, 6 night.
import * as THREE from "./vendor/three.module.min.js";

const V = THREE.Vector3, Q = THREE.Quaternion, WALL = -1.15, FLOOR = -1.92;
const clamp = (v, a = 0, b = 1) => Math.min(b, Math.max(a, v)), mix = (a, b, t) => a + (b - a) * t, ease = (t) => t * t * (3 - 2 * t);
const rand = (i) => { const s = Math.sin(i * 127.1 + 11.7) * 43758.5453; return s - Math.floor(s); };
const INK = "#14191c", BONE = "#efece2", RED = "#b3150d", BLUE = "#12408f";

/* What each kind of token is cut from: shape, paint, paint of the letters, height */
const CUT = { KW_INT: ["tag", BONE, INK, 0.36], KW_RETURN: ["tag", BONE, INK, 0.36], KW_IF: ["tag", BONE, INK, 0.36], KW_ELSE: ["tag", BONE, INK, 0.36], KW_WHILE: ["tag", BONE, INK, 0.36],
  NUMBER: ["disc", RED, BONE, 0.5], IDENT: ["leaf", BLUE, BONE, 0.44], LPAREN: ["left", INK, null, 0.5], RPAREN: ["right", INK, null, 0.5], LBRACE: ["open", INK, null, 0.72], RBRACE: ["close", INK, null, 0.72], SEMI: ["semi", INK, null, 0.36], COMMA: ["drop", INK, null, 0.2] };
const cutOf = (type) => CUT[type] ?? ["disc", INK, BONE, 0.4];
const SYMBOL = { "*": "×", "/": "÷", "-": "−" };

export function createWorld(canvas) {
  const gl = new THREE.WebGLRenderer({ canvas, antialias: true, powerPreference: "high-performance" });
  gl.shadowMap.enabled = true; gl.shadowMap.type = THREE.PCFShadowMap; gl.shadowMap.autoUpdate = false; // drawn for every second frame, see render()
  gl.toneMapping = THREE.NeutralToneMapping; gl.toneMappingExposure = 0.8;
  const scene = new THREE.Scene(), camera = new THREE.PerspectiveCamera(28, 1, 0.1, 60);

  /* ---------- The room: one bent sheet of plaster, so wall and floor have no seam ---------- */
  const plaster = (() => {
    const c = document.createElement("canvas"); c.width = c.height = 512; const p = c.getContext("2d"); p.fillStyle = "#808080"; p.fillRect(0, 0, 512, 512);
    for (let i = 0; i < 2600; i++) { const r = 2 + rand(i) * 26, g = rand(i + 0.5) > 0.5 ? 255 : 0; p.globalAlpha = 0.018 + rand(i + 0.2) * 0.03; p.fillStyle = `rgb(${g},${g},${g})`; for (const [dx, dy] of [[0, 0], [512, 0], [0, 512], [-512, 0], [0, -512]]) { p.beginPath(); p.ellipse(rand(i + 0.7) * 512 + dx, rand(i + 0.9) * 512 + dy, r, r * (0.25 + rand(i + 0.3) * 0.5), rand(i + 0.1) * 3, 0, 7); p.fill(); } }
    const t = new THREE.CanvasTexture(c); t.wrapS = t.wrapT = THREE.RepeatWrapping; t.repeat.set(9, 5); t.anisotropy = 8; return t;
  })();
  const sheet = new THREE.PlaneGeometry(44, 26, 1, 420), at = sheet.attributes.position, bend = 1.1;
  for (let i = 0; i < at.count; i++) { // distance along the sheet, from high on the wall to the front of the floor
    const d = 13 - at.getY(i), wall = 9 - FLOOR - bend, arc = (bend * Math.PI) / 2; let y, z;
    if (d < wall) { y = 9 - d; z = WALL; } else if (d < wall + arc) { const a = (d - wall) / bend; y = FLOOR + bend - Math.sin(a) * bend; z = WALL + bend - Math.cos(a) * bend; } else { y = FLOOR; z = WALL + bend + (d - wall - arc); }
    at.setXYZ(i, at.getX(i), y, z);
  }
  sheet.computeVertexNormals();
  const wall = new THREE.Mesh(sheet, new THREE.MeshStandardMaterial({ roughness: 0.94, bumpMap: plaster, bumpScale: 1.6 })); wall.receiveShadow = true; scene.add(wall);

  const sky = new THREE.HemisphereLight("#fff", "#999", 1), sun = new THREE.DirectionalLight("#fff", 3); scene.add(sky, sun, sun.target);
  sun.castShadow = true; Object.assign(sun.shadow.camera, { top: 5, bottom: -9, near: 1, far: 26 }); sun.shadow.bias = -0.0004; sun.shadow.normalBias = 0.012; sun.shadow.radius = 2.2;

  /* A tall window between the sun and the room. It's never seen, only the light that it lets through. */
  const window_ = new THREE.Group(), unseen = new THREE.MeshBasicMaterial({ colorWrite: false, depthWrite: false });
  const bar = (x, y, w, h) => { const m = new THREE.Mesh(new THREE.BoxGeometry(w, h, 0.05), unseen); m.position.set(x, y, 0); m.castShadow = true; window_.add(m); };
  const WIDE = 5.6, HIGH = 5.2; bar(-10 - WIDE / 2, 0, 20, 40); bar(10 + WIDE / 2, 0, 20, 40); bar(0, 10 + HIGH / 2, 60, 20); bar(0, -10 - HIGH / 2, 60, 20); bar(-WIDE / 6, 0, 0.085, HIGH); bar(WIDE / 6, 0, 0.085, HIGH); bar(0, 0.55, WIDE, 0.085); scene.add(window_);

  /* Something for the paint to reflect: a bright window in a dim room */
  { const room = new THREE.Scene(); room.background = new THREE.Color("#59636a"); const pane = (x, y, z, w, h, c) => { const m = new THREE.Mesh(new THREE.PlaneGeometry(w, h), new THREE.MeshBasicMaterial({ color: new THREE.Color(c).multiplyScalar(4), side: THREE.DoubleSide })); m.position.set(x, y, z); m.lookAt(0, 0, 0); room.add(m); }; pane(-6, 4, 5, 4, 6, "#fff"); pane(7, 1, 3, 2, 7, "#9fb4c4"); const make = new THREE.PMREMGenerator(gl); scene.environment = make.fromScene(room, 0.03).texture; }

  /* ---------- Plates ---------- */
  const paint = (color) => new THREE.MeshStandardMaterial({ color, roughness: color === INK ? 0.34 : 0.46, metalness: 0.08, envMapIntensity: color === INK ? 1.5 : 0.7 }), paints = new Map(), shapes = new Map(), letters = new Map();
  const painted = (c) => paints.get(c) ?? paints.set(c, paint(c)).get(c), steel = paint("#1a1e21"); steel.roughness = 0.5;
  const pen = document.createElement("canvas").getContext("2d");
  function lettersFor(text, color, sign) {
    const key = text + color; if (letters.has(key)) return letters.get(key);
    const size = 150, weight = sign ? 900 : 700, font = `${weight} ${size}px "Big Shoulders", sans-serif`; pen.font = font; const w = Math.ceil(pen.measureText(text).width) + 24, c = document.createElement("canvas"); c.width = w; c.height = 190; const p = c.getContext("2d"); p.font = font; p.textAlign = "center"; p.textBaseline = "alphabetic"; p.fillStyle = color;
    if (sign) { // operators are drawn small in every typeface, so each is made to fill its disc
      const b = pen.measureText(text), wide = b.actualBoundingBoxLeft + b.actualBoundingBoxRight, high = b.actualBoundingBoxAscent + b.actualBoundingBoxDescent, pair = text.length > 1, k = Math.min(3.4, (pair ? 150 : 116) / Math.max(wide, high)), mid = pair ? 122 : 95; c.width = mid * 2; c.height = 190; p.font = `900 ${size * k}px "Big Shoulders", sans-serif`; p.fillStyle = color; p.fillText(text, mid + ((b.actualBoundingBoxLeft - b.actualBoundingBoxRight) / 2) * k, 95 + ((b.actualBoundingBoxAscent - b.actualBoundingBoxDescent) / 2) * k);
    } else p.fillText(text, w / 2, 148);
    const map = new THREE.CanvasTexture(c); map.colorSpace = THREE.SRGBColorSpace; map.anisotropy = 8; const made = { material: new THREE.MeshStandardMaterial({ map, transparent: true, roughness: 0.55, envMapIntensity: 0.4, emissive: "#fff", emissiveMap: map, emissiveIntensity: 0.1, polygonOffset: true, polygonOffsetFactor: -2 }), ratio: c.width / 190 }; letters.set(key, made); return made;
  }
  function plateShape(kind, w, h) {
    const key = `${kind}${w.toFixed(2)},${h}`; if (shapes.has(key)) return shapes.get(key);
    const s = new THREE.Shape(), a = w / 2, b = h / 2; let tail = null;
    if (kind === "disc") { for (let i = 0; i <= 64; i++) { const t = (i / 64) * Math.PI * 2, c = Math.cos(t), n = Math.sin(t), e = 0.92; s[i ? "lineTo" : "moveTo"](a * Math.sign(c) * Math.abs(c) ** e, b * Math.sign(n) * Math.abs(n) ** e * (1 - 0.06 * c)); } }
    else if (kind === "leaf") { s.moveTo(-a, -b * 0.1); s.bezierCurveTo(-a * 0.96, b * 0.86, -a * 0.35, b * 1.06, a * 0.12, b * 0.98); s.bezierCurveTo(a * 0.62, b * 0.9, a * 1.02, b * 0.52, a, b * 0.02); s.bezierCurveTo(a * 0.97, -b * 0.7, a * 0.5, -b * 1.05, -a * 0.1, -b * 0.96); s.bezierCurveTo(-a * 0.6, -b * 0.88, -a, -b * 0.62, -a, -b * 0.1); }
    else if (kind === "tag") { const k = 0.05; s.moveTo(-a + k, b); s.lineTo(a - k * 0.4, b * 0.86); s.quadraticCurveTo(a, b * 0.84, a, b * 0.6); s.lineTo(a - k * 1.3, -b * 0.8); s.quadraticCurveTo(a - k * 1.6, -b, a - k * 2.8, -b); s.lineTo(-a + k * 1.6, -b * 0.88); s.quadraticCurveTo(-a + k * 0.5, -b * 0.86, -a + k * 0.4, -b * 0.6); s.lineTo(-a, b * 0.76); s.quadraticCurveTo(-a, b, -a + k, b); }
    else if (kind === "semi") { s.absarc(0, b * 0.55, a, 0, 7); tail = new THREE.Shape(); const y = -b * 0.35; tail.moveTo(0, y + a); tail.bezierCurveTo(a * 1.4, y + a, a * 1.3, y - a, -a * 0.5, y - a * 2); tail.bezierCurveTo(0, y - a * 1.2, -a * 1.5, y + a * 0.6, 0, y + a); }
    else if (kind === "drop") { s.moveTo(0, b); s.bezierCurveTo(a * 1.3, b * 0.6, a * 1.2, -b * 0.7, -a * 0.6, -b * 1.3); s.bezierCurveTo(-a * 0.2, -b * 0.5, -a * 1.5, b * 0.9, 0, b); }
    else if (kind === "open" || kind === "close") { // a brace: a spine that hooks over at both ends, with a point in the middle
      const d = kind === "open" ? 1 : -1, line = (t) => { const u = Math.abs(t); return [d * (u > 0.55 ? a * (1 - Math.sqrt(1 - ((u - 0.55) / 0.45) ** 2)) : u < 0.3 ? -a * (1 - Math.sqrt(1 - (1 - u / 0.3) ** 2)) : 0), t * b]; }, one = [], two = [];
      for (let i = 0; i <= 64; i++) { const t = -1 + i / 32, [x, y] = line(t), p = line(Math.max(-1, t - 0.02)), q = line(Math.min(1, t + 0.02)), l = Math.hypot(q[0] - p[0], q[1] - p[1]) || 1, u = Math.abs(t), k = h * (0.028 + 0.03 * Math.sin(Math.PI * clamp((u - 0.05) / 0.95))), nx = (-(q[1] - p[1]) / l) * k, ny = ((q[0] - p[0]) / l) * k; one.push([x + nx, y + ny]); two.unshift([x - nx, y - ny]); }
      [...one, ...two].forEach(([x, y], i) => s[i ? "lineTo" : "moveTo"](x, y));
    }
    else { const d = kind === "left" ? 1 : -1, pts = []; for (let i = 0; i <= 28; i++) { const t = -1 + i / 14; pts.push([d * (a - w * Math.sqrt(1 - t * t * 0.99)), t * b]); } for (let i = 28; i >= 0; i--) { const t = -1 + i / 14; pts.push([d * (a - w * 0.42 * Math.sqrt(1 - t * t * 0.99)), t * b * 0.93]); } pts.forEach(([x, y], i) => s[i ? "lineTo" : "moveTo"](x, y)); }
    const g = new THREE.ExtrudeGeometry(tail ? [s, tail] : s, { depth: 0.026, bevelEnabled: true, bevelThickness: 0.012, bevelSize: 0.01, bevelSegments: 3, curveSegments: 20 }); g.translate(0, 0, -0.013); shapes.set(key, g); return g;
  }
  function makePlate(text, type) {
    const [kind, color, lettering, h] = cutOf(type), shown = SYMBOL[text] ?? text, group = new THREE.Group(); let w = { left: h * 0.24, right: h * 0.24, open: h * 0.36, close: h * 0.36, drop: 0.13, semi: 0.13 }[kind] ?? h;
    if (lettering) {
      const sign = !CUT[type], l = lettersFor(shown, lettering, sign), high = h * (kind === "tag" ? 0.86 : 0.8), wide = high * l.ratio; w = sign ? h * (shown.length > 1 ? 1.3 : 1.02) : Math.max(kind === "disc" ? h * 1.02 : h * 1.15, wide + h * (kind === "tag" ? 0.34 : 0.42));
      const m = new THREE.Mesh(new THREE.PlaneGeometry(wide, high), l.material); m.position.z = 0.0265; m.receiveShadow = true; group.add(m);
    }
    const body = new THREE.Mesh(plateShape(kind, w, h), painted(color)); body.castShadow = body.receiveShadow = true; group.add(body); scene.add(group); return { group, w, h, text, type };
  }

  /* ---------- Arms and wires ---------- */
  const half = new THREE.TubeGeometry(new THREE.QuadraticBezierCurve3(new V(0, 0, 0), new V(0.5, 0.075, 0), new V(1, -0.1, 0)), 24, 0.0135, 8), thread = new THREE.CylinderGeometry(0.0048, 0.0048, 1, 6).translate(0, -0.5, 0), UP = new V(0, 1, 0);
  const pool = { arm: [], wire: [] }, used = { arm: 0, wire: 0 };
  const take = (kind) => { const list = pool[kind]; if (used[kind] === list.length) { const m = new THREE.Mesh(kind === "arm" ? half : thread, steel); m.castShadow = true; scene.add(m); list.push(m); } const m = list[used[kind]++]; m.visible = true; return m; };
  const wire = (from, to, show) => { const m = take("wire"), d = tmp.copy(to).sub(from), l = d.length(); m.position.copy(from); m.quaternion.setFromUnitVectors(UP, d.multiplyScalar(-1 / Math.max(l, 1e-5))); const thick = Math.min(1, show * 2.5); m.scale.set(thick, l * show, thick); };
  const tmp = new V(), tmp2 = new V(), turn = new Q(), turn2 = new Q(), eul = new THREE.Euler();

  /* A ring at the top of every hanging plate, all in one draw */
  const MANY = 300, rings = new THREE.InstancedMesh(new THREE.TorusGeometry(0.024, 0.0062, 8, 20), steel, MANY), spot = new THREE.Matrix4(), raise = new THREE.Matrix4(); rings.castShadow = true; rings.frustumCulled = false; scene.add(rings);

  /* The soft dark patch under whatever lies on the floor */
  const patches = (() => { const c = document.createElement("canvas"); c.width = c.height = 64; const p = c.getContext("2d"), g = p.createRadialGradient(32, 32, 0, 32, 32, 32); g.addColorStop(0, "rgba(255,255,255,1)"); g.addColorStop(0.45, "rgba(255,255,255,.55)"); g.addColorStop(1, "rgba(255,255,255,0)"); p.fillStyle = g; p.fillRect(0, 0, 64, 64);
    const m = new THREE.InstancedMesh(new THREE.PlaneGeometry(1, 1).rotateX(-Math.PI / 2), new THREE.MeshBasicMaterial({ color: "#10181d", map: new THREE.CanvasTexture(c), transparent: true, opacity: 0.42, depthWrite: false }), MANY); m.frustumCulled = false; scene.add(m); return m; })();

  /* ---------- A program ---------- */
  let plates = [], leaving = [], root = null, steps = [], extras = [], born = -9, time = 0, broken = 0, isBroken = false, narrow = false;
  const GAP = 0.3, DROP = 0.2;

  /** Works out how the tree hangs: widths first, then where each arm balances. */
  function hang(node, tokens, tiers = 99, top = tiers) {
    // Blocks have no token of their own, so what's in them hangs straight from the function, if or while
    const kids = node.children.flatMap(function open(c) { return c.kind === "Block" ? c.children.flatMap(open) : c.kind === "CallStmt" ? c.children : [c]; });
    const plate = node.kind === "Program" ? null : plates[node.token], me = { plate, kids: kids.map((c) => hang(c, tokens, tiers)), sway: rand(node.token + 3) * 6.28, speed: 0.22 + rand(node.token + 5) * 0.2 };
    if (plate) plate.hung = true;
    const own = plate ? plate.w + GAP : 0; me.mass = (plate ? plate.w * plate.h : 0) + me.kids.reduce((m, k) => m + k.mass, 0);
    // Side by side, or with every second one on a longer wire below its neighbours, which makes a wide program narrower
    const two = me.kids.length >= (node.kind === "Program" ? top : tiers), upper = two ? Math.max(...me.kids.map((k, i) => (i % 2 ? 0 : k.high))) + 0.12 : 0, ends = [0, 0]; let x = 0, wireAt = 0;
    me.kids.forEach((k, i) => {
      k.fall = fall(i, me.kids.length) + (i % 2 ? upper : 0); if (!two) { k.x = x + k.left; x += k.left + k.right; return; }
      const row = i % 2; k.x = Math.max(ends[row] + k.left, i ? (row ? ends[0] + 0.06 : wireAt + 0.06 + k.left) : 0); ends[row] = k.x + k.right; wireAt = k.x; x = Math.max(ends[0], ends[1]);
    });
    const pivot = me.kids.length > 1 ? me.kids.reduce((m, k) => m + k.x * k.mass, 0) / me.kids.reduce((m, k) => m + k.mass, 0) : me.kids[0]?.x ?? 0;
    me.kids.forEach((k) => { k.x -= pivot; }); me.left = Math.max(own / 2, pivot); me.right = Math.max(own / 2, x - pivot);
    me.high = (plate ? plate.h + 0.05 : 0) + (me.kids.length ? DROP + (me.kids.length > 1 ? 0.2 : 0) + Math.max(...me.kids.map((k) => k.high + k.fall)) : 0); return me;
  }
  /** Tries the ways to hang it, and keeps the one that can be shown largest */
  function best(tree, tokens) {
    const room = SHOT[0]?.hang ?? [0, 0, 3.7, 3.5], size = (t) => Math.min(room[2] / (t.left + t.right), room[3] / t.high);
    return [99, 2].flatMap((top) => [99, 4, 3, 2].map((tiers) => hang(tree, tokens, tiers, top))).reduce((a, b) => (size(b) > size(a) * 1.08 ? b : a));
  }
  const fall = (i, n) => (n > 1 ? 0.1 + (i % 2) * 0.24 : 0);

  function setProgram(result, trace) {
    const old = plates; for (const e of extras) scene.remove(e.group); extras = [];
    // Plates that stay the same keep hanging. The rest are swapped.
    const next = result.tokens.slice(0, -1); let a = 0, b = 0; while (a < old.length && a < next.length && old[a].text === next[a].text && old[a].type === next[a].type) a++;
    while (b < old.length - a && b < next.length - a && old[old.length - 1 - b].text === next[next.length - 1 - b].text && old[old.length - 1 - b].type === next[next.length - 1 - b].type) b++;
    old.slice(a, old.length - b).forEach((p, i) => { p.group.userData.v = 0.4; p.spin = rand(i + time) * 4 - 2; leaving.push(p); });
    plates = [...old.slice(0, a), ...next.slice(a, next.length - b).map((t) => { const p = makePlate(t.text, t.type); p.from = null; p.isNew = true; return p; }), ...old.slice(old.length - b)];
    plates.forEach((p, i) => { p.i = i; p.hung = false; p.token = next[i]; p.from = p.isNew ? null : { p: p.group.position.clone(), q: p.group.quaternion.clone(), s: p.group.scale.x }; p.isNew = false; }); born = time;
    root = result.tree ? best(result.tree, next) : null; isBroken = result.errors.length > 0; if (isBroken && !root) plates.forEach((p) => { p.hung = false; });
    steps = trace ?? []; steps.forEach((s) => { if (s.made != null) { s.plate = makePlate(String(s.made), "NUMBER"); extras.push(s.plate); } }); lay();
  }

  /* Places that don't move: the row, and where things land */
  let row = [], heap = [];
  function lay() {
    const all = plates.reduce((t, p) => t + p.w + 0.085, 0), max = narrow ? 2.5 : all < 9.5 ? 99 : 7.4, gap = 0.085, lines = [[]]; let x = 0;
    for (const p of plates) { if (x + p.w > max * (plates.length > 60 ? 1.6 : 1)) { lines.push([]); x = 0; } lines.at(-1).push([p, x + p.w / 2]); x += p.w + gap; }
    const scale = Math.min(1, narrow ? 1 : 6.9 / Math.min(all, max), (narrow ? 2.6 : 2.4) / (lines.length * 0.82), plates.length > 60 ? 0.62 : 1); row = []; heap = [];
    lines.forEach((l, r) => { const w = l.at(-1) ? l.at(-1)[1] + l.at(-1)[0].w / 2 : 0; l.forEach(([p, px]) => { row[p.i] = { x: (px - (narrow ? w / 2 : w / 2)) * scale, y: ((lines.length - 1) / 2 - r) * 0.82 * scale, s: scale }; }); });
    // Where they land. Brackets lie flat in front, on top of each other where they cross. The rest lean back,
    // all at the same angle and each in a slot of its own, so that no plate can cut through another.
    let brackets = 0; const small = plates.length > 60 ? 0.66 : 1, spread = narrow ? 1 : 1.75, down = [];
    const front = (i) => (cutOf(plates[i].type)[0] === "disc" ? 1 : 0); // words first, in front, so that they can be read
    plates.map((p, i) => i).sort((a, b) => front(a) - front(b) || rand(a + 0.4) - rand(b + 0.4)).forEach((i) => {
      const p = plates[i], kind = cutOf(p.type)[0], flat = !["disc", "leaf", "tag"].includes(kind), box = flat || kind === "tag", lean = flat ? -Math.PI / 2 + 0.06 : -0.92, roll = flat ? rand(i + 7) * 6.28 : (rand(i + 7) - 0.5) * (kind === "disc" ? 1.9 : 0.8);
      const sin = Math.abs(Math.sin(roll)), cos = Math.abs(Math.cos(roll)), half = (a, b) => (box ? a + b : Math.hypot(a, b)) * 0.5 * small, reach = half(p.w * cos, p.h * sin), tall = half(p.w * sin, p.h * cos), x = (rand(i + 0.3) * 0.65 + rand(i + 0.8) * 0.65 - 0.65) * 1.55 * spread, z = flat ? 0.78 + rand(i + 0.6) * 0.22 : 0;
      let k = flat ? 0 : kind === "disc" ? 4 : 5; while (down.some((o) => o.flat === flat && o.k === k && Math.abs(o.x - x) < o.reach + reach && (!flat || Math.abs(o.z - z) < o.tall + tall))) k += kind === "disc" ? -1 : 1; down.push({ flat, k, x, z, reach, tall });
      heap[i] = { x, z: flat ? z : 0.08 + k * 0.066, y: FLOOR + (flat ? 0.03 + k * 0.055 : 0.02 + tall * Math.cos(lean)), s: flat && ++brackets > 24 ? 0.001 : small, reach, tall: flat ? tall : 0.16, q: new Q().setFromAxisAngle(new V(1, 0, 0), lean).multiply(turn.setFromAxisAngle(new V(0, 0, 1), roll)) };
    });
  }

  /* ---------- The other programs: a crowd of small mobiles that comes down in the evening ---------- */
  const others = (() => {
    const HANGING = 16, group = new THREE.Group(), disc = plateShape("disc", 0.5, 0.5), rod = new THREE.BoxGeometry(1, 1, 1), parts = { red: [], blue: [], ink: [], rod: [] }, m = new THREE.Matrix4(), q0 = new Q(); let seed = 40; const next = () => rand(seed++ * 1.37);
    const put = (kind, x, y, z, w, h, d, q = q0) => parts[kind].push(m.compose(new V(x, y, z), q, new V(w, h, d)).clone());
    const grow = (x, y, z, size, wide, deep, tilt) => { // one random expression, hung the same way as yours
      put("rod", x, y - size * 0.1, z, 0.005, size * 0.22, 0.005); const at = y - size * 0.36, leaf = !deep || (deep < 3 && next() < 0.28);
      put(leaf ? (next() < 0.65 ? "red" : "blue") : "ink", x, at, z, size, size, size, tilt); if (leaf) return;
      const low = at - size * 0.42; put("rod", x, low, z, wide * 2 * Math.cos(1), 0.009, 0.009); for (const side of [-1, 1]) grow(x + side * wide * Math.cos(1), low, z, size * 0.92, wide * 0.52, deep - 1, tilt);
    };
    // Each takes the emptiest place out of forty, and all of them stay clear of the visitor's own program
    const taken = [[1.75, 0.55]]; for (let i = 0; i < HANGING; i++) {
      let best = null; for (let t = 0; t < 40; t++) { const x = 0.95 + next() * 5, y = -0.75 + next() * 2.7, d = Math.min(...taken.map(([a, b], n) => Math.hypot((x - a) * 1.25, y - b) - (n ? 0 : 0.75))); if (!best || d > best[2]) best = [x, y, d]; }
      const [x, y] = best, far = next(), z = -0.75 + far * 0.9, size = 0.2 + far * 0.07; taken.push([x, y]); put("rod", x, (y + 12) / 2, z, 0.004, 12 - y, 0.004); grow(x, y, z, size, 0.3 + next() * 0.12, 2, new Q().setFromAxisAngle(UP, next() * 1.6 - 0.8));
    }
    for (const [kind, list] of Object.entries(parts)) { const mesh = new THREE.InstancedMesh(kind === "rod" ? rod : disc, kind === "rod" ? steel : painted({ red: RED, blue: BLUE, ink: INK }[kind]), list.length); list.forEach((v, i) => mesh.setMatrixAt(i, v)); mesh.castShadow = mesh.receiveShadow = true; mesh.frustumCulled = false; group.add(mesh); }
    scene.add(group); return { show(story) { const down = ease(clamp(story < 5.2 ? (story - 4.35) / 0.6 : (6 - story) / 0.75)); group.visible = down > 0.001; group.position.set(narrow ? -1.75 : 0, (1 - down) * 5.5, 0); } };
  })();

  /* ---------- Light through the day, and where to stand ---------- */
  const C = (h) => new THREE.Color(h);
  // win: where the patch of sun falls on the wall, x, y, and how wide it is
  const LOOK = [
    { wall: C("#dfe3e4"), sun: C("#fff4e4"), power: 2.5, sky: C("#cbd9e2"), glow: 2.15, from: [-2.6, 3.7, 6.4], win: [1.95, 0.25, 0.8] },
    { wall: C("#e0e4e3"), sun: C("#fff5e8"), power: 2.5, sky: C("#cfdbe1"), glow: 2.15, from: [-2.2, 4.4, 6.4], win: [0, 0.2, 1.2] },
    { wall: C("#e0e4e3"), sun: C("#fff7ec"), power: 2.6, sky: C("#cfdbe1"), glow: 2.15, from: [-1.7, 4.2, 6.2], win: [1.85, 0.3, 0.8] },
    { wall: C("#c6ced2"), sun: C("#e3ecf2"), power: 1.1, sky: C("#bccad4"), glow: 2.3, from: [1.2, 5.2, 5.4], win: [1.5, 0, 0.8] },
    { wall: C("#e8dccf"), sun: C("#ffdcae"), power: 2.8, sky: C("#cdd0d2"), glow: 2, from: [2.2, 3.4, 6.2], win: [1.75, 0.2, 0.82] },
    { wall: C("#c9a493"), sun: C("#ffbd8c"), power: 2.9, sky: C("#8d86a0"), glow: 1, from: [3.6, 2.2, 6], win: [2.4, 0.15, 0.78] },
    { wall: C("#7086a8"), sun: C("#bcd4ff"), power: 1.9, sky: C("#2b477c"), glow: 0.7, from: [-3, 2.8, 5.6], win: [2.4, 0.1, 0.7] },
  ];
  /* cam: x, y, z, and what it looks at: x, y. hang: where the mobile hangs, and the room it has. */
  let SHOT = [];
  const stand = () => {
    // On a phone the words are at the bottom, so `low` lifts the picture until the floor is that far down the screen
    const phone = (hook, low, high = 2.2) => ({ cam: [0, 0.8, 11.6, 0, 0.1], hang: [0, hook, 2.45, high], low });
    SHOT = narrow ? [phone(0.5, 0.505, 2), phone(0.62, null), phone(0.62, 0.58), phone(0.62, 0.52), phone(0.62, 0.585), phone(0.62, 0.555), phone(0.62, 0.54)] : [
      { cam: [0, 0.75, 9.4, 0, 0.08], hang: [1.62, 2.2, 3.7, 3.55] },
      { cam: [0, 0.1, 9.4, 0, 0.1], hang: [0, 2.3, 4, 3.8] },
      { cam: [-1.7, -1.05, 8.7, 0.12, 0.2], hang: [1.5, 2.3, 3.7, 3.6] },
      { cam: [1.3, -0.1, 6.4, -0.62, -0.92], hang: [0.8, 2.3, 3.7, 3.7] },
      { cam: [0, 0.1, 9.2, 0, 0.1], hang: [1.5, 2.3, 3.7, 3.7] },
      { cam: [-0.7, -0.35, 9.2, 0.1, 0.12], hang: [1.75, 1.55, 1.9, 2] },
      { cam: [0.9, -0.7, 9.2, 0.25, 0.14], hang: [1.75, 2.3, 3.7, 3.5] },
    ];
  };

  let W = 1, H = 1, seen = 1, marked = -1, drawn = 0; const pointer = { x: 0, y: 0, tx: 0, ty: 0 }, wind = { v: 0, x: 0 }; let ratio = 1;
  /** `visible` is the height without the parts that a phone's browser covers */
  function resize(w, h, quality = 1, visible = h, fine = true) {
    W = w; H = h; seen = visible; narrow = w / h < 0.86; ratio = Math.min(window.devicePixelRatio || 1, 2) * quality; gl.setPixelRatio(ratio); gl.setSize(w, h, false); camera.aspect = w / h; camera.updateProjectionMatrix(); stand(); lay();
    Object.assign(sun.shadow.camera, narrow ? { left: -4.5, right: 4.5 } : { left: -10, right: 7 }); sun.shadow.camera.updateProjectionMatrix(); const size = fine && !narrow ? 2560 : 1536; if (sun.shadow.mapSize.x !== size) { sun.shadow.mapSize.set(size, size); sun.shadow.map?.dispose(); sun.shadow.map = null; drawn = 0; }
  }

  /** Hangs one node from a hook, and everything that hangs from it. `show` lets the wires grow. */
  function place(me, hook, angle, scale, show, depth) {
    const sway = angle + Math.sin(time * me.speed + me.sway) * 0.17 * Math.min(1, depth * 0.6) + wind.x * 0.5 * Math.sin(me.sway + 1), p = me.plate; let low = hook.clone();
    turn.setFromAxisAngle(UP, sway);
    if (p) { p.hang = { p: new V(hook.x, hook.y - (0.05 + p.h / 2) * scale, hook.z), q: turn.clone(), s: scale }; low.y -= (p.h + 0.05) * scale; }
    if (!me.kids.length) return;
    if (me.kids.length === 1) { const to = low.clone(); to.y -= DROP * scale; wire(low, to, show); return place(me.kids[0], to, angle, scale, show, depth + 1); }
    const beam = low.clone(); beam.y -= DROP * 0.55 * scale; if (depth || p) wire(low, beam, show);
    const ends = [Math.min(...me.kids.map((k) => k.x)), Math.max(...me.kids.map((k) => k.x))];
    for (const e of ends) { const m = take("arm"); m.position.copy(beam); m.quaternion.copy(turn2.setFromAxisAngle(UP, sway + (e < 0 ? Math.PI : 0))); const thick = scale * Math.min(1, show * 2.5); m.scale.set(Math.max(Math.abs(e) * scale * show, 0.001), thick, thick); }
    me.kids.forEach((k) => { const u = Math.abs(k.x) / Math.max(1e-4, Math.abs(k.x < 0 ? ends[0] : ends[1])), top = tmp2.set(k.x * scale, (0.15 * u - 0.25 * u * u) * scale, 0).applyAxisAngle(UP, sway).add(beam).clone(), to = top.clone(); to.y -= k.fall * scale; wire(top, to, show); place(k, to, sway, scale, show, depth + 1); });
  }

  const set = (o, x, y, z, q, s) => ({ x, y, z, q, s }), FACE = new Q(), SLOT = 0.64;
  /** Where plate p is at one whole number of the story */
  function pose(p, stage, m) {
    const i = p.i, h = heap[i];
    if (stage === 1) { const r = row[i]; return { x: r.x, y: r.y + (narrow ? 0.25 : 0.1), z: 0, q: FACE, s: r.s }; }
    if (stage === 3) return { x: h.x + SHOT[3].hang[0], y: h.y, z: h.z, q: h.q, s: h.s, falls: 1 };
    if (stage === 4) { const k = steps.findIndex((s) => s.token === i); if (k >= 0) return belt(k, m, steps[k].op !== "const"); return { x: h.x, y: h.y - 1.4, z: h.z + 2, q: h.q, s: 0.001 }; }
    if (p.hang) return { x: p.hang.p.x, y: p.hang.p.y, z: p.hang.p.z, q: p.hang.q, s: p.hang.s, hung: 1 };
    return { x: h.x * 1.15 + SHOT[stage].hang[0], y: h.y, z: h.z, q: h.q, s: h.s, falls: 1 };
  }
  /* The machine: instructions wait in line at the top, and each one comes down onto the stack in turn */
  function belt(k, m, passes) {
    const n = narrow, cx = n ? 0.2 : 1.55, top = n ? 0.72 : 1.5, floor = n ? -1.3 : -1.3, t = m - k, s = steps[k], size = 1.12;
    if (t < 0) { const x = cx + (k - m) * 0.62; return { x, y: top, z: 0, q: FACE, s: clamp((n ? 1.7 : 2.95) - (x - cx), 0.001, 1) }; }
    const down = ease(clamp(t / 0.5)), y = floor + (passes ? s.depth + 0.5 : s.depth) * SLOT; let scale = mix(1, size, down);
    if (passes) scale *= 1 - ease(clamp((t - 0.5) / 0.22)); // an operator lands, does its work and is gone
    else if (s.usedAt != null) scale *= 1 - ease(clamp((m - s.usedAt - 0.42) / 0.26));
    return { x: cx + (passes ? 0 : 0), y: mix(top, y, down), z: Math.sin(down * Math.PI) * 0.35 + (passes ? 0.12 * down : 0), q: FACE, s: Math.max(scale, 0.001) };
  }

  function update(dt, story, machine = 0) {
    time += dt; const k = Math.min(5, Math.floor(story)), f = clamp(story - k), e = ease(f), A = LOOK[k], B = LOOK[k + 1], SA = SHOT[k], SB = SHOT[k + 1];
    broken = clamp(broken + (isBroken ? dt * 1.05 : -dt * 1.2)); pointer.x = mix(pointer.x, pointer.tx, 0.05); pointer.y = mix(pointer.y, pointer.ty, 0.05); wind.v += (-wind.x * 5 - wind.v * 1.3) * dt; wind.x = clamp(wind.x + wind.v * dt, -0.9, 0.9);
    wall.material.color.copy(A.wall).lerp(B.wall, e); sun.color.copy(A.sun).lerp(B.sun, e); sun.intensity = mix(A.power, B.power, e); sky.color.copy(A.sky).lerp(B.sky, e); sky.groundColor.copy(wall.material.color).multiplyScalar(0.62); sky.intensity = mix(A.glow, B.glow, e); scene.environmentIntensity = 0.35 + 0.4 * sky.intensity;
    const d = new V(...A.from.map((v, i) => mix(v, B.from[i], e))), wx = narrow ? 0 : mix(A.win[0], B.win[0], e), wy = mix(A.win[1], B.win[1], e) + (narrow ? 0.95 : 0); sun.target.position.set(wx, wy, WALL); sun.position.copy(sun.target.position).addScaledVector(d, 1.35); window_.position.copy(sun.target.position).addScaledVector(d, 0.98); window_.lookAt(sun.position); window_.scale.set(narrow ? 0.62 : mix(A.win[2], B.win[2], e), 1, 1);
    const c = SA.cam.map((v, i) => mix(v, SB.cam[i], e)), fit = Math.max(1, (narrow ? 0.46 : 1.55) / camera.aspect); camera.position.set(c[0] + pointer.x * 0.25, c[1] + pointer.y * 0.12, c[2] * fit); camera.lookAt(c[3], c[4], 0);
    const lift = (shot) => (shot.low == null ? 0 : H * (0.5 + 0.39 / fit) - seen * shot.low), up = mix(lift(SA), lift(SB), e); if (narrow) camera.setViewOffset(W, H, 0, up, W, H); else if (camera.view) camera.clearViewOffset();

    // The mobile hangs in stages 0, 2, 5 and 6. In between, its wires pull in.
    used.arm = used.wire = 0; const there = [1 - broken, 0, 1, 0, 0, 1, 1], show = ease(clamp(mix(there[k], there[k + 1], f) * 2 - 1)), hangs = [SA, SB].map((s, i) => (there[k + i] || k + i === 0 ? s.hang : null)), box = (hangs[0] ?? hangs[1] ?? SA.hang).map((v, i) => mix(v, (hangs[1] ?? hangs[0] ?? SA.hang)[i], e));
    if (root) { const scale = Math.min(1.3, box[2] / (root.left + root.right), box[3] / root.high), x = box[0] + ((root.left - root.right) / 2) * scale, hook = new V(x, box[1], 0); if (show > 0.01) wire(new V(x, 8, 0), hook, 1); place(root, hook, 0, scale, show, 0); } else for (const p of plates) p.hang = null;
    for (const kind of ["arm", "wire"]) { for (let i = 0; i < pool[kind].length; i++) if (i >= used[kind] || show < 0.08) pool[kind][i].visible = false; }

    const fresh = time - born;
    for (const p of plates) {
      if (!p.hung) p.hang = null;
      let a = pose(p, k, machine), b = pose(p, k + 1, machine); if (k === 0 && broken > 0) a = blend(a, { ...pose(p, 3, 0), x: heap[p.i].x + SHOT[0].hang[0] }, clamp(broken * 1.7 - rand(p.i) * 0.45), p);
      const late = k === 0 || k === 1 ? (p.i / Math.max(1, plates.length)) * 0.35 : rand(p.i) * 0.3, o = blend(a, b, clamp((f * 1.35 - late) / 0.95), p), g = p.group;
      if (fresh < 2.2) { const u = ease(clamp(fresh / 1.1 - rand(p.i) * 0.25)); if (p.from) { o.x = mix(p.from.p.x, o.x, u); o.y = mix(p.from.p.y, o.y, u); o.z = mix(p.from.p.z, o.z, u); o.q = turn.copy(p.from.q).slerp(o.q, u).clone(); o.s = mix(p.from.s, o.s, u); } else { o.y += (1 - ease(clamp(fresh / 0.9 - rand(p.i) * 0.3))) * 4.2; } }
      p.lit = mix(p.lit ?? 0, marked === p.i ? 1 : 0, 1 - Math.exp(-dt * 12)); g.position.set(o.x, o.y, o.z + p.lit * 0.22); g.quaternion.copy(o.q); g.scale.setScalar(o.s * (1 + p.lit * 0.16)); g.visible = o.s > 0.01;
    }
    let n = 0; if (show > 0.9) for (const p of plates) if (p.hang && p.group.visible && n < MANY) { p.group.updateMatrix(); rings.setMatrixAt(n++, spot.multiplyMatrices(p.group.matrix, raise.makeTranslation(0, p.h / 2 + 0.018, 0))); }
    let d2 = 0; for (const p of plates) { const h = heap[p.i], g = p.group, close = clamp(1 - (g.position.y - h.y) * 1.6) * clamp(1 - (h.y - FLOOR) * 1.2); if (g.scale.x > 0.1 && close > 0.02 && d2 < MANY) { raise.makeScale((h.reach * 2 + 0.22) * close, 1, (h.tall * 2 + 0.24) * close); patches.setMatrixAt(d2++, raise.setPosition(g.position.x, FLOOR + 0.006, g.position.z + 0.03)); } }
    patches.count = d2; patches.instanceMatrix.needsUpdate = true; rings.count = n; rings.instanceMatrix.needsUpdate = true; others.show(story);
    const near = clamp(1 - Math.abs(story - 4) * 2.2);
    for (const s of steps) if (s.plate) { const t = machine - s.at - 0.5, g = s.plate.group, n = narrow, cx = n ? 0.2 : 1.55, last = s.final; g.visible = near > 0 && t > 0; if (!g.visible) continue; let size = ease(clamp(t / 0.24)) * 1.12 * near; if (s.usedAt != null) size *= 1 - ease(clamp((machine - s.usedAt - 0.42) / 0.26)); g.scale.setScalar(Math.max(size, 0.001)); g.position.set(cx, -1.3 + s.depth * SLOT, 0); g.quaternion.identity(); }
    for (const p of leaving) { p.group.userData.v -= dt * 9; p.group.position.y += p.group.userData.v * dt; p.group.rotation.x += p.spin * dt; if (p.group.position.y < -4) { scene.remove(p.group); p.gone = true; } } leaving = leaving.filter((p) => !p.gone);
  }
  function blend(a, b, t, p) {
    const u = ease(t), falling = b.falls && !a.falls ? 1 : a.falls && !b.falls ? -1 : 0, land = (v) => { const g = v * v * 1.9; if (g < 1) return g; const r = (v - 0.7255) / 0.2745; return 1 - Math.sin(r * Math.PI) * 0.055 * (1 - r); };
    const down = falling > 0 ? land(t) : falling < 0 ? 1 - land(1 - t) : u;
    return { x: mix(a.x, b.x, u), y: mix(a.y, b.y, down), z: mix(a.z, b.z, u) + (falling || a.hung && b.hung ? 0 : Math.sin(u * Math.PI) * 0.5 * (0.4 + rand(p.i))), q: turn2.copy(a.q).slerp(b.q, falling > 0 ? clamp(t * 1.35) ** 1.5 : u).clone(), s: mix(a.s, b.s, u) };
  }
  return {
    resize, update, setProgram, render() { gl.shadowMap.needsUpdate = ++drawn % 2 === 0 || drawn < 3; gl.render(scene, camera); }, get narrow() { return narrow; }, get broken() { return broken; },
    point: (x, y) => { wind.v += (x - pointer.tx) * 0.9; pointer.tx = x; pointer.ty = y; },
    /** Which token is under the pointer, or -1 */
    pick: (() => { const ray = new THREE.Raycaster(), v = new THREE.Vector2(); return (x, y) => { ray.setFromCamera(v.set(x, y), camera); const hit = ray.intersectObjects(plates.map((p) => p.group), true)[0]; return hit ? plates.findIndex((p) => p.group === hit.object.parent) : -1; }; })(),
    /** Brings the plate of one token forward */
    mark: (i) => { marked = i; },
  };
}
