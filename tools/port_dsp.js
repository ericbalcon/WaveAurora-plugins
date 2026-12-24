/* Translates the engine of the page (web/src/dsp.js) into C++ (plugin/Source/WAEngineGen.cpp).
   Run it after every change of dsp.js:  node tools/port_dsp.js       (needs: npm install acorn, or NODE_PATH)
   - types come from plugin/Source/WAEngine.h; locals are int only when every value they receive is an int, else double;
   - array elements are stored in 32 bits and computed in 64, as in a JavaScript Float32Array;
   - JavaScript evaluates from left to right and C++ does not, so calls that draw random numbers are written out in order;
   - the few places that JavaScript writes in its own way (strings, null, object literals) are listed in PATCH, or written by hand in WAEngine.cpp (HAND).
   tests/parity.js then plays both engines and compares them. */
'use strict';
const fs = require('fs'), path = require('path'), acorn = require('acorn');
const ROOT = path.join(__dirname, '..');
let src = fs.readFileSync(path.join(ROOT, 'web/src/dsp.js'), 'utf8');
src = src.slice(src.indexOf('var WA_INS'));
const header = fs.readFileSync(path.join(ROOT, 'plugin/Source/WAEngine.h'), 'utf8');

const HAND = { WAInput: ['select'], WAChannel: ['set', 'flush'], WAFile: ['load', 'set'], WAEngine: ['newLayer', 'msg', 'setFx', 'fxRun', 'rvRun'] };
const PATCH = [ // [from, to, how many times]
  ["for (k in q) p[k] = this.first ? q[k] : k === 'hp' || k === 'lp' || k === 'mf' ? p[k] * Math.pow(q[k] / p[k], 0.02) : p[k] + (q[k] - p[k]) * 0.02;", 'this.glide();', 1],
  ["this.rs = ''", 'this.rst = -1', 3],
  ['if (!v.b) v.b = new Float32Array(WA_IB); ', '', 1],
  ['z = [], k = 0;', 'z = this.zz, k = 0;', 1],
  ['[4, 6, 8, 9, 12, 16][', 'TAB_THROAT[', 1], ['[16, 12, 8, 6, 4, 3, 2][', 'TAB_BREATH[', 1], ['[16, 16, 8, 8, 4][', 'TAB_SEA[', 1], ['[1, -1, 2, -2][', 'TAB_VARY[', 1],
  ['[k[6], k[7], k[8]]', 'K6', 2], ['var sr = this.sr, s = L.s, k = L.k, a = L.q1', 'var K6 = L.k + 6, sr = this.sr, s = L.s, k = L.k, a = L.q1', 1],
  ['x = WA_BODY[u]; for (i = 0; i < 4; i++) { l = x[i * 3 + 2] / x[i * 3]; this.coef(k, i * 3, x[i * 3], l); k[15 + i] = l * x[i * 3 + 1]; }', 'var bo = WA_BODY[u]; for (i = 0; i < 4; i++) { l = bo[i * 3 + 2] / bo[i * 3]; this.coef(k, i * 3, bo[i * 3], l); k[15 + i] = l * bo[i * 3 + 1]; }', 1],
  ['x = WA_BODY[0]; for (i = 0; i < 4; i++) { l = x[i * 3 + 2] / x[i * 3] * 0.8; this.coef(k, i * 3, x[i * 3] * 0.97, l); k[15 + i] = l * x[i * 3 + 1]; }', 'var bo = WA_BODY[0]; for (i = 0; i < 4; i++) { l = bo[i * 3 + 2] / bo[i * 3] * 0.8; this.coef(k, i * 3, bo[i * 3] * 0.97, l); k[15 + i] = l * bo[i * 3 + 1]; }', 1],
  ['F = (L && L.fig) || WA_FIGS[p] || WA_FIGS[0], n = F[2], B = F[3], j = ur % n, bar = Math.floor(ua / n), st = B[bar % B.length][j]', 'F = this.figOf(L, p), n = F.steps, j = ur % n, bar = Math.floor(ua / n), st = F.at(bar % F.bars, j)', 1],
  ['e = st[i]; v = (e[2]', 'e = st.e + i; v = (e.v[2]', 1], ['d = e[4] * z;', 'd = e.v[4] * z;', 1], [' : e[2] === 0 ?', ' : e.v[2] === 0 ?', 1], ['z * e[4] *', 'z * e.v[4] *', 2],
  ['if (e[0] === 0) {\n      h = e[1]; r = e[3];', 'if (e.v[0] === 0) {\n      h = e.v[1]; r = e.v[3];', 1], ['j > 0 && e[2] < 2', 'j > 0 && e.v[2] < 2', 1], ['else if (e[0] === 1)', 'else if (e.v[0] === 1)', 1], ['else if (e[0] === 2)', 'else if (e.v[0] === 2)', 1],
  ['st.length', 'st.n', 2], ['L && (L.vl = k);', 'if (L) L.vl = k;', 1],
  ['WA_SCALE[this.g.scale] || WA_SCALE[0]', 'WA_SCALE[this.g.scale]', 2],
  ['var C = WA_CHORD[this.g.chord] || WA_CHORD[0], d', 'var Q = WA_CHORD[this.g.chord], C = Q.v, d', 1], ['C.length', 'Q.n', 3],
  ['var c = WA_CAL[t]; if (!c) return 1;', 'var c = WA_CAL[t];', 1],
  ['if (E.length > 4)', 'if (E.n > 4)', 1], ['return E[4];', 'return E.v[4];', 1], ['if (E[0]) {', 'if (E.v[0]) {', 1], ['e.degree(a) + E[1]', 'e.degree(a) + E.v[1]', 1], ['E[1]', 'E.v[1]', 2],
  ['v.a = T.lev * E[2]', 'v.a = T.lev * E.v[2]', 1], ['v.len = E[3]', 'v.len = E.v[3]', 1], ['0.5 * E[2])', '0.5 * E.v[2])', 1],
  ['this.hit(T, [E[a][0], E[a][1], E[a][2], E[a][3] - j], 60', 'this.hit(T, later(E.e + a, j), 60', 1], ['E[0][3] > j', 'E.e[0].v[3] > j', 1], ['this.hit(T, E[a], ', 'this.hit(T, E.e + a, ', 2], ['a < E.length', 'a < E.n', 3],
  ['this.hit(T, [0, 0, this.qv[i], this.qd[i] / (z * x / T.sp), this.qn[i]], z', 'this.hit(T, exact(this.qv[i], this.qd[i] / (z * x / T.sp), this.qn[i]), z', 1],
  ['X.fill(0); Y.fill(0); U.fill(0); V.fill(0);', 'L.rx.fill(0); L.ry.fill(0); L.ru1.fill(0); L.ru2.fill(0);', 1], ['this.tr.length', 'this.ntr', 3], ['fx.tape.e.A.vNow', 'fx.tape.e.speed()', 1], ['if (this.post) this.post(new Float32Array(m)); m.fill(0);', 'this.send();', 1],
  ['if (fx.order) { this.fxRun(fx.sky, bl, br, n); this.fxRun(fx.tape, bl, br, n); } else { this.fxRun(fx.tape, bl, br, n); this.fxRun(fx.sky, bl, br, n); }', 'if (fx.order) { this.fxSky(bl, br, n); this.fxTape(bl, br, n); } else { this.fxTape(bl, br, n); this.fxSky(bl, br, n); }', 1],
  ['s[Math.round(i)] || 0', 'atOr0(s, Math.round(i))', 1],
];
for (const [a, b, n] of PATCH) {
  if (a === b || n === 0) continue; const c = src.split(a).length - 1;
  if (c !== n) throw Error('PATCH: expected ' + n + ', found ' + c + ': ' + a); src = src.split(a).join(b);
}
const KEYS = /var P = (\[\[6\.35[^;]*?\]\]), bc/.exec(src); src = src.replace(KEYS[1], 'TAB_KEYS');

