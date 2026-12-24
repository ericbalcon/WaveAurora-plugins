// Writes plugin/Resources/init_state.json: the start-up sound, what a new instance plays before its editor is ever opened.
// Run it after python3 tools/build.py (tests/ui_mock.js fails if the file is stale).
'use strict';
const path = require('path'), fs = require('fs'), root = path.join(__dirname, '..');
(async () => {
  const b = await require('./pw.js').launch(), p = await b.newPage(); await p.goto('file://' + path.join(root, 'web/WaveAurora.html')); await p.waitForFunction(() => window.__wa);
  const s = await p.evaluate(() => JSON.stringify({ state: __wa.S, sel: 0, tab: 'A', cur: __wa.cur, src: 'host', bpm: 72 }));
  fs.writeFileSync(path.join(root, 'plugin/Resources/init_state.json'), s + '\n'); console.log('init_state.json', s.length, 'bytes'); await b.close();
})();
