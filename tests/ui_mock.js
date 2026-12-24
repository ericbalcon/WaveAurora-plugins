// Interface checks with Playwright (run python3 tools/build.py first):
//  1. browser edition: loads without script errors, plays, every factory preset loads, English only;
//  2. plug-in mode (mocked window.__JUCE__): the page says hello and waits for 'restore', then sends its state with the
//     list of what changed; host automation ('pv') moves the knobs and is never sent back; tempo, keys, presets, files;
//  3. plugin/Resources/init_state.json is the page's start-up sound, and every knob has the range of its host parameter.
'use strict';
const path = require('path'), fs = require('fs'), root = path.join(__dirname, '..'), url = f => 'file://' + path.join(root, f);
let fails = 0; const ok = (c, n) => { console.log((c ? 'ok   ' : 'FAIL ') + n); if (!c) fails++; };
const init = fs.readFileSync(path.join(root, 'plugin/Resources/init_state.json'), 'utf8'), shots = process.argv[2];
(async () => {
  const b = await require('../tools/pw.js').launch({ args: ['--autoplay-policy=no-user-gesture-required'] });
  const size = { viewport: { width: 1600, height: 900 } };
  const browser = async () => {
    const p = await b.newPage(size), errs = []; p.on('pageerror', e => errs.push(e.message)); await p.goto(url('web/WaveAurora.html')); await p.waitForFunction(() => window.__wa);
    ok(await p.evaluate(() => JSON.stringify({ state: __wa.S, sel: 0, tab: 'A', cur: __wa.cur, src: 'host', bpm: 72 })) + '\n' === init, 'init_state.json is the start-up sound (else run node tools/make_resources.js)');
    await p.click('#play'); await p.waitForTimeout(1500); ok(await p.evaluate(() => __wa.kind !== '' && __wa.M.some(m => m.rms > 0)), 'browser edition plays');
    const names = await p.evaluate(() => __wa.FACTORY.map(f => { __wa.load({ kind: 'factory', name: f.name }); return f.name; })); ok(names.length >= 20, names.length + ' factory presets load');
    const text = await p.evaluate(() => document.body.innerText + ' ' + Array.from(document.querySelectorAll('[title]')).map(e => e.title).join(' ')) + names.join(' ');
    const fr = text.match(/[àâçéèêëîïôûùœ«»]|\b(Courbe|Préset|Fichier|Sortie|Entrée|Grave|Aigu|Médium|Seuil|Lissage)\b/); ok(!fr, 'interface in English' + (fr ? ' (found "' + fr[0] + '")' : ''));
    ok(!errs.length, 'no script error ' + JSON.stringify(errs)); await p.close();
  };
  const plugin = async () => {
    const p = await b.newPage(size), errs = []; p.on('pageerror', e => errs.push(e.message));
    await p.addInitScript(() => {
      const L = {}; window.__sent = []; window.__fire = (n, d) => (L[n] || []).forEach(f => f(d)); let names = [];
      window.__JUCE__ = { backend: { addEventListener: (n, f) => { (L[n] = L[n] || []).push(f); }, emitEvent: (n, o) => {
        o = JSON.parse(JSON.stringify(o || {})); window.__sent.push([n, o]);
        if (n === 'presetSave') { names.push(o.name); window.__store = o.data; } if (n === 'presetDelete') names = names.filter(x => x !== o.name);
        const r = { presetList: ['presetList', { names }], presetSave: ['presetSaved', { ok: true }], presetDelete: ['presetSaved', {}], presetLoad: ['presetData', { name: o.name, data: window.__store }] }[n]; if (r) setTimeout(() => window.__fire(r[0], r[1]), 10); } } };
    });
    const sent = (n, clear) => p.evaluate(([n, c]) => { const r = window.__sent.filter(x => x[0] === n).map(x => x[1]); if (c) window.__sent = []; return r; }, [n, clear]), fire = (n, d) => p.evaluate(([n, d]) => window.__fire(n, d), [n, d]), wait = t => p.waitForTimeout(t);
    await p.goto(url('plugin/Resources/waveaurora.html')); await p.waitForFunction(() => window.__wa); await wait(500);
    ok((await sent('hello')).length === 1 && !(await sent('uiState')).length, 'says hello, sends nothing before restore');
    const u = JSON.parse(init); u.state.g.heat = 0.77; u.state.name = 'My project'; u.state.L[2].pan = -0.4; u.cur = { kind: 'user', name: 'My project' }; u.sel = 2; u.tab = 'T'; u.src = 'in3';
    await fire('restore', { json: JSON.stringify(u), file: null, kind: 'synth', scale: 0.9 }); await wait(400);
    let s = await p.evaluate(() => ({ S: __wa.S, sel: __wa.sel, tab: __wa.tab, n: document.getElementById('pn').textContent, src: document.getElementById('src').value, menu: document.getElementById('src').textContent, shown: document.getElementById('srcb').textContent, z: document.getElementById('zoom').value === '90' }));
    ok(s.S.g.heat === 0.77 && s.S.L[2].pan === -0.4 && s.sel === 2 && s.tab === 'T' && s.n === 'My project' && s.src === 'in3' && s.shown.length > 2, 'a project is shown as it was'); ok(/Side chain/.test(s.menu) && s.z, 'plug-in menus');
    if (shots) await p.screenshot({ path: shots + '/plugin.png' });
    // knobs against host parameters
    const src = fs.readFileSync(path.join(root, 'plugin/Source/WAState.cpp'), 'utf8'), spec = {}; let pre = '';
    src.split('\n').forEach(l => { const q = l.match(/pathPre = "(\w+)\."/); if (q) pre = q[1] + '.'; else if (/pathPre = "L"/.test(l)) pre = 'L.'; const w = l.match(/addList \("(\w+)"/); if (w) spec[pre + w[1]] = [0, 0, 'L']; const m = l.match(/add \("(\w+)", "[^"]*", (-?[\d.]+), (-?[\d.]+), (\w)/); if (m) spec[pre + m[1]] = [+m[2], +m[3], m[4]]; });
    const knobs = await p.evaluate(() => { const o = {}, take = (pre, set) => { for (const k in set) if (set[k] && set[k].o) o[pre + k] = [set[k].o.min, set[k].o.max]; };
      const K = __wa.S.L[2], T = __wa.S.fx.T, was = [K.mode, K.tex, K.av, T.sync]; take('g.', __wa.knobs.g); K.mode = 1; for (const t of ['A', 'G', 'T', 'P', 'R', 'F']) { __wa.setTab(t); take('L.', __wa.knobs.L); } K.tex = 6; K.av = 1; __wa.setTab('R'); take('L.', __wa.knobs.L); __wa.showIn(true); take('g.', __wa.ik); __wa.showIn(false); __wa.setTab('T'); o['L.lev'] = [__wa.knobs.lev.o.min, __wa.knobs.lev.o.max];
for (const y of [true, false]) { T.sync = y; __wa.buildFx(); const F = __wa.knobs.F; for (const k in F) if (F[k] && F[k].o) o[y ? k.replace('T.rate', 'T.div') : k] = [F[k].o.min, F[k].o.max]; } K.mode = was[0]; K.tex = was[1]; K.av = was[2]; T.sync = was[3]; __wa.setTab('T'); __wa.buildFx(); return o; });
    const bad = Object.keys(knobs).filter(k => !spec[k] || spec[k][0] !== knobs[k][0] || spec[k][1] !== knobs[k][1]); ok(Object.keys(knobs).length >= 100 && !bad.length, Object.keys(knobs).length + ' knobs have the range of their host parameter' + (bad.length ? ': ' + bad.map(k => k + ' page ' + knobs[k] + ' host ' + spec[k]).join('; ') : ''));
    const flat = await p.evaluate(() => Object.keys(__wa.flatten(__wa.S))), norm = k => k.replace(/^L\d/, 'L'), miss = Object.keys(spec).filter(k => !flat.some(f => norm(f) === k)); ok(!miss.length, 'every host parameter exists in the page ' + miss);
    // automation
    await wait(200); await sent('uiState', true); await fire('pv', { v: [['g.heat', 0.1], ['L2.pan', 0.6], ['L0.lev', -12], ['L1.on', false], ['T.fb', 33], ['g.fall', 0], ['fx.to', 1]] }); await wait(300);
    s = await p.evaluate(() => ({ S: __wa.S, k: __wa.knobs.g.heat.v, q: __wa.knobs.L.pan.v })); ok(s.S.g.heat === 0.1 && s.S.L[2].pan === 0.6 && s.S.L[1].on === false && s.S.fx.T.fb === 33 && s.S.fx.to === 1, 'host automation applied'); if (s.k !== undefined) ok(Math.abs(s.k - 0.1) < 1e-6 && Math.abs(s.q - 0.6) < 1e-6, 'and the knobs follow');
    ok(!(await sent('uiState')).some(m => m.ch.length), 'automation is not sent back to the host');
    await p.evaluate(() => __wa.knobs.g.breathe.set(0.66)); await wait(300); const ch = (await sent('uiState', true)).pop(); ok(ch && ch.ch.join() === 'g.breathe' && JSON.parse(ch.json).state.g.breathe === 0.66, 'a knob turned on the page sends only itself ' + (ch && ch.ch.join()));
    const pick = async (kind, i) => { await p.click('#pname'); await wait(120); await p.click('#menu [data-k=' + kind + '][data-i="' + i + '"]'); await wait(300); }; await pick('factory', 5); const pr = (await sent('uiState', true)).pop(); ok(pr && pr.fresh && pr.ch.length > 4, 'a preset sends all that it changes' + (pr ? ' (' + pr.ch.length + ', fresh ' + pr.fresh + ')' : ': nothing sent'));
    // meters, tempo, keys, trigger
    const m = new Array(45).fill(0.3); for (let i = 0; i < 10; i++) { m[7] = i / 4; await fire('meter', { data: m.concat(m) }); await wait(30); } await wait(100); ok(await p.evaluate(() => __wa.M[0].rms > 0), 'meters move');
    await fire('transport', { bpm: 96, host: true, playing: true, preview: false, notes: 0 }); await wait(100); ok(await p.evaluate(() => { const e = document.getElementById('bpm'); return e.disabled && e.value === '96'; }), 'host tempo shown, field locked');
    await fire('transport', { bpm: 120, host: false, playing: false, preview: false, notes: 0 }); await wait(100); ok(await p.evaluate(() => !document.getElementById('bpm').disabled), 'no host tempo: field open');
    await p.keyboard.down('a'); await wait(60); await p.keyboard.up('a'); await p.keyboard.press('Enter'); await p.click('#play'); await wait(100);
    const notes = await sent('note'); ok(notes.length === 2 && notes[0].n === 48 && notes[0].v > 0 && notes[1].v === 0, 'computer keys play'); ok((await sent('trig')).length === 1 && (await sent('preview')).length === 1, 'TRIG and PLAY reach the plug-in');
    await p.selectOption('#zoom', '80'); ok((await sent('scale', true))[0].v === 0.8, 'window size'); 
    // presets and files
    await p.click('#psave'); await wait(100); await p.fill('#dn', 'Mine'); await p.click('#do'); await wait(200); ok((await sent('presetSave'))[0].name === 'Mine' && await p.evaluate(() => __wa.cur.kind === 'user' && __wa.cur.name === 'Mine'), 'preset saved by the plug-in');
    await pick('factory', 2); await pick('user', 0); ok((await sent('presetLoad')).length >= 1 && await p.evaluate(() => __wa.cur.name === 'Mine'), 'user preset loaded back');
    const imp = await p.evaluate(() => JSON.stringify(Object.assign({}, __wa.S, { name: 'Imported one' }))); await fire('presetImported', { name: 'x.waur', data: imp }); await wait(300); ok(await p.evaluate(() => __wa.cur.name === 'Imported one'), 'preset import'); await fire('presetImported', { name: 'y', data: '{}' }); await wait(50); ok(/not a WaveAurora preset/.test(await p.textContent('#toast')), 'bad import refused');
    await p.click('#load'); await p.click('#pexp'); await p.click('#pimp'); ok((await sent('audioOpen')).length === 1 && (await sent('presetExport')).length === 1 && (await sent('presetImport')).length === 1, 'files go through the plug-in');
    // the user's file: the plug-in says what it found, the page shows and edits it
    await sent('uiState', true); await fire('audioLoaded', { name: 'drums.wav', bpm: 97, off: 0.1, beats: 8, key: 2, minor: true, dur: 5.5, match: true, sure: true, pk: new Array(832).fill(0.4) }); await wait(300);
    ok(await p.evaluate(() => document.getElementById('src').value === 'file' && __wa.viewIn && document.getElementById('fbpm').value === '97'), 'own audio file selected and shown'); if (shots) await p.screenshot({ path: shots + '/plugin-file.png' });
    await p.click('#mkey'); await wait(200); const fu = JSON.parse((await sent('uiState')).pop().json); ok(fu.src === 'file' && fu.fi.bpm === 97 && fu.fi.match === false && !fu.fi.pk, 'its settings reach the plug-in');
    await fire('pv', { v: [['g.iTr', 5], ['g.iDr', 0.4], ['g.key', 4], ['L1.arp', 7], ['g.iEt', 1]] }); await wait(300); ok(await p.evaluate(() => __wa.S.g.iTr === 5 && Math.abs(__wa.ik.iDr.v - 0.4) < 1e-6 && document.getElementById('key').value === '4'), 'automation of the input channel and of the key');
    // the menu of input sounds
    await p.click('#srcb'); await wait(80); await p.click('#msolo'); await wait(200); ok(JSON.parse((await sent('uiState')).pop().json).solo === true, 'Solo reaches the plug-in'); await p.click('#mhost'); await wait(200); const uh = JSON.parse((await sent('uiState')).pop().json); ok(uh.src === 'host' && uh.solo === false, 'side chain chosen');
    ok(await p.evaluate(() => getComputedStyle(document.getElementById('play')).outlineStyle === 'none'), 'no focus ring');
    ok(await p.evaluate(() => __wa.kind === ''), 'no Web Audio in the plug-in'); ok(!errs.length, 'no script error in the plug-in ' + JSON.stringify(errs)); await p.close();
  };
  await Promise.all([browser(), plugin()]); await b.close(); console.log(fails ? 'interface FAILED (' + fails + ')' : 'interface OK'); process.exit(fails ? 1 : 0);
})();
