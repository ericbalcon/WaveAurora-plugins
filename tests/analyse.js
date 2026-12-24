// Tempo, first beat, length and key found in an audio file: the native waAnalyse against the page's, on loops of the synth itself.
// Usage: node tests/analyse.js <engine_test binary>
'use strict';
const fs = require('fs'), path = require('path'), os = require('os'), cp = require('child_process');
const page = require('./page_state.js').load(path.join(__dirname, '..')), { WAEngine, initState } = page, bin = process.argv[2] || 'build-tests/engine_test', SR = 22050;
let bad = 0, sure = 0; const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'wa-')), state = page.factory()[0].state;
for (const [id, bpm] of [[0, 72], [5, 96], [12, 120], [20, 133], [33, 101], [41, 140], [52, 88], [64, 110]]) {
  const st = JSON.parse(JSON.stringify(state, (k, v) => v instanceof Float32Array ? Array.from(v) : v)); st.L.forEach(l => { l.on = false; for (const k in l) if (Array.isArray(l[k]) && l[k].length === 513) l[k] = Float32Array.from(l[k]); });
  st.fx.T.on = st.fx.K.on = false; st.bpm = bpm; st.g.dry = 1; st.g.input = id;
  const n = Math.round(16 * 60 / bpm * SR), e = new WAEngine(SR, () => {}), z = new Float32Array(128), l = new Float32Array(n), r = new Float32Array(n), a = new Float32Array(128), b = new Float32Array(128);
  e.msg({ t: 'bpm', bpm }); e.msg(st); e.msg({ t: 'transport', playing: true, reset: true });
  for (let i = 0; i < n; i += 128) { e.process(z, z, a, b, 128); l.set(a.subarray(0, Math.min(128, n - i)), i); r.set(b.subarray(0, Math.min(128, n - i)), i); }
  const x = page.waAnalyse(l, r, SR, 120), f = path.join(dir, 'a.f32'), raw = new Float32Array(2 * n); for (let i = 0; i < n; i++) { raw[2 * i] = l[i]; raw[2 * i + 1] = r[i]; } fs.writeFileSync(f, Buffer.from(raw.buffer));
  const y = JSON.parse(cp.execFileSync(bin, ['--analyse', f, String(SR), '120'], { encoding: 'utf8' }));
  const same = ['bpm', 'off', 'beats', 'key', 'dur'].every(k => Math.abs(+x[k] - +y[k]) <= 1e-6 * (1 + Math.abs(x[k]))) && !!x.minor === !!y.minor && !!x.sure === !!y.sure; if (!same) bad++; if (Math.abs(x.bpm - bpm) < 0.5) sure++;
  console.log((same ? 'ok   ' : 'FAIL ') + 'input sound ' + id + ' at ' + bpm + ' BPM: page', x.bpm.toFixed(2), x.key, 'native', (+y.bpm).toFixed(2), y.key);
}
fs.rmSync(dir, { recursive: true }); console.log(bad ? 'analysis FAILED' : 'analysis OK (' + sure + ' of 8 tempos found exactly)'); process.exit(bad ? 1 : 0);
