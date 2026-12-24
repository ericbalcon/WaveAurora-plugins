// Native engine (plugin/Source/WA*.cpp) vs the page's engine (web/src/*.js) on the same input and settings: every
// voice (chords and keys), arpeggio, figure, built-in loop, the channel strip, a file of one's own, the delay and reverb of the layers,
// every mode of WaveTape and machine of WaveSky, and every factory preset as the page compiles it.
// Usage: node tests/parity.js <engine_test binary> [part of a scenario name]
'use strict';
const fs = require('fs'), path = require('path'), os = require('os'), cp = require('child_process');
const { Worker, isMainThread, workerData, parentPort } = require('worker_threads');
const root = path.join(__dirname, '..'), page = require('./page_state.js').load(root), { WAEngine, WA_FIGS, WA_INLIST, udFig } = page;
const bin = (isMainThread ? process.argv[2] : workerData.bin) || 'build-tests/engine_test';
const SR = 44100, N = SR * 3, BPM = 123;

let seed = 1; function rnd() { seed = (seed * 16807) % 2147483647; return seed / 2147483647; }
const table = fn => { const t = new Float32Array(513); for (let i = 0; i <= 512; i++) t[i] = Math.max(0, Math.min(1, fn(i / 512))); return t; };
const curves = [x => 1 - ((x * 8) % 1), x => 0.5 + 0.5 * Math.sin(2 * Math.PI * x), x => 1 - x, x => Math.floor(x * 8) / 7];
// input: drums-like noise bursts and a chord, with silences
const input = new Float32Array(N * 2);
for (let i = 0; i < N; i++) {
  const t = i / SR, beat = (t * BPM / 60) % 1, env = Math.exp(-beat * 18), on = (t * BPM / 60) % 4 < 2.5 ? 1 : 0;
  const ch = on * 0.12 * (Math.sin(2 * Math.PI * 110 * t) + Math.sin(2 * Math.PI * 138.6 * t)), nz = (rnd() * 2 - 1) * env * 0.5;
  input[i * 2] = ch + nz; input[i * 2 + 1] = ch * 0.8 + nz * 0.9;
}
const fx = () => ({ to: 0, order: 0,
  T: { on: false, sync: true, link: true, mode: 5, divA: 6, divB: 8, type: 0, inGain: 0, rateA: 250, rateB: 250, off: 0, fb: 45, echo: 70, reverb: 45, mix: 35, width: 100, bass: 0, treble: 0, mid: 0, hpf: 20, lpf: 20000, flutter: 25, noise: 10 },
  K: { on: false, freeze: false, machine: 1, decay: 0.45, size: 0.5, a: 0.4, b: 0.3, tone: 0.6, predelay: 0.2, duck: 0, mix: 0.4, lowend: 0.5, width: 0.5, diffusion: 0.7, moddepth: 0.45, modrate: 0.45, gx: 0.5, gy: 0.7, out: 2 / 3 } });
const { initState } = page;
const lay = o => { const l = Object.assign({}, initState().L[1], { on: false, solo: false, ud: null, pq: false, lev: 0.8, p1: 0.5, p2: 0.5, cut: 0.8, tamt: 0.3, tuned: 0.2, ring: 0.5, pamt: 0, rel: 0.3, atk: 0.05, sm: 3, depth: 1, rate: 4, g1: 0.3, g2: 0.3, fig: null }, o); 'AGTP'.split('').forEach((k, i) => { if (!(l[k] instanceof Float32Array)) l[k] = table(curves[i]); l[k + '2'] = table(curves[(i + 1) % 4]); }); delete l.solo; delete l.ud; return l; };
const IC = { on: 1, dr: 0, cp: 0, hp: 20, lp: 20000, rs: 0, ch: 0, cr: 0.6, lo: 0, md: 0, mf: 1000, hi: 0, et: 0.75, ef: 0.35, eo: 0.6, es: 0.7, em: 0, rt: 1, rd: 3, rm: 0, pn: 0, wd: 1, tr: 0, sp: 1, ar: 0, af: 5, fu: 0, fb: 0, fo: 0, fn: 0 };
const st = (ls, g, f, ic) => ({ t: 'state', bpm: BPM, fresh: false, ic: Object.assign({}, IC, ic), g: Object.assign({ inG: 1, dry: 0.5, noise: 1.5, outG: 1, thr: 0.06, react: 0.12, xlo: 200, xhi: 2500, heat: 0.15, breathe: 0.3, bcyc: 8, morph: 0, key: 9, scale: 1, chord: 1, lead: 1, input: -1, root: 57, cutoff: 20000, reso: 0, fall: 1 }, g),
  L: [0, 1, 2, 3].map(i => lay(ls[i] || {})), fx: f || fx() });
