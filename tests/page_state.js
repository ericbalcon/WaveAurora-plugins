// The parts of the page that turn a factory preset into engine settings, run without a browser.
'use strict';
const fs = require('fs'), path = require('path');
exports.source = root => {
  const ui = fs.readFileSync(path.join(root, 'web/src/ui.html'), 'utf8'), pr = fs.readFileSync(path.join(root, 'web/src/presets.js'), 'utf8');
  const cut = (a, b) => { const i = ui.indexOf(a), j = ui.indexOf(b, i); if (i < 0 || j < 0) throw new Error('page_state: marker not found: ' + (i < 0 ? a : b)); return ui.slice(i, j); };
  return 'var SRC="none",FI={match:false},solo0=false;function $(){return {value:SRC};}function isFile(){return false;}\n' + 'function lin(d){return Math.pow(10,d/20);}\n' +
    cut('/* ---------- curves', '/* ---------- state') + cut('/* ---------- state', 'var S=initState()') + cut('function lay(s,i,o)', '/*PRESETS*/') + pr + cut('function rack(', '/* ---------- user presets') +
    'var S,bpm=123,fresh=true;\n' + cut('var ICH=', '\n') + '\n' + cut('function chan(g)', '\n') + '\n' + cut('function keyShift()', '\n') + '\n' + cut('function inId()', '\n') + '\n' + cut('function udFig(u)', '\n') + '\n' + cut('function compiled()', 'function sendState()') +
    '\nfunction setSrcOf(s){SRC="none";WA_INLIST.forEach(function(x,i){if(x[0]===s.inp)SRC="in"+i;});}' +
    '\nfunction factory(){return FACTORY.map(function(f,i){S=factoryState(i);setSrcOf(S);fresh=true;return {name:f.name,S:JSON.parse(JSON.stringify(S)),state:compiled(),keys:S.L.some(function(l){return l.on&&l.keys;})};});}\n';
};
exports.load = root => { const rd = f => fs.readFileSync(path.join(root, 'web/src', f + '.js'), 'utf8'); return new Function(rd('wavetape') + '\n' + rd('wavesky') + '\n' + rd('dsp') + '\n' + exports.source(root) + '\nreturn {WAEngine:WAEngine,WA_INLIST:WA_INLIST,WA_FIGS:WA_FIGS,waAnalyse:waAnalyse,initState:initState,udFig:udFig,factory:factory};')(); };