// ---------------------------------------------------------------- types, from the header
const S = {}, SUP = {}, SIG = {};
function declType(t) { t = t.replace(/\bconst\b/g, '').replace(/\s+/g, ' ').trim(); return t.replace('std::vector<float>', 'vec').replace('uint8_t', 'int').replace(/^float ?\*$/, 'float[]').replace(/ \*/, '*'); }
(function () {
  const h = header.replace(/\/\*[\s\S]*?\*\//g, '').replace(/\/\/.*$/gm, ''), re = /\b(?:struct|class) (\w+)(?: : (\w+))?\s*\{/g; let m;
  while ((m = re.exec(h))) {
    let i = re.lastIndex, d = 1; const st = i; while (d) { if (h[i] === '{') d++; else if (h[i] === '}') d--; i++; }
    const cls = m[1], F = S[cls] = {}; SUP[cls] = m[2]; SIG[cls] = {};
    let body = h.slice(st, i - 1).replace(/\b(public|private):/g, '');
    body = body.replace(/\{[^{}]*\}/g, '').split(';');
    for (let s of body) {
      s = s.replace(/^\s*(static|explicit)\b/, '').replace(/constexpr/, '').trim(); if (!s) continue;
      let q = /^((?:const )?[\w:]+(?:<[^>]*>)?[*]?) (\w+) ?\((.*)\)( const)?$/s.exec(s);
      if (q) { SIG[cls][q[2]] = { ret: declType(q[1].replace(/\*$/, ' *').replace(' *', '*')), par: q[3].trim() ? q[3].split(',').map(p => { p = p.replace(/=.*/, '').trim(); const k = p.lastIndexOf(' '); return { t: declType(p.slice(0, k)).replace(/^float\*$/, 'float[]'), n: p.slice(k + 1) }; }) : [], text: s }; continue; }
      q = /^((?:const )?[\w:]+(?:<[^>]*>)?[*]?) (.*)$/s.exec(s); if (!q || /\(/.test(q[2])) continue;
      const T = declType(q[1]);
      for (let v of q[2].split(',')) { v = v.replace(/=.*/s, '').trim(); const a = /^(\w+)((?:\[[^\]]*\])*)$/.exec(v); if (!a) continue; F[a[1]] = T === 'float*' ? 'float[]' : T + (a[2] ? '[]'.repeat((a[2].match(/\[/g)).length) : ''); }
    }
  }
})();
function field(c, n) { for (; c; c = SUP[c]) if (S[c] && S[c][n]) return S[c][n]; return null; }
Object.assign(SIG.Tape = {}, { speed: { ret: 'double', par: [] } }); S.Tape = { pk: 'double' }; S.Sky = { peak: 'double' }; SIG.Sky = { clear: { ret: 'void', par: [] }, process: { ret: 'void', par: ['float[]', 'float[]', 'float[]', 'float[]', 'int'].map(t => ({ t })) } };
SIG.Fig.at = { ret: 'FStep*', par: [{ t: 'int' }, { t: 'int' }] };
const FREE = { later: { ret: 'EvTmp', par: [{ t: 'Ev*' }, { t: 'int' }] }, exact: { ret: 'EvTmp', par: [{ t: 'double' }, { t: 'double' }, { t: 'double' }] }, atOr0: { ret: 'double', par: [{ t: 'vec' }, { t: 'double' }] } };
const GLOB = { TAB_THROAT: 'double[]', TAB_BREATH: 'double[]', TAB_SEA: 'double[]', TAB_VARY: 'int[]', TAB_KEYS: 'double[][]', WA_BELL: 'double[][]', WA_SCALE: 'double[][]', WA_FH: 'double[][]', WA_FL: 'double[][]', WA_BODY: 'double[][]', WA_DT: 'double[]', WA_HIT: 'double[]', WA_CAL: 'double[][]', WA_FLOW: 'double[]', WA_BG: 'double[]', WA_HB: 'double[]', WA_FIGG: 'double[]', WA_CHORD: 'Chord[]' };
for (const k of ['WA_N', 'WA_L', 'WA_V', 'WA_G', 'WA_P', 'WA_HV', 'WA_IV', 'WA_IB']) GLOB[k] = 'int';
const NAME = { near: 'nearest', or: 'or_' }, nm = n => NAME[n] || n;
const PURE = new Set(['degree', 'pitchOf', 'snap', 'nearest', 'saw', 'env01', 'low', 'nn', 'pick', 'rung', 'over', 'curve', 'calOf', 'wrap', 'rd', 'waTonal', 'waArps', 'speed', 'at', 'score', 'atOr0', 'later', 'exact', 'figOf']);

// ---------------------------------------------------------------- expressions
const isNum = t => t === 'int' || t === 'double' || t === 'bool', isInt = t => t === 'int' || t === 'bool', elem = t => t === 'vec' ? 'float' : t === 'vecd' ? 'double' : t.endsWith('[]') ? t.slice(0, -2) : null;
const isObj = t => /^[A-Z]\w*\*?$/.test(t), base = t => t.replace('*', ''), rd = t => t === 'float' ? 'double' : t;
let env, cls, pre, tmp, bad;
function fail(n, m) { throw Error(m + ': ' + src.slice(n.start, Math.min(n.end, n.start + 160)) + '   (in ' + cls + ')'); }
function lref(e) { // an lvalue or an object: {c: code, t: type}
  if (e.type === 'ThisExpression') return { c: 'this', t: cls + '*' };
  if (e.type === 'Identifier') { if (env[e.name]) return { c: e.name === 'near' ? 'near_' : e.name, t: env[e.name] }; if (GLOB[e.name]) return { c: e.name, t: GLOB[e.name] }; fail(e, 'unknown name'); }
  if (e.type === 'MemberExpression' && !e.computed) {
    if (e.object.name === 'Math') return { c: e.property.name === 'LN2' ? 'LN2_' : 'PI_', t: 'double' };
    if (e.property.name === 'length') { const o = lref(e.object), q = lrefQuiet(e.object); if (q) return { c: q.c.replace(/->p$/, '->np'), t: 'int' }; if (o.t === 'vec*') return { c: '(int) ' + o.c + '->size()', t: 'int' }; if (o.t === 'vec' || /^std::vector/.test(o.t)) return { c: '(int) ' + o.c + '.size()', t: 'int' }; fail(e, 'length of ' + o.t); }
    const o = lref(e.object); if (!isObj(o.t)) fail(e, 'field of ' + o.t); const f = field(base(o.t), nm(e.property.name)); if (!f) fail(e, 'no field ' + e.property.name + ' in ' + o.t);
    return { c: o.c + (o.t.endsWith('*') ? '->' : '.') + nm(e.property.name), t: f };
  }
  if (e.type === 'MemberExpression') {
    const o = e.object;
    if (o.type !== 'ThisExpression') { // instruments: I[4] is a number for some and a list of partials for others
      const p = o.type === 'MemberExpression' && o.computed ? lrefQuiet(o.object) : null;
      if (p && p.t === 'MemberP') return { c: p.c + '[' + idx(o.property) + '][' + idx(e.property) + ']', t: 'double' };
    }
    const a = lref(o); if (a.t === 'Ins*') return { c: a.c + '->v[' + idx(e.property) + ']', t: 'double' };
    let t = a.t; if (t === 'vec*') return { c: '(*' + a.c + ')[' + idxS(e.property) + ']', t: 'float' };
    if (t === 'EvList*') return { c: a.c + '->e[' + idx(e.property) + ']', t: 'Ev' };
    const vv = /^std::vector<(\w+)>$/.exec(t); if (vv) return { c: a.c + '[' + idxS(e.property) + ']', t: vv[1] }; if (t === 'Track*' || t === 'Ev*') return { c: a.c + '[' + idx(e.property) + ']', t: base(t) }; if (!elem(t)) fail(e, 'index of ' + t); return { c: a.c + '[' + (t === 'vec' ? idxS(e.property) : idx(e.property)) + ']', t: elem(t) };
  }
  if (e.type === 'CallExpression') return gen(e);
  fail(e, 'not a reference');
}
function lrefQuiet(o) { if (o.type === 'MemberExpression' && o.computed && o.property.value === 4) { const a = lref(o.object); if (a.t === 'Ins*') return { c: a.c + '->p', t: 'MemberP' }; } return null; }
function idx(e) { const x = gen(e); return isInt(x.t) ? x.c : 'i32 (' + x.c + ')'; }
function idxS(e) { return '(size_t) (' + idx(e) + ')'; }
function truth(e) { const x = gen(e); return tr(x); }
function tr(x) { if (x.t === 'bool') return x; if (x.t === 'EvList*') return { c: '(' + x.c + '->n > 0)', t: 'bool', p: 20 }; if (isNum(x.t)) return { c: par(x, 9) + ' != 0', t: 'bool', p: 9 }; if (x.t.endsWith('*') || x.t.endsWith('[]')) return { c: par(x, 9) + ' != nullptr', t: 'bool', p: 9 }; throw Error('truth of ' + x.t); }
const PREC = { '*': 13, '/': 13, '%': 13, '+': 12, '-': 12, '>>': 11, '<<': 11, '<': 10, '>': 10, '<=': 10, '>=': 10, '==': 9, '!=': 9, '&': 8, '^': 7, '|': 6, '&&': 5, '||': 4 };
function par(x, p) { return (x.p === undefined ? 20 : x.p) < p ? '(' + x.c + ')' : x.c; }
function walk(n, f) { if (!n || typeof n.type !== 'string') return; if (f(n) === false) return; for (const k in n) { const v = n[k]; if (Array.isArray(v)) v.forEach(c => walk(c, f)); else if (v && typeof v.type === 'string') walk(v, f); } }
function callName(n) { return nm(n.callee.type === 'MemberExpression' ? n.callee.property.name : n.callee.name); }
function impure(e) { let r = false; walk(e, n => { if (n.type === 'AssignmentExpression' || n.type === 'UpdateExpression') r = true; if (n.type === 'CallExpression' && !(n.callee.object && n.callee.object.name === 'Math') && !PURE.has(callName(n))) r = true; }); return r; }
function writes(e) { const w = new Set(); walk(e, n => { const t = n.type === 'AssignmentExpression' ? n.left : n.type === 'UpdateExpression' ? n.argument : null; if (t && t.type === 'Identifier') w.add(t.name); }); return w; }
function steady(e, w) { // the value of e does not change when what follows runs
  let ok = true; walk(e, n => {
    if (n.type === 'Identifier' && w.has(n.name)) ok = false;
    if (n.type === 'CallExpression' && !(n.callee.object && n.callee.object.name === 'Math')) ok = false;
    if (n.type === 'AssignmentExpression' || n.type === 'UpdateExpression') ok = false;
    if (n.type === 'MemberExpression' && !(n.object.name === 'Math') && !(n.object.type === 'ThisExpression' && n.property.name === 'sr')) { if (n.object.name === 'Math') return; const c = pre.length; let t; try { t = lref(n).t; } catch (x) { t = 'double'; } pre.length = c; if (isNum(rd(t))) ok = false; return false; }
  }); return ok;
}
function operands(list, fs) { // several values, from left to right
  return list.map((e, i) => {
    const rest = list.slice(i + 1), g = (fs && fs[i]) || gen, x = g(e);
    if (rest.some(impure)) { const w = new Set(); rest.forEach(r => writes(r).forEach(v => w.add(v))); if (!steady(e, w)) { const n = 't' + (++tmp); if (!isNum(x.t)) fail(e, 'cannot hold ' + x.t); pre.push('const ' + x.t + ' ' + n + ' = ' + x.c + ';'); return { c: n, t: x.t }; } }
    return x;
  });
}
function cond(e, g) { const save = pre; pre = []; const x = (g || gen)(e); if (pre.length) { x.c = '[&] { ' + pre.join(' ') + ' return ' + x.c + '; }()'; x.p = 20; } pre = save; return x; } // evaluated only sometimes
function un(a, b) { return a === b ? a : isInt(a) && isInt(b) ? 'int' : isNum(a) && isNum(b) ? 'double' : a === 'nullptr' ? b : b === 'nullptr' ? a : null; }
function pass(x, t) { // an argument or a value of type t
  t = rd(t); if (x.t === 'EvTmp') return 'ref (' + x.c + ')'; if (t === 'double' || t === 'int' || t === 'bool') { if (t === 'int' && x.t === 'double') return 'i32 (' + x.c + ')'; if (t === 'bool' && x.t !== 'bool') return tr(x).c; if (!isNum(x.t)) throw Error('number expected, got ' + x.t + ' ' + x.c); return x.c; }
  if (t.endsWith('*') && x.t === t.slice(0, -1)) return '&' + par(x, 18); if (t === 'float[]' && x.t === 'vec') return x.c + '.data()'; return x.c;
}
function gen(e) {
  switch (e.type) {
    case 'Literal': if (typeof e.value === 'boolean') return { c: String(e.value), t: 'bool' }; if (e.value === null) return { c: 'nullptr', t: 'nullptr' }; { const isI = !/[.e]/i.test(e.raw) && Math.abs(e.value) < 1000000; return { c: isI ? e.raw : /[.e]/i.test(e.raw) ? e.raw : e.raw + '.0', t: isI ? 'int' : 'double' }; }
    case 'Identifier': case 'ThisExpression': { const r = lref(e); return r; }
    case 'MemberExpression': { const r = lref(e); if (r.t === 'float') return { c: '(double) ' + r.c, t: 'double', p: 16 }; return r; }
    case 'UnaryExpression': { if (e.operator === '!') { const x = truth(e.argument); return { c: '! ' + par(x, 16), t: 'bool', p: 16 }; } const x = gen(e.argument); return { c: e.operator + par(x, 17), t: isInt(x.t) ? 'int' : 'double', p: 16 }; }
    case 'UpdateExpression': { const r = lref(e.argument); if (r.t === 'float') { if (e.prefix) return { c: '(double) ' + e.operator + r.c, t: 'double', p: 16 }; return { c: r.c + e.operator, t: 'double', p: 17 }; } return e.prefix ? { c: e.operator + r.c, t: r.t, p: 16 } : { c: r.c + e.operator, t: r.t, p: 17 }; }
    case 'BinaryExpression': return bin(e);
    case 'LogicalExpression': {
      const L = gen(e.left); const R = cond(e.right); const b = L.t === 'bool' && R.t === 'bool';
      if (b || e.inCond) { const l = tr(L), r = tr(R), p = PREC[e.operator]; return { c: par(l, p === 4 ? 6 : p) + ' ' + e.operator + ' ' + par(r, p === 4 ? 6 : p), t: 'bool', p }; }
      if (e.operator === '||' && isNum(L.t) && isNum(R.t)) return { c: 'orElse (' + L.c + ', ' + R.c + ')', t: 'double' }; if (e.operator === '&&' && L.t === 'bool' && isNum(R.t)) return { c: '(' + L.c + ' ? ' + R.c + ' : 0)', t: R.t };
      fail(e, 'logical value ' + L.t + ' ' + R.t);
    }
    case 'ConditionalExpression': { const t = truthC(e.test), a = cond(e.consequent), b = cond(e.alternate); if (b.t === 'nullptr' && isObj(a.t) && !a.t.endsWith('*')) { a.c = '&' + a.c; a.t += '*'; } const u = un(rd(a.t), rd(b.t)); if (!u) fail(e, 'mixed types ' + a.t + ' / ' + b.t); return { c: par(t, 4) + ' ? ' + par(a, 3) + ' : ' + par(b, 2), t: u, p: 2 }; }
    case 'AssignmentExpression': return assign(e);
    case 'SequenceExpression': fail(e, 'sequence');
    case 'CallExpression': return call(e);
  }
  fail(e, 'expression ' + e.type);
}
function mark(e) { if (e.type === 'LogicalExpression') { e.inCond = true; mark(e.left); mark(e.right); } else if (e.type === 'UnaryExpression' && e.operator === '!') mark(e.argument); return e; }
function truthC(e) { return tr(gen(mark(e))); }
function bin(e) {
  const op = e.operator, o = op === '===' ? '==' : op === '!==' ? '!=' : op;
  if (e.left.type === 'MemberExpression' && !/[&|^]|>>/.test(op) && lrefIsPtr(e.left) && op === '+') { const a = lref(e.left), b = gen(e.right); return { c: a.c + ' + ' + par(b, 13), t: a.t === 'float[]' ? a.t : base(a.t).replace('[]', '') + '*', p: 12 }; }
  const [a, b] = operands([e.left, e.right]), p = PREC[o];
  if (!isNum(a.t) || !isNum(b.t)) { if (a.t === b.t && (o === '==' || o === '!=')) return { c: a.c + ' ' + o + ' ' + b.c, t: 'bool', p }; fail(e, 'operands ' + a.t + ' ' + b.t); }
  if (op === '|' && e.right.value === 0) return isInt(a.t) ? a : { c: 'i32 (' + a.c + ')', t: 'int' };
  if (/^(&|\||\^|>>|<<)$/.test(op)) { const f = x => isInt(x.t) ? par(x, 13) : 'i32 (' + x.c + ')'; return { c: f(a) + ' ' + op + ' ' + f(b), t: 'int', p }; }
  const both = isInt(a.t) && isInt(b.t);
  if (op === '%') return both ? { c: par(a, 13) + ' % ' + par(b, 14), t: 'int', p } : { c: 'std::fmod (' + a.c + ', ' + b.c + ')', t: 'double' };
  if (op === '/') return { c: (both ? '(double) ' + par(a, 16) : par(a, 13)) + ' / ' + par(b, 14), t: 'double', p };
  if (p >= 12) return { c: par(a, p) + ' ' + op + ' ' + par(b, p + 1), t: both ? 'int' : 'double', p };
  return { c: par(a, 11) + ' ' + o + ' ' + par(b, 11), t: 'bool', p };
}
function lrefIsPtr(e) { let t; const c = pre.length; try { t = lref(e).t; } catch (x) { return false; } pre.length = c; return t === 'float[]' || t === 'EvList' || t === 'Ev*' || t === 'FEv[]' || t === 'Ev[]' || (t.endsWith('*')); }
function put(l, v) { // store v in l
  if (l.t === 'float') return l.c + ' = ' + (v.c === '0' ? '0' : '(float) ' + par(v, 16)); if (isNum(l.t)) return l.c + ' = ' + pass(v, l.t); if (l.t === 'vec' || l.t === v.t) return l.c + ' = ' + v.c; return l.c + ' = ' + pass(v, l.t);
}
function assign(e) {
  const op = e.operator;
  if (op === '=') { const v = gen(e.right), l = lref(e.left); return { c: put(l, v), t: rd(l.t), p: 1 }; }
  if (impure(e.left)) fail(e, 'impure target'); const l = lref(e.left), v = gen(e.right), o = op.slice(0, -1);
  if (o === '%') fail(e, '%='); if (l.t === 'int' && /[&^|]/.test(o)) return { c: l.c + ' ' + op + ' ' + v.c, t: 'int', p: 1 };
  if (l.t === 'float') { const p = PREC[o]; return { c: l.c + ' = (float) ((double) ' + l.c + ' ' + o + ' ' + par(v, p + 1) + ')', t: 'double', p: 1 }; }
  if (l.t === 'int' && !isInt(v.t)) return { c: l.c + ' = i32 (' + l.c + ' ' + o + ' ' + par(v, PREC[o] + 1) + ')', t: 'int', p: 1 };
  return { c: l.c + ' ' + op + ' ' + v.c, t: l.t, p: 1 };
}
const M1 = { abs: 'std::abs', exp: 'std::exp', log: 'std::log', sin: 'std::sin', cos: 'std::cos', tan: 'std::tan', tanh: 'std::tanh', sqrt: 'std::sqrt', floor: 'std::floor', ceil: 'std::ceil', round: 'jsround' };
function call(e) {
  const c = e.callee;
  if (c.type === 'MemberExpression' && c.object.name === 'Math') {
    const f = c.property.name, A = operands(e.arguments);
    if (f === 'min' || f === 'max') { const t = A.every(x => isInt(x.t)) ? 'int' : 'double'; let r = A[0]; for (let i = 1; i < A.length; i++) r = { c: 'std::' + f + '<' + t + '> (' + r.c + ', ' + A[i].c + ')', t }; return r; }
    if (f === 'pow') return { c: 'std::pow (' + (isInt(A[0].t) ? '(double) ' + par(A[0], 16) : A[0].c) + ', ' + (isInt(A[1].t) ? '(double) ' + par(A[1], 16) : A[1].c) + ')', t: 'double' };
    if (!M1[f]) fail(e, 'Math.' + f); if (f === 'abs' && isInt(A[0].t)) return { c: 'std::abs (' + A[0].c + ')', t: 'int' }; return { c: M1[f] + ' (' + (isInt(A[0].t) ? '(double) ' + par(A[0], 16) : A[0].c) + ')', t: 'double' };
  }
  if (c.type === 'MemberExpression' && c.property.name === 'fill') { const o = lref(c.object); return { c: 'fill (' + (o.t === 'vec*' ? '*' : '') + o.c + ', ' + gen(e.arguments[0]).c + ')', t: 'void' }; }
  let sig, head;
  if (c.type === 'Identifier') { if (LOCALF[c.name]) { sig = LOCALF[c.name]; head = c.name; } else if (FREE[c.name]) { sig = FREE[c.name]; head = c.name; } else if (c.name === 'waTonal' || c.name === 'waArps') { sig = { ret: 'bool', par: [{ t: 'int' }] }; head = c.name; } else fail(e, 'unknown function'); }
  else { const o = lref(c.object), n = nm(c.property.name); sig = SIG[base(o.t)] && SIG[base(o.t)][n]; if (!sig) fail(e, 'no method ' + n + ' in ' + o.t); head = o.c === 'this' ? n : o.c + (o.t.endsWith('*') ? '->' : '.') + n; }
  const A = operands(e.arguments); if (A.length > sig.par.length) fail(e, 'too many arguments');
  return { c: head + ' (' + A.map((x, i) => pass(x, sig.par[i].t)).join(', ') + ')', t: sig.ret };
}

// ---------------------------------------------------------------- statements
let LOCALF = {}, ret;
function flush(ind, s) { const p = pre; pre = []; if (!p.length) return ind + s + '\n'; return ind + '{\n' + p.map(x => ind + '    ' + x + '\n').join('') + ind + '    ' + s + '\n' + ind + '}\n'; }
function exprStmt(e, ind) {
  if (e.type === 'SequenceExpression') return e.expressions.map(x => exprStmt(x, ind)).join('');
  if (e.type === 'AssignmentExpression' && e.right.type === 'NewExpression') { const l = lref(e.left); if (l.t === 'vecd') return ''; return flush(ind, l.c + '.assign ((size_t) (' + pass(gen(e.right.arguments[0]), 'int') + '), 0);'); }
  return flush(ind, gen(e).c + ';');
}
function block(s, ind) { if (s.type === 'BlockStatement') return ind + '{\n' + s.body.map(x => stmt(x, ind + '    ')).join('') + ind + '}\n'; const r = stmt(s, ind + '    '); return r.trim().split('\n').length > 1 ? ind + '{\n' + r + ind + '}\n' : r; }
function decl(d, ind) { return d.declarations.map(v => { if (!v.init) return ''; if (v.init.type === 'ObjectExpression') return ''; if (v.init.type === 'NewExpression') return exprStmt({ type: 'AssignmentExpression', operator: '=', left: v.id, right: v.init, start: v.start, end: v.end }, ind); return exprStmt({ type: 'AssignmentExpression', operator: '=', left: v.id, right: v.init, start: v.start, end: v.end }, ind); }).join(''); }
function part(e) { if (!e) return ''; const l = e.type === 'VariableDeclaration' ? e.declarations.filter(v => v.init).map(v => ({ type: 'AssignmentExpression', operator: '=', left: v.id, right: v.init, start: v.start, end: v.end })) : e.type === 'SequenceExpression' ? e.expressions : [e]; const r = l.map(x => gen(x).c).join(', '); if (pre.length) fail(e, 'loop head needs statements'); return r; }
function stmt(s, ind) {
  switch (s.type) {
    case 'EmptyStatement': return '';
    case 'BlockStatement': return ind + '{\n' + s.body.map(x => stmt(x, ind + '    ')).join('') + ind + '}\n';
    case 'VariableDeclaration': return decl(s, ind);
    case 'ExpressionStatement': return exprStmt(s.expression, ind);
    case 'IfStatement': {
      const t = truthC(s.test), p = pre; pre = []; const i2 = p.length ? ind + '    ' : ind;
      let r = i2 + 'if (' + t.c + ')\n' + (dangling(s) ? i2 + '{\n' + stmt(s.consequent, i2 + '    ') + i2 + '}\n' : block(s.consequent, i2)); if (s.alternate) r += i2 + 'else\n' + (s.alternate.type === 'IfStatement' ? i2 + '{\n' + stmt(s.alternate, i2 + '    ') + i2 + '}\n' : block(s.alternate, i2));
      return p.length ? ind + '{\n' + p.map(x => i2 + x + '\n').join('') + r + ind + '}\n' : r;
    }
    case 'ForStatement': { if (s.init && s.init.type === 'VariableDeclaration' && 0) return ''; const a = part(s.init), b = s.test ? cond(mark(s.test), x => tr(gen(x))).c : '', c = part(s.update), body = s.body.type === 'EmptyStatement' ? ind + '    ;\n' : block(s.body, ind); return ind + 'for (' + a + '; ' + b + '; ' + c + ')\n' + body; }
    case 'WhileStatement': return ind + 'while (' + cond(mark(s.test), x => tr(gen(x))).c + ')\n' + block(s.body, ind);
    case 'ReturnStatement': return s.argument ? (s.argument.name === 'res' ? ind + 'return res;\n' : flush(ind, 'return ' + pass(ret === 'bool' ? truthC(s.argument) : gen(s.argument), ret) + ';')) : ind + 'return;\n';
    case 'BreakStatement': return ind + 'break;\n'; case 'ContinueStatement': return ind + 'continue;\n';
    case 'SwitchStatement': return ind + 'switch (' + gen(s.discriminant).c + ')\n' + ind + '{\n' + s.cases.map(c => ind + '    ' + (c.test ? 'case ' + c.test.raw : 'default') + ':\n' + c.consequent.map(x => stmt(x, ind + '        ')).join('')).join('') + ind + '}\n';
    case 'FunctionDeclaration': return localFn(s, ind);
  }
  fail(s, 'statement ' + s.type);
}
function dangling(s) { return s.alternate && s.consequent.type === 'IfStatement'; }
const FORCE = { tex: { i: 'int' }, harp: { i: 'int' }, waAnalyse: { C: 'vecd', res: 'Analysis', n: 'int', N: 'int', o: 'vec', s: 'vec', ac: 'vec', B: 'vec' }, block: { z: 'int' }, phrase: { j: 'int', bar: 'double' }, near: {} };
S.Analysis = { bpm: 'double', off: 'double', beats: 'double', dur: 'double', sure: 'bool', minor: 'bool', key: 'int' };
function locals(name, params, bodyNode) {
  const names = [], src_ = {}; const force = FORCE[name] || {};
  walk(bodyNode, n => { if (n.type === 'FunctionDeclaration') return false; if (n.type === 'VariableDeclarator') { if (!names.includes(n.id.name) && !params[n.id.name]) names.push(n.id.name); if (n.init) (src_[n.id.name] = src_[n.id.name] || []).push(n.init); } if (n.type === 'AssignmentExpression' && n.left.type === 'Identifier') (src_[n.left.name] = src_[n.left.name] || []).push(n.operator === '=' ? n.right : { type: 'BinaryExpression', operator: n.operator.slice(0, -1), left: n.left, right: n.right, start: n.start, end: n.end }); });
  env = Object.assign({}, env, params); names.forEach(n => { env[n] = force[n] || '?'; });
  for (let round = 0; round < 40; round++) {
    let ch = false;
    for (const n of names) { if (force[n]) continue; let t = null; for (const e of src_[n] || []) { let x; pre = []; try { x = rd(gen(e).t); } catch (q) { if (/\?/.test(q.message) || /unknown type/.test(q.message)) continue; bad = q; continue; } if (x === '?') continue; if (x === 'vec') x = 'vec*'; else if (/^[A-Z]\w*$/.test(x)) x += '*'; else if (x === 'bool') x = 'bool'; t = t === null ? x : t === x ? t : un(t, x); if (!t) throw Error('local ' + n + ' of ' + name + ' has two types'); }
      if (t && t !== env[n]) { env[n] = t; ch = true; } }
    if (!ch) break;
  }
  pre = []; names.forEach(n => { if (env[n] === '?') { if (src_[n]) throw Error('no type for local ' + n + ' in ' + name + ': ' + (bad && bad.message)); env[n] = 'double'; } });
  return names;
}
const CT = { 'float[]': n => 'float* ' + n + ' = nullptr', 'double[]': n => 'const double* ' + n + ' = nullptr', 'vec*': n => 'std::vector<float>* ' + n + ' = nullptr', vec: n => 'std::vector<float> ' + n, vecd: n => 'double ' + n + '[12] {}', 'int[]': n => 'int* ' + n + ' = nullptr', 'vec[]': n => 'std::vector<float>* ' + n + ' = nullptr', 'double[][]': n => 'const double (*' + n + ')[15] = nullptr', Analysis: n => 'Analysis ' + n };
function declare(names, ind, cname) {
  const g = {}; let o = ''; for (const n of names) { const t = env[n]; if (t === 'double' || t === 'int' || t === 'bool') (g[t] = g[t] || []).push(n + (t === 'bool' ? ' = false' : ' = 0')); else if (CT[t]) o += ind + (n === 'z' && t === 'double[]' ? 'double* z = nullptr' : n === 'm' && ret === 'double' && t === 'float[]' ? 'const float* m = nullptr' : CT[t](n)) + ';\n'; else if (/^[A-Z]\w*\*$/.test(t)) { const k = /^(Ins|Ev|EvList|Fig|FStep|FEv|Chord)\*$/.test(t); o += ind + (k ? 'const ' : '') + t + ' ' + n + ' = nullptr;\n'; } else if (/^[A-Z]\w*\[\]$/.test(t)) o += ind + t.slice(0, -2) + '* ' + n + ' = nullptr;\n'; else throw Error('declare ' + n + ' ' + t); }
  for (const t in g) o = ind + t + ' ' + g[t].join(', ') + ';\n' + o; return o;
}
function used(names, node) { const u = new Set(); walk(node, n => { if (n.type === 'Identifier') u.add(n.name); }); return names.filter(n => u.has(n)); }
function localFn(f, ind) { // at (t) and score (b, K) of waAnalyse
  const save = env, sr_ = ret, params = {}; f.params.forEach(p => params[p.name] = p.name === 'K' ? 'int' : 'double'); ret = 'double'; const names = locals(f.id.name, params, f.body);
  const r = ind + 'auto ' + f.id.name + ' = [&] (' + f.params.map(p => params[p.name] + ' ' + p.name).join(', ') + ') -> double\n' + ind + '{\n' + declare(names, ind + '    ') + f.body.body.map(x => stmt(x, ind + '    ')).join('') + ind + '};\n'; env = save; ret = sr_; return r;
}

// ---------------------------------------------------------------- the file
const ast = acorn.parse(src, { ecmaVersion: 5 }); let out = '';
function method(c, name, fn) {
  cls = c; const n = nm(name), sig = SIG[c][n]; if (!sig) throw Error('no declaration for ' + c + '::' + n); tmp = 0; pre = []; env = {}; bad = null; ret = sig.ret;
  const params = {}; fn.params.forEach((p, i) => { params[p.name] = sig.par[i].t; });
  const names = locals(n, params, fn.body), head = sig.text.replace(/ = [^,)]*/g, '').replace(new RegExp('\\b' + n + ' ?\\('), c + '::' + n + ' (');
  const P = head.slice(head.indexOf('(')), pp = P.slice(1, -1).trim() ? P.slice(1, -1).split(',') : []; const q = pp.map((s, i) => { const k = s.trim().lastIndexOf(' '); return s.trim().slice(0, k) + ' ' + fn.params[i].name; }).join(', ');
  const body = fn.body.body.map(x => stmt(x, '    ')).join('');
  const un_ = fn.params.map(p => p.name).filter(p => !new RegExp('\\b' + p + '\\b').test(body)); out += '\n' + head.slice(0, head.indexOf('(')) + '(' + q + ')\n{\n' + un_.map(p => '    (void) ' + p + ';\n').join('') + declare(names.filter(v => new RegExp('\\b' + v + '\\b').test(body)), '    ') + body + '}\n';
}
for (const s of ast.body) {
  const e = s.type === 'ExpressionStatement' && s.expression; if (!e || e.type !== 'AssignmentExpression' || e.left.type !== 'MemberExpression') continue;
  const c = e.left.object.object.name, name = e.left.property.name; if (HAND[c].includes(name)) continue; method(c, name, e.right);
}
{ // waAnalyse
  const f = ast.body.find(s => s.type === 'FunctionDeclaration' && s.id.name === 'waAnalyse'); cls = 'waAnalyse'; tmp = 0; pre = []; env = {}; ret = 'Analysis';
  LOCALF = { at: { ret: 'double', par: [{ t: 'double' }] }, score: { ret: 'double', par: [{ t: 'double' }, { t: 'int' }] } };
  const names = locals('waAnalyse', { l: 'vec', r: 'vec', sr: 'double', near: 'double' }, f.body); out += '\nAnalysis waAnalyse (const std::vector<float>& l, const std::vector<float>& r, double sr, double near_)\n{\n' + declare(names.filter(n => n !== 'P'), '    ') + '    res.bpm = near_; res.dur = l.size() / sr;\n' + f.body.body.map(x => stmt(x, '    ')).join('').replace(/\bP\[/g, 'TAB_KEYS[').replace(/^\s*P = TAB_KEYS;\n/m, '') + '}\n'; LOCALF = {};
}

// ---------------------------------------------------------------- tables, from the running page code
const D = new Function(src.replace(/TAB_KEYS/g, KEYS[1]).replace(/K6 = L\.k \+ 6, /, '') + '\nreturn {WA_INS:WA_INS,WA_INLIST:WA_INLIST,WA_INLEV:WA_INLEV,waArpTrack:waArpTrack,WA_FIGS:WA_FIGS,WA_FIGG:WA_FIGG,WA_BELL:WA_BELL,WA_SCALE:WA_SCALE,WA_CHORD:WA_CHORD,WA_FH:WA_FH,WA_FL:WA_FL,WA_BODY:WA_BODY,WA_DT:WA_DT,WA_HIT:WA_HIT,WA_CAL:WA_CAL,WA_FLOW:WA_FLOW,WA_BG:WA_BG,WA_HB:WA_HB,WA_SK:WA_SK,WAInput:WAInput,WA_CHD:WA_CHD};')();
const num = v => v === null ? '0' : String(v), wrap = (l, w) => { let o = '', c = 4; for (const x of l) { if (c + x.length > (w || 150)) { o += '\n    '; c = 4; } o += x + ', '; c += x.length + 2; } return o.trimEnd().replace(/,$/, ''); };
const t1 = (n, a, t) => (t === undefined ? 'static ' : '') + 'const ' + (t || 'double') + ' ' + n + '[] = { ' + wrap(a.map(num)) + ' };\n', t2 = (n, a, st) => { const m = Math.max(...a.map(r => r.length)); return (st === false ? '' : 'static ') + 'const double ' + n + '[' + a.length + '][' + m + '] =\n{\n' + a.map(r => '    { ' + r.map(num).join(', ') + ' }').join(',\n') + '\n};\n'; };
let T = t1('TAB_THROAT', [4, 6, 8, 9, 12, 16]) + t1('TAB_BREATH', [16, 12, 8, 6, 4, 3, 2]) + t1('TAB_SEA', [16, 16, 8, 8, 4]) + 'static const int TAB_VARY[] = { 1, -1, 2, -2 };\n' + t2('TAB_KEYS', JSON.parse(KEYS[1]));
for (const k of ['WA_DT', 'WA_HIT', 'WA_FLOW', 'WA_BG', 'WA_HB', 'WA_FIGG']) T += t1(k, D[k]); for (const k of ['WA_BELL', 'WA_SCALE', 'WA_FH', 'WA_FL', 'WA_BODY', 'WA_CAL']) T += t2(k, D[k]);
T += 'static const Chord WA_CHORD[] = { ' + D.WA_CHORD.map(c => '{ ' + c.length + ', { ' + c.join(', ') + ' } }').join(', ') + ' };\n';
// instruments, loops and figures, packed for WAEngine.cpp
const insN = Object.keys(D.WA_INS), insF = []; insN.forEach(k => { const I = D.WA_INS[k], part = Array.isArray(I[4]) ? I[4] : []; const v = []; for (let i = 0; i < 11; i++) v.push(Array.isArray(I[i]) ? 0 : I[i] || 0); insF.push(...v, part.length); part.forEach(p => insF.push(...p)); });
const loop = []; const ns = { cur: null };
D.WA_INLIST.forEach((S_, id) => { // through the page's own select()
  const w = new D.WAInput(48000, {}); w.select(id); loop.push(w.room, w.lev, w.at, w.ag, w.tr.length);
  w.tr.forEach((t, i) => { loop.push(insN.indexOf(S_[1][i][0]), t.lev, t.pan, t.oct, t.sp, t.ev.length); t.ev.forEach(E => { loop.push(E ? E.length : 0); if (E) E.forEach(x => { if (x.length !== 4) throw Error('note'); loop.push(...x); }); }); });
});
const fig = []; let big = 0; D.WA_FIGS.forEach(F => { fig.push(F[1], F[2], F[3].length); F[3].forEach(b => { if (b.length !== F[2]) throw Error('figure ' + F[0]); b.forEach(st => { big = Math.max(big, st.length); fig.push(st.length); st.forEach(e => fig.push(...e)); }); }); }); if (big > 8) throw Error('more than 8 notes in a step');
const round = v => +v.toPrecision(15);
fs.writeFileSync(path.join(ROOT, 'plugin/Source/WATables.cpp'), '// Made by tools/port_dsp.js from web/src/dsp.js. Do not edit.\n#include "WATables.h"\nnamespace wa\n{\n' + t2('WA_SK', D.WA_SK, false) + 'const int INS_N = ' + insN.length + ';\n' + t1('INS_DATA', insF, 'double') + '// each loop: room, level, arpeggio track, its gain, tracks; track: instrument, level, pan, octave, steps per beat, steps; step: notes; note: 4 values\n' + t1('LOOP_DATA', loop.map(round), 'double') + '// each figure: flow, steps, bars; step: notes; note: 5 values\n' + t1('FIG_DATA', fig, 'signed char') + 'const char* const FIG_NAMES[] = { ' + D.WA_FIGS.map(F => JSON.stringify(F[0])).join(', ') + ' };\n} // namespace wa\n');
const pal = Object.keys(D.WA_CHD); if (pal.some(k => !field('ChanP', k))) throw Error('ChanP');
fs.writeFileSync(path.join(ROOT, 'plugin/Source/WAEngineGen.cpp'), '// Made by tools/port_dsp.js from web/src/dsp.js. Do not edit: change dsp.js and run the script again.\n#include "WAEngine.h"\n#include "WAMath.h"\n\nnamespace wa\n{\n' + T + 'static Ev later (const Ev* e, int j) { Ev x = *e; x.v[3] -= j; return x; }\nstatic Ev exact (double v, double steps, double n) { Ev x; x.v[2] = v; x.v[3] = steps; x.v[4] = n; x.n = 5; return x; }\nstatic const Ev* ref (const Ev& e) { return &e; }\nstatic double atOr0 (const std::vector<float>& s, double i) { return i < (double) s.size() ? (double) s[(size_t) i] : 0; }\nstatic bool waTonal (int t) { return t < 4 || (t > 5 && t < 9) || (t > 14 && t < 22); }\nstatic bool waArps (int t) { return t < 2 || t == 6 || t == 7 || (t > 14 && t < 22); }\n' + out + '} // namespace wa\n');
console.log('WAEngineGen.cpp: ' + out.split('\n').length + ' lines, ' + insN.length + ' instruments, ' + D.WA_INLIST.length + ' loops, ' + D.WA_FIGS.length + ' figures');