const chords = table(x => 0.5 + [0, -4, 3, -2][Math.min(3, Math.floor(x * 4))] / 48), scen = [], add = (name, states, ev, o) => scen.push(Object.assign({ name, states: Array.isArray(states) ? states : [[0, states]], ev: ev || [], play: 1, chunk: 128, file: 0 }, o));
const TEX = 'angels monks throat kulning breath whisper violins cellos harp drum wind rain ice fire input fiddle flute horns pipes bells dulcimer glass sea'.split(' '), notes = [45, 52, 57, 60, 64, 69, 71, 74];
const chordKeys = notes.map((n, i) => [3000 + i * 6000, 1, n, 0.4 + i * 0.07]).concat(notes.map((n, i) => [70000 + i * 3000, 2, n, 0]));
TEX.forEach((n, t) => {
  add('voice ' + n, st([{ on: true, tex: t, P: chords, pamt: 24, pq: true }, { on: true, tex: t, p1: 0.95, p2: 0.05, tuned: 0.7, pitch: 7, rate: 1 }, { on: true, tex: t, p1: 0.1, p2: 0.95, lfp: 0.4, lff: 0.5, lfa: 0.3, lfs: t % 5, res: 0.4 }], { scale: t % 7, chord: t % 8 }));
  add('voice ' + n + ', keys', st([{ on: true, tex: t, keys: true, rel: 0.6, sus: 0.5, lfp: 0.2 }], { chord: 5 }), chordKeys, { play: 0 });
});
[0, 1, 6, 7, 15, 16, 17, 18, 19, 20, 21, 8].forEach((t, i) => add('arpeggio on ' + TEX[t], st([{ on: true, tex: t, av: 1, arp: i * 7, vry: 0.8, asw: 0.4, aoc: i % 3 - 1, P: chords, pamt: 24 }, { on: true, tex: t, av: 1, arp: 50 + i, ar: 6, keys: true, sus: 0.6 }], { lead: 1 }), [[20000, 1, 57, 0.8], [22000, 1, 60, 0.7], [80000, 2, 57, 0], [84000, 2, 60, 0]]));
for (let k = 0; k < WA_FIGS.length; k += 4) add('figures ' + (k + 1) + ' to ' + (k + 4), st([0, 1, 2, 3].map(i => ({ on: true, tex: [8, 20, 19, 8][i], av: 1, arp: k + i, ar: WA_FIGS[k + i][1], p1: 0.6 })), { chord: k / 4 % 8 }));
add('drawn figure', st([{ on: true, tex: 8, av: 1, fig: udFig({ g: 12, b: 2, n: [[0, 0, 4, 2, 0, 0], [3, 4, 2, 1, 0, 1], [3, 2, 2, 1, 0, 0], [6, 0, 6, 2, 1, 0], [12, 3, 3, 0, 0, 0], [18, 0, 6, 1, 3, 0]] }) }, { on: true, tex: 0, av: 1, arp: 3 }]));
add('bands, follow, fill, choke, chaos', st([{ on: true, tex: 11, band: 1, follow: 0.8 }, { on: true, tex: 0, band: 2, follow: -1, chaos: 0.7 }, { on: true, tex: 13, band: 3, chk: 1, pan: -0.6 }, { on: true, tex: 6, pan: 0.5, depth: 0.4 }]));
add('modes and sources', st([{ on: true, tex: 11, mode: 3, src: 1, rate: 0.5 }, { on: true, tex: 4, mode: 2, src: 3, rate: 1 }, { on: true, tex: 7, mode: 3, src: 0, rate: 1 }, { on: true, tex: 9, mode: 1, hz: 3.3 }]), [[20000, 0, 0, 0], [50000, 1, 57, 0.7], [60000, 2, 57, 0]]);
add('stop, play, tempo, panic', st([{ on: true, tex: 11 }, { on: true, tex: 0, keys: true }, { on: true, tex: 8 }], { input: 0 }), [[30000, 4, 0, 0], [40000, 1, 50, 1], [55000, 5, 0, 0], [70000, 4, 1, 1], [90000, 3, 0, 97]]);
add('morph and change of voice', [[0, st([{ on: true, tex: 6 }, { on: true, tex: 10 }], { morph: 0.3 })], [44032, st([{ on: true, tex: 17 }, { on: true, tex: 21 }], { morph: 0.8, key: 2 })], [88064, st([{ on: false, tex: 17 }, { on: true, tex: 2 }], { morph: 1, scale: 4 })]]);
add('general filter', [[0, st([{ on: true, tex: 11 }], { cutoff: 900, reso: 0.9 })], [44032, st([{ on: true, tex: 11 }], { cutoff: 4000, reso: 0.5, fall: 0 })], [88064, st([{ on: true, tex: 11 }], {})]]);
for (let m = 0; m < 9; m++) add('delay and reverb of a layer, machine ' + m, [[0, st([{ on: true, tex: 9, dym: 0.6, dyt: [0.75, 0.5, 1.5][m % 3], rym: 0.7, ryt: m, ryd: 2 + m, rys: 0.4, ryo: 0.7 }])], [88064, st([{ on: false, tex: 9, dym: 0, rym: 0.5, ryt: (m + 1) % 9 }])]]);
for (let k = 0; k < WA_INLIST.length; k++) add('loop ' + WA_INLIST[k][0], st([{ on: true, tex: 14, lev: 0.3 }], { input: k, dry: 1 }, null, k % 2 ? { tr: [0, 5, -7][k % 3], sp: [1, 0.5, 2][k % 3] } : { ar: 1 + k, af: k % 8 }));
add('channel strip', [[0, st([], { input: 5, dry: 1 }, null, { dr: 0.6, cp: 0.7, hp: 90, lp: 9000, rs: 0.5, ch: 0.6, lo: 6, md: -7, mf: 900, hi: 5, em: 0.4, rm: 0.4, pn: -0.4, wd: 1.6 })], [66048, st([], { input: 9, dry: 1 }, null, { em: 0.4, rm: 0.4, rt: 4, rd: 8, et: 0.5 })], [88064, st([], { input: 9, dry: 1 }, null, { on: 0 })]]);
[[1, 0], [1, 5], [0.5, -7], [2, 3], [0, 0], [0, 4]].forEach(a => add('own file, speed ' + a[0] + ', transpose ' + a[1], st([{ on: true, tex: 14, lev: 0.4 }], { dry: 1 }, null, { fu: 1, fb: 118.5, fo: 0.031, fn: 2, sp: a[0], tr: a[1] }), [[90000, 4, 0, 0], [100000, 4, 1, 1]], { file: 1 }));
for (let m = 1; m <= 12; m++) { const f = fx(); Object.assign(f.T, { on: true, mode: m, type: m % 3, link: m % 2 === 0, sync: m % 4 !== 0, off: m - 6, inGain: m - 4, bass: 3, mid: -3, hpf: m > 6 ? 200 : 20, lpf: m > 8 ? 5000 : 20000 }); f.to = m % 2; add('WaveTape mode ' + m, st([{ on: true, tex: 9 }], {}, f)); }
for (let m = 0; m < 9; m++) { const f = fx(); Object.assign(f.K, { on: true, machine: m, a: 0.7, b: 0.8, duck: m % 2 * 0.5, lowend: m / 9 }); add('WaveSky machine ' + m, st([{ on: true, tex: 0 }], {}, f)); }
{ const a = fx(), b = fx(), c = fx(); a.T.on = a.K.on = true; b.T.on = false; b.K.on = true; b.K.machine = 8; b.order = 1; c.T.on = c.K.on = true; c.K.freeze = true; const s3 = st([{ on: true, tex: 3 }], {}, c); s3.fresh = true;
  add('FX: order, machine change, freeze, fresh', [[0, st([{ on: true, tex: 3 }], {}, a)], [44032, st([{ on: true, tex: 3 }], {}, b)], [88064, s3]]); }
{ const f = fx(); f.T.on = f.K.on = true; add('blocks of 48 samples', st([{ on: true, tex: 9 }, { on: true, tex: 0 }], {}, f), [], { chunk: 48 }); }
page.factory().forEach(p => add('preset: ' + p.name, p.state, p.keys ? [[1000, 1, 45, 0.8], [1000, 1, 52, 0.8]] : []));

const num = x => x === true ? '1' : x === false ? '0' : Number.isInteger(x) ? String(x) : x.toPrecision(17);
// the order is that of read() in engine_test.cpp
const KEYS = { g: 'inG dry noise outG thr react xlo xhi heat breathe bcyc morph key scale chord lead input root cutoff reso fall', ic: 'on dr cp hp lp rs ch cr lo md mf hi et ef eo es em rt rd rm pn wd tr sp ar af fu fb fo fn',
  L: 'on pq keys tex band mode src chk lfs arp av ar ryt lev pan p1 p2 cut tamt width tuned ring pitch pamt rel atk dec sus res lfr lfp lff lfa follow depth chaos rate hz g1 g2 cha ryd rys ryo rym vry aac0 asw aoc dyt dyf dyo dys dym sm',
  T: 'on sync link mode divA divB type inGain rateA rateB off fb echo reverb mix width bass treble mid hpf lpf flutter noise', K: 'on freeze machine decay size a b tone predelay duck mix lowend width diffusion moddepth modrate gx gy out' };
function text(sc) {
  const L = [SR, BPM, N, sc.chunk, sc.play, sc.file, sc.states.length, sc.ev.length], put = (o, ks, w) => ks.split(' ').forEach(k => { const v = o[k] === undefined && (k === 'fb' || k === 'fo' || k === 'fn') ? 0 : o[k]; if (typeof v !== 'number' && typeof v !== 'boolean') throw Error(sc.name + ': ' + w + '.' + k + ' = ' + v); L.push(v); });
  sc.states.forEach(([at, s]) => {
    L.push(at, s.bpm, s.fresh, s.fx.to, s.fx.order); put(s.g, KEYS.g, 'g'); put(s.ic, KEYS.ic, 'ic');
    s.L.forEach(l => { put(l, KEYS.L, 'L'); ['A', 'G', 'T', 'P', 'A2', 'G2', 'T2', 'P2'].forEach(k => { for (const x of l[k]) L.push(x); });
      L.push(!!l.fig); if (l.fig) { L.push(l.fig[1], l.fig[2], l.fig[3].length); l.fig[3].forEach(b => b.forEach(q => { L.push(q.length); q.forEach(e => L.push(...e)); })); } });
    put(s.fx.T, KEYS.T, 'T'); put(s.fx.K, KEYS.K, 'K');
  });
  sc.ev.forEach(e => L.push(...e)); return L.map(num).join(' ');
}
function render(sc) {
  const e = new WAEngine(SR, null), oL = new Float32Array(N), oR = new Float32Array(N), iL = new Float32Array(N), iR = new Float32Array(N);
  for (let i = 0; i < N; i++) { iL[i] = input[i * 2]; iR[i] = input[i * 2 + 1]; }
  e.msg({ t: 'bpm', bpm: BPM }); e.msg({ t: 'transport', playing: !!sc.play, reset: true }); if (sc.file) { e.msg({ t: 'file', l: iL.slice(0, N / 2), r: iR.slice(0, N / 2) }); iL.fill(0); iR.fill(0); } let si = 0, ei = 0; const t0 = process.hrtime.bigint();
  for (let p = 0; p < N; p += sc.chunk) {
    while (si < sc.states.length && sc.states[si][0] <= p) e.msg(JSON.parse(JSON.stringify(sc.states[si++][1], (k, v) => v instanceof Float32Array ? Array.from(v) : v)));
    for (; ei < sc.ev.length && sc.ev[ei][0] <= p; ei++) { const [, k, a, b] = sc.ev[ei]; e.msg([{ t: 'trig' }, { t: 'on', n: a, v: b }, { t: 'off', n: a }, { t: 'bpm', bpm: b }, { t: 'transport', playing: !!a, reset: !!b }, { t: 'panic' }][k]); }
    const n = Math.min(sc.chunk, N - p); e.process(iL.subarray(p, p + n), iR.subarray(p, p + n), oL.subarray(p, p + n), oR.subarray(p, p + n), n);
  }
  return [oL, oR, Number(process.hrtime.bigint() - t0) / 1e9 / (N / SR)];
}
const only = (isMainThread ? process.argv[3] : workerData.only) || ''; if (only) for (let i = scen.length - 1; i >= 0; i--) if (!scen[i].name.includes(only)) scen.splice(i, 1);
if (!isMainThread) {
  const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'waparity-')), inp = path.join(tmp, 'in.f32'); fs.writeFileSync(inp, Buffer.from(input.buffer));
  scen.forEach((sc, k) => {
    if (k % workerData.of !== workerData.i) return;
    const sf = path.join(tmp, k + '.txt'), of = path.join(tmp, k + '.f32'); fs.writeFileSync(sf, text(sc)); const info = JSON.parse(cp.execFileSync(bin, [inp, sf, of]));
    const raw = fs.readFileSync(of), nat = new Float32Array(raw.buffer.slice(raw.byteOffset, raw.byteOffset + raw.length)), [oL, oR, cpu] = render(sc); let d = 0, sig = 0;
    for (let i = 0; i < N; i++) { d = Math.max(d, Math.abs(nat[i * 2] - oL[i]), Math.abs(nat[i * 2 + 1] - oR[i])); sig = Math.max(sig, Math.abs(oL[i])); if (nat[i * 2] !== nat[i * 2]) d = 1e9; }
    fs.unlinkSync(sf); fs.unlinkSync(of); parentPort.postMessage({ k, db: 20 * Math.log10(d + 1e-30), sig, al: info.allocations, cpu: info.cpu, js: cpu });
  });
  fs.rmSync(tmp, { recursive: true, force: true });
} else {
  const of = Math.max(1, Math.min(4, os.cpus().length)), res = []; let left = of, died = false;
  for (let i = 0; i < of; i++) new Worker(__filename, { workerData: { i, of, bin, only } }).on('message', m => { res[m.k] = m; }).on('error', e => { console.log(String(e)); died = true; }).on('exit', () => {
    if (--left) return; let worst = -999, fails = died ? 1 : 0;
    scen.forEach((sc, k) => { const m = res[k] || { db: 999, sig: 0 }, silent = sc.name === 'preset: Empty start', ok = m.db < -80 && m.al === 0 && (m.sig > 1e-3 || silent); worst = Math.max(worst, m.db); if (!ok) fails++; console.log((ok ? 'ok   ' : 'FAIL ') + sc.name.padEnd(42) + ' max diff ' + m.db.toFixed(1) + ' dB, peak ' + m.sig.toFixed(3) + ', load ' + (m.cpu * 100).toFixed(1) + ' % (page ' + (m.js * 100).toFixed(1) + ' %)' + (m.al ? ', ALLOCATIONS ' + m.al : '')); });
    console.log(fails ? 'parity FAILED (' + fails + ')' : 'parity OK (' + scen.length + ' scenarios, worst ' + worst.toFixed(1) + ' dB)'); process.exit(fails ? 1 : 0);
  });
}
