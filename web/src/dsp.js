// WaveAurora built-in input sounds: a small groove box inside the engine. Every loop is played live, so it always sits on the
// tempo, the key and the chords of the synth. Plain ES5, like the engine, to be ported line by line.
// Instruments. kind 0 = struck: [0, Hz (0 = the note), sweep, sweep s, partials [ratio, level, decay s], noise level, noise s, noise Hz, noise k]
// kind 1 = plucked string: [1, brightness, ring s, body Hz, pick noise]
// kind 2 = held: [2, wave (0 sine, .5 triangle-like, 1 saw), detune cents, cutoff x note, filter env, attack s, release s, vibrato cents, breath, formant (0 none, 1 A, 2 O), sub]
// kind 3 = noise: [3, Hz, k, high-pass 0/1, attack s, decay s, end Hz ratio, bursts, crunch]
var WA_INS = {
  kick: [0, 47, 3.6, 0.028, [[1, 1, 0.34]], 0.35, 0.005, 2800, 1.2], boom: [0, 38, 2.4, 0.05, [[1, 1, 0.9], [1.59, 0.25, 0.3]], 0.5, 0.02, 420, 0.8], thud: [0, 62, 2.6, 0.02, [[1, 1, 0.16]], 0.5, 0.012, 900, 0.9],
  dist: [0, 50, 5, 0.022, [[1, 1, 0.3], [2, 0.5, 0.16], [3, 0.35, 0.1]], 0.6, 0.008, 3600, 1],
  tom: [0, 92, 1.7, 0.05, [[1, 1, 0.32], [1.59, 0.35, 0.15]], 0.3, 0.02, 800, 0.7], tomlo: [0, 66, 1.7, 0.06, [[1, 1, 0.42], [1.59, 0.35, 0.2]], 0.3, 0.02, 600, 0.7], tomhi: [0, 138, 1.6, 0.04, [[1, 1, 0.24], [1.59, 0.35, 0.12]], 0.3, 0.02, 1100, 0.7],
  frame: [0, 78, 1.4, 0.04, [[1, 1, 0.38], [1.59, 0.55, 0.22], [2.14, 0.35, 0.16], [2.65, 0.2, 0.1]], 0.75, 0.018, 1500, 0.6], rim: [0, 176, 1.1, 0.01, [[1, 0.6, 0.07], [2.3, 0.6, 0.05], [3.6, 0.35, 0.03]], 1.1, 0.02, 2600, 0.7],
  snare: [0, 182, 1.5, 0.018, [[1, 0.7, 0.11], [1.83, 0.4, 0.07]], 1.5, 0.1, 3400, 1.3], brush: [0, 200, 1.2, 0.02, [[1, 0.15, 0.06]], 0.9, 0.13, 4600, 1.6], fatsn: [0, 150, 1.6, 0.03, [[1, 0.9, 0.18], [1.83, 0.4, 0.1]], 1.9, 0.2, 2400, 1.4],
  wood: [0, 840, 1.1, 0.004, [[1, 0.8, 0.035], [2.72, 0.4, 0.018]], 0.5, 0.004, 3000, 0.7], wood2: [0, 610, 1.1, 0.004, [[1, 0.8, 0.045], [2.72, 0.4, 0.022]], 0.5, 0.004, 2200, 0.7], bone: [0, 1650, 1.05, 0.003, [[1, 0.7, 0.022], [1.48, 0.5, 0.018]], 0.7, 0.003, 5200, 0.6], stick: [0, 1150, 1.05, 0.003, [[1, 0.5, 0.012], [2.2, 0.4, 0.008]], 0.9, 0.006, 4200, 0.8],
  anvil: [0, 520, 1, 0.01, [[1, 0.5, 0.7], [2.76, 0.5, 0.5], [5.4, 0.35, 0.3], [8.93, 0.2, 0.16]], 0.5, 0.004, 6000, 0.8], chain: [0, 1900, 1, 0.01, [[1, 0.3, 0.12], [1.37, 0.35, 0.1], [2.09, 0.3, 0.07], [2.9, 0.2, 0.05]], 0.7, 0.03, 7400, 0.8], shield: [0, 205, 1, 0.01, [[1, 0.6, 0.5], [2.32, 0.5, 0.34], [3.85, 0.4, 0.2], [5.1, 0.25, 0.13]], 0.6, 0.01, 2400, 0.8],
  gong: [0, 74, 1, 0.01, [[1, 0.6, 3], [1.52, 0.5, 2.4], [2.46, 0.45, 1.7], [3.71, 0.35, 1.1]], 0.3, 0.3, 900, 1.2],
  bell: [0, 0, 1, 0.01, [[1, 0.8, 1.6], [2.76, 0.4, 0.8], [5.4, 0.22, 0.35], [0.5, 0.25, 2]], 0.1, 0.003, 6000, 0.7], mbox: [0, 0, 1, 0.01, [[1, 0.9, 0.9], [3.01, 0.25, 0.4], [6.2, 0.16, 0.14]], 0.18, 0.004, 5200, 0.7], glass: [0, 0, 1, 0.01, [[1, 0.9, 1.2], [2.32, 0.3, 0.7], [4.25, 0.2, 0.4]], 0, 0.01, 4000, 1],
  kalim: [0, 0, 1.02, 0.01, [[1, 1, 0.55], [2.01, 0.12, 0.3], [5.9, 0.2, 0.07]], 0.25, 0.006, 2600, 0.7], marim: [0, 0, 1, 0.01, [[1, 1, 0.32], [3.93, 0.28, 0.1], [9.2, 0.08, 0.03]], 0.2, 0.006, 1800, 0.7], felt: [0, 0, 1, 0.01, [[1, 1, 1.1], [2.002, 0.42, 0.7], [3.006, 0.2, 0.45], [4.013, 0.1, 0.3]], 0.35, 0.012, 700, 0.8], tubeb: [0, 0, 1, 0.01, [[1, 0.5, 2.2], [2, 0.6, 1.8], [2.98, 0.45, 1.3], [4.17, 0.25, 0.8]], 0.12, 0.004, 4200, 0.7],
  lute: [1, 0.55, 1.6, 210, 0.3], lyre: [1, 0.35, 2.4, 260, 0.15], dulc: [1, 0.95, 2.2, 480, 0.5], bpick: [1, 0.3, 1.8, 90, 0.4], zither: [1, 0.8, 3, 380, 0.3], muted: [1, 0.4, 0.22, 180, 0.5],
  bass: [2, 1, 4, 3, 3.2, 0.004, 0.09, 0, 0, 0, 0.7], sub: [2, 0, 0, 8, 0, 0.012, 0.12, 0, 0, 0, 0], reese: [2, 1, 16, 3.4, 1.2, 0.02, 0.15, 0, 0, 0, 0.5], acid: [2, 1, 0, 2.2, 7, 0.003, 0.05, 0, 0, 0, 0], drone: [2, 1, 9, 3, 0, 1.2, 1.5, 3, 0.04, 0, 0.4],
  flute: [2, 0.12, 0, 7, 0.4, 0.06, 0.14, 16, 0.2, 0, 0], whist: [2, 0.04, 0, 9, 0, 0.03, 0.09, 20, 0.07, 0, 0], horn: [2, 0.75, 5, 2.6, 2.4, 0.09, 0.2, 5, 0.03, 0, 0.2], fiddle: [2, 1, 5, 7, 0.6, 0.05, 0.12, 17, 0.07, 0, 0], nyckel: [2, 1, 7, 5, 0.8, 0.03, 0.25, 9, 0.09, 0, 0.25], pipes: [2, 1, 6, 11, 0, 0.02, 0.05, 0, 0.03, 0, 0],
  organ: [2, 0.35, 6, 5, 0, 0.05, 0.2, 4, 0.02, 0, 0.6], pad: [2, 1, 13, 3.6, 0.6, 0.5, 0.9, 6, 0.02, 0, 0.2], stab: [2, 1, 10, 3, 4, 0.004, 0.16, 0, 0, 0, 0.3], vox: [2, 1, 10, 9, 0, 0.05, 0.14, 14, 0.12, 1, 0], voxo: [2, 1, 9, 9, 0, 0.12, 0.3, 14, 0.1, 2, 0], hey: [2, 1, 24, 12, 0, 0.012, 0.1, 0, 0.35, 1, 0.3],
  hat: [3, 8200, 0.9, 1, 0.0005, 0.03, 1, 1, 0], ohat: [3, 7600, 0.9, 1, 0.0005, 0.17, 1, 1, 0], shak: [3, 6200, 0.8, 1, 0.012, 0.045, 1, 1, 0], seed: [3, 4300, 0.5, 0, 0.02, 0.09, 1.2, 1, 0.85], clap: [3, 1500, 0.8, 0, 0.0005, 0.11, 1, 4, 0], step: [3, 1900, 0.9, 0, 0.012, 0.13, 0.6, 2, 0.93], crack: [3, 3600, 0.4, 0, 0.0005, 0.05, 0.5, 1, 0.7],
  rise: [3, 400, 0.35, 0, 1.4, 0.35, 7, 1, 0], gust: [3, 700, 0.3, 0, 0.7, 0.9, 0.6, 1, 0], inhale: [3, 1700, 0.45, 0, 0.45, 0.16, 1.4, 1, 0], exhale: [3, 900, 0.5, 0, 0.12, 0.6, 0.6, 1, 0], sea: [3, 520, 0.9, 0, 1.6, 2.2, 0.7, 1, 0], ember: [3, 2600, 0.5, 0, 0.0005, 0.02, 0.8, 2, 0.5]
};
// Loops: [name, tracks, room]. Track: [instrument, pattern, level, pan, octave, steps per beat (4)]
// struck patterns: X hard, x normal, o soft, . rest. Tunes: 0 1 2... = notes of the chord going up, s1 = steps of the scale, + together, - hold, . rest
var WA_INPUTS = [
 ['DRUMS', [
  ['Frost walk', [['kick', 'X.....x.X.......', 1, 0], ['snare', '....X.......X..o', 0.6, 0], ['hat', 'x.o.x.o.x.o.x.oo', 0.35, 0.2]], 0.15],
  ['Half-time giant', [['boom', 'X.........x.....', 1.1, 0], ['fatsn', '........X.......', 0.8, 0], ['hat', 'x...o...x...o.o.', 0.3, -0.2], ['shield', '..............x.', 0.25, 0.4]], 0.3],
  ['Longboat beat', [['boom', 'X..x..X...x.....', 1, 0], ['frame', '....X..o....X.oo', 0.8, 0.1], ['stick', 'x.x.x.x.x.x.x.x.', 0.25, -0.4]], 0.25],
  ['Broken ice', [['kick', 'X..x......x.....X.....x..x......', 1, 0], ['snare', '....X..o.o..X.......X..o.o..X.o.', 0.6, 0], ['hat', 'xoxxoxxoxoxxoxxo', 0.28, 0.25], ['crack', '......x.......x.', 0.4, -0.4]], 0.12],
  ['Four fires', [['kick', 'X...X...X...X...', 1, 0], ['clap', '....X.......X...', 0.5, 0], ['ohat', '..x...x...x...x.', 0.3, 0.2], ['shak', 'xoxoxoxoxoxoxoxo', 0.2, -0.3]], 0.12],
  ['Iron techno', [['dist', 'X...X...X...X...', 1, 0], ['anvil', '......x.......x.', 0.3, 0.3], ['hat', '..x...x...x...x.', 0.4, 0], ['chain', 'o..o..o..o..o.o.', 0.3, -0.4]], 0.18],
  ['Slow brushes', [['kick', 'x.......x.o.....', 0.8, 0], ['brush', '..o.X.o...o.X.oo', 0.6, 0.1], ['hat', 'o...o...o...o...', 0.25, 0.3]], 0.22],
  ['Six-eight snow', [['kick', 'X..x..X...x.', 1, 0, 0, 3], ['snare', '...X.....X.o', 0.55, 0, 0, 3], ['hat', 'xoxxoxxoxxox', 0.3, 0.2, 0, 3]], 0.18],
  ['Trip in the dark', [['kick', 'X.......x.X.....', 1, 0], ['fatsn', '....X.......X...', 0.6, 0], ['hat', 'x.xoo.x.x.xoo.xo', 0.3, 0.15], ['wood', '.......x......x.', 0.25, -0.4]], 0.28],
  ['Two-step thaw', [['kick', 'X.........X.....X.....x...X.....', 1, 0], ['snare', '....X.......X...', 0.6, 0], ['shak', '..x.x.x...x.x.xx', 0.35, 0.25], ['bone', '...x......x..x..', 0.25, -0.35]], 0.14],
  ['Toms at midnight', [['tomlo', 'X.....x.X...x...', 0.9, -0.3], ['tom', '...x......x...x.', 0.8, 0], ['tomhi', '.....x.......x.x', 0.7, 0.35], ['kick', 'X.......X.......', 0.7, 0]], 0.28],
  ['Heartbeat', [['thud', 'X..o............', 1, 0], ['sub', '. . . . . . . . . . . . . . . .', 0, 0]], 0.2]
 ]],
 ['PERCUSSION', [
  ['War drums', [['boom', 'X...x...X.x.x...', 1, 0], ['tomlo', '..x...xx..x...xx', 0.8, -0.35], ['tom', 'x.xxx.xxx.xxx.xx', 0.4, 0.35]], 0.35],
  ['Bodhran jig', [['frame', 'X.xx.xX.xxox', 1, 0, 0, 3], ['rim', '..o..o..o.x.', 0.3, 0.3, 0, 3]], 0.18],
  ['Bodhran reel', [['frame', 'X.xoX.xox.xoX.xx', 1, 0], ['rim', '...o...o..x....o', 0.35, 0.35]], 0.18],
  ['Shaman', [['frame', 'X...X...X...X.x.', 1, 0], ['seed', 'x.x.x.x.x.x.x.x.', 0.5, 0.4], ['chain', '..............x.', 0.3, -0.4]], 0.3],
  ['Bones and sticks', [['bone', 'x..x..x.x..x.x..', 0.7, 0.35], ['stick', '..x..x...x..x..x', 0.6, -0.35], ['wood2', 'X.......X...o...', 0.6, 0]], 0.15],
  ['Shield wall', [['shield', 'X.......X..x....', 0.8, 0], ['boom', 'X.......X.......', 0.9, 0], ['hey', '. . . . 0! . . . . . . . 0! . . .', 0.6, 0]], 0.35],
  ['Blacksmith', [['anvil', 'X..o..x...X.o...', 0.6, 0.2], ['thud', 'X.......X.......', 0.7, 0], ['ember', '.o..o.....o..o..', 0.3, -0.3]], 0.28],
  ['Wooden clock', [['wood', 'X...x...X...x...', 0.6, -0.25], ['wood2', '..x...x...x...x.', 0.6, 0.25], ['stick', 'oooooooooooooooo', 0.2, 0]], 0.2],
  ['Snow boots', [['step', 'X.......x.......', 0.9, -0.15], ['step', '....x.......X...', 0.9, 0.15]], 0.08],
  ['Seeds and shells', [['seed', 'x.oxx.oxx.oxx.ox', 0.7, 0.2], ['shak', 'xoxoxoxoxoxoxoxo', 0.4, -0.35], ['chain', '....x.......x...', 0.3, 0.4]], 0.12],
  ['Temple gong', [['gong', 'X...............................................................', 1, 0], ['wood2', '........o...............o.......', 0.3, 0.3]], 0.45],
  ['Frozen taiko', [['boom', 'X..x..x.X..x..x.X..x..x.x.x.x.xx', 1, 0], ['rim', '..o..o...oo..o..', 0.4, 0.4], ['rim', 'o..o..oo...o..o.', 0.4, -0.4]], 0.32]
 ]],
 ['BASS', [
  ['Deep root', [['sub', '0 - - - - - - . 0 - - - - - . .', 1, 0, -2]], 0],
  ['Oar strokes', [['bass', '0! - . 0 . 0 - . 0! - . 0 . 1 - .', 0.9, 0, -2]], 0.05],
  ['Rolling hull', [['bass', '. 0 0 0 . 0 0 0 . 0 0 0 . 0 0 1', 0.9, 0, -2]], 0.04],
  ['Acid thaw', [['acid', '0! 0 3 . 0 1 . 0! 0 . 3! 0 . 1 0 3', 0.8, 0, -1]], 0.08],
  ['Dark current', [['reese', '0 - - - - - - - - - - - - - 1 -', 0.9, 0, -2]], 0.08],
  ['Picked low strings', [['bpick', '0! . . 0 . . 1 . 0 . . 0 1 . 0 .', 1, 0, -2]], 0.1],
  ['Octave stomp', [['bass', '0! . 0+ . 0 . 3 . 0! . 0 . 0 . 3 .', 0.8, 0, -2]], 0.05],
  ['Dub anchor', [['sub', '0! - - . . . 0 - . . 1 - 0 - . .', 1, 0, -2], ['muted', '. . . . 3 . . . . . . . 3 . . .', 0.3, 0.2, -1]], 0.12],
  ['Six-eight bass', [['bpick', '0! . . 0 . 1 0! . . 1 . 0', 1, 0, -2, 3]], 0.08],
  ['Pulse eights', [['bass', '0! . 0 . 0 . 0 . 0! . 0 . 0 . 0 .', 0.9, 0, -2]], 0.04]
 ]],
 ['PLUCKED', [
  ['Lyre arpeggio', [['lyre', '0 . 1 . 2 . 3 . 4 . 3 . 2 . 1 .', 0.9, -0.1, 0]], 0.25],
  ['Lute by the fire', [['lute', '0! . 2 1 . 3 2 . 0! . 2 1 3 . 2 1', 0.9, 0.1, -1]], 0.18],
  ['Hammered dulcimer', [['dulc', '0 2 3 2 4 2 3 2 5 2 3 2 4 3 2 1', 0.7, 0, 0]], 0.3],
  ['Zither shimmer', [['zither', '0+2+4 . . . . . 3 . 1+3+5 . . . 4 . 2 .', 0.7, 0.15, 0]], 0.35],
  ['Muted pulse', [['muted', '0! 0 2 0 0! 2 0 3 0! 0 2 0 3 2 0 2', 0.9, 0, -1]], 0.15],
  ['Kalimba snow', [['kalim', '0 . 3 . 2 4 . 3 0 . 5 . 4 . 2 3', 0.9, 0, 0]], 0.25],
  ['Six-eight lyre', [['lyre', '0! 2 3 4 3 2 1! 3 4 5 4 3', 0.9, 0, 0, 3]], 0.25],
  ['Marimba ripples', [['marim', '0 2 4 . 3 5 . 2 4 . 3 1 . 2 4 3', 0.9, 0.1, 0]], 0.2],
  ['Two lutes', [['lute', '0! . . 2 . . 3 . . 2 . . 1 . 2 .', 0.8, -0.5, -1], ['lute', '. . 3 . . 4 . . 2 . . 3 . . . 4', 0.6, 0.5, 0]], 0.2],
  ['Raindrop strings', [['zither', '4 . . . 2 . . 5 . . . 3 . . 1 . . . 6 . . . 4 . . 2 . . . 3 . .', 0.8, 0, 0], ['muted', '0 . . . . . . . 0 . . . . . . .', 0.5, 0, -1]], 0.35]
 ]],
 ['MELODIES', [
  ['Shepherd flute', [['flute', '3 - - s1 4 - - - 3 - 2 - 0 - - - 2 - - 3 4 - 5 - 3 - - - - - . .', 0.8, 0.1, 0]], 0.38],
  ['Low whistle air', [['whist', '2 - - - 3 - 2 - 4 - - - - - 3 - 2 - - - 0 - 1 - 2 - - - - - . .', 0.8, -0.1, 0]], 0.4],
  ['Fiddle reel', [['fiddle', '0! 2 3 2 4 2 3 2 0! 2 3 4 3 2 1 2', 0.6, 0.15, 0]], 0.2],
  ['Nyckelharpa', [['nyckel', '0+2 - - - 3 - 2 - 0+3 - - - 1 - - - 0+2 - - - 4 - 3 - 0+2 - - - - - . .', 0.6, 0, 0]], 0.28],
  ['War horn', [['horn', '0! - - - - - - - 1 - - - - - - - 0! - - - - - - - - - - - - - . .', 0.9, 0, -1]], 0.45],
  ['Pipes on the hill', [['pipes', '3 . 3 4 3 2 3 - 4 - 3 2 0 - 2 -', 0.45, 0.1, 0], ['pipes', '0+1 - - - - - - - - - - - - - - -', 0.25, -0.2, -1]], 0.3],
  ['Music box', [['mbox', '4 . 3 . 2 . 3 . 5 . 4 . 3 . 2 . 4 . 2 . 0 . 2 . 3 . . . . . . .', 0.8, 0, 1]], 0.28],
  ['Church bells', [['tubeb', '3 . . . . . . . 2 . . . . . . . 1 . . . . . . . 0 . . . . . . .', 0.7, 0, 0]], 0.45],
  ['Glass melody', [['glass', '2 - . 4 - . 3 - . . 5 - . . 4 .', 0.7, 0.1, 1]], 0.4],
  ['Fiddle in six', [['fiddle', '0! - 2 3 - 2 4! - 3 2 - 1', 0.6, 0, 0, 3]], 0.22]
 ]],
 ['CHORDS', [
  ['Felt piano', [['felt', '0+2+3 . . . . . 4 . . . 3 . . . 2 .', 0.8, 0, 0], ['felt', '0 . . . . . . . . . . . . . . .', 0.7, -0.1, -1]], 0.3],
  ['Falling piano', [['felt', '5 . 4 . 3 . 2 . 4 . 3 . 2 . 1 .', 0.7, 0.1, 0], ['felt', '0 . . . . . . . 1 . . . . . . .', 0.7, -0.15, -1]], 0.32],
  ['Village organ', [['organ', '0+2+3 - - - - - - - - - - - - - - -', 0.6, 0, 0], ['organ', '0 - - - - - - - - - - - - - - -', 0.5, 0, -1]], 0.3],
  ['Warm pad', [['pad', '0+1+2+4 - - - - - - - - - - - - - - -', 0.6, 0, 0]], 0.3],
  ['Off-beat stabs', [['stab', '. . 0+2+3 . . . 0+2+3 . . . 0+2+3 . . . 0+2+4 .', 0.6, 0, 0]], 0.25],
  ['Choir hits', [['vox', '0+2+3! - . . . . . . . . 0+2+4 - . . . .', 0.6, 0, 0]], 0.42],
  ['Humming crowd', [['voxo', '0+2+3 - - - - - - - - - - - - - . .', 0.6, 0, -1]], 0.4],
  ['Strummed lute', [['lute', '0+2+3+4! . . 0+2+3 . . 2+3+4 . 0+2+3+4! . . 0+2+3 . 2+3 . 4', 0.5, 0, 0]], 0.2],
  ['Horn section', [['horn', '0+1+2 - - - - - . . 0+1+3 - - - - - . .', 0.5, 0, 0]], 0.38],
  ['Bell chords', [['bell', '0+2+4 . . . . . . . . . . . 3 . 5 .', 0.6, 0, 0]], 0.42]
 ]],
 ['ATMOSPHERES', [
  ['Sea of ice', [['sea', 'x...............o...............', 1, -0.3], ['sea', '........o...............x.......', 1, 0.3]], 0.2],
  ['Sleeping giant', [['inhale', 'x...............', 0.8, 0], ['exhale', '.......x........', 0.8, 0], ['drone', '0 - - - - - - - - - - - - - - -', 0.25, 0, -2]], 0.3],
  ['Long drone', [['drone', '0+1 - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -', 0.8, 0, -1]], 0.25],
  ['Embers', [['ember', 'x..o.xo..ox..o.xo.x..o.o.xo..x.o', 0.8, 0.1], ['gust', 'o...............', 0.3, 0]], 0.1],
  ['Cracking lake', [['crack', 'x.....o..x..............o.x.....', 0.8, 0.2], ['boom', '..........................o.....', 0.5, 0], ['glass', '. . . . . . . . . . . . . . . . . . 5 . . . . . . . . . 6 . . .', 0.3, -0.3, 1]], 0.45],
  ['Rising storm', [['rise', 'x...............................', 1, 0], ['gust', '........o.......................', 0.7, 0.3], ['boom', '........................x.......', 0.7, 0]], 0.35],
  ['Rowing chant', [['hey', '0! - . . . . . . 0! - . . . . . .', 0.7, 0, -1], ['exhale', '....x.......x...', 0.6, 0], ['boom', 'x.......x.......', 0.7, 0]], 0.35],
  ['Night forest', [['glass', '. . . . 6 . . . . . . . . . . . . . . . . . 5 . . . . . . . . .', 0.35, 0.4, 1], ['gust', 'o...............', 0.5, -0.2], ['wood', '...........o.......o............', 0.25, -0.4]], 0.45]
 ]]
];
var WA_INLIST = [], WA_INLEV = /*INLEV*/[0.327,0.273,0.204,0.348,0.296,0.269,0.558,0.311,0.309,0.335,0.265,0.592,0.168,0.243,0.213,0.232,0.633,0.233,0.454,1.03,0.923,0.606,0.303,0.2,0.463,0.466,0.503,0.418,0.556,0.326,0.545,0.384,0.342,0.483,0.483,0.314,0.402,0.423,0.347,0.293,0.393,0.333,0.305,0.502,0.559,0.46,1.13,0.965,0.768,1.3,0.359,0.389,0.417,0.943,0.267,0.237,0.739,1.05,1.27,1.11,1.47,0.716,2.1,0.4,1.83,1.16,0.677,0.832,0.618,0.637,0.503,1.35]/*ENDINLEV*/;
(function () { for (var c = 0; c < WA_INPUTS.length; c++) for (var i = 0; i < WA_INPUTS[c][1].length; i++) WA_INLIST.push(WA_INPUTS[c][1][i]); })();
// which input sounds can play an arpeggio, and on which of their tracks. Pads, drones, drums and noises cannot
var WA_ARPI = ' bass acid bpick lute lyre dulc zither muted bell mbox kalim marim glass tubeb felt flute whist fiddle nyckel stab vox horn pipes ';
function waArpTrack(id) { var t = 0, c, i, T; for (c = 0; c < WA_INPUTS.length; c++) { i = id - t; t += WA_INPUTS[c][1].length; if (id >= t) continue; if (i < 0 || c < 2 || WA_INPUTS[c][0] === 'ATMOSPHERES') return -1; T = WA_INPUTS[c][1][i][1]; for (i = 0; i < T.length; i++) if (WA_ARPI.indexOf(' ' + T[i][0] + ' ') >= 0) return i; return -1; } return -1; }
var WA_IV = 28, WA_IB = 4096;

function WAInput(sr, eng) {
  this.sr = sr; this.e = eng; this.id = -1; this.tr = []; this.seed = 4711; this.oL = 0; this.oR = 0; this.V = []; this.room = 0; this.lev = 1; this.quiet = 0; this.ag = 1; this.join = false; this.tp = 0; this.sp = 1; this.ar = 0; this.af = 5; this.at = -1; this.al = -1; this.ao = 0; this.ak = -1; this.fl = { keys: false, lr: 0, nn1: false, pitch: 0 }; this.qn = new Float32Array(24); this.qt = new Float32Array(24); this.qv = new Float32Array(24); this.qd = new Float32Array(24); this.cp = new Float32Array(8);
  for (var i = 0; i < WA_IV; i++) this.V.push({ on: 0, k: 0, t: 0, f: 0, a: 0, gl: 0.7, gr: 0.7, n: 0, ph: new Float32Array(6), s: new Float32Array(12), c: new Float32Array(6), pr: new Float32Array(6), pa: new Float32Array(6), pd: new Float32Array(6), np: 0, sw: 0, sd: 0, na: 0, nd: 0, b: null, w: 0, d: 0, env: 0, st: 0, len: 0, I: null, rel: 0, cut: 0, g: 0, cr: 0 });
  var ks = [1687, 1933, 2239, 2571]; this.rb = []; this.ri = new Int32Array(4); this.rl = new Float32Array(4);
  for (i = 0; i < 4; i++) this.rb.push(new Float32Array((ks[i] * sr / 48000) | 0));
}
WAInput.prototype.rand = function () { this.seed = (this.seed * 1664525 + 1013904223) | 0; return this.seed / 2147483648; };
WAInput.prototype.uni = function () { return (this.rand() + 1) * 0.5; };
// the patterns become one list of notes per step
WAInput.prototype.select = function (id) {
  if (id === this.id) return; this.id = id; var S0 = WA_INLIST[id]; this.tr = []; this.at = waArpTrack(id); this.ag = this.at < 0 ? 1 : ({ bell: 0.5, tubeb: 0.45, vox: 0.45, pipes: 0.5, stab: 0.45, muted: 1.2 }[S0[1][this.at][0]] || 1) * Math.max(1, 0.62 / S0[1][this.at][2]); this.ak = -1; this.qt.fill(0); for (var v = 0; v < WA_IV; v++) if (this.V[v].on) this.V[v].rel = 1;
  if (id < 0 || id >= WA_INLIST.length) { this.id = -1; return; }
  var S = WA_INLIST[id]; this.room = S[2]; this.lev = WA_INLEV[id] || 1;
  for (var i = 0; i < S[1].length; i++) {
    var T = S[1][i], I = WA_INS[T[0]], tune = T[1].indexOf(' ') >= 0, a = tune ? T[1].split(' ') : T[1].split(''), ev = [], j, q, L, m;
    for (j = 0; j < a.length; j++) {
      var x = a[j], E = null;
      if (x !== '.' && x !== '-') {
        if (!tune) E = [[0, 0, x === 'X' ? 1 : x === 'x' ? 0.72 : 0.38, 1]];
        else { L = 1; while (j + L < a.length && a[j + L] === '-') L++; E = []; m = x.replace('!', '').split('+'); for (q = 0; q < m.length; q++) if (m[q] !== '') E.push([m[q].charAt(0) === 's' ? 1 : 0, parseInt(m[q].replace('s', ''), 10), (x.indexOf('!') > 0 ? 1 : 0.78) / Math.sqrt(m.length), L]); }
      }
      ev.push(E);
    }
    this.tr.push({ I: I, ev: ev, lev: T[2], pan: T[3] || 0, oct: T[4] || 0, sp: T[5] || 4, last: -1 });
  }
  this.join = 1;
};
// a sound chosen in the middle of a bar starts at once: held notes and slow waves do not wait for their next turn
WAInput.prototype.joinIn = function (beats, bpm) {
  for (var i = 0; i < this.tr.length; i++) {
    var T = this.tr[i], I = T.I, n = T.ev.length, u = Math.floor(beats * T.sp + 0.0001), j, E, a, slow = (I[0] === 3 && I[4] > 0.4) || (I[0] === 0 && I[4][0][2] > 2); if (T.lev <= 0) continue;
    for (j = 1; j < n && j <= u; j++) {
      E = T.ev[(u - j) % n]; if (!E) continue;
      if (I[0] === 2 && E[0][3] > j + 0.5) for (a = 0; a < E.length; a++) this.hit(T, [E[a][0], E[a][1], E[a][2], E[a][3] - j], 60 / bpm * this.sr / T.sp); else if (slow) for (a = 0; a < E.length; a++) this.hit(T, E[a], 60 / bpm * this.sr / T.sp);
      break;
    }
  }
};
WAInput.prototype.restart = function () { for (var i = 0; i < this.tr.length; i++) this.tr[i].last = -1; };
// the n-th note of the chord of the moment, going up; or a step of the scale above its root
WAInput.prototype.note = function (E, oct) {
  if (E.length > 4) return E[4];
  var e = this.e, L = e.g.lead > 0 ? e.L[e.g.lead - 1] : null, a = L && L.root > 0 ? L.root : e.snap(e.g.root), p = this.cp, n = 0, i, j, x, d;
  while (a > 64) a -= 12; while (a < 53) a += 12;
  if (E[0]) { x = e.pitchOf(e.degree(a) + E[1]) + oct * 12; return this.tp ? e.snap(x + this.tp) : x; }
  e.chordOf(a);
  for (i = 0; i < e.cn; i++) { x = e.ch[i] % 12; for (j = 0; j < n; j++) if (Math.abs(p[j] - x) < 0.5) break; if (j === n) p[n++] = x; }
  if (n < 2) { p[0] = 0; p[1] = 7; n = 2; }
  for (i = 1; i < n; i++) for (j = i; j > 0 && p[j] < p[j - 1]; j--) { x = p[j]; p[j] = p[j - 1]; p[j - 1] = x; }
  d = Math.floor(E[1] / n); x = a + p[E[1] - d * n] + 12 * (d + oct); return this.tp ? e.near(x + this.tp, a, e.ch, e.cn) : x; // transposed notes stay in the chord
};
WAInput.prototype.hit = function (T, E, spb) {
  var I = T.I, sr = this.sr, i, b = 0, best = 1e9, v, f, q, x;
  for (i = 0; i < WA_IV; i++) { v = this.V[i]; x = v.on ? v.env + 0.5 : 0; if (x < best) { best = x; b = i; } }
  v = this.V[b]; v.on = 1; v.k = I[0]; v.I = I; v.t = 0; v.rel = 0; v.env = 1; v.st = 0; v.s.fill(0); v.ph.fill(0);
  q = (T.pan + 1) * 0.78539816 + this.rand() * 0.03; v.gl = Math.cos(q) * 1.2; v.gr = Math.sin(q) * 1.2; v.a = T.lev * E[2] * (0.94 + 0.06 * this.rand()); v.len = E[3] * spb * 0.96;
  if (v.k === 0) {
    f = I[1] > 0 ? I[1] * Math.pow(2, this.tp / 12) * (1 + 0.012 * this.rand()) : 440 * Math.pow(2, (this.note(E, T.oct) - 69) / 12); v.np = I[4].length;
    for (i = 0; i < v.np; i++) { v.pr[i] = f * I[4][i][0] / sr; v.pa[i] = v.pr[i] < 0.42 ? I[4][i][1] : 0; x = I[4][i][2]; if (I[1] === 0) x *= Math.pow(330 / f, 0.4); v.pd[i] = Math.exp(-1 / (x * sr)); }
    v.sw = I[2] - 1; v.sd = Math.exp(-1 / (I[3] * sr)); v.na = I[5]; v.nd = Math.exp(-1 / (I[6] * sr)); this.e.coef(v.c, 0, I[7], I[8]);
  } else if (v.k === 1) {
    f = 440 * Math.pow(2, (this.note(E, T.oct) - 69) / 12); if (!v.b) v.b = new Float32Array(WA_IB); v.b.fill(0);
    v.cr = 0.5 - 0.42 * I[1]; v.d = Math.min(WA_IB - 4, sr / f - v.cr / (1 - v.cr)); q = Math.min(WA_IB - 1, Math.ceil(v.d)); x = 0; var y = 0, br = 0.12 + 0.8 * I[1] * (0.5 + 0.5 * E[2]), pk = (q * 0.17) | 0;
    for (i = 0; i < q; i++) { x += (this.rand() - x) * br; y += x; v.b[i] = x; } y /= q; for (i = 0; i < q; i++) v.b[i] -= y; for (i = q - 1; i >= pk; i--) v.b[i] = (v.b[i] - v.b[i - pk] * 0.7) * 1.5; y = 0; for (i = 0; i < q; i++) y += v.b[i]; y /= q; for (i = 0; i < q; i++) v.b[i] -= y;
    v.w = q; v.g = Math.pow(0.001, v.d / (sr * I[2] * Math.pow(220 / f, 0.35))); this.e.coef(v.c, 0, I[3], 0.7); v.na = I[4]; v.nd = Math.exp(-1 / (0.004 * sr));
  } else if (v.k === 2) {
    v.f = 440 * Math.pow(2, (this.note(E, T.oct) - 69) / 12); v.env = 0.0001; for (i = 0; i < 4; i++) v.ph[i] = this.uni();
    v.nd = 1 - Math.exp(-1 / (I[5] * 0.5 * sr)); v.g = 1 - Math.exp(-1 / (I[6] * 0.5 * sr));
  } else { v.f = Math.min(sr * 0.4, I[1] * Math.pow(2, this.tp / 12)) * (1 + 0.06 * this.rand()); v.env = 1; v.cr = 1; v.w = 0; }
};
// one voice, one sample; ctl once every 16 samples
// the chosen figure, played by the instrument of the loop instead of its own pattern
WAInput.prototype.arp = function (beats, bpm) {
  var e = this.e, T = this.tr[this.at], L = e.g.lead > 0 ? e.L[e.g.lead - 1] : null, a = L && L.root > 0 ? L.root : e.snap(e.g.root), x = WA_FLOW[this.af], sr = this.sr, i, u, ua, z = sr * 60 / bpm / x, f = this.fl;
  for (i = 0; i < 24; i++) if (this.qt[i] > 0) { this.qt[i] -= 16; if (this.qt[i] <= 0) this.hit(T, [0, 0, this.qv[i], this.qd[i] / (z * x / T.sp), this.qn[i]], z * x / T.sp); }
  u = Math.floor((beats - 0.003 * bpm / 60) * x + 0.0001); if (u < 0 || u === this.al) return; this.al = ua = u; if (a !== this.ak) { this.ak = a; this.ao = u; } u -= this.ao; if (u < 0) { this.ao = this.al; u = 0; }
  f.lr = a; f.pitch = this.tp + (T.oct > 0 ? 12 : 0); e.ladder(f); e.phrase(this.ar - 1, ua, u, z, 0.6, 0, 0);
  for (i = 0; i < e.ec; i++) this.wait(e.en[i], e.ev[i] * (e.ec > 3 ? 0.55 : 1), e.et[i], e.ed[i]);
};
WAInput.prototype.wait = function (n, v, t, d) { for (var i = 0; i < 24; i++) if (this.qt[i] <= 0) { this.qn[i] = n; this.qv[i] = v * this.ag; this.qt[i] = t; this.qd[i] = Math.max(d, 0.08 * this.sr); return; } };
WAInput.prototype.voice = function (v, ctl) {
  var e = this.e, I = v.I, sr = this.sr, s = v.s, x = 0, i, u, n = this.rand(), d, p;
  if (v.k === 0) {
    v.sw *= v.sd; u = 1 + v.sw; d = 0;
    for (i = 0; i < v.np; i++) { v.ph[i] += v.pr[i] * u; if (v.ph[i] >= 1) v.ph[i] -= 1; x += Math.sin(6.2831853 * v.ph[i]) * v.pa[i]; v.pa[i] *= v.pd[i]; d += v.pa[i]; }
    v.na *= v.nd; e.svf(s, 0, n * v.na, v.c[0], v.c[1], v.c[2]); x += e.bp * 0.9; v.env = d + v.na; if (v.env < 0.0006) v.on = 0;
  } else if (v.k === 1) {
    u = v.w - v.d; if (u < 0) u += WA_IB; i = u | 0; d = u - i; x = v.b[i % WA_IB] * (1 - d) + v.b[(i + 1) % WA_IB] * d; s[4] += (x - s[4]) * (1 - v.cr); v.b[v.w] = s[4] * v.g; v.w = (v.w + 1) % WA_IB;
    e.svf(s, 0, x, v.c[0], v.c[1], v.c[2]); v.na *= v.nd; x = x + e.bp * 0.8 + n * v.na * 0.4; s[5] += (Math.abs(x) - s[5]) * 0.0004; if (v.t > sr * 0.2 && s[5] < 0.0006) v.on = 0; v.env = s[5] + 0.01; x *= 1.5;
  } else if (v.k === 2) {
    if (v.t > v.len) v.rel = 1; v.env += v.rel ? -v.env * v.g : (1 - v.env) * v.nd; if (v.rel && v.env < 0.0006) v.on = 0;
    if (ctl) {
      s[8] += 5.3 * 16 / sr; if (s[8] > 1) s[8] -= 1; s[9] += (this.rand() - s[9]) * 0.02; u = Math.min(1, v.t / (0.35 * sr)); d = I[7] * u * Math.sin(6.2831853 * s[8]) + s[9] * 12;
      v.pr[0] = v.f * Math.pow(2, (d - I[2]) / 1200) / sr; v.pr[1] = v.f * Math.pow(2, (d + I[2]) / 1200) / sr; v.pr[2] = v.f * 0.5 / sr; 
      if (I[9]) { u = I[9] === 1; e.coef(v.c, 0, Math.max(v.f, u ? 760 : 430), 0.16); e.coef(v.c, 3, u ? 1180 : 820, 0.12); } else e.coef(v.c, 0, Math.min(9000, v.f * (I[3] + I[4] * 3 * Math.exp(-v.t / (0.11 * sr))) + 60), I[4] > 5 ? 0.35 : 0.9);
    }
    for (i = 0; i < 2; i++) { d = v.pr[i]; p = v.ph[i] + d; if (p >= 1) p -= 1; v.ph[i] = p; u = 2 * p - 1; if (p < d) { u -= 2 * p / d - (p / d) * (p / d) - 1; } else if (p > 1 - d) { p = (p - 1) / d; u -= p * p + 2 * p + 1; } x += (u * I[1] + Math.sin(6.2831853 * v.ph[i]) * (1 - I[1])) * 0.5; if (I[2] === 0) { x *= 2; break; } }
    if (I[10] > 0) { v.ph[2] += v.pr[2]; if (v.ph[2] >= 1) v.ph[2] -= 1; x += Math.sin(6.2831853 * v.ph[2]) * I[10]; }
    x += n * I[8] * (1 + 2 * Math.exp(-v.t / (0.05 * sr)));
    if (I[9]) { e.svf(s, 0, x, v.c[0], v.c[1], v.c[2]); u = e.bp * 0.16; e.svf(s, 2, x, v.c[3], v.c[4], v.c[5]); x = (u + e.bp * 0.09) * 2.4; } else x = e.svf(s, 2, e.svf(s, 0, x, v.c[0], v.c[1], v.c[2]), v.c[0], v.c[1], v.c[2]);
    x *= v.env * 0.6;
  } else {
    u = v.t / sr; if (v.st < I[7] - 1 && u > 0.011 * (v.st + 1) * (I[8] > 0.8 ? 6 : 1)) { v.st++; v.w = v.t; }
    d = (v.t - v.w) / sr; v.env = d < I[4] ? d / I[4] : Math.exp(-(d - I[4]) / (v.st < I[7] - 1 ? 0.006 : I[5])); if (d < I[4]) v.env *= v.env;
    if (ctl) { p = Math.min(1, u / (I[4] + I[5])); e.coef(v.c, 0, v.f * Math.pow(I[6], p), I[2]); }
    if (I[8] > 0) { if (this.uni() < 0.05) v.cr = this.uni() > I[8] * 0.6 ? 1.8 : 0.1; s[4] += (v.cr - s[4]) * 0.1; n *= s[4]; }
    x = e.svf(s, 0, n, v.c[0], v.c[1], v.c[2]); x = I[3] ? n - I[2] * e.bp - x : e.bp * 1.2; x *= v.env; if (v.t > (I[4] + 0.02 * I[7]) * sr && v.env < 0.0006 && v.st >= I[7] - 1) v.on = 0;
  }
  if (v.k !== 2 && v.rel) { v.a *= 0.9992; if (v.a < 0.0005) v.on = 0; }
  v.t++; return x * v.a;
};
WAInput.prototype.run = function (beats, bpm, play, ctl) {
  var i, T, u, E, v, x, l = 0, r = 0, a, b;
  beats *= this.sp; bpm *= this.sp;
  if (play && this.join && ctl) { this.join = 0; if (beats > 0.02) this.joinIn(beats, bpm); }
  if (play && this.id >= 0 && ctl) for (i = 0; i < this.tr.length; i++) {
    T = this.tr[i]; if (this.ar > 0 && this.at >= 0 && (i === this.at || T.I[0] === 1 || T.I[0] === 2 || (T.I[0] === 0 && T.I[1] === 0))) continue; u = Math.floor(beats * T.sp + 0.0001);
    if (u !== T.last) { T.last = u; E = T.ev[((u % T.ev.length) + T.ev.length) % T.ev.length]; if (E && T.lev > 0) for (a = 0; a < E.length; a++) this.hit(T, E[a], 60 / bpm * this.sr / T.sp); }
  }
  if (play && ctl && this.ar > 0 && this.at >= 0) this.arp(beats, bpm);
  if (!play && ctl) for (i = 0; i < WA_IV; i++) if (this.V[i].on && this.V[i].k === 2) this.V[i].rel = 1;
  for (i = 0; i < WA_IV; i++) { v = this.V[i]; if (!v.on) continue; x = this.voice(v, ctl); l += x * v.gl; r += x * v.gr; }
  if (this.id < 0 && l === 0 && r === 0 && this.quiet > this.sr * 4) { this.oL = 0; this.oR = 0; return; } this.quiet = l === 0 && r === 0 ? this.quiet + 1 : 0;
  // a small wooden hall
  var R = this.rb, I = this.ri, q0 = R[0][I[0]], q1 = R[1][I[1]], q2 = R[2][I[2]], q3 = R[3][I[3]], h = (q0 + q1 + q2 + q3) * 0.5, g = 0.8, z = this.rl, w = this.room;
  z[0] += (q0 - h - z[0]) * 0.45; z[1] += (q1 - h - z[1]) * 0.45; z[2] += (q2 - h - z[2]) * 0.45; z[3] += (q3 - h - z[3]) * 0.45;
  R[0][I[0]] = l * 0.5 + z[0] * g; R[1][I[1]] = r * 0.5 + z[1] * g; R[2][I[2]] = (l - r * 0.3) * 0.5 + z[2] * g; R[3][I[3]] = (r - l * 0.3) * 0.5 + z[3] * g;
  for (i = 0; i < 4; i++) if (++I[i] >= R[i].length) I[i] = 0;
  this.oL = (l + (q0 + q2) * w * 1.3) * this.lev; this.oR = (r + (q1 + q3) * w * 1.3) * this.lev;
};
// WaveAurora: the channel strip of the input sound. Plain ES5, float state arrays, like the engine.
// Drive and Comp, low and high cut, chorus, three-band EQ, then echo, reverb, pan and width. What the Input voice sings is taken after the EQ.
var WA_CHD = { on: 1, dr: 0, cp: 0, hp: 20, lp: 20000, rs: 0, ch: 0, cr: 0.6, lo: 0, md: 0, mf: 1000, hi: 0, et: 0.75, ef: 0.35, eo: 0.6, es: 0.7, em: 0, rt: 1, rd: 3, rm: 0, pn: 0, wd: 1 };
// the reverb of the channel is a WaveSky of its own. For each machine: size, its two controls, tone, how much it moves
var WA_SK = [[0.45, 0.6, 0, 0.6, 0.35], [0.7, 0.35, 0, 0.62, 0.4], [0.55, 0.6, 0, 0.72, 0.4], [0.75, 0.3, 0.7, 0.62, 0.45], [0.8, 0.5, 0.35, 0.5, 0.6], [0.7, 0.6, 0.45, 0.58, 0.45], [0.7, 0.45, 0, 0.55, 0.45], [0.6, 0.5, 0.45, 0.6, 0.4], [0.6, 0.3, 0.6, 0.65, 0.3]];
function WAChannel(sr) {
  this.want = false; this.dk = 1.5; this.dg = 0.5; this.et = 0.5; this.ec = 0.5; this.gl = 0.5; this.gr2 = 0.5;
  this.sr = sr; this.p = {}; this.q = {}; var k, i; for (k in WA_CHD) this.p[k] = this.q[k] = WA_CHD[k];
  this.f = 0; this.act = false; this.s = new Float32Array(32); this.c = new Float32Array(32); this.cnt = 0; this.bpm = 120; this.first = true;
  this.cl = new Float32Array(4096); this.cr = new Float32Array(4096); this.cw = 0; this.cph = 0; this.cd = new Float32Array(2);
  i = 65536; while (i < sr * 3.1) i *= 2; this.el = new Float32Array(i); this.er = new Float32Array(i); this.ew = 0; this.ed = 0.4 * sr;
  this.rv = new TNSky(sr); this.ri = new Float32Array(128); this.rj = new Float32Array(128); this.ro = new Float32Array(128); this.rq = new Float32Array(128); this.rk = 0; this.ru = false; this.rs = '';
  this.env = 0; this.gr = 1; this.tl = 0; this.tr = 0; this.ol = 0; this.or = 0;
}
WAChannel.prototype.set = function (d) {
  for (var k in WA_CHD) this.q[k] = d && typeof d[k] === 'number' ? d[k] : WA_CHD[k];
  var q = this.q; this.want = q.on > 0 && (q.dr > 0 || q.cp > 0 || q.hp > 20.5 || q.lp < 19900 || q.ch > 0 || q.lo !== 0 || q.md !== 0 || q.hi !== 0 || q.em > 0 || q.rm > 0 || q.pn !== 0 || q.wd !== 1);
};
WAChannel.prototype.clear = function () { var i; this.s.fill(0); this.cl.fill(0); this.cr.fill(0); this.el.fill(0); this.er.fill(0); this.rv.clear(); this.ro.fill(0); this.rq.fill(0); this.ru = false; this.rs = ''; this.rk = 0; this.env = 0; this.gr = 1; this.first = true; };
// biquads: 0 = low shelf, 1 = bell, 2 = high shelf. Written at o: b0 b1 b2 a1 a2
WAChannel.prototype.eq = function (o, kind, f, db, Q) {
  var A = Math.pow(10, db / 40), w = 6.2831853 * Math.min(f, this.sr * 0.45) / this.sr, cs = Math.cos(w), al = Math.sin(w) / (2 * Q), c = this.c, a0, r = 2 * Math.sqrt(A) * al;
  if (kind === 1) { a0 = 1 + al / A; c[o] = (1 + al * A) / a0; c[o + 1] = -2 * cs / a0; c[o + 2] = (1 - al * A) / a0; c[o + 3] = c[o + 1]; c[o + 4] = (1 - al / A) / a0; return; }
  var u = kind === 0 ? 1 : -1; a0 = A + 1 + u * (A - 1) * cs + r;
  c[o] = A * (A + 1 - u * (A - 1) * cs + r) / a0; c[o + 1] = u * 2 * A * (A - 1 - u * (A + 1) * cs) / a0; c[o + 2] = A * (A + 1 - u * (A - 1) * cs - r) / a0; c[o + 3] = -u * 2 * (A - 1 + u * (A + 1) * cs) / a0; c[o + 4] = (A + 1 + u * (A - 1) * cs - r) / a0;
};
WAChannel.prototype.bq = function (o, z, x) { var c = this.c, s = this.s, y = c[o] * x + s[z]; s[z] = c[o + 1] * x - c[o + 3] * y + s[z + 1]; s[z + 1] = c[o + 2] * x - c[o + 4] * y; return y; };
WAChannel.prototype.sv = function (o, z, x, hi) { var c = this.c, s = this.s, v3 = x - s[z + 1], v1 = c[o] * s[z] + c[o + 1] * v3, v2 = s[z + 1] + c[o + 1] * s[z] + c[o + 2] * v3; s[z] = 2 * v1 - s[z]; s[z + 1] = 2 * v2 - s[z + 1]; return hi ? x - c[o + 3] * v1 - v2 : v2; };
WAChannel.prototype.svc = function (o, f, k) { var c = this.c, g = Math.tan(3.14159265 * Math.min(f, this.sr * 0.45) / this.sr); c[o] = 1 / (1 + g * (g + k)); c[o + 1] = g * c[o]; c[o + 2] = g * c[o + 1]; c[o + 3] = k; };
WAChannel.prototype.ctl = function () {
  var p = this.p, q = this.q, k, sr = this.sr, i, t;
  for (k in q) p[k] = this.first ? q[k] : k === 'hp' || k === 'lp' || k === 'mf' ? p[k] * Math.pow(q[k] / p[k], 0.02) : p[k] + (q[k] - p[k]) * 0.02; // no zipper noise
  k = 1.414 * Math.pow(0.08, p.rs); this.svc(0, p.hp, k); this.svc(4, p.lp, k);
  this.eq(8, 0, 130, p.lo, 0.7); this.eq(13, 1, p.mf, p.md, 0.8); this.eq(18, 2, 5500, p.hi, 0.7);
  this.dk = 1 + p.dr * p.dr * 45; this.dg = 0.18 / Math.tanh(0.18 * this.dk); this.et = Math.min(this.el.length - 8, q.et * 60 / this.bpm * sr); if (this.first) this.ed = this.et;
  this.ec = 1 - Math.exp(-6.2831853 * 600 * Math.pow(25, p.eo) / sr);
  t = Math.min(1, Math.max(0, p.pn + 1)); this.gl = Math.min(1, 1 - p.pn); this.gr2 = t; this.first = false;
};
WAChannel.prototype.run = function (l, r) {
  if (!this.want && this.f === 0) { if (this.act) { this.act = false; this.clear(); } this.tl = this.ol = l; this.tr = this.or = r; return; }
  this.act = true; if ((this.cnt++ & 15) === 0) this.ctl();
  this.f += ((this.want ? 1 : 0) - this.f) * 0.002; if (!this.want && this.f < 0.0005) this.f = 0;
  var p = this.p, s = this.s, sr = this.sr, f = this.f, x = l, y = r, a, b, m, i, d, u, v, n, w;
  if (p.dr > 0.001) { x = Math.tanh(x * this.dk) * this.dg; y = Math.tanh(y * this.dk) * this.dg; }
  if (p.cp > 0.001) { // compressor: threshold and ratio move together, the level comes back up
    a = Math.max(Math.abs(x), Math.abs(y)); this.env += (a - this.env) * (a > this.env ? 1 - Math.exp(-1 / (0.004 * sr)) : 1 - Math.exp(-1 / (0.14 * sr)));
    b = 0.35 * Math.pow(0.09, p.cp); a = this.env > b ? Math.pow(this.env / b, -0.85 * p.cp) : 1; this.gr += (a - this.gr) * 0.01; a = this.gr * Math.pow(0.35 / b, 0.6 * p.cp); x *= a; y *= a;
  }
  if (p.hp > 20.5) { x = this.sv(0, 0, x, true); y = this.sv(0, 2, y, true); }
  if (p.lp < 19900) { x = this.sv(4, 4, x, false); y = this.sv(4, 6, y, false); }
  this.cl[this.cw] = x; this.cr[this.cw] = y;
  if (p.ch > 0.001) {
    this.cph += p.cr / sr; if (this.cph >= 1) this.cph -= 1; u = Math.sin(6.2831853 * this.cph); v = Math.cos(6.2831853 * this.cph); m = Math.min(4000, 0.011 * sr); a = Math.min(m * 0.6, 0.0035 * sr / Math.max(0.6, p.cr));
    d = m + a * u; i = d | 0; n = d - i; b = this.cl[(this.cw - i) & 4095]; b += (this.cl[(this.cw - i - 1) & 4095] - b) * n;
    d = m * 1.25 + a * v; i = d | 0; n = d - i; w = this.cr[(this.cw - i) & 4095]; w += (this.cr[(this.cw - i - 1) & 4095] - w) * n;
    a = p.ch * 0.75; d = 1 / Math.sqrt(1 + a * a); x = (x + b * a) * d; y = (y + w * a) * d;
  }
  this.cw = (this.cw + 1) & 4095;
  x = this.bq(18, 20, this.bq(13, 14, this.bq(8, 8, x))); y = this.bq(18, 22, this.bq(13, 16, this.bq(8, 10, y)));
  this.tl = l + (x - l) * f; this.tr = r + (y - r) * f;
  // echo: ping-pong as Spread opens
  m = this.el.length - 1; this.ed += (this.et - this.ed) * 0.0004; d = this.ed; i = d | 0; n = d - i; a = this.el[(this.ew - i) & m]; a += (this.el[(this.ew - i - 1) & m] - a) * n; b = this.er[(this.ew - i) & m]; b += (this.er[(this.ew - i - 1) & m] - b) * n;
  if (p.em > 0.0005) {
    s[24] += (a - s[24]) * this.ec; s[25] += (b - s[25]) * this.ec; a = s[24]; b = s[25]; u = (x + y) * 0.5; v = p.es; w = p.ef;
    this.el[this.ew] = x + (u * 1.2 - x) * v + (a + (b - a) * v) * w; this.er[this.ew] = y * (1 - v) + (b + (a - b) * v) * w; x += a * p.em * 1.2; y += b * p.em * 1.2;
  } else { this.el[this.ew] = 0; this.er[this.ew] = 0; }
  this.ew = (this.ew + 1) & m;
  if (this.rk < 128) { i = this.rk++; this.ri[i] = x; this.rj[i] = y; if (this.ru) { a = 1 - p.rm * 0.45; x = x * a + this.ro[i] * p.rm * 1.9; y = y * a + this.rq[i] * p.rm * 1.9; } }
  a = (x + y) * 0.5; b = (x - y) * 0.5 * p.wd; x = (a + b) * this.gl; y = (a - b) * this.gr2; this.ol = l + (x - l) * f; this.or = r + (y - r) * f;
  if (this.ol !== this.ol || this.or !== this.or) { this.clear(); this.ol = l; this.or = r; }
};

// once per block: the reverb works on what the channel has just played, and is heard one block later
WAChannel.prototype.flush = function () {
  var n = this.rk, q = this.q, z, k; this.rk = 0; if (!n) return; if (!this.act || (q.rm < 0.0005 && this.p.rm < 0.0005)) { if (this.ru) { this.ru = false; this.rv.clear(); this.rs = ''; } return; }
  k = q.rt | 0; z = k + ' ' + q.rd; if (z !== this.rs) { var M = WA_SK[k] || WA_SK[1]; if (this.rs !== '' && this.rs.split(' ')[0] !== String(k)) this.rv.clear(); this.rs = z;
    this.rv.set({ machine: k, decay: Math.log(q.rd / 0.2) / Math.log(300), size: M[0], a: M[1], b: M[2], tone: M[3], predelay: 0.18, duck: 0, mix: 1, lowend: 0.4, width: 0.6, diffusion: 0.8, moddepth: M[4], modrate: 0.4, gx: 0.5, gy: 0.7, out: 2 / 3, freeze: false }); }
  this.rv.process(this.ri, this.rj, this.ro, this.rq, n); this.ru = true;
};
// WaveAurora: the user's audio file. WAFile plays it inside the engine, at any speed and any pitch (WSOLA, live), locked to the beat.
// waAnalyse finds its tempo, its first beat and its key. Plain ES5.
function WAFile(sr) {
  this.sr = sr; this.l = this.r = this.m = null; this.n = 0; this.oL = 0; this.oR = 0; this.H = (sr * 0.03) | 0; this.c = 0; this.a = 0; this.b = 0; this.x = 0; this.first = true; this.f = 0; this.pos = 0; this.rt = 1;
  this.win = new Float32Array(this.H); for (var i = 0; i < this.H; i++) this.win[i] = 0.5 - 0.5 * Math.cos(3.14159265 * i / this.H);
  this.use = 0; this.tr = 0; this.sp = 1; this.bpm = 120; this.off = 0; this.beats = 4;
}
WAFile.prototype.load = function (l, r) { var i; this.l = l; this.r = r; this.n = l.length; this.m = new Float32Array(this.n); for (i = 0; i < this.n; i++) this.m[i] = l[i] + r[i]; this.first = true; };
WAFile.prototype.set = function (d) { if (!d) { this.use = 0; return; } this.use = d.fu ? 1 : 0; this.tr = d.tr || 0; this.sp = d.sp === undefined ? 1 : d.sp; if (d.fb > 0) this.bpm = d.fb; this.off = d.fo || 0; if (d.fn > 0) this.beats = d.fn; };
WAFile.prototype.wrap = function (x) { // a place in the loop -> a sample of the file
  var L = this.len; x -= Math.floor(x / L) * L; x += this.o0; if (x >= this.n) x -= this.n; return x;
};
WAFile.prototype.rd = function (B, x) { // four-point interpolation
  var n = this.n, i = x | 0, f = x - i, a = B[i ? i - 1 : n - 1], b = B[i], c = B[i + 1 < n ? i + 1 : i + 1 - n], d = B[i + 2 < n ? i + 2 : i + 2 - n], c1 = (c - a) * 0.5, c2 = a - 2.5 * b + 2 * c - 0.5 * d, c3 = (d - a) * 0.5 + (b - c) * 1.5; return ((c3 * f + c2) * f + c1) * f + b;
};
WAFile.prototype.seek = function (nx, want) { // where, near the wanted place, does the file best continue what is playing?
  var R = this.sr * 0.011 | 0, m = this.m, H = this.H, r = this.rt, best = 0, bv = -1e9, d, q, v, e, a, b, st, z = [], k = 0; if (Math.abs(nx - want) < 0.75) return nx;
  for (q = 0; q < H; q += 12) z[k++] = m[this.wrap(nx + q * r) | 0];
  for (st = 0; st < 2; st++) { var lo = st ? best - 5 : -R, hi = st ? best + 5 : R, s = st ? 1 : 6; bv = -1e9; var bb = best;
    for (d = lo; d <= hi; d += s) { v = 0; e = 1e-5; k = 0; for (q = 0; q < H; q += 12) { b = m[this.wrap(want + d + q * r) | 0]; v += z[k++] * b; e += b * b; } v /= Math.sqrt(e); if (v > bv) { bv = v; bb = d; } } best = bb; }
  return want + best;
};
WAFile.prototype.run = function (beats, play) {
  if (!this.n || (!this.use && this.f === 0)) { this.oL = 0; this.oR = 0; this.first = true; return; }
  var on = play && this.use ? 1 : 0; this.f += (on > this.f ? 1 : -1) * 1 / (0.006 * this.sr); if (this.f > 1) this.f = 1; if (this.f <= 0) { this.f = 0; this.oL = 0; this.oR = 0; this.first = true; return; }
  if (this.first || ++this.c >= this.H) {
    var spb = 60 * this.sr / this.bpm, w, sy = this.sp > 0; this.o0 = Math.min(this.n - 1, Math.max(0, this.off * this.sr)) | 0; this.len = Math.max(this.sr * 0.05, sy ? Math.min(this.n, this.beats * spb) : this.n); if (!sy) this.o0 = 0;
    this.rt = Math.pow(2, this.tr / 12);
    if (sy) w = beats * this.sp * spb; else { this.x = this.first ? 0 : this.x + this.H; w = this.x; }
    this.c = 0; w -= Math.floor(w / this.len) * this.len;
    if (this.first) { this.a = this.b = w; this.first = false; } else { this.a = this.b + this.H * this.rt; var nx = this.a, L = this.len; nx -= Math.round((nx - w) / L) * L; this.b = this.seek(nx, w); }
    this.pos = this.wrap(w) / this.n;
  }
  var c = this.c, g = this.win[c], pa = this.wrap(this.a + c * this.rt), pb = this.wrap(this.b + c * this.rt), h = (1 - g) * this.f; g *= this.f;
  if (this.a === this.b) { this.oL = this.rd(this.l, pa) * this.f; this.oR = this.rd(this.r, pa) * this.f; return; }
  this.oL = this.rd(this.l, pa) * h + this.rd(this.l, pb) * g; this.oR = this.rd(this.r, pa) * h + this.rd(this.r, pb) * g;
};
// tempo, first beat, length in beats, key
function waAnalyse(l, r, sr, near) {
  var N = l.length, dur = N / sr, hop = Math.round(sr / 200), fps = sr / hop, F = Math.min(Math.floor(N / hop), Math.floor(120 * fps)), o = new Float32Array(F), i, j, k, x, lp = 0, e0 = 0, e1 = 0, p0 = 0, p1 = 0, m = 0, res = { bpm: near, off: 0, beats: 4, sure: false, key: -1, minor: false, dur: dur };
  for (i = 0; i < F; i++) { e0 = e1 = 0; for (j = 0; j < hop; j++) { x = l[i * hop + j] + r[i * hop + j]; lp += (x - lp) * 0.025; e0 += lp * lp; x -= lp; e1 += x * x; } e0 = Math.log(1e-5 + e0 / hop); e1 = Math.log(1e-5 + e1 / hop); if (i) o[i] = Math.max(0, e0 - p0) + Math.max(0, e1 - p1); p0 = e0; p1 = e1; m += o[i]; }
  m /= F; var v = 0; for (i = 0; i < F; i++) { o[i] -= m; v += o[i] * o[i]; } // onsets
  var s = new Float32Array(F); for (i = 1; i < F - 1; i++) s[i] = o[i - 1] * 0.5 + o[i] + o[i + 1] * 0.5; v = 0; for (i = 0; i < F; i++) v += s[i] * s[i];
  var mx = Math.min(F - 2, Math.ceil(fps * 8.2)), ac = new Float32Array(mx + 2); for (k = 1; k <= mx; k++) { x = 0; for (i = 0; i + k < F; i++) x += s[i] * s[i + k]; ac[k] = v > 0 ? x / v * F / (F - k) : 0; }
  function at(t) { var q = t | 0; return q < mx ? ac[q] + (ac[q + 1] - ac[q]) * (t - q) : 0; }
  function score(b, K) { var t = 60 / b * fps, q, y = 0, c = 0; for (q = 1; q <= K; q++) if (q * t < mx && (F - q * t) > F * 0.15) { y += at(q * t); c++; } return c ? y / c : 0; }
  var best = 0, bs = -1, b; for (b = 62; b < 190; b *= 1.004) { x = Math.log(b / 112) / Math.LN2; x = score(b, 8) * Math.exp(-0.5 * x * x / 0.55); if (x > bs) { bs = x; best = b; } }
  res.sure = bs > 0.1; b = best; bs = -1; for (x = b * 0.992; x < b * 1.008; x += 0.02) { k = score(x, 16); if (k > bs) { bs = k; best = x; } }
  // a loop that was cut on the bar: its length says the tempo better than anything else
  var fit = 0, fd = 1, y; if (dur < 45 && res.sure) { var gs = 0, gb = 0; for (j = 1; j <= 128; j = j < 4 ? j * 2 : j + 4) { b = j * 60 / dur; if (b < 55 || b > 200) continue; x = Math.log(b / 112) / Math.LN2; y = score(b, 8) * Math.exp(-0.5 * x * x / 0.55) * ((j & (j - 1)) === 0 ? 1.4 : 1); if (y > gs) { gs = y; gb = b; } } x = Math.log(best / 112) / Math.LN2; if (gs > 0.85 * score(best, 8) * Math.exp(-0.5 * x * x / 0.55)) best = gb; } // most loops last 1, 2, 4 or 8 bars
  if (dur < 45) for (j = 1; j <= 128; j = j < 4 ? j * 2 : j + 4) { b = j * 60 / dur; if (b < 55 || b > 200) continue; if (res.sure) y = Math.abs(b / best - 1); else y = Math.abs(Math.log(b / near)) * 0.03 + (j % 8 ? 0.004 : 0); if (y < fd) { fd = y; fit = j; } }
  if (fit && fd < 0.02 || (fit && !res.sure)) { b = fit * 60 / dur; res.beats = fit; y = Math.round(best); if (res.sure && Math.abs(best / b - 1) > 0.004 && Math.abs(y / best - 1) < 0.004) b = y; res.bpm = b; for (i = 0; i < N && i < sr * 0.08 && Math.abs(l[i]) + Math.abs(r[i]) < 0.0006; i++); res.off = i < sr * 0.08 && i > sr * 0.005 && fit * 60 / b * sr + i <= N + sr * 0.01 ? i / sr : 0; }
  else { y = Math.round(best); if (Math.abs(y / best - 1) < 0.003) best = y; res.bpm = best; k = 60 / best * fps; bs = -1e9; for (j = 0; j < k; j++) { x = 0; for (i = j; i < F; i += k) x += s[Math.round(i)] || 0; if (x > bs) { bs = x; res.off = Math.max(0, (j - 0.6) / fps); } } x = (dur - res.off) * best / 60 + 0.05; res.beats = x >= 4 ? Math.floor(x / 4) * 4 : Math.max(1, Math.floor(x)); }
  // key: how loud is each of the twelve notes, against the profiles of the major and minor keys
  var D = Math.max(1, Math.round(sr / 11025)), n = Math.floor(N / D), W = 4096, C = new Float64Array(12), ds = sr / D, T = Math.min(48, Math.floor(n / W)), z, w, a1, a2, a0, tot, st; if (T < 1) return res;
  var B = new Float32Array(W); for (k = 0; k < T; k++) { st = Math.floor(k * (n - W) / Math.max(1, T - 1)); tot = 0; for (i = 0; i < W; i++) { x = 0; for (j = 0; j < D; j++) x += l[(st + i) * D + j] + r[(st + i) * D + j]; B[i] = x * (0.5 - 0.5 * Math.cos(6.2831853 * i / W)); }
    for (z = 43; z < 84; z++) { w = 2 * Math.cos(6.2831853 * 440 * Math.pow(2, (z - 69) / 12) / ds); a1 = a2 = 0; for (i = 0; i < W; i++) { a0 = B[i] + w * a1 - a2; a2 = a1; a1 = a0; } C[z % 12] += Math.sqrt(Math.sqrt(Math.max(0, a1 * a1 + a2 * a2 - w * a1 * a2))); } }
  var P = [[6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88], [6.33, 2.68, 3.52, 5.38, 2.6, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17]], bc = -1, c, mc = 0, mp, sx, sy, sxy; for (i = 0; i < 12; i++) mc += C[i] / 12;
  for (c = 0; c < 2; c++) { mp = 0; for (i = 0; i < 12; i++) mp += P[c][i] / 12; for (j = 0; j < 12; j++) { sx = sy = sxy = 0; for (i = 0; i < 12; i++) { x = C[(i + j) % 12] - mc; y = P[c][i] - mp; sxy += x * y; sx += x * x; sy += y * y; } x = sx > 0 ? sxy / Math.sqrt(sx * sy) : 0; if (x > bc) { bc = x; res.key = j; res.minor = c === 1; } } }
  sx = 0; for (i = 0; i < 12; i++) sx += (C[i] - mc) * (C[i] - mc); if (bc < 0.55 || Math.sqrt(sx / 12) / mc < 0.12) res.key = -1; return res;
}
// WaveAurora: 104 arpeggios written for the north. Each has its own steps, rests, accents and answer.
// numbers = notes the hand can reach (0 bass, 1 fifth, 2 octave, 3, 4, 5... chord tones going up), ^ the scale note above, + together, . rest,
// ! strong, , soft, r a chord strummed upwards, R downwards, g a glissando to the end of the bar, | next bar. The second value: steps per beat (index in WA_FLOW)
var WA_FIGCAT = [
 ['AURORA', [
  ['Aurora', 5, '0! 3 5 7 8 7 5 4 6 4 5 7 9 7 5, 3, | 1 4 6 8 10 8 6 5 7 5 4 6 8 6 4, 3,'],
  ['Green veil', 3, '0! . 4 5 7! . 6 5, | 2 . 5 6 8! . 7 6,'],
  ['Curtain of light', 5, '0! 4 5 7 4 5 7 8! 5 7 8 10! 8 7 5 4 | 1 4 6 7 4 6 7 9! 6 7 9 10! 9 7 6 4'],
  ['Solar wind', 6, '0! 2 3 4 5 6 7 8 9 10 9 8 7! 6 5 4 5 6 7 6 5 4 3 2 | 1! 2 3 4 5 6 7 6 5 6 7 8 9! 8 7 6 7 8 9 10 9 8 7 6'],
  ['Polar night', 3, '0+4 . . 7, . 5 . . | 1+5 . . 8, . 6 . 4,'],
  ['Corona', 4, '0+8! 7 5 9! 7 5 10! 8 7 9 7 5 | 1+7! 6 4 8! 6 4 9! 7 6 8 5 4'],
  ['Violet arc', 5, '0! . 5 . 7 . 8 9! . 8 . 7 . 5 . 4 | 2! . 4 . 6 . 7 10! . 9 . 7 . 6 . 5'],
  ['Magnetic north', 5, '0! 5 8 5 1 5 8 5 2! 5 9 5 1 5 8 5 | 0! 6 9 6 1 6 9 6 2! 6 10 6 1 7 9 7'],
  ['Star trail', 4, '0! . 10 9 . 8 7! . 6 5 . 4 | 2! . 4 5 . 6 7! . 8 9 . 10'],
  ['First glow', 3, '0! 2 4 5, 7 5, 4 . | 0! 2 5 7, 8 7, 5 .'],
  ['Slow ribbon', 4, '0! 4 7 5 8 7 9! 7 8 5 7 4 | 1! 5 8 6 9 8 10! 8 9 6 8 5'],
  ['Midnight sun', 5, '0+7! . . 8 . . 9 . 1+10! . . 9 . . 8 . | 2+9! . . 8 . . 7 . 1+8! . 7 . 6 . 5 .'],
  ['Sky river', 6, '0! 3 5 3 5 7 5 7 8 7 8 10! 8 10 8 7 8 7 5 7 5 4 5 3 | 1! 4 6 4 6 7 6 7 9 7 9 10! 9 10 9 7 9 7 6 7 6 4 6 4']]],
 ['SNOW', [
  ['First snow', 5, '0 . . 10, . 9 . . 8, . 7 . . 9, . . | 1 . . 9, . 8 . . 10, . 7 . 8, . . .'],
  ['Snowfall', 5, '10! . 9 . 8, . 7 9! . 8 . 7, . 5 8 . | 9! . 8 . 7, . 6 8! . 7 . 5, . 4 0 .'],
  ['Drift', 4, '0! 9 8 . 7 8, 5 . 7, 4 5 . | 1! 10 9 . 8 9, 7 . 8, 5 6 .'],
  ['Powder', 5, '. 8, . 9 . 10, . 8 . 9, . 7 . 8, . 9 | 0 7, . 8 . 9, . 7 . 8, . 5 . 7, . 8'],
  ['Icicles', 5, '0! 10 . 10, . 9 . 9, . 8 . 8, . 7 . 7, | 1! 9 . 9, . 8 . 8, . 7 . 7, . 5 . 5,'],
  ['Hoarfrost', 6, '0! . . 8 9 10 . . . 7, 8, 9, 5 . . 7 8 9 . . . 5, 7, 8, | 1! . . 7 8 9 . . . 6, 7, 8, 4 . . 6 7 8 . . . 4, 6, 7,'],
  ['Blizzard', 7, '0! 7 5 8 6 9 7 10 8 9 7 8 6 7 5 6 2! 6 4 7 5 8 6 9 7 8 6 7 5 6 4 5 | 1! 8 6 9 7 10 8 9 7 8 6 7 5 6 4 5 0! 5 3 6 4 7 5 8 6 7 5 6 4 5 3 4'],
  ['Thaw drops', 5, '0 . . . 9! . . 7, . . 8 . . . 10! . | . . 5, . 8! . . . 7 . . 9, . . 5 .'],
  ['White silence', 1, '0+5 . 9, . | 1+6 . 8, 10,'],
  ['Snow bells', 4, '7+10! . 9 8 . 7 7+10! . 9 8 9 7 | 6+9! . 8 7 . 5 6+9! . 8 7 8 5'],
  ['Footprints', 3, '0! 4, 1 5, 0! 4, 2 6, | 0! 5, 1 6, 2! 7, 1 5,'],
  ['Crystal lattice', 5, '5! 8 7 10 5 8 7 9 4! 8 6 9 4 7 6 8 | 5! 9 7 10 5 9 7 8 3! 7 5 8 3 7 5 6'],
  ['Last flakes', 3, '10 . 9, . 8 . . 7, | 5 . 7, . 4 . . 0,']]],
 ['FJORD', [
  ['Fjord', 4, '0! 1 2 4 5 7 5! 4 2 4 2 1 | 0! 1 2 4 6 7 8! 7 6 4 2 1'],
  ['Deep water', 4, '0! 1 2 1 2 3 2! 1 2 4 2 1 | 0! 1 2 1 3 4 5! 4 3 2 1 2'],
  ['Tide', 6, '0! 1 2 3 4 5 6! 5 4 3 2 1 0 2 3 4 5 6 7! 6 5 4 3 2 | 1! 2 3 4 5 6 7! 6 5 4 3 2 1 3 4 5 6 7 8! 7 6 5 4 3'],
  ['Long swell', 4, '0! . 2 4 . 5 7! . 5 4 . 2 | 0! . 2 5 . 7 8! . 7 5 . 4'],
  ['Slack water', 3, '0! 2 4 2 5 4 2 1, | 0! 2 5 2 6 5 4 2,'],
  ['Ferryman', 4, '0! 4 5 1 4 5 2! 4 5 1 4 5 | 0! 4 6 1 4 6 2! 5 7 1 5 6'],
  ['Waterfall', 5, '0! 10 9 8 10 9 8 7! 9 8 7 5 8 7 5 4 | 1! 10 9 8 9 8 7 6! 8 7 6 5 7 6 5 4'],
  ['Undertow', 5, '0! . 1 2 . 4 1 . 2! 5 . 4 2 . 1 . | 0! . 1 3 . 5 1 . 2! 6 . 5 3 . 1 .'],
  ['Mirror lake', 5, '0! 4 5 7 . 7, 5, 4, 1! 5 6 8 . 8, 6, 5, | 2! 5 7 9 . 9, 7, 5, 1! 4 6 7 . 7, 6, 4,'],
  ['Rowing home', 4, '0! . 1 2 . . 0! . 1 3 . . | 0! . 1 4 . . 2! . 4 5 4 2'],
  ['Skerries', 5, '0! 5 . 4 7 . 5 8! . 7 5 . 4 5 2 . | 1! 6 . 5 7 . 6 9! . 7 6 . 5 4 2 .'],
  ['Gulls', 5, '0 . 7 8 10! . . 9, . 8 . 7 8! . . . | 1 . 6 7 9! . . 8, . 7 . 6 7! . 5, .'],
  ['Ebb', 4, '7! 5 4 5 4 2 4! 2 1 2 1 0 | 8! 7 5 7 5 4 5! 4 2 4 2 1']]],
 ['CELTIC DANCES', [
  ['Jig', 4, '0+5! . 6 7 6 5 0+7! . 5 6 5 4 | 0+5! 5^ 6 7 8 7 1+6! . 5 4 3 4'],
  ['Reel', 5, '0+5! 4 5 6 7! 5 6 5 1+4! 5 6 7 8! 7 6 5 | 0+7! 6 5 6 5! 4 3 4 1+5! 6 7 5 6! 4 5 4'],
  ['Slip jig', 4, '0+7! . 5 6 . 4 5! 6 7 5 . 4 | 0+8! . 7 6 . 5 4! 5 6 5 . 3'],
  ['Hornpipe', 4, '0+5! . 6 7 . 5 1+8! . 7 6 . 5 | 0+6! . 5 4 . 6 2+7! . 7, 7 . .'],
  ['Strathspey', 5, '0+5! 7 . . 6 . . 5 1+7! 8 . . 6 . . 4 | 0+5! 7 . . 8 . . 7 2+6! 4 . . 5 . . .'],
  ['Polka', 5, '0! . 5 6 1! . 7 . 0! . 7 6 1! . 5 . | 0! . 6 7 1! . 8 . 2! . 6 5 1! . 4 .'],
  ['Harvest home', 5, '0+7! . 7 8 7 5 4 5 1+6! . 6 7 6 4 3 4 | 0+5! 6 7 8 9! 8 7 6 1+7! 5 6 4 5 . . .'],
  ['Butterfly', 4, '0+7! . 6 5 6 7 1+8! . 7 5 . . | 0+7! . 6 5 6 4 1+5! . 4 3 . .'],
  ['Highland snap', 5, '0+7! 5 . . 8! 7 . . 1+6! 4 . . 7! 6 . . | 0+5! 7 . . 9! 8 . . 1+7! 5 . . 5 . . .'],
  ['Rolling jig', 4, '0! 4 5 6! 5 4 1! 5 6 7! 6 5 | 0! 5 6 7! 6 5 2! 4 5 6! 5 4'],
  ['Stone circle', 4, '0+4! . . 5 6 . 0+7! . . 6 5 . | 1+4! . . 6 7 . 0+5! . . 4 3 .'],
  ['March of clans', 5, '0+1! . . 5 0+1 . 5 6 0+1! . . 7 0+1 . 6 5 | 0+1! . . 6 0+1 . 6 7 0+2! . 8 7 5! . 5 .'],
  ['Fairy reel', 5, '7! 8 7 5 6 7 5 4 7! 8 9 10 9! 7 8 7 | 0+6! 7 6 4 5 6 4 3 1+7! 6 5 4 5! . 7 .']]],
 ['LYRES', [
  ['Skald', 5, '0+1! . . 4 5 . 4 . 0+1! . . 5 6 . 4 . | 0+1! . . 6 7 . 5 . 0+2! . 5 4 3 . 4 .'],
  ['Tagelharpa', 5, '0+1! 0, 4 0, 5! 4 0, 4 0+1! 0, 5 0, 6! 5 0, 4 | 0+1! 0, 5 0, 7! 6 0, 5 0+1! 0, 4 0, 3! 4 0, 0,'],
  ['Longship oars', 3, '0+1! . 0 2 0+1! . 3 2 | 0+1! . 0 2 0+2! . 4 3'],
  ['Shield wall', 5, '0+1! . 0+1, 0+1, 0+1! . 2 . 0+1! . 0+1, 0+1, 3! . 2 . | 0+1! . 0+1, 0+1, 0+1! . 3 . 0+1! . 4 3 2! . 1 .'],
  ['Mead hall', 4, '0! 2+4 2+4, 1! 2+4 2+4, 0! 3+5 3+5, 1! 2+4 2+4, | 0! 2+5 2+5, 1! 3+5 3+5, 0! 4+6 4+6, 1! 2+4 .'],
  ['Halling', 4, '0+5! . 5 7! . . 1+6! . 6 8! . . | 0+7! . 7 9! . 8 1+7! 6 5 4! . .'],
  ['Springar', 4, '0+4! . 5 6 . 5! . 7 6 . 5 . | 0+6! . 7 8 . 7! . 6 5 . 4 .'],
  ['Kantele', 5, '4! 5 6 7 5 6 7 8! 6 7 8 9 7 8 6 5 | 4! 6 5 7 6 8 7 9! 8 7 6 5 6 5 4 3'],
  ['Bone flute', 5, '0+7! . . . 8 7 5 . 0+6 . . . 5 6 7! . | 0+8! . . . 9 8 7 . 0+5 . . . 4, . . .'],
  ['Forge', 5, '0! . 7+8! . 0 0 5 . 0! . 7+8! . 0 5 4 . | 0! . 7+9! . 0 0 6 . 0! 0 8+9! . 6 5 4 .'],
  ['Berserker', 5, '0! 0 0 4 0! 0 5 0 0! 0 6 0 5! 4 0 4 | 0! 0 0 5 0! 0 6 0 0! 0 7 0 6! 5 4 5'],
  ['Wolf run', 6, '0! 4 5 0 4 5 0! 4 6 0 4 6 1! 5 7 1 5 7 1! 5 6 1 4 5 | 0! 5 7 0 5 7 0! 5 8 0 5 8 1! 6 8 1 6 8 2! 5 7 2 4 6'],
  ['Funeral pyre', 1, '0+1+2! . 4 5, | 0+1+2! . 5 3,']]],
 ['HEARTH', [
  ['Hearth', 4, '0+7! 4 5 2 4 5 0+8 5 6 2 5 6 | 1+9! 5 7 2 5 7 0+7 4 5 2 4 5,'],
  ['Cradle song', 4, '0 . 5 4 . 5 1 . 6 4 . 6 | 0 . 7 5 . 7 1 . 6 4 . 5'],
  ['Embers', 3, '0 4, 5 4, 2 4, 5 . | 1 4, 6 4, 2 5, 7 .'],
  ['Wool and candle', 5, '0 . 4 5 . 7 . 5 2 . 4 6 . 4 . . | 1 . 4 6 . 8 . 6 2 . 5 7 . 5 . .'],
  ['Grandmother', 4, '0+5! . 4, 5 . 4, 1+7! . 5, 7 . 5, | 0+8! . 7, 5 . 4, 1+5! . 4, 4 . .'],
  ['Winter letter', 5, '0! . . 4 . . 5 . 7! . 5 . 4 . 2 . | 0! . . 5 . . 7 . 8! . 7 . 5 . 4 .'],
  ['Yule', 4, '0+7! . 7, 8 . 7, 2+9! . 8, 7 . 5, | 1+8! . 8, 7 . 6, 0+7! . 5, 7 . .'],
  ['Kettle', 5, '0! 5, 4, 5, 2 5, 4, 5, 1! 6, 4, 6, 2 6, 4, 6, | 0! 7, 5, 7, 2 7, 5, 7, 1! 6, 5, 6, 2 5, 4, 3,'],
  ['Old photograph', 3, '0! 5 4 7 5 8, 7 5, | 1! 6 4 7 6 9, 7 6,'],
  ['Frosted window', 4, '0 4 7 10! . 9, 0 5 8 9! . 7, | 1 4 6 9! . 8, 2 5 7 8! . 5,'],
  ['Waltz of snow', 4, '0! 4+5, 4+5, 1! 4+6, 4+6, 2! 5+7, 5+7, 1! 4+6, 4+5, | 0! 5+7, 5+7, 1! 6+8, 6+8, 2! 5+8, 5+7, 0! 4+5, .'],
  ['Moonlit window', 4, '0+7! 3 4 5 3 4 0+7 3 4 5 3 4 | 1+8! 3 4 6 3 4 1+9 4 5 7 4 5'],
  ['Homecoming', 5, '0! 4 5 7! . 5 4 5 1! 5 6 8! . 6 5 6 | 2! 5 7 9! . 8 7 5 0+7! . 5 4 2 . . .']]],
 ['SAGA', [
  ['Saga', 5, '0! 2 3 2 4 2 3 2 5! 2 3 2 4 2 3 2 | 0! 2 3 2 4 2 3 2 6! 2 5 2 4 2 3 2'],
  ['Ride north', 6, '0! 4 4 5 4 4 0! 4 4 6 4 4 0! 4 4 7 4 4 1! 5 5 6 5 5 | 0! 5 5 7 5 5 0! 5 5 8 5 5 1! 6 6 8 6 6 2! 5 5 7 5 5'],
  ['Siege', 5, '0! 0 2 0 0! 2 0 2 0! 0 3 0 0! 3 0 2 | 0! 0 4 0 0! 4 0 3 0! 0 5 0 4! 3 2 1'],
  ['Hero returns', 5, '0+2! . . 4 5 . . 7! . . 5 4 5! . . . | 1+4! . . 5 6 . . 8! . . 7 6 7! . . .'],
  ['Frozen throne', 4, '0+2+4! . . . 5 7 0+2+5! . . . 7 8 | 1+4+6! . . . 7 9 0+2+4! . . 5 4 2'],
  ['Pursuit', 5, '0! 4 2 4 5 2 4 2 0! 5 2 5 6 2 5 2 | 0! 6 4 6 7 4 6 4 1! 7 5 7 8! 5 7 5'],
  ['Storm front', 6, '0! 2 4 5 4 2 0! 2 4 6 4 2 0! 3 5 7 5 3 0! 4 6 8 6 4 | 1! 4 6 8 6 4 1! 4 6 9 6 4 2! 5 7 10 7 5 2! 5 7 9 7 5'],
  ['Pulse of ice', 5, '4! 4, 4, 5! 4, 4, 6! 4, 4, 5! 4, 4, 7! 4, 6! 4, | 5! 5, 5, 6! 5, 5, 7! 5, 5, 6! 5, 5, 8! 5, 7! 5,'],
  ['Mountain pass', 5, '0! 2 4 2 5 4 2 4 7! 5 4 5 2 4 2 1 | 0! 2 5 2 6 5 2 5 8! 6 5 6 4 5 4 2'],
  ['The oath', 3, '0+2! . 4 . 5! . 4 2 | 0+2! . 5 . 7! . 5 4'],
  ['Eagle', 5, '0! 2 4 5 7 8 10! . . . 8 7 8! . . . | 1! 2 4 6 7 9 10! . . . 9 7 6! . 5 4'],
  ['Clockwork giant', 5, '0! . 5 0, . 5 1! . 6 1, . 6 2! . 5 . | 0! . 7 0, . 7 1! . 6 1, . 6 2! 5 4 .'],
  ['End of the world', 7, '0! 2 4 2 5 2 4 2 6 2 4 2 5 2 4 2 0! 3 5 3 6 3 5 3 7 3 5 3 6 3 5 3 | 1! 4 6 4 7 4 6 4 8 4 6 4 7 4 6 4 2! 5 7 5 8 5 7 5 10 5 7 5 8! 7 5 4']]],
 ['MYTHS', [
  ['Kulning', 5, '0 . 8! . 9 10 . . . . 8, . 9, 10, . . | 1 . 7! . 8 9 . 8 . . 7, . 8, 9, . 8,'],
  ['Runes', 3, '0! 4 5 2 5 6 3 7! | 0! 5 6 2 6 7 4 8!'],
  ['World tree', 6, 'r . . . . . . 5 7 . 8 . r . . . . . . 6 8 . 9 . | r . . . . . . 7 8 . 10 . R . . . . 4 5 . 4 . 2 .'],
  ['Norns', 4, '0! 5 . 1 6 . 2! 7 . 1 8 . | 0! 7 . 1 6 . 2! 5 . 1 4 .'],
  ['Avalanche', 5, '0! 5 7 8 . 7 5 4 0! 4 5 7 g . . . | 0! 6 8 9 . 8 6 5 1! 5 6 8 g . . .'],
  ['Valkyries', 4, 'r . 5 7! . 5 r . 7 8! . 7 | r . 8 9! . 8 10! 9 8 7 5 4'],
  ['Well of voices', 5, '7! . . 7, . . 7, . 5! . . 5, . . 4, . | 8! . . 8, . . 8, . 6! . . 6, . . 5, .'],
  ['Bifrost', 6, '0! 1 2 3 4 5 6 7 8 9 10 . 10! 9 8 7 6 5 4 3 2 1 0 . | 1! 2 3 4 5 6 7 8 9 10 9 . 9! 8 7 6 5 4 5 6 7 8 9 .'],
  ['Selkie', 4, '0 . 4 7 5^ 5 1 . 5 8 7 5 | 2 . 5 9 8 7 1 . 4 7 5 4'],
  ['Will-o-wisp', 5, '. 9! . . 7, . 8 . . 10! . . 9, . 7 . | 0 8! . . 5, . 7 . . 9! . . 8, . 5 .'],
  ['Stave bells', 3, '0+8! . 7 . 9 . 7, . | 1+7! . 6 . 8 . 5, .'],
  ['Raven', 5, 'R . . . 4 5, . . R . . . 5 6, . 4 | R . . . 5 7, . . r . . . 7! 5 4 2'],
  ['Harp of Bragi', 4, 'r . . 7 8 10 R . . 5 4 2 | r . . 6 7 9 0! 4 5 7 g .']]]
];
var WA_FIGG = /*FIGG*/[1.1,1.11,1.08,0.98,1.3,1.06,1.18,0.98,1.15,1,1.06,1.1,1.04,1.62,1.53,1.17,1.75,1.28,1.24,1,1.62,1.12,1.33,0.92,1.14,1.82,0.94,0.9,0.91,1.01,0.94,0.93,1.12,0.97,1.05,0.96,1.06,1.4,1.03,0.94,0.89,1.03,0.98,1.02,0.92,0.97,0.98,1,0.94,0.98,0.88,1.07,0.92,0.92,0.81,0.87,0.83,0.97,1.04,1.12,1.11,1.03,1.02,0.93,0.67,0.95,1.16,1.19,1.2,0.98,1.18,1.06,1.02,1.03,1.17,0.92,0.94,0.99,0.96,0.9,0.94,1.01,0.85,0.94,0.91,1.17,0.95,0.92,1.1,1.03,0.95,1.5,0.99,1.21,1,1.01,1.1,1.68,0.96,1.15,1.68,1.1,1.28,1.1]/*ENDFIGG*/; // strength of each figure, so that the sparse and the high ones are not lost
var WA_FIGS = []; // [name, natural flow, steps in a bar, bars: steps: [kind (0 note, 1 strum up, 2 strum down, 3 glissando), rung, strength, neighbour, steps held]]
(function () {
  for (var c = 0; c < WA_FIGCAT.length; c++) for (var i = 0; i < WA_FIGCAT[c][1].length; i++) {
    var F = WA_FIGCAT[c][1][i], B = F[2].split(' | '), bars = [], j, q, a, k, h, st, m, x, v, ev, n = 0;
    for (j = 0; j < B.length; j++) { a = B[j].split(' '); n = a.length; st = [];
      for (q = 0; q < n; q++) { ev = []; h = 1; while (q + h < n && a[q + h] === '.') h++;
        if (a[q] !== '.') { m = a[q].split('+'); v = a[q].indexOf('!') > 0 ? 2 : a[q].indexOf(',') > 0 ? 0 : 1; for (k = 0; k < m.length; k++) { x = m[k]; if (x.charAt(0) === 'r') ev.push([1, 0, v, 0, h]); else if (x.charAt(0) === 'R') ev.push([2, 0, v, 0, h]); else if (x.charAt(0) === 'g') ev.push([3, 0, v, 0, h]); else ev.push([0, parseInt(x, 10), v, x.indexOf('^') > 0 ? 1 : 0, h]); } }
        st.push(ev); }
      bars.push(st); }
    WA_FIGS.push([F[0], F[1], n, bars]);
  }
})();
// WaveAurora DSP engine (from TripperNoiser). Runs in an AudioWorklet (or a ScriptProcessor fallback).
// Plain ES5, float state arrays, LCG random numbers: written to be ported line by line to C++.
// Curve reading, trigger detector, SVF and band split come from the TripperShaper engine.
var WA_TEX = ['angels', 'monks', 'throat', 'kulning', 'breath', 'whisper', 'violins', 'cellos', 'harp', 'drum', 'wind', 'rain', 'ice', 'fire', 'input', 'fiddle', 'flute', 'horns', 'pipes', 'bells', 'dulcimer', 'glass', 'sea'];
function waTonal(t) { return t < 4 || (t > 5 && t < 9) || (t > 14 && t < 22); }
function waArps(t) { return t < 2 || t === 6 || t === 7 || (t > 14 && t < 22); }
// bells: ratio, level, ring of eight partials. A church bell, then a bar of bright metal
var WA_BELL = [[0.5, 0.55, 1.6, 1, 0.8, 1, 1.189, 0.3, 0.8, 1.5, 0.22, 0.6, 2, 1, 0.55, 2.52, 0.22, 0.35, 3.01, 0.35, 0.28, 4.17, 0.25, 0.18], [0.501, 0.05, 1, 1, 1, 1.3, 1.002, 0.5, 1.2, 2.76, 0.35, 0.5, 3, 0.25, 0.5, 4, 0.3, 0.4, 5.4, 0.3, 0.25, 8.93, 0.16, 0.12]];
var WA_N = 513, WA_L = 4, WA_V = 6, WA_G = 36, WA_P = 5; // curve table, layers, notes, grains per layer, players per note
var WA_CURVES = ['A', 'G', 'T', 'P'];
// semitones of the seven degrees of each scale
var WA_SCALE = [[0, 2, 3, 5, 7, 8, 10], [0, 2, 3, 5, 7, 9, 10], [0, 1, 3, 5, 7, 8, 10], [0, 2, 4, 5, 7, 9, 11], [0, 2, 4, 6, 7, 9, 11], [0, 2, 4, 5, 7, 9, 10], [0, 2, 3, 5, 7, 8, 11]];
// chords, in degrees above the root
var WA_CHORD = [[0], [0, 4, 7], [0, 2, 4], [0, 1, 4], [0, 3, 4], [0, 2, 4, 6], [0, 4, 7, 8], [0, 2, 4, 6, 8]];
// formants U O A E I: frequency, level, bandwidth. High voices, then low voices
var WA_FH = [[325, 1, 60, 700, 0.2, 80, 2700, 0.03, 170, 3800, 0.015, 180, 4950, 0.004, 200], [450, 1, 70, 800, 0.32, 80, 2830, 0.085, 110, 3800, 0.08, 130, 4950, 0.01, 135], [800, 1, 90, 1150, 0.55, 100, 2900, 0.09, 130, 3900, 0.12, 140, 4950, 0.02, 150], [400, 1, 65, 1900, 0.17, 100, 2800, 0.18, 120, 3600, 0.05, 150, 4950, 0.01, 200], [290, 1, 60, 2140, 0.27, 90, 2950, 0.1, 100, 3900, 0.08, 120, 4950, 0.02, 120]];
var WA_FL = [[320, 1, 50, 600, 0.14, 80, 2400, 0.03, 100, 2675, 0.04, 120, 2950, 0.02, 120], [400, 1, 50, 750, 0.3, 80, 2400, 0.09, 100, 2600, 0.1, 120, 2900, 0.02, 120], [600, 1, 65, 1040, 0.45, 75, 2250, 0.35, 110, 2450, 0.32, 120, 2750, 0.1, 130], [400, 1, 50, 1620, 0.25, 80, 2400, 0.33, 100, 2800, 0.25, 120, 3100, 0.12, 120], [270, 1, 60, 1750, 0.06, 90, 2600, 0.16, 100, 3050, 0.09, 120, 3340, 0.04, 120]];
var WA_BODY = [[290, 1, 90, 480, 0.8, 120, 1050, 0.6, 300, 2600, 0.75, 800], [105, 0.9, 40, 220, 1, 70, 420, 0.7, 150, 1500, 0.5, 600]]; // violins, cellos
var WA_DT = [0, 1, -1.13, 0.52, -0.61], WA_PAN = [0, -0.8, 0.8, 0.42, -0.45];
var WA_HIT = [1, 0.12, 0.3, 0.22, 0.55, 0.16, 0.62, 0.3, 0.85, 0.14, 0.42, 0.5, 0.7, 0.2, 0.58, 0.36]; // how early each 16th joins the drum pattern
// level calibration: gain for p1 = 0, 0.5, 1 (rows) and p2 = 0, 0.5, 1 (columns)
var WA_CAL = /*CAL*/[[0.22,0.283,0.393,0.528,0.678,0.831,0.253,0.326,0.45],[0.369,0.339,0.246,0.734,0.669,0.436,0.3,0.267,0.19],[0.0606,0.0727,0.0872,0.111,0.131,0.155,0.177,0.213,0.249],[0.0886,0.166,0.121,0.0884,0.163,0.119,0.0882,0.151,0.115],[1.19,0.78,0.472,1.15,0.783,0.485,1.2,0.778,0.471],[2.41,2.38,2.24,1.59,1.57,1.48,1.02,1,0.945],[0.219,0.309,0.466,0.174,0.245,0.369,0.167,0.235,0.354],[0.163,0.228,0.348,0.145,0.203,0.309,0.142,0.199,0.303],[0.889,0.774,0.758,0.434,0.379,0.374,0.325,0.283,0.285],[0.523,0.599,0.697,0.257,0.29,0.355,0.219,0.232,0.257],[0.896,0.84,0.85,1.13,1.06,1.09,0.711,0.633,0.623],[1.39,1.39,1.39,1.17,1.15,0.954,0.615,0.415,0.332],[null,1.76,1.27,0.779,0.962,0.85,0.479,0.441,0.458],[1.22,1.18,0.465,1.04,1.05,0.44,0.846,0.809,0.431],[1,1,1,1,1,1,1,1,1],[0.389,0.294,0.12,0.355,0.272,0.113,0.346,0.267,0.112],[0.237,0.237,0.237,0.285,0.285,0.285,0.342,0.342,0.342],[0.255,0.267,0.312,0.159,0.168,0.205,0.125,0.132,0.159],[0.264,0.252,0.241,0.17,0.162,0.157,0.102,0.0974,0.0952],[0.346,0.313,0.307,0.388,0.351,0.343,0.323,0.298,0.294],[0.325,0.241,0.255,0.293,0.218,0.229,0.276,0.207,0.215],[0.133,0.134,0.131,0.132,0.132,0.13,0.127,0.128,0.126],[1.46,0.814,0.46,0.761,0.607,0.414,0.537,0.484,0.38]]/*END*/;
var WA_HV = 28, WA_FLOW = [0.5, 1, 1.5, 2, 3, 4, 6, 8]; // harp: strings, notes per beat
var WA_BG = [1, 2, 1.4, 1.5]; // make-up of the All / Low / Mid / High bands

function WAEngine(sr, post) {
  // every property exists from the start, so that the browser keeps the engine in its fast form
  this.att = 0.1; this.cF = 0.1; this.cS = 0.1; this.cR = 0.1; this.dmp = 0.1; this.gld = 0.1; this.eL = 0; this.eR = 0; this.wx = 0;
  this.sr = sr; this.post = post; this.bpm = 120; this.playing = false; this.pos = 0; this.clock = 0;
  this.g = { inG: 1, dry: 1, noise: 1, outG: 1, thr: 0.06, react: 0.12, xlo: 200, xhi: 2500, heat: 0, breathe: 0, bcyc: 8, morph: 0, key: 9, scale: 1, chord: 1, lead: 1, input: -1, root: 57, cutoff: 20000, reso: 0, fall: 1 };
  this.flt = { s: new Float32Array(8), lc: Math.log(20000), k: 0.765, on: 0, all: 1, up: 1, c: 0 }; // general filter
  this.seed = 22222; this.size = sr > 100000 ? 16384 : sr > 50000 ? 8192 : 4096; this.mask = this.size - 1;
  this.L = [];
  for (var i = 0; i < WA_L; i++) this.L.push(this.newLayer(i));
  this.V = [];
  for (i = 0; i < WA_V; i++) this.V.push({ note: -1, gate: 0, vel: 0, age: 0, f: 110 });
  this.held = 0; this.age = 0;
  this.ef = 0; this.es = 0; this.hold = 0; this.trigs = 0;
  this.env = new Float32Array(4); this.fol = new Float32Array(4); this.xi = new Float32Array(16);
  this.cLo = new Float32Array(3); this.cHi = new Float32Array(3);
  this.relF = Math.exp(-1 / (0.03 * sr)); this.slowC = 1 - Math.exp(-1 / (0.25 * sr));
  this.oL = 0; this.oR = 0; this.bp = 0; this.dc = new Float32Array(4);
  this.brv = 1; this.pl = new Float32Array(WA_P); this.pr = new Float32Array(WA_P); this.oc = new Int32Array(5); this.nc = 1;
  for (i = 0; i < WA_P; i++) { this.pl[i] = Math.cos((WA_PAN[i] + 1) * 0.78539816); this.pr[i] = Math.sin((WA_PAN[i] + 1) * 0.78539816); }
  this.inp = new WAInput(sr, this); this.chn = new WAChannel(sr); this.file = new WAFile(sr); this.iL = 0; this.iR = 0; this.ch = new Float32Array(WA_V); this.cn = 1; this.cv = new Float32Array(WA_V); this.bt = 0; this.lad = new Float32Array(20); this.ln = 0; this.pc = new Float32Array(WA_V); this.ec = 0; this.en = new Float32Array(24); this.ev = new Float32Array(24); this.et = new Float32Array(24); this.ed = new Float32Array(24);
  // FX rack: the noise bus (or the whole mix) through WaveTape and WaveSky. f = fade in / out of each machine
  this.fx = { to: 0, order: 0, tape: { e: new TNTape(sr), on: false, f: 0, re: false, used: false, next: null }, sky: { e: new TNSky(sr), on: false, f: 0, re: false, used: false, next: null } };
  this.bl = new Float32Array(128); this.br = new Float32Array(128); this.cl = new Float32Array(128); this.cr = new Float32Array(128); this.wl = new Float32Array(128); this.wr = new Float32Array(128);
  this.nm = 8 + WA_L * 8 + 5; this.mb = new Float32Array(this.nm); this.bc = 0;
  this.setX(); this.setG();
}

WAEngine.prototype.newLayer = function (i) {
  var n = this.size, L = { i: i, on: false, tex: 0, lev: 0.5, pan: 0, p1: 0.5, p2: 0.5, cut: 0.7, tamt: 0, width: 1,
    tuned: 0, ring: 0.5, pitch: 0, pamt: 0, pq: false, rel: 0.3, atk: 0.05, dec: 0.5, sus: 1, res: 0, lfr: 4, lfs: 0, lfp: 0, lff: 0, lfa: 0, lfph: 0, lfv: 0, lfz: 0, rg: 1, vd: new Float32Array(WA_V), vs: new Float32Array(WA_V), vn: new Float32Array(WA_V), ge: 1, gsm: 1, gst: 0, nk: 0, follow: 0, depth: 1, smc: 0, chaos: 0, band: 0, keys: false,
    mode: 0, rate: 4, hz: 1, src: 0, g1: 0, g2: 0, chk: 0, cha: 1, q1: 0.5, q2: 0.5, gv: 0.5, ef: 0, es: 0, eh: 0, sf: 0, pvl: 0,
    A: new Float32Array(WA_N), G: new Float32Array(WA_N), T: new Float32Array(WA_N), P: new Float32Array(WA_N), A2: new Float32Array(WA_N), G2: new Float32Array(WA_N), T2: new Float32Array(WA_N), P2: new Float32Array(WA_N),
    ph: 0, fph: 0, cyc: -1, trigClock: -1e12, fired: false, rnd: new Float32Array(9), val: 0, tv: 0.5, pv: 0.5, gate: 0,
    s: new Float32Array(80), op: new Float32Array(WA_V * WA_P), oi: new Float32Array(WA_V * WA_P), vp: new Float32Array(WA_V * WA_P), od: new Float32Array(WA_V * WA_P), sn: new Float32Array(WA_V), sc: new Float32Array(WA_V), sg: new Float32Array(WA_V), sfq: new Float32Array(WA_V), step: -1, hn: 0, held: 0, nt: -1, fd: 1, root: 0, lr: 0, damp: 0, atc: 0.001, k: new Float32Array(64), cnt: i * 4, xs: new Float32Array(16), fs: new Float32Array(4), fk: new Float32Array(3),
    ga: new Float32Array(WA_G), gp: new Float32Array(WA_G), gf: new Float32Array(WA_G), gd: new Float32Array(WA_G),
    gw: new Float32Array(WA_G), gl: new Float32Array(WA_G), gr: new Float32Array(WA_G), gq: new Float32Array(WA_G), gi: 0, gz: 0,
    dl: new Float32Array(2048), dw: 0, pat: new Float32Array(1024), pi: 0,
    cl: [], cr: [], w: 0, dt: new Float32Array(WA_V), d: new Float32Array(WA_V), g: new Float32Array(WA_V),
    zl: new Float32Array(WA_V), zr: new Float32Array(WA_V), hl: new Float32Array(WA_V), hr: new Float32Array(WA_V), hc: new Float32Array(WA_V), ve: new Float32Array(WA_V), gd2: 0, f: 110, ratio: 1,
    dcc: 0.1, aac: 0.1, arc: 0.1, lfn: 0, rv: null, ryt: 1, ryd: 3, rys: 0.6, ryo: 0.6, rym: 0, rmx: 0, ru: false, rk: 0, rn: 0, rc: 0, rs: '', ri: new Float32Array(64), rj: new Float32Array(64), ro: new Float32Array(64), rq: new Float32Array(64), rx: new Float32Array(64), ry: new Float32Array(64), ru1: new Float32Array(32), ru2: new Float32Array(32), rw: 0, rv1: 0, fig: null, vry: 0, vb: -1, vsh: 0, vl: 3, shf: 0, solo: -1, kk: new Uint8Array(WA_V), osg: new Float32Array(WA_V), osn: new Float32Array(WA_V), wv: new Float32Array(WA_V), age: new Float32Array(WA_V), gcr: new Float32Array(WA_V), gct: new Float32Array(WA_V), fq: new Float32Array(WA_V), bx: new Float32Array(64), by: new Float32Array(64), bc: new Float32Array(64), bs: new Float32Array(64), bd: new Float32Array(64), bg: new Float32Array(16), bn: 0, bl8: new Float32Array(8), sf5: new Float32Array(5), arp: 0, av: 0, ar: 5, aon: false, aj: 0, asg: new Float32Array(WA_V), asn: new Float32Array(WA_V), avd: new Float32Array(WA_V), avt: new Float32Array(WA_V), aqn: new Float32Array(24), aqt: new Float32Array(24), aqv: new Float32Array(24), aqd: new Float32Array(24), aac0: 0.6, asw: 0, aoc: 0, dyt: 0.75, dyf: 0.4, dyo: 0.5, dys: 0.8, dym: 0, yl: null, yr: null, yz: new Float32Array(4), yp: 0, yd: 0, yt: 0, yc: 0, yk: 0.3, yx: 0, yf: 0, ys: 0, yw: 0, ho: 0, hr0: -1, bend: 1, hs: [], hw: new Int32Array(WA_HV), hn0: new Float32Array(WA_HV), hf: new Float32Array(WA_HV), hg: new Float32Array(WA_HV), hz1: new Float32Array(WA_HV), hx: new Float32Array(WA_HV), ha: new Float32Array(WA_HV), he: new Float32Array(WA_HV), hpl: new Float32Array(WA_HV), hpr: new Float32Array(WA_HV), hd: new Float32Array(WA_HV), hi: new Int32Array(WA_HV), hq0: new Float32Array(WA_HV), hq1: new Float32Array(WA_HV), hq2: new Float32Array(WA_HV), hq3: new Float32Array(WA_HV), ht: new Float32Array(WA_HV), hwt: new Int32Array(WA_HV), hdm: new Uint8Array(WA_HV), hal: new Int32Array(WA_HV), hct: 0, hr1: -1, hbd: false, nn1: false,
    cal: 1, msq: 0, tL: 0, tR: 0, relc: 0 };
  for (var v = 0; v < WA_V; v++) { L.cl.push(new Float32Array(n)); L.cr.push(new Float32Array(n)); L.dt[v] = L.d[v] = 400; }
  for (v = 65536; v < this.sr * 2.6;) v *= 2; L.yl = new Float32Array(v); L.yr = new Float32Array(v);
  for (v = 0; v < WA_HV; v++) L.hs.push(new Float32Array(n >> 1));
  for (v = 0; v < 1024; v++) L.pat[v] = this.rand();
  L.A.fill(1); L.G.fill(0.5); L.T.fill(0.5); L.P.fill(0.5); L.A2.fill(1); L.G2.fill(0.5); L.T2.fill(0.5); L.P2.fill(0.5);
  for (v = 0; v < WA_V * WA_P; v++) { L.op[v] = this.uni(); L.vp[v] = this.uni(); }
  return L;
};

WAEngine.prototype.rand = function () { this.seed = (this.seed * 1664525 + 1013904223) | 0; return this.seed / 2147483648; };
WAEngine.prototype.uni = function () { return (this.rand() + 1) * 0.5; };

WAEngine.prototype.coef = function (c, o, fc, k) {
  var f = Math.min(Math.max(fc, 10), this.sr * 0.45), g = Math.tan(Math.PI * f / this.sr);
  c[o] = 1 / (1 + g * (g + k)); c[o + 1] = g * c[o]; c[o + 2] = g * c[o + 1];
};
WAEngine.prototype.setX = function () {
  this.coef(this.cLo, 0, this.g.xlo, 1.41421356); this.coef(this.cHi, 0, this.g.xhi, 1.41421356);
};
WAEngine.prototype.setG = function () {
  var h = this.g.heat; this.hk = 1 + h * h * 40; this.hg = 0.16 / Math.tanh(0.16 * this.hk);
  this.relE = Math.exp(-1 / (this.g.react * this.sr));
};
// Cytomic TPT state-variable filter. Returns lowpass; band in this.bp.
WAEngine.prototype.svf = function (st, o, x, a1, a2, a3) {
  var ic1 = st[o], ic2 = st[o + 1], v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
  st[o] = 2 * v1 - ic1; st[o + 1] = 2 * v2 - ic2; this.bp = v1; return v2;
};
// general filter, one side: 24 dB per octave low-pass. The resonance damps itself as it gets loud, so it sings without exploding
WAEngine.prototype.vcf = function (st, o, x, g, k) {
  var a = 1 / (1 + g * (g + 1.848)), v3 = x - st[o + 1], v1 = a * st[o] + g * a * v3, v2 = st[o + 1] + g * a * st[o] + g * g * a * v3, d;
  st[o] = 2 * v1 - st[o]; st[o + 1] = 2 * v2 - st[o + 1]; x = v2;
  d = st[o + 2]; k += 0.6 * d * d / (1 + d * d); a = 1 / (1 + g * (g + k));
  v3 = x - st[o + 3]; v1 = a * d + g * a * v3; v2 = st[o + 3] + g * a * d + g * g * a * v3;
  st[o + 2] = 2 * v1 - d; st[o + 3] = 2 * v2 - st[o + 3]; return v2;
};
WAEngine.prototype.lp4 = function (st, o, x, c) {
  return this.svf(st, o + 2, this.svf(st, o, x, c[0], c[1], c[2]), c[0], c[1], c[2]);
};
WAEngine.prototype.hp4 = function (st, o, x, c) {
  var lp = this.svf(st, o, x, c[0], c[1], c[2]), h = x - 1.41421356 * this.bp - lp;
  lp = this.svf(st, o + 2, h, c[0], c[1], c[2]); return h - 1.41421356 * this.bp - lp;
};

/* ---------- triggers and notes ---------- */
// kind: 0 = MIDI, 1 = audio transient, 2 = TRIG button (every layer), 3 + n = layer n fired
// layer.src: 0 = MIDI, 1 = audio, 2 = both, 3 + n = another layer
WAEngine.prototype.trigger = function (kind) {
  var hit = false;
  for (var i = 0; i < WA_L; i++) {
    var L = this.L[i];
    if (L.on && L.mode >= 2 && (kind === 2 || (L.src === 2 && kind < 2) || L.src === kind)) { L.trigClock = this.clock; L.cyc = -1; L.fired = true; hit = true; }
  }
  if (hit) this.trigs++;
};
WAEngine.prototype.noteOn = function (n, vel) {
  var b = -1, i, v;
  for (i = 0; i < WA_V; i++) if (this.V[i].note === n) { b = i; break; }
  if (b < 0) { // free voice first, then the oldest released one, then the oldest one
    var best = 1e18;
    for (i = 0; i < WA_V; i++) { v = this.V[i]; var sc = v.age + (v.gate ? 1e12 : 0); if (sc < best) { best = sc; b = i; } }
  }
  v = this.V[b]; if (!v.gate) this.held++;
  v.note = n; v.gate = 1; v.vel = 0.25 + 0.75 * vel; v.age = ++this.age;
  if (!this.playing && this.held === 1) { this.pos = 0; for (i = 0; i < WA_L; i++) { this.L[i].cyc = -1; this.L[i].step = -1; } }
  this.g.root = n; for (i = 0; i < WA_L; i++) this.L[i].hn = 0; this.trigger(0);
};
WAEngine.prototype.noteOff = function (n) {
  for (var i = 0; i < WA_V; i++) if (this.V[i].note === n && this.V[i].gate) { this.V[i].gate = 0; this.held--; }
};

WAEngine.prototype.msg = function (d) {
  if (!d) return;
  var k, i;
  if (d.t === 'state') {
    for (k in d.g) this.g[k] = d.g[k]; this.chn.set(d.ic); this.file.set(d.ic); this.inp.tp = d.ic && d.ic.tr ? d.ic.tr : 0; this.inp.sp = d.ic && d.ic.sp > 0 ? d.ic.sp : 1; this.inp.ar = d.ic && d.ic.ar ? d.ic.ar : 0; this.inp.af = d.ic && d.ic.af !== undefined ? d.ic.af : 5;
    this.inp.select(this.g.input); this.setX(); this.setG(); if (d.bpm) this.bpm = d.bpm;
    if (d.fx) this.setFx(d.fx, d.fresh);
    for (i = 0; i < WA_L; i++) {
      var L = this.L[i], s = d.L[i];
      if (s.on && !L.on) { L.tex = s.tex; L.nt = -1; this.clearLayer(L); } else if (s.tex !== L.tex) { if (L.on) L.nt = s.tex; else L.tex = s.tex; } else L.nt = -1;
      for (k in s) { if (k === 'tex') continue; if (L[k] instanceof Float32Array) L[k].set(s[k]); else if (k !== 'sm') L[k] = s[k]; }
      L.smc = s.sm > 0 ? Math.exp(-1 / (s.sm * 0.001 * this.sr)) : 0;
    }
  } else if (d.t === 'file') this.file.load(d.l, d.r);
  else if (d.t === 'transport') {
    this.playing = !!d.playing;
    if (d.reset) { this.inp.restart(); this.file.first = true; this.pos = 0; for (i = 0; i < WA_L; i++) { this.L[i].cyc = -1; this.L[i].step = -1; this.L[i].hn = 0; this.L[i].fph = 0; this.L[i].trigClock = -1e12; this.L[i].fired = false; } }
  } else if (d.t === 'bpm') { this.bpm = d.bpm; this.fx.tape.e.bpm = d.bpm; }
  else if (d.t === 'trig') this.trigger(2);
  else if (d.t === 'on') this.noteOn(d.n, d.v);
  else if (d.t === 'off') this.noteOff(d.n);
  else if (d.t === 'panic') { for (i = 0; i < WA_V; i++) this.V[i].gate = 0; this.held = 0; }
};
// d.T, d.K: knobs of WaveTape and WaveSky. fresh = another preset: both start again, empty
WAEngine.prototype.setFx = function (d, fresh) {
  var x = this.fx, t = x.tape, k = x.sky; x.to = d.to; x.order = d.order;
  t.on = !!d.T.on; t.next = d.T; k.on = !!d.K.on;
  if (fresh) { t.re = true; k.re = true; } else if (k.next && k.next.machine !== d.K.machine) k.re = true;
  k.next = d.K;
  if (!t.re) t.e.set(d.T, this.bpm);
  if (!k.re) k.e.set(d.K);
};
// one machine, in place on l / r. It fades out before it is emptied or switched off, so nothing clicks
WAEngine.prototype.fxRun = function (o, l, r, n) {
  if (o.f === 0) {
    if (o.re || !o.on) { o.used = false; o.re = false; }
    if (!o.on) return;
    if (!o.used) { o.e.clear(); o.e.set(o.next, this.bpm); }
  }
  var tg = o.on && !o.re ? 1 : 0, st = 1 / (0.012 * this.sr), a = this.wl, b = this.wr, f = o.f; o.used = true;
  o.e.process(l, r, a, b, n);
  for (var i = 0; i < n; i++) {
    if (f < tg) { f += st; if (f > 1) f = 1; } else if (f > tg) { f -= st; if (f < 0) f = 0; }
    l[i] += (a[i] - l[i]) * f; r[i] += (b[i] - r[i]) * f;
  }
  o.f = f;
};
WAEngine.prototype.calOf = function (t, a, b) {
  var c = WA_CAL[t]; if (!c) return 1;
  var x = a * 2, y = b * 2, i = Math.min(1, x | 0), j = Math.min(1, y | 0); x -= i; y -= j;
  var u = c[i * 3 + j] * (1 - y) + c[i * 3 + j + 1] * y, w = c[i * 3 + 3 + j] * (1 - y) + c[i * 3 + 4 + j] * y;
  return u * (1 - x) + w * x;
};
WAEngine.prototype.clearLayer = function (L) {
  L.s.fill(0); L.k.fill(0); L.ve.fill(0); L.step = -1; L.osg.fill(0); L.age.fill(0); L.bx.fill(0); L.by.fill(0); L.bl8.fill(0); L.hct = 0; L.hw.fill(0); for (var q = 0; q < 5; q++) L.hs[q].fill(0); L.ht.fill(0); L.hr0 = -1; L.ga.fill(0); L.dl.fill(0); L.xs.fill(0); L.fs.fill(0); L.zl.fill(0); L.zr.fill(0); L.hl.fill(0); L.hr.fill(0);
  for (var v = 0; v < WA_V; v++) { L.cl[v].fill(0); L.cr[v].fill(0); }
};

/* ---------- grains: decaying sine bursts (drops, pops, crackles, bubbles) ---------- */
WAEngine.prototype.spawn = function (L, f, amp, dec, sweep, q) { // q: 0 = pure tone, 1 = band of noise
  var i = L.gi; L.gi = (i + 1) % WA_G;
  var p = this.uni(), sr = this.sr;
  L.ga[i] = amp; L.gq[i] = q; L.gp[i] = 0; L.gf[i] = Math.min(0.45, f / sr); L.gd[i] = Math.exp(-1 / (dec * sr)); L.gw[i] = sweep > 0 ? Math.pow(sweep, 1 / (dec * sr)) : 1;
  L.gl[i] = Math.cos(p * 1.5707963); L.gr[i] = Math.sin(p * 1.5707963);
};
WAEngine.prototype.grains = function (L) {
  var l = 0, r = 0, ga = L.ga, z; L.gz += (this.rand() - L.gz) * 0.4; z = L.gz * 3;
  for (var i = 0; i < WA_G; i++) {
    var a = ga[i]; if (a < 0.0002) continue;
    var x = Math.sin(6.2831853 * L.gp[i]) * a * (1 + L.gq[i] * (z - 1));
    L.gp[i] += L.gf[i]; if (L.gp[i] > 1) L.gp[i] -= 1;
    L.gf[i] *= L.gw[i]; if (L.gf[i] > 0.45) L.gf[i] = 0.45;
    ga[i] = a * L.gd[i]; l += x * L.gl[i]; r += x * L.gr[i];
  }
  if (L.damp > 0) { for (i = 0; i < WA_G; i++) ga[i] *= this.dmp; L.damp -= 1 / (0.35 * this.sr); }
  L.tL = l; L.tR = r;
};

/* ---------- notes, scale and chord ---------- */
WAEngine.prototype.degree = function (n) { // nearest degree of the scale, counted from the key note
  var S = WA_SCALE[this.g.scale] || WA_SCALE[0], x = n - this.g.key, o = Math.floor(x / 12), b = 0, bd = 99, i, d; x -= o * 12;
  for (i = 0; i < 8; i++) { d = Math.abs((i < 7 ? S[i] : 12) - x); if (d < bd - 0.001) { bd = d; b = i; } }
  return o * 7 + b;
};
WAEngine.prototype.pitchOf = function (d) { var S = WA_SCALE[this.g.scale] || WA_SCALE[0], o = Math.floor(d / 7); return this.g.key + o * 12 + S[d - o * 7]; };
WAEngine.prototype.snap = function (n) { return this.pitchOf(this.degree(n)); };

// the chord on a root of the scale, in semitones: always a perfect fifth, no minor second, no tritone inside
WAEngine.prototype.chordOf = function (a) {
  var C = WA_CHORD[this.g.chord] || WA_CHORD[0], d = this.degree(a), r = this.pitchOf(d), i, k, x, t = this.pitchOf(d + 2) - r; this.cn = C.length;
  for (i = 0; i < C.length; i++) {
    k = C[i] % 7; x = this.pitchOf(d + C[i]) - r;
    if (k === 4) x += 7 - x % 12; else if (k === 1) x = t === 3 && C.length > 4 ? 19 : x - x % 12 + 2; else if (k === 3 && x % 12 === 6) x -= 1; else if (k === 6 && t === 4) x = 14; else if (k === 6 && x % 12 !== 10) x = 19; // a major seventh would rub against the root of another layer: a ninth sounds as rich
    this.ch[i] = x;
  }
};
// the note of the chord that is nearest to n
WAEngine.prototype.near = function (n, a, C, cn) {
  var b = n, bd = 99, i, o, x, e; for (i = 0; i < cn; i++) { x = a + C[i]; x += 12 * Math.round((n - x) / 12); e = Math.abs(x - n); if (e < bd) { bd = e; b = x; } } return b;
};

/* ---------- ensemble: up to five players on each note, each with its own vibrato, drift and place on the stage ---------- */
// writes this.eL / this.eR. mul = octave, det = detune in cents, vib = vibrato in cents, spd = vibrato speed
WAEngine.prototype.ens = function (L, ctl, np, mul, det, vib, spd) {
  var sr = this.sr, l = 0, r = 0, v, u, i, a, d, x, p, q = 16 / sr;
  for (v = 0; v < WA_V; v++) {
    a = L.ve[v]; if (a < 0.0003) continue;
    for (u = 0; u < np; u++) {
      i = v * WA_P + u;
      if (ctl) {
        L.vp[i] += spd * (0.88 + 0.06 * ((i * 7) % 5)) * q; if (L.vp[i] >= 1) { L.vp[i] -= 1; }
        L.od[i] += (this.rand() * 14 - L.od[i]) * 0.004;
        L.oi[i] = Math.min(0.4, L.sfq[v] * mul / sr * Math.pow(2, (det * WA_DT[u] + vib * Math.sin(6.2831853 * L.vp[i]) + L.od[i] * 6) / 1200));
      }
      d = L.oi[i]; p = L.op[i] + d; if (p >= 1) p -= 1; L.op[i] = p; x = 2 * p - 1;
      if (p < d) { p = p / d; x -= p + p - p * p - 1; } else if (p > 1 - d) { p = (p - 1) / d; x -= p * p + p + p + 1; }
      x *= a; l += x * this.pl[u]; r += x * this.pr[u];
    }
  }
  this.eL = l; this.eR = r;
};
// formants: five resonances between two vowels. low = low voices, f0 = the first resonance never sits below the note
WAEngine.prototype.vowel = function (L, a, low, f0, size) {
  var F = low ? WA_FL : WA_FH, x = a * 3.999, i = x | 0, u = x - i, A = F[i], B = F[i + 1], j, f, bw; 
  for (j = 0; j < 5; j++) {
    f = (A[j * 3] + (B[j * 3] - A[j * 3]) * u) * size; bw = (A[j * 3 + 2] + (B[j * 3 + 2] - A[j * 3 + 2]) * u) * 1.5;
    if (j === 0 && f < f0) f = f0; if (j === 1 && f < f0 * 1.7) f = f0 * 1.7;
    x = bw / f; if (x < 0.02) x = 0.02; this.coef(L.k, j * 3, f, x); L.k[15 + j] = x * (A[j * 3 + 1] + (B[j * 3 + 1] - A[j * 3 + 1]) * u);
  }
};
WAEngine.prototype.formant = function (L, l, r, n) {
  var s = L.s, k = L.k, i, x = 0, y = 0;
  for (i = 0; i < n; i++) { this.svf(s, i * 2, l, k[i * 3], k[i * 3 + 1], k[i * 3 + 2]); x += this.bp * k[15 + i]; this.svf(s, 10 + i * 2, r, k[i * 3], k[i * 3 + 1], k[i * 3 + 2]); y += this.bp * k[15 + i]; }
  L.tL = x; L.tR = y;
};
// the nearest note for a lone voice: any note of the scale that rubs against no note of the chord
WAEngine.prototype.safe = function (x, a) {
  var i, j, d, t, ok, best = 1e9, y = x; this.chordOf(a);
  for (i = -4; i <= 4; i++) { t = this.pitchOf(this.degree(x) + i); ok = true; for (j = 0; j < this.cn; j++) { d = ((Math.round(t - a - this.ch[j]) % 12) + 12) % 12; if (d === 1 || d === 11 || d === 6) ok = false; } if (ok && Math.abs(t - x) < best - 0.01) { best = Math.abs(t - x); y = t; } }
  return best < 1e8 ? y : this.near(x, a, this.ch, this.cn);
};
WAEngine.prototype.low = function (L) { var f = 1e9, v; for (v = 0; v < WA_V; v++) if (L.ve[v] > 0.02 && L.sfq[v] < f) f = L.sfq[v]; return f > 1e8 ? L.f : f; };
WAEngine.prototype.pick = function (L, i) { // the i-th note that is sounding
  var n = 0, v, a = -1; for (v = 0; v < WA_V; v++) if (L.sg[v] > 0) n++; if (!n) return 0; i = i % n;
  for (v = 0; v < WA_V; v++) if (L.sg[v] > 0) { if (i-- === 0) a = v; } return L.sfq[a];
};
WAEngine.prototype.nn = function (L) { var n = 0, v; for (v = 0; v < WA_V; v++) if (L.sg[v] > 0) n++; return n; };

/* ---------- the voices: write L.tL / L.tR; ctl is true once every 16 samples ---------- */
WAEngine.prototype.tex = function (L, ctl) {
  var sr = this.sr, s = L.s, k = L.k, a = L.q1, b = L.q2, R = L.ratio, n1 = this.rand(), n2 = this.rand(), l, r, i, x, u, f;
  switch (L.tex) {
    case 0: // angels: a women's choir. Vowel, Air
      if (ctl) { f = this.low(L); this.vowel(L, a, false, f, 1); k[20] = 1 - Math.exp(-6.2831853 * (900 + f * 2.2) / sr); s[24] += (this.rand() - s[24]) * 0.01; s[25] += (this.rand() - s[25]) * 0.01; k[21] = this.env01(L); }
      this.ens(L, ctl, 5, 1, 11, 17, 5.3); l = this.eL * (1 + s[24] * 2.4); r = this.eR * (1 + s[25] * 2.4);
      s[20] += (l - s[20]) * k[20]; s[21] += (r - s[21]) * k[20]; x = b * b * 0.9 * k[21];
      this.formant(L, s[20] * (1 - 0.45 * b) + n1 * x, s[21] * (1 - 0.45 * b) + n2 * x, 5);
      s[22] += (n1 - s[22]) * 0.35; s[23] += (n2 - s[23]) * 0.35; L.tL += (n1 - s[22]) * x * 0.05; L.tR += (n2 - s[23]) * x * 0.05; return;
    case 1: // monks: a men's choir. Vowel, Depth (an octave below joins, and the throat rattles)
      if (ctl) { f = this.low(L) * 0.5; this.vowel(L, a, true, f, 1); k[20] = 1 - Math.exp(-6.2831853 * (700 + f * 3) / sr); s[24] += (this.rand() - s[24]) * 0.01; s[25] += (this.rand() - s[25]) * 0.01; k[21] = this.env01(L); k[22] = f * 0.5 / sr; }
      this.ens(L, ctl, 4, 0.5, 9, 9, 4.6); l = this.eL * (1 + s[24] * 2); r = this.eR * (1 + s[25] * 2);
      s[26] += k[22]; if (s[26] >= 1) s[26] -= 1; u = 1 - s[26]; u = u * u * u * 4 - 1; x = b * b * 0.8; l *= 1 + u * x; r *= 1 + u * x; u *= b * 0.8 * k[21]; l += u; r += u;
      s[20] += (l - s[20]) * k[20]; s[21] += (r - s[21]) * k[20]; this.formant(L, s[20] + n1 * 0.05 * k[21], s[21] + n2 * 0.05 * k[21], 5); return;
    case 2: // throat singing: a drone, and a whistled harmonic above it. Harmonic, Growl
      if (ctl) {
        f = L.sfq[0]; for (i = 0; i < WA_V; i++) if (L.ve[i] > L.ve[0] + 0.05) f = L.sfq[i]; r = Math.pow(2, L.shf / 12) * L.bend; if (L.keys) f *= 0.5; else { f /= r; while (f > 140) f *= 0.5; while (f < 65) f *= 2; f *= r; } while (f > 700) f *= 0.5; while (f < 24) f *= 2; k[23] = f / sr;
        x = [4, 6, 8, 9, 12, 16][Math.min(5, a * 6 | 0)]; s[27] += (x - s[27]) * 0.02; if (s[27] < 4) s[27] = x; u = f * s[27]; this.coef(k, 0, u, 0.018); k[15] = 0.09; this.coef(k, 3, 420 - 160 * b, 0.35); k[16] = 0.3; this.coef(k, 6, u * 2, 0.03); k[17] = 0.03; this.coef(k, 9, 2700, 0.12); k[18] = 0.025 + 0.05 * b;
        k[21] = this.env01(L); s[28] += 5.1 * 16 / sr; if (s[28] > 1) s[28] -= 1; k[24] = 1 + 0.12 * Math.sin(6.2831853 * s[28]);
      }
      s[26] += k[23]; if (s[26] >= 1) { s[26] -= 1; s[29] = 1 - s[29]; s[30] = 1 + this.rand() * 0.16 * b; } u = 1 - s[26]; x = (u * u * u * u * 5 - 1) * (s[30] || 1) * (1 - b * 0.55 * s[29]) + n1 * 0.05 * (1 + b * u * 3);
      x *= k[21]; this.formant(L, x, x, 4); l = L.tL * k[24]; L.dl[L.dw] = l; r = L.dl[(L.dw - (0.011 * sr | 0)) & 2047]; L.dw = (L.dw + 1) & 2047; L.tL = l + r * 0.35; L.tR = l * 0.7 + r * 0.75; return;
    case 3: // kulning: a lone high call over the valley. Call (how much it bends and turns), Distance
      if (ctl) {
        f = 0; for (i = 0; i < WA_V; i++) if (L.sg[i] > 0 && L.sfq[i] > f) f = L.sfq[i]; if (f === 0) f = s[31] || L.sfq[0]; s[31] = f;
        // the call lives between 520 and 1250 Hz; Transpose and the LFO move it from there, the keys play it an octave up
        r = Math.pow(2, L.pitch / 12) * L.bend; if (L.keys) f *= 2; else if (L.solo > 0 && L.pitch !== 0) { x = this.safe(L.solo + L.pitch, L.lr) - L.solo; f = 440 * Math.pow(2, (L.solo - 69) / 12); while (f < 520) f *= 2; while (f > 1250) f *= 0.5; f *= Math.pow(2, x / 12) * L.bend; }
        else { f /= r; while (f < 520) f *= 2; while (f > 1250) f *= 0.5; f *= r; } while (f > 5000) f *= 0.5; while (f < 90) f *= 2; l = L.keys ? Math.max(1700, f * 1.4) : 1700 * Math.max(1, r);
        if (s[32] <= 0) { s[32] = 0.25 + 1.5 * this.uni(); x = this.uni(); s[33] = x < 0.3 * a ? 12 : x < 0.55 * a ? 7 : x < 0.8 * a ? 2 : 0; if (this.uni() < 0.3) s[33] = 0; } s[32] -= 16 / sr * (0.4 + a * 2);
        x = f; if (s[33] > 2 && a > 0.02) { x = 69 + 12 * Math.log(f / 440) / Math.LN2 + s[33]; this.chordOf(L.lr); x = 440 * Math.pow(2, ((L.keys ? x : this.near(x, L.lr, this.ch, this.cn)) - 69) / 12); } else if (s[33] === 2) { if (s[32] > 0.16) s[32] = 0.16; x = 440 * Math.pow(2, (this.snap(69 + 12 * Math.log(f / 440) / Math.LN2 + 2) - 69) / 12); } if (x > l) x *= 0.5;
        s[34] += (x - s[34]) * (s[34] < 100 ? 1 : 0.016); s[28] += 5.7 * 16 / sr; if (s[28] > 1) s[28] -= 1; s[35] += (this.rand() - s[35]) * 0.02;
        k[23] = s[34] * Math.pow(2, (Math.sin(6.2831853 * s[28]) * 22 + s[35] * 30) / 1200) / sr; this.coef(k, 0, s[34], 0.5); k[15] = 0.8; this.coef(k, 3, 2500, 0.18); k[16] = 0.12; this.coef(k, 6, 3600, 0.15); k[17] = 0.07; k[21] = this.env01(L); k[25] = (0.021 + 0.018 * b) * sr | 0; if (k[25] > 2040) k[25] = 2040;
      }
      s[26] += k[23]; if (s[26] >= 1) s[26] -= 1; u = s[26]; x = Math.sin(6.2831853 * u) + 0.5 * Math.sin(12.5663706 * u) + 0.28 * Math.sin(18.8495559 * u) + 0.16 * Math.sin(25.1327412 * u) + n1 * 0.08; x *= k[21];
      this.formant(L, x, x, 3); l = L.tL; s[36] += (l - s[36]) * 0.12; l += (s[36] - l) * b * 0.8; x = L.dl[(L.dw - k[25]) & 2047]; u = L.dl[(L.dw - (k[25] * 0.63 | 0)) & 2047]; L.dl[L.dw] = l + x * 0.62 * b; L.dw = (L.dw + 1) & 2047; L.tL = l * (1 - 0.7 * b) + x * b * 0.8; L.tR = l * (1 - 0.7 * b) + u * b * 0.8; return;
    case 4: // breath: in, a pause, out. Pace (from one breath in 16 beats to one in 2), Voice (a sigh on the note)
      if (ctl) {
        x = this.bt / [16, 12, 8, 6, 4, 3, 2][Math.min(6, a * 7 | 0)]; if (!this.playing && this.held === 0) x = this.clock / sr / 4; x -= Math.floor(x);
        if (x < 0.42) { u = x / 0.42; k[30] = Math.pow(Math.sin(3.14159265 * Math.pow(u, 0.8)), 1.4); k[31] = 0; f = 1 + 0.35 * u; }
        else if (x > 0.5 && x < 0.97) { u = (x - 0.5) / 0.47; k[30] = Math.pow(Math.sin(3.14159265 * Math.pow(u, 0.55)), 1.2) * 1.1; k[31] = 1; f = 1 - 0.3 * u; } else { k[30] = 0; f = 1; }
        x = k[31]; this.coef(k, 0, (x ? 560 : 1150) * f, 0.4); k[15] = x ? 0.32 : 0.17; this.coef(k, 3, (x ? 1450 : 2350) * f, 0.24); k[16] = 0.16; this.coef(k, 6, (x ? 2700 : 4300) * f, 0.25); k[17] = x ? 0.07 : 0.16; this.coef(k, 9, 7200, 0.6); k[18] = x ? 0.03 : 0.1;
        f = Math.pow(2, L.shf / 12) * L.bend; k[23] = L.sfq[0] / sr / f; if (k[23] * sr > 330) k[23] *= 0.5; k[23] = Math.min(0.2, k[23] * f); s[24] += (this.rand() - s[24]) * 0.03;
      }
      s[27] += (k[30] - s[27]) * 0.002; s[26] += k[23]; if (s[26] >= 1) s[26] -= 1; u = 1 - s[26]; x = (u * u * u * 4 - 1) * b * k[31] * 0.9; u = s[27] * (1 + s[24]);
      this.formant(L, (n1 + x) * u, (n2 + x) * u, 4); return;
    case 5: // whisper: voices in the dark, with no words. Crowd, Close (the hiss of the consonants)
      if (ctl) for (i = 0; i < 2; i++) {
        x = 40 + i * 12; s[x] -= 16 / sr;
        if (s[x] <= 0) { u = this.uni(); s[x + 7] = this.uni(); s[x] = 0.07 + 0.13 * this.uni(); if (u < 0.3 * (1 - a)) { s[x] = 0.25 + this.uni() * 0.9; s[x + 1] = 0; } else s[x + 1] = 0.45 + 0.55 * this.uni(); s[x + 2] = this.uni() < 0.34 ? 1 : 0; s[x + 3] = this.uni(); }
        s[x + 4] += (s[x + 1] - s[x + 4]) * 0.03; s[x + 5] += (s[x + 2] * s[x + 1] - s[x + 5]) * 0.05; s[x + 6] += (s[x + 3] - s[x + 6]) * 0.02;
        u = s[x + 6]; f = i * 9; this.coef(k, f, 330 + 620 * u, 0.22); this.coef(k, f + 3, 2300 - 1300 * Math.abs(u - 0.35), 0.13); this.coef(k, f + 6, 2900 + 500 * s[x + 7], 0.12);
      }
      for (i = 0; i < 2; i++) {
        x = 40 + i * 12; f = i * 9; u = (i ? n2 : n1) * s[x + 4]; l = 0; this.svf(s, i * 6, u, k[f], k[f + 1], k[f + 2]); l += this.bp * 0.13; this.svf(s, i * 6 + 2, u, k[f + 3], k[f + 4], k[f + 5]); l += this.bp * 0.13; this.svf(s, i * 6 + 4, u, k[f + 6], k[f + 7], k[f + 8]); l += this.bp * 0.07;
        u = (i ? n2 : n1); s[12 + i] += (u - s[12 + i]) * 0.5; s[14 + i] += (s[12 + i] - s[14 + i]) * 0.5; l += (u - s[12 + i] - (s[12 + i] - s[14 + i]) * 0.6) * s[x + 5] * (0.03 + 0.3 * b); if (i) r = l; else x = l; if (!i) this.wx = l;
      }
      L.dl[L.dw] = this.wx + r; u = L.dl[(L.dw - 1900) & 2047] * a * 0.6; f = L.dl[(L.dw - 1307) & 2047] * a * 0.6; L.dw = (L.dw + 1) & 2047; L.tL = this.wx + r * 0.25 + u; L.tR = r + this.wx * 0.25 + f; return;
    case 6: case 7: // violins, cellos: an orchestra section. Bow (from the fingerboard to the bridge), Tremolo
      if (ctl) {
        f = this.low(L); u = L.tex === 7 ? 1 : 0; if (u) f *= 0.5; x = WA_BODY[u]; for (i = 0; i < 4; i++) { l = x[i * 3 + 2] / x[i * 3]; this.coef(k, i * 3, x[i * 3], l); k[15 + i] = l * x[i * 3 + 1]; }
        k[20] = 1 - Math.exp(-6.2831853 * Math.min(sr * 0.3, (500 + f * 1.2) * Math.pow(u ? 12 : 16, a)) / sr); k[21] = this.env01(L); k[22] = 0.02 + 0.07 * a;
        for (i = 0; i < 2; i++) { s[28 + i] += (10.5 + i * 1.3 + 3 * s[30 + i]) * 16 / sr; if (s[28 + i] >= 1) { s[28 + i] -= 1; s[30 + i] = this.rand(); } l = Math.abs(1 - 2 * s[28 + i]); k[24 + i] = 1 - b * (1 - l * (0.8 + 0.4 * s[30 + i])); }
        s[24] += (this.rand() - s[24]) * 0.012; s[25] += (this.rand() - s[25]) * 0.012;
      }
      this.ens(L, ctl, 5, L.tex === 7 ? 0.5 : 1, L.tex === 7 ? 8 : 10, 13 * (1 - b * 0.7), 5.6);
      s[32] += (k[24] - s[32]) * 0.006; s[33] += (k[25] - s[33]) * 0.006; l = (this.eL + n1 * k[22] * k[21] * (1 + b)) * (1 + s[24] * 1.8) * s[32]; r = (this.eR + n2 * k[22] * k[21] * (1 + b)) * (1 + s[25] * 1.8) * s[33];
      s[20] += (l - s[20]) * k[20]; s[21] += (r - s[21]) * k[20]; s[22] += (s[20] - s[22]) * k[20]; s[23] += (s[21] - s[23]) * k[20]; this.formant(L, s[22], s[23], 4); L.tL = L.tL * 0.7 + s[22] * 0.3; L.tR = L.tR * 0.7 + s[23] * 0.3; return;
    case 8: // harp: composed arpeggios on real strings. Flow (notes per beat), Nail (from soft fingers to metal strings), Arpeggio (L.arp)
      this.harp(L, ctl); return;
    case 9: // drum: a big frame drum in the snow, in time. Pattern (more and more hits), Skin (deep to dry)
      if (ctl) {
        u = Math.floor(this.bt * 4 + 0.0001); i = ((u % 16) + 16) % 16;
        if (u !== L.step && (this.playing || this.held > 0)) { L.step = u; if (WA_HIT[i] > 0.98 - a * 0.9) { s[0] = 0.55 + 0.45 * WA_HIT[i] * (0.85 + 0.15 * this.uni()); s[1] = 0; s[2] = s[0]; s[3] = s[0]; s[9] = this.rand() * 0.3; } }
        r = Math.pow(2, L.shf / 12) * L.bend; f = L.f / r; while (f > 78) f *= 0.5; while (f < 39) f *= 2; f = Math.max(18, f * r); k[0] = f * (1 + 0.9 * b) / sr; k[1] = Math.exp(-1 / ((0.3 - 0.2 * b) * sr)); k[2] = Math.exp(-1 / ((0.03 + 0.03 * (1 - b)) * sr)); k[3] = Math.exp(-1 / (0.1 * sr)); this.coef(k, 6, 340 + 900 * b, 0.5);
      }
      s[0] *= k[1]; s[2] *= k[2]; s[3] *= k[3]; s[4] += k[0] * (1 + 1.3 * s[2] * s[2]); if (s[4] >= 1) s[4] -= 1; s[5] += k[0] * 1.594 * (1 + 0.6 * s[2]); if (s[5] >= 1) s[5] -= 1; s[8] += k[0] * 2.136; if (s[8] >= 1) s[8] -= 1;
      x = Math.sin(6.2831853 * s[4]) * s[0] + (Math.sin(6.2831853 * s[5]) * 0.45 + Math.sin(6.2831853 * s[8]) * 0.28 * (0.5 + b)) * s[3]; this.svf(s, 10, n1 * s[2], k[6], k[7], k[8]); u = this.bp * (0.9 + 1.1 * b);
      L.tL = x + u * (1 - s[9]); L.tR = x + u * (1 + s[9]); return;
    case 10: // wind: two wandering resonances. Gusts moves them, Howl sharpens them
      if (ctl) {
        u = (0.3 + 3 * a) * 16 / sr * 6;
        if (this.uni() < u * 0.25) s[10] = this.rand(); if (this.uni() < u * 0.25) s[11] = this.rand();
        s[12] += (s[10] - s[12]) * u; s[13] += (s[11] - s[13]) * u; s[14] += (s[12] - s[14]) * u; s[15] += (s[13] - s[15]) * u;
        x = 0.9 * Math.pow(0.02, b); u = Math.min(1, b * 2.2); for (i = 0; i < 2; i++) { f = 69 + 12 * Math.log((i ? 620 : 480) * R * Math.pow(2, s[14 + i] * (0.4 + 2 * a)) / 440) / Math.LN2; if (u > 0) { this.chordOf(L.lr); l = this.near(f, L.lr, this.ch, this.cn); s[16 + i] += (l - s[16 + i]) * (s[16 + i] === 0 ? 1 : 0.004); f += (s[16 + i] - f) * u; } this.coef(k, i * 3, 440 * Math.pow(2, (f - 69) / 12), x); }
        k[6] = Math.sqrt(x) * Math.max(0.1, 1 + s[14] * 1.4 * a); k[7] = Math.sqrt(x) * Math.max(0.1, 1 + s[15] * 1.4 * a);
      }
      s[4] += (n1 - s[4]) * 0.3; s[5] += (n2 - s[5]) * 0.3;
      this.svf(s, 0, s[4], k[0], k[1], k[2]); l = this.bp * k[6]; this.svf(s, 2, s[5], k[3], k[4], k[5]); r = this.bp * k[7];
      L.tL = l + r * 0.35 + s[4] * 0.02; L.tR = r + l * 0.35 + s[5] * 0.02; return;
    case 11: // rain: Downpour, Puddles (drops on frozen ground to drops in water)
      if (ctl) { k[0] = 10 * Math.pow(60, a) / sr; k[1] = 0.03 + 0.2 * a * a; }
      this.grains(L);
      if (this.uni() < k[0]) { u = this.uni(); if (this.uni() < b * 0.75) this.spawn(L, (500 + 1500 * u) * R, 0.08 + 0.45 * Math.pow(this.uni(), 3), 0.012 + 0.03 * this.uni(), 1.5, 0); else this.spawn(L, (700 + 3600 * u * u) * R, 0.1 + 0.8 * Math.pow(this.uni(), 3), 0.0015 + 0.004 * this.uni(), 0.6, 0.85); }
      s[0] += (n1 - s[0]) * 0.5; s[1] += (n2 - s[1]) * 0.5; s[2] += (s[0] - s[2]) * 0.12; s[3] += (s[1] - s[3]) * 0.12;
      L.tL += (s[0] - s[2]) * k[1]; L.tR += (s[1] - s[3]) * k[1]; return;
    case 12: // ice: crystals ringing on the chord, and a frozen lake that cracks. Crystals, Cracks
      if (ctl) { k[0] = a > 0.01 ? 0.7 * Math.pow(22, a) * 16 / sr : 0; k[1] = b > 0.01 ? 0.12 * Math.pow(14, b) * 16 / sr : 0; 
        if (this.uni() < k[0] && this.nn(L) > 0) { f = this.pick(L, this.uni() * 6 | 0); u = Math.pow(2, L.shf / 12) * L.bend; f /= u; while (f < 1050) f *= 2; f = Math.max(150, f * u); while (f > 7000) f *= 0.5; if (this.uni() < 0.4) f *= 2; u = 0.1 + 0.3 * this.uni() * this.uni(); r = this.uni(); this.pluck(L, f, u, 0.5 + 0.7 * this.uni(), r); this.pluck(L, f * 2.756, u * 0.35, 0.22, r); this.pluck(L, f * 5.404, u * 0.12, 0.08, r); }
        if (this.uni() < k[1]) { s[0] = 3 + (this.uni() * 9 | 0); if (this.uni() < 0.55) { u = this.uni(); this.spawn(L, 2600 + 2400 * u, 0.5, 0.05 + 0.07 * u, 0.12, 0); this.spawn(L, 900 + 500 * u, 0.4, 0.16, 0.3, 0); } }
        if (s[0] > 0 && this.uni() < 0.02) { s[0]--; this.spawn(L, 900 + 5000 * this.uni(), 0.3 + 0.6 * this.uni() * b, 0.0015 + 0.006 * this.uni(), 0.5, 0.8); } }
      this.grains(L); return;
    case 13: // fire: crackles in clusters over a breathing roar
      if (ctl) {
        s[8] += (this.uni() - s[8]) * 0.006; k[0] = 5 * Math.pow(60, a) / sr * Math.max(0.1, (s[8] - 0.3) * 4);
        if (this.uni() < 0.01) s[10] = this.uni(); s[9] += (s[10] - s[9]) * 0.03; k[2] = Math.min(0.6, 0.03 * R); k[3] = Math.min(0.6, 0.05 * R); k[1] = b * b * (0.35 + 1.1 * s[9]) * 0.6;
      }
      this.grains(L);
      if (this.uni() < k[0]) { u = this.uni(); this.spawn(L, (450 + 3800 * this.uni() * this.uni()) * R, 0.12 + 1.0 * u * u * u, 0.0006 + 0.006 * this.uni() * this.uni(), 0.5, 0.8); }
      s[0] += (n1 - s[0]) * k[2]; s[1] += (n2 - s[1]) * k[2]; s[2] += (s[0] - s[2]) * k[3]; s[3] += (s[1] - s[3]) * k[3];
      L.tL += (s[2] * 6 + s[0] * 0.8) * k[1] + n1 * 0.012; L.tR += (s[3] * 6 + s[1] * 0.8) * k[1] + n2 * 0.012; return;
    case 15: // fiddle: one player, and strings under the bridge that answer. Bow, Sympathy
      if (ctl) {
        this.play(L, 0.45); f = 0;
        for (i = 0; i < WA_V; i++) if (L.ve[i] > 0.0003) { if (L.ve[i] * L.wv[i] > 0.05 && L.sfq[i] > f) f = L.sfq[i]; u = L.age[i]; L.vp[i] += (5.5 + 0.13 * i) * 16 / sr; if (L.vp[i] >= 1) L.vp[i] -= 1; L.od[i] += (this.rand() * 12 - L.od[i]) * 0.006; x = u < 0.16 ? 0 : Math.min(1, (u - 0.16) / 0.4) * 19 * Math.sin(6.2831853 * L.vp[i]); L.oi[i] = Math.min(0.4, L.fq[i] / sr * Math.pow(2, (x + L.od[i] * 5 - 70 * Math.exp(-u / 0.03)) / 1200)); }
        x = WA_BODY[0]; for (i = 0; i < 4; i++) { l = x[i * 3 + 2] / x[i * 3] * 0.8; this.coef(k, i * 3, x[i * 3] * 0.97, l); k[15 + i] = l * x[i * 3 + 1]; } k[20] = 1 - Math.exp(-6.2831853 * Math.min(sr * 0.3, (900 + f * 1.6) * Math.pow(9, a)) / sr); k[22] = 0.05 + 0.22 * a;
        this.chordOf(L.lr > 0 ? L.lr : 57); for (i = 0; i < 5; i++) { u = (L.lr > 0 ? L.lr : 57) + this.ch[i % this.cn] + 12 * (i / this.cn | 0) + L.shf; while (u < 62) u += 12; while (u > 88) u -= 12; u = sr / (440 * Math.pow(2, (u - 69) / 12)) - 0.7; L.sf5[i] += (u - L.sf5[i]) * (L.sf5[i] === 0 ? 1 : 0.01); }
        s[24] += (this.rand() - s[24]) * 0.02;
      }
      x = 0; u = 0; for (i = 0; i < WA_V; i++) { f = L.ve[i] * L.wv[i]; if (f < 0.0003) continue; l = L.op[i] + L.oi[i]; if (l >= 1) l -= 1; L.op[i] = l; x += this.saw(l, L.oi[i]) * f; u += f; }
      x = (x + n1 * u * k[22] * (0.4 + x * x * 0.5)) * (1 + s[24]); s[20] += (x - s[20]) * k[20]; s[21] += (s[20] - s[21]) * k[20]; this.formant(L, s[21], s[21], 4); x = L.tL * 1.5 + s[21] * 0.14; l = r = 0; f = L.hs[0].length - 1;
      for (i = 0; i < 5; i++) { var hb = L.hs[i], hq = L.hw[i], hx = hq - L.sf5[i], hi = Math.floor(hx), hy; hx -= hi; hy = hb[hi & f] * (1 - hx) + hb[(hi + 1) & f] * hx; s[30 + i] += (hy - s[30 + i]) * 0.72; hb[hq] = x * 0.06 + s[30 + i] * 0.9965; L.hw[i] = (hq + 1) & f; if (i & 1) l += hy; else r += hy; }
      u = b * b * 1.1 + b * 0.25; s[36] += (l - s[36]) * 0.02; s[37] += (r - s[37]) * 0.02; L.tL = x + (l - s[36]) * u; L.tR = x + (r - s[37]) * u; return;
    case 16: // flute: a wooden whistle. Breath, Ornaments (the quick notes of an Irish player)
      if (ctl) {
        this.play(L, 0, b); f = 0; for (i = 0; i < WA_V; i++) if (L.ve[i] > 0.0003) { if (L.ve[i] * L.wv[i] > 0.05) f = Math.max(f, L.sfq[i]); L.vp[i] += 4.9 * 16 / sr; if (L.vp[i] >= 1) L.vp[i] -= 1; u = L.age[i]; k[40 + i] = 1 + Math.min(1, Math.max(0, u - 0.25) * 2.5) * 0.13 * Math.sin(6.2831853 * L.vp[i]); L.oi[i] = Math.min(0.4, L.fq[i] / sr * Math.pow(2, ((k[40 + i] - 1) * 60 - 45 * Math.exp(-u / 0.02)) / 1200)); k[46 + i] = Math.exp(-u / 0.035); }
        if (f > 0) { this.coef(k, 0, f, 0.05); this.coef(k, 3, f * 2, 0.08); this.coef(k, 6, 3600, 0.9); }
      }
      x = 0; u = 0; for (i = 0; i < WA_V; i++) { f = L.ve[i] * L.wv[i]; if (f < 0.0003) continue; l = L.op[i] + L.oi[i]; if (l >= 1) l -= 1; L.op[i] = l; l = Math.sin(6.2831853 * l); r = 2 * l * l - 1; f *= k[40 + i]; x += (l + r * (0.1 + 0.16 * f) + l * (3 - 4 * l * l) * (0.1 + 0.12 * f)) * f; u += f * (1 + 2.2 * k[46 + i]); }
      l = n1 * u * (0.05 + a * a * 1.2 + a * 0.2); this.svf(s, 0, l, k[0], k[1], k[2]); r = this.bp * 0.22; this.svf(s, 2, l, k[3], k[4], k[5]); r += this.bp * 0.12; this.svf(s, 4, l, k[6], k[7], k[8]); r += this.bp * 0.1; x = x * (1 - 0.35 * a) + r;
      L.dl[L.dw] = r; r = L.dl[(L.dw - 400) & 2047]; L.dw = (L.dw + 1) & 2047; L.tL = x + r * 0.3; L.tR = x - r * 0.3; return;
    case 17: // horns: a section of low brass. Brass (from far away to a blare), Swell (the note opens as it lasts)
      if (ctl) {
        this.play(L, 1); f = this.low(L) * 0.5; u = 9; for (i = 0; i < WA_V; i++) if (L.sg[i] > 0 && L.age[i] < u) u = L.age[i]; x = 1 - Math.exp(-u / (0.05 + b * b * 2.6)); if (b < 0.02) x = 1; s[30] += (x - s[30]) * (x < s[30] ? 0.05 : 0.2); u = this.env01(L); k[21] = u;
        x = u * u * (0.12 + 0.88 * s[30]); this.coef(k, 6, Math.min(sr * 0.4, 180 + f * 1.4 + (300 + f * 9) * x * Math.pow(6, a) * 0.5), 1.1); this.coef(k, 9, 430, 0.55); this.coef(k, 12, 1250, 0.7); k[20] = 0.35 + 0.65 * s[30]; if (b < 0.02) k[20] = 1; k[22] = 1 + a * a * 6 * x;
      }
      this.ens(L, ctl, 3, 0.5, 7, 6, 4.7); l = Math.tanh(this.lp4(s, 0, this.eL + n1 * 0.02 * k[21], [k[6], k[7], k[8]]) * k[22] * 0.8) * k[20]; r = Math.tanh(this.lp4(s, 4, this.eR + n2 * 0.02 * k[21], [k[6], k[7], k[8]]) * k[22] * 0.8) * k[20];
      this.svf(s, 8, l, k[9], k[10], k[11]); x = this.bp * 0.5; this.svf(s, 10, l, k[12], k[13], k[14]); L.tL = l * 0.6 + x + this.bp * 0.3; this.svf(s, 12, r, k[9], k[10], k[11]); x = this.bp * 0.5; this.svf(s, 14, r, k[12], k[13], k[14]); L.tR = r * 0.6 + x + this.bp * 0.3; return;
    case 18: // pipes: a chanter that never breathes, over drones. Drones, Reed
      if (ctl) {
        this.play(L, 0, 0.55); for (i = 0; i < WA_V; i++) if (L.ve[i] > 0.0003) L.oi[i] = Math.min(0.4, L.fq[i] / sr); x = L.sfq[0]; if (L.keys) x = this.low(L); else x = 440 * Math.pow(2, ((L.lr > 0 ? L.lr : 57) + L.shf - 69) / 12) * L.bend; if (x > 0) k[30] += (x - k[30]) * (k[30] === 0 ? 1 : 0.01);
        k[31] = k[30] * 0.5 / sr; k[32] = k[30] * 0.2508 / sr; k[33] = k[30] * 0.7507 / sr; k[21] = this.env01(L); this.coef(k, 0, 780, 0.5); this.coef(k, 3, 1500 + 500 * b, 0.3); this.coef(k, 6, 3100, 0.35); k[20] = 1 - Math.exp(-6.2831853 * (1700 * Math.pow(5, b)) / sr); this.coef(k, 9, 460, 0.7); this.coef(k, 12, 1100, 0.6);
      }
      x = 0; for (i = 0; i < WA_V; i++) { f = L.ve[i] * L.wv[i]; if (f < 0.0003) continue; f = Math.min(0.6, f * 1.3); l = L.op[i] + L.oi[i]; if (l >= 1) l -= 1; L.op[i] = l; r = l + 0.18; if (r >= 1) r -= 1; x += (this.saw(l, L.oi[i]) - this.saw(r, L.oi[i])) * f; } // a narrow pulse: the double reed
      s[20] += (x - s[20]) * k[20]; x = s[20] * 0.45; this.svf(s, 0, s[20], k[0], k[1], k[2]); x += this.bp * 0.4; this.svf(s, 2, s[20], k[3], k[4], k[5]); x += this.bp * 0.4; this.svf(s, 4, s[20], k[6], k[7], k[8]); x += this.bp * 0.25 * (0.3 + b);
      u = 0; for (i = 0; i < 3; i++) { l = s[40 + i] + k[31 + i]; if (l >= 1) l -= 1; s[40 + i] = l; r = l + 0.3; if (r >= 1) r -= 1; u += (this.saw(l, k[31 + i]) - this.saw(r, k[31 + i])) * (i === 2 ? 0.55 : 1); } u *= k[21]; s[21] += (u - s[21]) * k[20] * 0.5; u = s[21] * 0.5; this.svf(s, 6, s[21], k[9], k[10], k[11]); u += this.bp * 0.5; this.svf(s, 8, s[21], k[12], k[13], k[14]); u += this.bp * 0.35; u *= a * 1.1;
      L.dl[L.dw] = u; r = L.dl[(L.dw - (0.009 * sr | 0)) & 2047]; L.dw = (L.dw + 1) & 2047; L.tL = x + u; L.tR = x + r; return;
    case 19: // bells: from a church tower to a bar of bright metal. Metal, Clapper (from wood to iron)
      if (ctl) {
        for (i = 0; i < WA_V; i++) if (this.onset(L, i)) this.bell(L, L.sfq[i], Math.max(0.3, L.sg[i] / 0.7), a, b);
        if (L.keys && this.nn(L) === 0) { x = Math.exp(-16 / (sr * (0.12 + L.rel * 1.3))); for (i = 0; i < 64; i++) { L.bx[i] *= x; L.by[i] *= x; } }
        for (i = 0; i < 8; i++) if (L.bl8[i] > 0) L.bl8[i] -= 16; i = (L.cnt >> 4) & 63; if (Math.abs(L.bx[i]) + Math.abs(L.by[i]) < 1e-5) L.bd[i] = 0; this.coef(k, 0, 1800 + 3500 * b, 0.6); s[3] *= Math.exp(-16 / (0.006 * sr));
      }
      this.ring(L); l = this.eL; r = this.eR;
      this.svf(s, 0, n1 * s[3], k[0], k[1], k[2]); L.tL = l + this.bp; L.tR = r + this.bp; return;
    case 20: // dulcimer: hammers on double strings, a small piano when they are soft. Hammer, Courses (how far apart each pair is tuned)
      if (ctl) {
        if (L.lr !== L.hr1 && !L.keys) { this.chordOf(L.lr); for (i = 0; i < WA_HV; i++) if (L.ht[i] > 0 && L.hr1 > 0) { u = this.near(L.hn0[i], L.lr, this.ch, this.cn); if (Math.abs(u - L.hn0[i]) > 0.3) this.mute(L, i, 0.35); } L.hr1 = L.lr; }
        if (L.keys && this.nn(L) === 0) for (i = 0; i < WA_HV; i++) if (L.ht[i] > 0 && !L.hdm[i]) this.mute(L, i, 0.1 + L.rel * 1.6);
        for (i = 0; i < WA_V; i++) if (this.onset(L, i)) { u = Math.max(0.25, L.sg[i] / 0.7); this.string(L, L.sn[i], u, 0, a, 0.13 + 0.05 * (1 - a)); if (b > 0.02) this.string(L, L.sn[i] + 0.02 + b * b * 0.16, u * 0.8, 0.0015 * sr, a, 0.13); s[70] = u * (0.2 + 0.5 * a); }
      }
      this.strings(L, ctl); s[70] *= 0.9965; this.svf(s, 60, n1 * s[70], 0.9, 0.05, 0.003); L.tL += this.bp * 0.5; L.tR += this.bp * 0.5; return;
    case 21: // glass: wet fingers on crystal, and singing bowls. Bowl (more and more metal), Rub (the finger grips and slips)
      if (ctl) { this.play(L, 1); for (i = 0; i < WA_V; i++) if (L.ve[i] > 0.0003) { L.oi[i] = L.fq[i] / sr; s[50 + i] += (this.rand() - s[50 + i]) * 0.03; k[40 + i] = 1 + s[50 + i] * b * 3; } k[21] = this.env01(L); this.coef(k, 0, Math.max(200, this.low(L) * 3), 0.25); }
      l = r = 0; for (i = 0; i < WA_V; i++) {
        f = L.ve[i]; if (f < 0.0003) continue; f *= k[40 + i]; x = i * WA_P; var o0 = L.oi[i];
        L.op[x] += o0; if (L.op[x] >= 1) L.op[x] -= 1; L.op[x + 1] += o0 * 1.0016 + 0.35 / sr; if (L.op[x + 1] >= 1) L.op[x + 1] -= 1; L.op[x + 2] += o0 * 2.003; if (L.op[x + 2] >= 1) L.op[x + 2] -= 1; L.op[x + 3] += Math.min(0.45, o0 * 2.71); if (L.op[x + 3] >= 1) L.op[x + 3] -= 1; L.op[x + 4] += Math.min(0.45, o0 * 5.18); if (L.op[x + 4] >= 1) L.op[x + 4] -= 1;
        u = Math.sin(6.2831853 * L.op[x]); var u2 = Math.sin(6.2831853 * L.op[x + 1]), u3 = Math.sin(6.2831853 * L.op[x + 2]) * 0.14 + (Math.sin(6.2831853 * L.op[x + 3]) * 0.3 + Math.sin(6.2831853 * L.op[x + 4]) * 0.12) * a; l += (u + u2 * 0.35 + u3) * f; r += (u2 + u * 0.35 + u3) * f; }
      this.svf(s, 0, n1 * k[21] * b * b * 0.5, k[0], k[1], k[2]); L.tL = l + this.bp; L.tR = r + this.bp * 0.8; return;
    case 22: // sea: waves that break in time with the song. Swell (from a calm shore to a storm), Foam
      if (ctl) {
        u = [16, 16, 8, 8, 4][Math.min(4, a * 5 | 0)]; x = this.playing || this.held > 0 ? this.bt / u : this.clock / sr / (u * 0.6);
        for (i = 0; i < 2; i++) { f = x * (i ? 0.75 : 1) + i * 0.43; f -= Math.floor(f); l = f < 0.38 ? Math.pow(f / 0.38, 2.4) : Math.pow(1 - (f - 0.38) / 0.62, 1.7); l = 0.07 + l * (0.93 - 0.25 * i); k[20 + i] = l; k[22 + i] = f < 0.38 ? 0 : Math.pow(Math.sin(3.14159265 * Math.min(1, (f - 0.36) / 0.64)), 1.5); this.coef(k, i * 3, (160 + 1500 * l * l) * (0.8 + a) * Math.sqrt(R), 1); }
        this.coef(k, 6, 75 * Math.sqrt(R), 0.7); this.coef(k, 9, 4200 * Math.sqrt(R), 1.1); s[30] += (this.rand() - s[30]) * 0.01;
      }
      l = this.svf(s, 0, n1, k[0], k[1], k[2]) * k[20] + this.bp * 0.35 * k[20]; r = this.svf(s, 2, n2, k[3], k[4], k[5]) * k[21] + this.bp * 0.35 * k[21]; this.svf(s, 4, n1 + n2, k[6], k[7], k[8]); u = this.bp * (0.5 + 2.2 * a) * (k[20] + k[21]);
      this.svf(s, 6, n1, k[9], k[10], k[11]); x = this.bp * k[22]; this.svf(s, 8, n2, k[9], k[10], k[11]); f = this.bp * k[23]; s[31] = s[31] * 0.9994 + (this.uni() < 0.004 ? this.uni() : 0) * 0.5; if (s[31] > 1) s[31] = 1; x *= b * (0.5 + s[31]); f *= b * (0.5 + s[31]);
      L.tL = l + r * 0.45 + u + x + f * 0.4; L.tR = r + l * 0.45 + u + f + x * 0.4; return;
    default: // input: the input sound goes through the mouth of the choir. Vowel, Sing
      if (ctl) this.vowel(L, a, false, 0, 1);
      l = this.iL; r = this.iR; this.formant(L, l, r, 5); x = Math.sqrt(b); L.tL = l * (1 - x) + L.tL * 8 * x; L.tR = r * (1 - x) + L.tR * 8 * x;
  }
};
/* ---------- what the solo and the struck voices share ---------- */
WAEngine.prototype.saw = function (p, d) { var x = 2 * p - 1; if (p < d) { p /= d; x -= p + p - p * p - 1; } else if (p > 1 - d) { p = (p - 1) / d; x -= p * p + p + p + 1; } return x; };
WAEngine.prototype.onset = function (L, v) { var g = L.sg[v], n = L.sn[v], o = g > 0 && (L.kk[v] > 0 || L.osg[v] === 0 || Math.abs(n - L.osn[v]) > 0.3); L.kk[v] = 0; L.osg[v] = g; if (g > 0) L.osn[v] = n; return o; };
// one player: on a held chord it takes the top note, and the lowest one at the level w. gr = how often a quick note from above opens the note
WAEngine.prototype.play = function (L, w, gr) {
  var v, h = -1, b = -1, all = L.keys || L.aon || w === 1, q = 16 / this.sr;
  for (v = 0; v < WA_V; v++) if (L.sg[v] > 0) { if (h < 0 || L.sn[v] > L.sn[h]) h = v; if (b < 0 || L.sn[v] < L.sn[b]) b = v; }
  for (v = 0; v < WA_V; v++) {
    if (this.onset(L, v)) { L.gct[v] = gr > 0 && L.age[v] > 0.11 && this.uni() < gr * 1.2 ? 0.045 : 0; L.gcr[v] = Math.pow(2, (this.pitchOf(this.degree(L.sn[v]) + 1) - this.pitchOf(this.degree(L.sn[v]))) / 12); L.age[v] = 0; } else L.age[v] += q;
    if (L.gct[v] > 0) L.gct[v] -= q; L.fq[v] = L.sfq[v] * (L.gct[v] > 0 ? L.gcr[v] : 1);
    var t = all || v === h ? 1 : v === b ? w : 0; if (L.sg[v] > 0 || L.ve[v] < 0.0005) L.wv[v] += (t - L.wv[v]) * (L.ve[v] < 0.01 ? 1 : 0.05);
  }
};
WAEngine.prototype.ring = function (L) {
  var X = L.bx, Y = L.by, C = L.bc, S = L.bs, D = L.bd, T = L.bl8, G = L.bg, l = 0, r = 0, i, j, e, u, x, y, d;
  for (i = 0; i < 8; i++) if (T[i] > 0) { u = 0; e = i * 8 + 8; for (j = e - 8; j < e; j++) { x = X[j]; y = Y[j]; d = D[j]; if (d === 0) continue; X[j] = (x * C[j] - y * S[j]) * d; y = (x * S[j] + y * C[j]) * d; Y[j] = y; u += y; } l += u * G[i * 2]; r += u * G[i * 2 + 1]; }
  this.eL = l; this.eR = r;
};
WAEngine.prototype.bell = function (L, f, v, a, b) {
  var i, j, sr = this.sr, A = WA_BELL[0], B = WA_BELL[1], q = 0, bd = 1e18, x, r, g, t, w; for (i = 0; i < 8; i++) if (L.bl8[i] < bd) { bd = L.bl8[i]; q = i; }
  t = 9 * Math.pow(220 / Math.max(60, f), 0.45); L.bl8[q] = t * 2 * sr;
  for (i = 0; i < 8; i++) { r = A[i * 3] + (B[i * 3] - A[i * 3]) * (a < 0.35 ? 0 : a > 0.65 ? 1 : (a - 0.35) / 0.3); g = A[i * 3 + 1] + (B[i * 3 + 1] - A[i * 3 + 1]) * a; x = A[i * 3 + 2] + (B[i * 3 + 2] - A[i * 3 + 2]) * a; j = q * 8 + i; w = f * r * (1 + this.rand() * 0.0012); if (w > sr * 0.42) g = 0;
    g *= v * 0.3 * Math.pow(1 / (1 + Math.pow(w / (700 + 7000 * b * b), 2)), 0.5); w = 6.2831853 * Math.min(w, sr * 0.42) / sr; L.bx[j] = g; L.by[j] = 0; L.bc[j] = Math.cos(w); L.bs[j] = Math.sin(w); L.bd[j] = Math.exp(-6.9 / (t * x * sr)); }
  x = (this.rand() * 0.6 + 1) * 0.78539816; L.bg[q * 2] = Math.cos(x); L.bg[q * 2 + 1] = Math.sin(x); L.s[3] = v * (0.05 + 0.5 * b);
};
/* ---------- harp: strings that ring on, and figures written for two hands ---------- */
// the ladder: every note the hands can reach, from the bass up. Bass, fifth, octave, then all the chord tones above
WAEngine.prototype.ladder = function (L) {
  var n = 0, i, j, x, bass = 0, a, m = 0, P = this.pc, t, top;
  if (L.keys) {
    for (i = 0; i < WA_V; i++) if (L.sg[i] > 0) { if (!n || L.sn[i] < bass) bass = L.sn[i]; n++; }
    if (!n) { this.ln = 0; return; }
    if (n === 1) { this.chordOf(bass); for (i = 0; i < this.cn; i++) P[m++] = this.ch[i] % 12; } // one finger: the chord of the song is built on it
    else for (i = 0; i < WA_V; i++) if (L.sg[i] > 0) P[m++] = (L.sn[i] - bass) % 12;
    a = bass;
  } else {
    this.chordOf(L.lr); for (i = 0; i < this.cn; i++) P[m++] = this.ch[i] % 12; a = L.lr;
    if (L.nn1) bass = L.sn[0]; else { bass = a; while (bass > 50) bass -= 12; while (bass < 38) bass += 12; bass = this.near(bass + L.pitch, a, this.ch, this.cn); }
    for (i = 0; i < m; i++) { x = (P[i] + a - bass) % 12; P[i] = x < 0 ? x + 12 : x; }
  }
  for (i = 1; i < m; i++) { x = P[i]; for (j = i - 1; j >= 0 && P[j] > x; j--) P[j + 1] = P[j]; P[j + 1] = x; }
  var D = this.lad; n = 0; D[n++] = bass; top = Math.min(Math.max(90, bass + 24), bass + 46);
  for (i = 0; i < m; i++) if (P[i] > 4.5 && P[i] < 9.5) { D[n++] = bass + P[i]; break; }
  for (j = 1; j < 5; j++) for (i = 0; i < m; i++) { t = bass + j * 12 + P[i]; if (t - D[n - 1] > 0.5 && t <= top && n < 16) D[n++] = t; }
  this.ln = n;
};
WAEngine.prototype.rung = function (i) { var T = this.ln - 1; if (T < 1) return 0; i = i % (2 * T); return i > T ? 2 * T - i : i; }; // the hand turns back at the top
// one step of an arpeggio: writes this.ec notes in en (note), ev (strength), et (wait) and ed (length, in samples).
// ua = steps since the start of the song (which bar of the phrase), ur = steps since the last chord, z = samples in one step
// L = the layer: L.fig is a figure drawn by the user, L.vry how much each bar is played differently (the first note and the strong ones stay)
WAEngine.prototype.phrase = function (p, ua, ur, z, acc, sw, oc, L) {
  var F = (L && L.fig) || WA_FIGS[p] || WA_FIGS[0], n = F[2], B = F[3], j = ur % n, bar = Math.floor(ua / n), st = B[bar % B.length][j], D = this.lad, m = this.ln, sr = this.sr, e, i, k, x, v, t0 = 1 + (j & 1 ? sw * 0.45 * z : 0), d, vy = L ? L.vry : 0, r, h; this.ec = 0; if (m < 1) return;
  if (vy > 0 && bar !== L.vb) { L.vb = bar; r = this.uni(); L.vsh = r < vy * (bar % 4 === 3 ? 1 : 0.55) ? [1, -1, 2, -2][this.uni() * 4 | 0] : 0; } // the end of a bar answers higher or lower, above all every fourth bar
  if (vy > 0 && st.length === 0 && (j & 1) && this.uni() < vy * 0.13) { k = L.vl + (this.uni() < 0.5 ? 1 : -1); if (k > 0 && k < m) this.put(D[k], (0.6 - 0.3 * acc) * (WA_FIGG[p] || 1), t0, z, oc); }
  for (i = 0; i < st.length; i++) {
    e = st[i]; v = (e[2] === 2 ? 0.6 + 0.55 * acc : e[2] === 0 ? 0.6 - 0.42 * acc : 0.6) * (WA_FIGG[p] || 1); d = e[4] * z;
    if (e[0] === 0) {
      h = e[1]; r = e[3];
      if (vy > 0 && j > 0 && e[2] < 2) {
        x = this.uni(); k = h; if (j >= n >> 1) k += L.vsh; if (x < vy * 0.3) k += this.uni() < 0.5 ? 1 : -1; else if (x < vy * 0.42) continue; if (k > 0 && k < m) { if (k !== h) r = 0; h = k; }
        if (x > 1 - vy * 0.12 && h + 2 < m) this.put(D[h + 2], v * 0.6, t0 + z * 0.5, d * 0.5, oc);
      }
      k = this.rung(h); L && (L.vl = k); x = D[k]; if (r) x = this.over(k); this.put(x, v, t0 + i * 0.006 * sr, d, oc);
    }
    else if (e[0] === 1) for (k = 0; k < Math.min(m, 9); k++) this.put(D[k], v * (0.7 + 0.35 * k / m), t0 + k * Math.min(0.042 * sr, z * e[4] * 0.08) * (1 - 0.03 * k), d, oc);
    else if (e[0] === 2) for (k = 0; k < Math.min(7, m); k++) this.put(D[m - 1 - k], v * 0.75, t0 + k * Math.min(0.05 * sr, z * e[4] * 0.09), d, oc);
    else for (k = 0; k < m; k++) this.put(D[k], v * (0.5 + 0.6 * k / m), t0 + d * Math.pow(k / m, 0.85), d / m * 2, oc);
  }
};
WAEngine.prototype.put = function (n, v, t, d, oc) { n += 12 * oc; while (n > 100) n -= 12; var i = this.ec; if (i >= 24) return; this.en[i] = n; this.ev[i] = v; this.et[i] = t; this.ed[i] = d; this.ec = i + 1; };
// the note of the scale just above a chord note, if it is a whole tone away and rubs against nothing. Else the chord note itself
WAEngine.prototype.over = function (k) { var x = this.lad[k], y = this.pitchOf(this.degree(x) + 1), i, d; if (Math.abs(y - x - 2) > 0.1) return x; for (i = 0; i < this.ln; i++) { d = Math.abs(this.lad[i] - y) % 12; if (Math.abs(d - 1) < 0.2 || Math.abs(d - 11) < 0.2 || Math.abs(d - 6) < 0.2) return x; } return y; };
// one string. n = note, v = strength, w = wait in samples
WAEngine.prototype.string = function (L, n, v, w, b, hm) { // hm = a hammer, and where it strikes
  var sr = this.sr, f = 440 * Math.pow(2, (n - 69) / 12), i, j = 0, bd = 1e18, P, B, e, x, y, m, T, q, g, fh; if (f > sr * 0.2) return;
  for (i = 0; i < WA_HV; i++) { if (L.ht[i] > 0 && Math.abs(L.hn0[i] - n) < (hm ? 0.01 : 0.3) && L.hwt[i] === 0) this.mute(L, i, 0.12); x = L.ht[i]; if (x < bd) { bd = x; j = i; } }
  B = L.hs[j]; m = B.length; P = sr / f; if (P > m - 8) return;
  T = 5.2 * Math.pow(196 / f, 0.55) * (1 + 0.35 * b); if (T > 9) T = 9; g = Math.pow(10, -3 / (f * T));
  fh = Math.min(sr * 0.4, Math.max(3000, f * 3)); q = Math.pow(10, -3 / (f * (0.42 + 0.9 * b))) / g; q = (1 - q * q) / (2 * (1 - Math.cos(6.2831853 * fh / sr))); q = q <= 0 ? 0 : q >= 0.25 ? 0.5 : (1 - Math.sqrt(1 - 4 * q)) * 0.5;
  // the finger lets go: a pulse as long as the plucking point is far from the end, with edges as soft as the fingertip
  var be = hm || 0.4 - 0.25 * b, ed = Math.max(3, sr * 0.0009 * Math.pow(0.07, b)) / P, o = 1 / Math.sqrt(be * (1 - be)); if (ed > be) ed = be;
  B.fill(0); for (i = 1; i < P + 4; i++) { y = (P - i) / P; y -= Math.floor(y); if (y > 0.5 + be * 0.5) y -= 1; e = (be * 0.5 - Math.abs(y - be * 0.5)) / ed + 0.5; e = e <= 0 ? 0 : e >= 1 ? 1 : e * e * (3 - 2 * e); B[m - i] = (e - be) * o + this.rand() * 0.05 * (0.4 + b); }
  L.hw[j] = 0; L.hn0[j] = n; L.hf[j] = f; L.hg[j] = g; L.hz1[j] = q; L.hx[j] = 0; L.ha[j] = v * 0.3; L.he[j] = 0; L.ht[j] = T * 1.1 * sr; L.hwt[j] = w | 0; L.hdm[j] = 0;
  x = (n - 62) / 34; x = x < -0.85 ? -0.85 : x > 0.85 ? 0.85 : x; L.hpl[j] = Math.cos((x + 1) * 0.78539816); L.hpr[j] = Math.sin((x + 1) * 0.78539816); this.tuneS(L, j);
};
WAEngine.prototype.mute = function (L, i, t) { var g = Math.pow(10, -3 / (L.hf[i] * t)); if (g < L.hg[i]) L.hg[i] = g; L.ht[i] = Math.min(L.ht[i], t * 1.2 * this.sr); L.hdm[i] = 1; };
WAEngine.prototype.tuneS = function (L, i) { // third-order interpolation: in tune, and no treble lost
  var d = this.sr / (L.hf[i] * L.bend) - L.hz1[i], k = d | 0, x; if (k > L.hs[i].length - 6) k = L.hs[i].length - 6; if (k < 3) k = 3; x = d - k; L.hi[i] = k;
  L.hq0[i] = -x * (x - 1) * (x - 2) / 6; L.hq1[i] = (x + 1) * (x - 1) * (x - 2) / 2; L.hq2[i] = -(x + 1) * x * (x - 2) / 2; L.hq3[i] = (x + 1) * x * (x - 1) / 6;
};
// the same figures for the singers and the strings. Decay and Sustain shape every note, Release lets them overlap
WAEngine.prototype.arpV = function (L) {
  var sr = this.sr, x = WA_FLOW[L.ar], z = sr * 60 / this.bpm / x, i, j, u, ua;
  for (i = 0; i < 24; i++) if (L.aqt[i] > 0) { L.aqt[i] -= 16; if (L.aqt[i] <= 0) { j = L.aj = (L.aj + 1) % WA_V; L.asn[j] = L.sc[j] = L.aqn[i]; L.asg[j] = L.aqv[i]; L.avd[j] = L.aqv[i]; L.kk[j] = 1; L.avt[j] = Math.max(L.aqd[i] * 0.94, 0.06 * sr); if (L.ve[j] > 0.02) L.ve[j] *= 0.5; } }
  for (j = 0; j < WA_V; j++) if (L.avt[j] > 0) { L.avt[j] -= 16; L.asg[j] += (L.avd[j] * L.sus - L.asg[j]) * L.dcc; if (L.avt[j] <= 0) { L.avt[j] = 0; L.asg[j] = 0; } }
  if (L.lr !== L.hr0 && !L.keys) { L.hr0 = L.lr; L.hn = 0; this.chordOf(L.lr); for (j = 0; j < WA_V; j++) if (Math.abs(this.near(L.asn[j], L.lr, this.ch, this.cn) - L.asn[j]) > 0.3) { L.asg[j] = 0; L.avt[j] = -1; } } // notes of the old chord stop
  for (j = 0; j < WA_V; j++) if (L.avt[j] < 0 && L.asg[j] === 0) L.ve[j] *= 0.985;
  u = Math.floor((this.bt - 0.003 * this.bpm / 60) * x + 0.0001); if (u < 0 || u === L.step || !(this.playing || this.held > 0) || (!L.keys && L.gate < 0.0005)) return;
  L.step = ua = u; if (L.hn === 0) { L.ho = u; L.hn = 1; } u -= L.ho; if (u < 0) { L.ho = L.step; u = 0; } this.ladder(L); this.phrase(L.arp, ua, u, z, L.aac0, L.asw, L.aoc, L);
  for (i = 0; i < this.ec; i++) this.arpQ(L, this.en[i], this.ev[i] * (this.ec > 3 ? 0.6 : 1), this.et[i], this.ed[i]);
};
WAEngine.prototype.arpQ = function (L, n, v, t, d) { for (var i = 0; i < 24; i++) if (L.aqt[i] <= 0) { L.aqn[i] = n; L.aqv[i] = v; L.aqt[i] = t; L.aqd[i] = d; return; } };
// the delay of a layer: in time, from ear to ear as Ping-pong opens. It keeps ringing after the layer has stopped
WAEngine.prototype.dly = function (L) {
  if (L.dym <= 0 && L.yw === 0) return; var sr = this.sr, l = this.oL, r = this.oR, a, b, i, d, n, m, x, B = L.yl, C = L.yr;
  if ((L.yc++ & 15) === 0) { d = Math.min(B.length - 4, L.dyt * 60 / this.bpm * sr); if (L.yd === 0) L.yd = d; L.yt = d; L.yk = 1 - Math.exp(-6.2831853 * 500 * Math.pow(26, L.dyo) / sr); L.yx += (L.dym - L.yx) * 0.03; L.yf += (L.dyf - L.yf) * 0.03; L.ys += (L.dys - L.ys) * 0.03; if (L.dym <= 0 && L.yx < 0.0004) { L.yx = 0; L.yw = 0; L.yd = 0; B.fill(0); C.fill(0); L.yz.fill(0); return; } }
  m = B.length - 1; L.yw = 1; L.yd += (L.yt - L.yd) * 0.0003; d = L.yd; i = d | 0; n = d - i;
  a = B[(L.yp - i) & m]; a += (B[(L.yp - i - 1) & m] - a) * n; b = C[(L.yp - i) & m]; b += (C[(L.yp - i - 1) & m] - b) * n;
  L.yz[0] += (a - L.yz[0]) * L.yk; L.yz[1] += (b - L.yz[1]) * L.yk; a = L.yz[0]; b = L.yz[1]; L.yz[2] += (a - L.yz[2]) * 0.012; L.yz[3] += (b - L.yz[3]) * 0.012; a -= L.yz[2]; b -= L.yz[3]; // dark on top, clean below
  x = (l + r) * 0.6; B[L.yp] = l + (x - l) * L.ys + (a + (b - a) * L.ys) * L.yf; C[L.yp] = r * (1 - L.ys) + (b + (a - b) * L.ys) * L.yf; L.yp = (L.yp + 1) & m;
  this.oL = l + a * L.yx * 1.25; this.oR = r + b * L.yx * 1.25;
};
// the reverb of a layer: a WaveSky of its own after the delay. It runs at half the sample rate, which halves the load:
// a half-band filter brings the sound down and up again (flat to 10 kHz), 64 slow samples at a time. It works only when its Mix is up
var WA_HB = (function () { var o = [], k, w; for (k = 1; k < 12; k += 2) { w = 0.42 + 0.5 * Math.cos(Math.PI * k / 12) + 0.08 * Math.cos(2 * Math.PI * k / 12); o.push(Math.sin(Math.PI * k / 2) / (Math.PI * k) * w); } w = 0; for (k = 0; k < 6; k++) w += o[k]; for (k = 0; k < 6; k++) o[k] *= 0.25 / w; return o; })();
WAEngine.prototype.rvb = function (L) {
  if (L.rym <= 0 && !L.ru) return; var X = L.rx, Y = L.ry, U = L.ru1, V = L.ru2, H = WA_HB, w = L.rw, c = L.rc, a, b, i, k, m, l = this.oL, r = this.oR;
  if (!L.ru) { L.ru = true; L.rk = 0; L.rn = 0; X.fill(0); Y.fill(0); U.fill(0); V.fill(0); L.ro.fill(0); L.rq.fill(0); }
  X[w] = l; Y[w] = r; L.rw = (w + 1) & 63;
  if ((L.rn ^= 1) === 1) { // one slow sample out of two: down
    k = w - 11; a = X[k & 63] * 0.5; b = Y[k & 63] * 0.5; for (i = 0; i < 6; i++) { m = 2 * i + 1; a += H[i] * (X[(k - m) & 63] + X[(k + m) & 63]); b += H[i] * (Y[(k - m) & 63] + Y[(k + m) & 63]); }
    i = L.rk; L.ri[i] = a; L.rj[i] = b; c = L.rc = (c + 1) & 31; U[c] = L.ro[i]; V[c] = L.rq[i]; if (++L.rk > 63) { L.rk = 0; this.rvRun(L); } a = U[(c - 6) & 31]; b = V[(c - 6) & 31];
  } else { a = b = 0; for (i = 0; i < 6; i++) { a += H[i] * (U[(c - 6 - i) & 31] + U[(c - 5 + i) & 31]); b += H[i] * (V[(c - 6 - i) & 31] + V[(c - 5 + i) & 31]); } a *= 2; b *= 2; }
  L.rmx += (L.rym - L.rmx) * 0.0006; m = L.rmx; k = 1 - m * 0.45; this.oL = l * k + a * m * 1.9; this.oR = r * k + b * m * 1.9;
};
WAEngine.prototype.rvRun = function (L) {
  var M, z; if (L.rym <= 0 && L.rmx < 0.0004) { L.ru = false; L.rmx = 0; L.rs = ''; if (L.rv) L.rv.clear(); return; }
  if (!L.rv) L.rv = new TNSky(this.sr / 2); z = L.ryt + ' ' + L.ryd + ' ' + L.rys + ' ' + L.ryo;
  if (z !== L.rs) { M = WA_SK[L.ryt] || WA_SK[1]; if (L.rs !== '' && L.rs.split(' ')[0] !== String(L.ryt)) L.rv.clear(); L.rs = z; L.rv.set({ machine: L.ryt, decay: Math.log(L.ryd / 0.2) / Math.log(300), size: L.rys, a: M[1], b: M[2], tone: L.ryo, predelay: 0.15, duck: 0, mix: 1, lowend: 0.4, width: 0.6, diffusion: 0.8, moddepth: M[4], modrate: 0.4, gx: 0.5, gy: 0.7, out: 2 / 3, freeze: false }); }
  L.rv.process(L.ri, L.rj, L.ro, L.rq, 64);
};
WAEngine.prototype.harp = function (L, ctl) {
  var sr = this.sr, s = L.s, k = L.k, i, j, u, x, y, l = 0, r = 0, F, q, B, m, w, v, z;
  if (ctl) {
    i = Math.min(7, L.q1 * 8 | 0); x = WA_FLOW[i]; L.nn1 = !L.keys && this.nn(L) === 1 && L.pamt > 0 && this.g.lead !== L.i + 1;
    u = Math.floor((this.bt - 0.003 * this.bpm / 60) * x + 0.0001); q = this.nn(L); // 3 ms late: the chord has changed by then
    if (L.lr !== L.hr0 && !L.keys) { this.chordOf(L.lr); for (j = 0; j < WA_HV; j++) if (L.ht[j] > 0 && L.hr0 > 0) { y = this.near(L.hn0[j], L.lr, this.ch, this.cn); if (Math.abs(y - L.hn0[j]) > 0.3) this.mute(L, j, 0.5); } L.hr0 = L.lr; L.hn = 0; } // strings of the old chord are damped, common notes ring on
    if (L.keys && q === 0) for (j = 0; j < WA_HV; j++) if (L.ht[j] > 0 && !L.hdm[j]) this.mute(L, j, 0.15 + L.rel * 1.6);
    if (u >= 0 && u !== L.step && q > 0 && (L.keys || (L.gate > 0.0005 && (this.playing || this.held > 0)))) {
      L.step = F = u; if (L.hn === 0) { L.ho = u; L.hn = 1; } u = u - L.ho; if (u < 0) { L.ho = L.step; u = 0; } this.ladder(L);
      v = 1; if (L.keys) { v = 0; for (i = 0; i < WA_V; i++) if (L.sg[i] > 0) { y = L.atk < 0.03 ? L.sg[i] : Math.min(L.sg[i], L.ve[i]); if (y > v) v = y; } v *= 1.43; }
      this.phrase(L.arp, F, u, sr * 60 / this.bpm / x, L.aac0, L.asw, L.aoc, L);
      for (i = 0; i < this.ec; i++) this.string(L, this.en[i], v * this.ev[i] * (1.02 + 0.05 * this.rand()) * (this.ec > 3 ? 0.8 : 1), this.et[i] + this.uni() * 0.004 * sr, L.q2);
    }
  }
  this.strings(L, ctl);
};
WAEngine.prototype.strings = function (L, ctl) {
  var s = L.s, k = L.k, sr = this.sr, i, x, y, l = 0, r = 0, q, B, m, w, j;
  if (ctl) {
    if (L.lfp > 0 || L.hbd) { L.hbd = L.lfp > 0; for (j = 0; j < WA_HV; j++) if (L.ht[j] > 0) this.tuneS(L, j); }
    if (k[20] === 0) { this.coef(k, 0, 175, 0.9); this.coef(k, 3, 390, 0.8); this.coef(k, 6, 1150, 1.1); k[20] = 1 - Math.exp(-1 / (0.0012 * sr)); } // soundboard
  }
  var ht = L.ht, hx = L.hx, he = L.he, hw = L.hw, c = k[20], n = L.hct, al = L.hal, wt = L.hwt, S = L.hs, hi = L.hi, q0 = L.hq0, q1 = L.hq1, q2 = L.hq2, q3 = L.hq3, z1 = L.hz1, hg = L.hg, ha = L.ha, pl = L.hpl, pr = L.hpr;
  if (ctl) { n = 0; for (j = 0; j < WA_HV; j++) if (ht[j] > 0) L.hal[n++] = j; L.hct = n; } // the strings that sound
  for (q = 0; q < n; q++) {
    j = al[q]; if (wt[j] > 0) { wt[j]--; continue; } if (ht[j] <= 0) continue;
    B = S[j]; m = B.length - 1; w = hw[j]; i = w - hi[j];
    x = B[(i + 1) & m] * q0[j] + B[i & m] * q1[j] + B[(i - 1) & m] * q2[j] + B[(i - 2) & m] * q3[j];
    y = (x + (hx[j] - x) * z1[j]) * hg[j]; hx[j] = x; B[w] = y; hw[j] = (w + 1) & m; ht[j]--;
    he[j] += (1 - he[j]) * c; y *= ha[j] * he[j]; if (ht[j] < 2000) y *= ht[j] / 2000; l += y * pl[j]; r += y * pr[j];
  }
  x = l; y = r; this.svf(s, 0, l, k[0], k[1], k[2]); x += this.bp * 0.5; this.svf(s, 2, l, k[3], k[4], k[5]); x += this.bp * 0.35; this.svf(s, 4, l, k[6], k[7], k[8]); x += this.bp * 0.2;
  this.svf(s, 6, r, k[0], k[1], k[2]); y += this.bp * 0.5; this.svf(s, 8, r, k[3], k[4], k[5]); y += this.bp * 0.35; this.svf(s, 10, r, k[6], k[7], k[8]); y += this.bp * 0.2;
  L.tL = x; L.tR = y;
};
// loudness of the notes, for the breath and the bow that go with them
WAEngine.prototype.env01 = function (L) { var m = 0, v; for (v = 0; v < WA_V; v++) if (L.ve[v] > m) m = L.ve[v]; return m * 1.7 > 1 ? 1 : m * 1.7; };
WAEngine.prototype.pluck = function (L, f, amp, dec, p) { if (f > this.sr * 0.4) return; var i = L.gi; this.spawn(L, f, amp, dec, 0, 0); L.gl[i] = Math.cos(p * 1.5707963); L.gr[i] = Math.sin(p * 1.5707963); };

/* ---------- one layer: texture, tuned strings, band, tone, movement ---------- */
WAEngine.prototype.comb = function (L, v, l, r) {
  // plucked-string resonator: fractional delay with a soft lowpass in the loop
  L.d[v] += (L.dt[v] - L.d[v]) * 0.006;
  var bl = L.cl[v], br = L.cr[v], m = this.mask, x = L.w - L.d[v]; if (x < 0) x += this.size;
  var i = x | 0, f = x - i, j = (i + 1) & m; i &= m;
  L.zl[v] += (bl[i] + (bl[j] - bl[i]) * f - L.zl[v]) * 0.7; L.zr[v] += (br[i] + (br[j] - br[i]) * f - L.zr[v]) * 0.7;
  L.hl[v] += (l - L.hl[v]) * L.hc[v]; L.hr[v] += (r - L.hr[v]) * L.hc[v]; // the loop also rings at 0 Hz: keep rumble out of it
  var g = L.g[v], yl = l - L.hl[v] + g * L.zl[v], yr = r - L.hr[v] + g * L.zr[v];
  bl[L.w] = yl; br[L.w] = yr;
  g = Math.sqrt(1 - g * g) * 1.35 + 0.05; this.oL = yl * g; this.oR = yr * g;
};

WAEngine.prototype.curve = function (T, p) {
  var fi = p * 512, i = fi | 0; if (i >= 512) return T[512];
  return T[i] + (T[i + 1] - T[i]) * (fi - i);
};

WAEngine.prototype.layer = function (L, beats, bpf, run) {
  var sr = this.sr, ph, tb = (this.clock - L.trigClock) * bpf, live = run, v, one = L.mode === 3;
  if (L.mode === 0) ph = beats / L.rate;
  else if (L.mode === 1) { if (run) { L.fph += L.hz / sr; if (L.fph > 1e6) L.fph -= 1e6; } ph = L.fph; }
  else { ph = L.fired ? tb / L.rate : 0; if (one) { live = L.fired && ph < 1; if (ph > 0.99999) ph = 0.99999; } else live = L.fired && (run || ph < 1); }
  if (ph < 0) ph = 0;
  var cyc = Math.floor(ph), p = ph - cyc, val, i;
  if (cyc !== L.cyc) { L.cyc = cyc; L.rnd[0] = 0; L.rnd[8] = 0; for (i = 1; i < 8; i++) L.rnd[i] = this.rand(); }
  L.ph = p; val = this.curve(L.A, p); L.tv = this.curve(L.T, p); L.pv = this.curve(L.P, p); L.gv = this.curve(L.G, p);
  var mo = this.g.morph;
  if (mo > 0) { val += (this.curve(L.A2, p) - val) * mo; L.tv += (this.curve(L.T2, p) - L.tv) * mo; L.pv += (this.curve(L.P2, p) - L.pv) * mo; L.gv += (this.curve(L.G2, p) - L.gv) * mo; }
  if (L.chaos > 0) {
    var ri = p * 8, r0 = ri | 0, rf = ri - r0; rf = rf * rf * (3 - 2 * rf); rf = L.chaos * (L.rnd[r0] + (L.rnd[r0 + 1] - L.rnd[r0]) * rf);
    val += rf * 0.9; val = val < 0 ? 0 : val > 1 ? 1 : val; L.tv += rf * 0.5; L.tv = L.tv < 0 ? 0 : L.tv > 1 ? 1 : L.tv;
  }
  L.val = val + L.smc * (L.val - val);
  // the notes: held keys (Keys), or the chord built on the last note (Always)
  var ksum = 0, V = this.V, ctl = (L.cnt++ & 15) === 0, vt;
  if (ctl) {
    L.dcc = 1 - Math.exp(-16 / (Math.max(0.01, L.dec) * 0.4 * sr));
    // LFO: sine, triangle, falling saw, square, random steps
    L.lfph += L.lfr * 16 / sr; if (L.lfph >= 1) { L.lfph -= Math.floor(L.lfph); if (L.lfs === 4) L.lfn = this.rand(); }
    vt = L.lfph; L.lfv = L.lfs === 0 ? Math.sin(6.2831853 * vt) : L.lfs === 1 ? 1 - 4 * Math.abs(((vt + 0.75) % 1) - 0.5) : L.lfs === 2 ? 1 - 2 * vt : L.lfs === 3 ? (vt < 0.5 ? 1 : -1) : (L.lfn || 0);
    // harmony: one layer leads, its Pitch curve gives the root of the chords. The other ALWAYS layers follow it, or sing one line of their own
    var own = (L.pv - 0.5) * 2 * L.pamt, st = L.pitch + own, base, lead = this.g.lead === L.i + 1, tune = L.pamt > 0 && !lead && !L.keys, top = this.g.root, C, cn, a, w;
    if (lead) { base = this.g.root + (L.pamt > 0 ? own : 0); L.root = L.pq ? this.snap(Math.round(base * 1000) / 1000) : base; }
    a = this.g.lead > 0 ? this.L[this.g.lead - 1].root : this.snap(this.g.root); if (!(a > 0)) a = this.snap(this.g.root);
    if (a !== L.lr) { if (L.lr > 0) L.damp = 1; L.lr = a; }
    this.chordOf(a); C = this.ch; cn = this.cn; // semitones above the root
    L.shf = L.pitch; L.solo = -1;
    if (L.keys) {
      for (v = 0; v < WA_V; v++) { vt = V[v].vel * 0.7;
        if (V[v].gate) { // attack, then decay to the sustain level
          if (L.sg[v] === 0 || L.vn[v] !== V[v].note) { L.vd[v] = 1; L.vs[v] = 0; L.vn[v] = V[v].note; }
          if (L.vs[v] === 0 && L.ve[v] >= vt * 0.9) L.vs[v] = 1; if (L.vs[v] > 0) L.vd[v] += (L.sus - L.vd[v]) * L.dcc; L.sg[v] = Math.max(0.00001, vt * L.vd[v]);
        } else L.sg[v] = 0;
        if (V[v].note >= 0) { vt = V[v].note + st; if (L.pq && L.pamt > 0) vt = this.snap(vt); L.sn[v] = vt; } }
      base = this.g.root + st;
    } else if (tune) {
      base = this.g.root + st; if (L.pq) base = this.snap(Math.round(base * 1000) / 1000);
      for (v = 0; v < WA_V; v++) { L.sg[v] = v ? 0 : 0.8; L.sn[v] = base; }
    } else {
      for (v = 0; v < WA_V; v++) {
        if (v >= cn) { L.sg[v] = 0; continue; }
        vt = a + C[v];
        if (v > 0) { while (vt > top + 15) vt -= 12; while (vt < top + 2) vt += 12; } // the upper voices stay close: they move by small steps
        this.cv[v] = vt;
      }
      // no semitone and no minor ninth between two voices: they open into a major seventh
      for (w = 0; w < 3; w++) for (v = 0; v < cn; v++) for (var z = 0; z < cn; z++) { vt = this.cv[v] - this.cv[z]; if (vt > 0.5 && vt < 1.5) this.cv[z] += 12; else if (vt > 12.5 && vt < 13.5) this.cv[z] += 24; }
      for (v = 0; v < cn; v++) { L.sn[v] = this.near(this.cv[v] + L.pitch, a, C, cn); L.sg[v] = 1 / Math.sqrt(cn); }
      L.shf = L.sn[0] - this.cv[0]; if (L.tex === 3) { base = -99; for (v = 0; v < cn; v++) if (this.cv[v] > base) base = this.cv[v]; L.solo = base; }
      base = this.near(a + L.pitch, a, C, cn);
    }
    // arpeggio: a choir or a string section plays the figure, one player after the other
    if (L.av > 0 && waArps(L.tex)) { L.nn1 = tune; this.arpV(L); L.aon = true; for (v = 0; v < WA_V; v++) { L.sg[v] = L.asg[v]; L.sn[v] = L.asn[v]; } } else if (L.aon) { L.aon = false; L.asg.fill(0); L.aqt.fill(0); L.hr0 = -1; }
    // the envelope of an ALWAYS layer starts again with each new chord or note
    if (Math.abs(L.sn[0] - L.nk) > 0.3 || L.gate < 0.002) { L.nk = L.sn[0]; L.gst = 0; if (L.gate < 0.002) L.ge = 1; }
    if (L.keys || L.aon || L.sus > 0.999) { L.ge = 1; } else if (L.gst === 0) { L.ge += (1 - L.ge) * (1 - Math.exp(-16 / (Math.max(0.004, L.atk * 0.45) * sr))); if (L.ge > 0.93 && L.gate > 0.9) L.gst = 1; } else L.ge += (L.sus - L.ge) * L.dcc;
    var bend = L.lfv * L.lfp * L.lfp * 12; L.bend = Math.pow(2, bend / 12);
    for (v = 0; v < WA_V; v++) {
      if (L.ve[v] < 0.001) L.sc[v] = L.sn[v]; else L.sc[v] += (L.sn[v] - L.sc[v]) * this.gld;
      L.sfq[v] = 440 * Math.pow(2, (L.sc[v] - 69 + bend) / 12);
    }
    L.f = 440 * Math.pow(2, (base - 69 + bend) / 12); if (L.f > sr * 0.2) L.f = sr * 0.2; L.ratio = L.f / 220;
    vt = (L.gv - 0.5) * 2; val = L.p1 + vt * L.g1; L.q1 = val < 0 ? 0 : val > 1 ? 1 : val; val = L.p2 + vt * L.g2; L.q2 = val < 0 ? 0 : val > 1 ? 1 : val;
    L.cal = this.calOf(L.tex, L.q1, L.q2);
    if (L.tuned > 0) { var t60 = 0.04 * Math.pow(120, L.ring);
      for (v = 0; v < WA_V; v++) { var D = sr / Math.min(L.sfq[v] || 110, sr * 0.12); D = Math.min(D, this.size - 4); L.dt[v] = D - 0.4286; L.hc[v] = 3.1 / D; L.g[v] = Math.min(0.9985, Math.pow(0.001, D / (sr * t60))); } }
    this.coef(L.fk, 0, 60 * Math.pow(300, L.cut) * Math.pow(2, (L.tv - 0.5) * 10 * L.tamt - this.g.breathe * 2.2 * (1 - this.brv) + L.lfv * L.lff * 3), 0.8 * Math.pow(0.05, L.res)); L.rg = 1 / (1 + 0.6 * L.res);
    L.aac = 1 - Math.exp(-1 / ((L.tex > 1 ? 0.005 : 0.018) * sr)); L.arc = 1 - Math.exp(-1 / (Math.min(1.2, 0.03 + L.rel * 0.12) * sr)); L.relc = 1 - Math.exp(-1 / (Math.max(0.005, L.rel) * 0.4 * sr)); L.atc = 1 - Math.exp(-1 / (Math.max(0.004, L.atk * 0.45) * sr));
  }
  for (v = 0; v < WA_V; v++) {
    vt = L.sg[v]; L.ve[v] += (vt - L.ve[v]) * (L.aon ? (vt > L.ve[v] ? L.aac : L.arc) : (vt > L.ve[v] ? (L.keys ? L.atc : 0.002) : (L.keys ? (vt > 0 ? 0.01 : L.relc) : 0.002))); if (L.ve[v] < 0.0001 && vt === 0) L.ve[v] = 0;
    if (L.ve[v] > ksum) ksum = L.ve[v];
  }
  if (L.keys && L.mode < 2) live = true;
  L.gate += ((live ? 1 : 0) - L.gate) * (L.keys ? this.att : live ? L.atc : L.relc);
  if (!L.on || (L.gate < 0.0002 && !live) || (L.keys && ksum === 0 && !L.held)) { this.oL = 0; this.oR = 0; return; }
  if (L.keys) { if (ksum > 0) L.held = (sr * 6) | 0; else L.held--; }
  if (L.nt >= 0) { L.fd -= 1 / (0.03 * sr); if (L.fd <= 0) { L.fd = 0; L.tex = L.nt; L.nt = -1; this.clearLayer(L); L.cal = this.calOf(L.tex, L.q1, L.q2); } } else if (L.fd < 1) { L.fd += 1 / (0.08 * sr); if (L.fd > 1) L.fd = 1; }
  this.tex(L, ctl);
  var tonal = waTonal(L.tex), raw = L.keys && !tonal && L.tex !== 12 ? ksum * 1.4 : 1, T = L.tuned, l = L.tL * L.cal, r = L.tR * L.cal, wl = l * raw, wr = r * raw;
  // tuned part: one ringing string for each note
  if (T > 0) {
    var tl = 0, tr = 0;
    for (v = 0; v < WA_V; v++) if (L.ve[v] > 0) { this.comb(L, v, l, r); tl += this.oL * L.ve[v]; tr += this.oR * L.ve[v]; }
    var c0 = Math.sqrt(1 - T), c1 = Math.sqrt(T); wl = wl * c0 + tl * c1; wr = wr * c0 + tr * c1;
  }
  L.w = (L.w + 1) & this.mask;
  // band
  if (L.band === 1) { wl = this.lp4(L.xs, 0, wl, this.cLo); wr = this.lp4(L.xs, 4, wr, this.cLo); }
  else if (L.band === 3) { wl = this.hp4(L.xs, 0, wl, this.cHi); wr = this.hp4(L.xs, 4, wr, this.cHi); }
  else if (L.band === 2) { wl = this.lp4(L.xs, 8, this.hp4(L.xs, 0, wl, this.cLo), this.cHi); wr = this.lp4(L.xs, 12, this.hp4(L.xs, 4, wr, this.cLo), this.cHi); }
  // tone
  wl = this.svf(L.fs, 0, wl, L.fk[0], L.fk[1], L.fk[2]); wr = this.svf(L.fs, 2, wr, L.fk[0], L.fk[1], L.fk[2]); wl *= L.rg; wr *= L.rg;
  // level curve, then follow the input (+) or fill its silences (-)
  L.gsm += (L.ge - L.gsm) * 0.02; L.lfz += (L.lfv - L.lfz) * 0.01;
  var am = (1 - L.depth + L.depth * L.val) * L.gsm * (1 - L.lfa * (0.5 - 0.5 * L.lfz)) * L.gate * L.fd * L.lev * WA_BG[L.band] * (1 - this.g.breathe * 0.85 * (1 - this.brv)), fo = this.fol[L.band];
  am *= L.follow >= 0 ? 1 - L.follow + L.follow * fo : 1 + L.follow * fo;
  if (L.chk > 0 && L.chk - 1 !== L.i) am *= 1 - L.cha * this.L[L.chk - 1].sf; // choked by another layer
  var mid = (wl + wr) * 0.5, sd = (wl - wr) * 0.5 * L.width, an = (L.pan + 1) * 0.78539816;
  this.oL = (mid + sd) * am * Math.cos(an) * 1.41421356; this.oR = (mid - sd) * am * Math.sin(an) * 1.41421356;
};

WAEngine.prototype.process = function (iL, iR, oL, oR, n) {
  for (var o = 0; o < n; o += 128) this.block(iL, iR, oL, oR, o, Math.min(128, n - o));
};
// up to 128 samples: layers and noise bus, then the FX rack, then the output
WAEngine.prototype.block = function (iL, iR, oL, oR, off, n) {
  var sr = this.sr, g = this.g, bpf = this.bpm / 60 / sr, q, i; this.att = 1 - Math.exp(-1 / (0.004 * sr));
  this.cF = 1 - Math.exp(-1 / (0.003 * sr)); this.cS = 1 - Math.exp(-1 / (0.2 * sr)); this.cR = 1 - Math.exp(-1 / (0.07 * sr));
  this.dmp = Math.exp(-1 / (0.09 * sr)); this.gld = 1 - Math.exp(-16 / (0.055 * sr));
  var bl = this.bl, br = this.br, cl = this.cl, cr = this.cr, fx = this.fx, m = this.mb, l, r, x, a, L, j, run;
  for (j = 0; j < n; j++) {
    run = this.playing || this.held > 0; this.inp.run(this.pos * bpf, this.bpm, this.playing, (this.clock & 15) === 0);
    this.file.run(this.pos * bpf, this.playing); l = (iL[off + j] + this.inp.oL + this.file.oL) * g.inG; r = (iR[off + j] + this.inp.oR + this.file.oR) * g.inG; a = Math.abs(l) > Math.abs(r) ? Math.abs(l) : Math.abs(r); if (a > m[4]) m[4] = a;
    var mo = (l + r) * 0.5;
    // transient detector
    this.ef = a > this.ef ? a : this.ef * this.relF; this.es += (a - this.es) * this.slowC;
    if (this.hold > 0) this.hold--;
    else if (this.ef > g.thr && this.ef > this.es * 2.2) { this.trigger(1); this.hold = (sr * 0.09) | 0; }
    // input envelope of each band: a layer listens to the band it works in
    var e = this.env;
    for (i = 0; i < 4; i++) {
      x = i === 0 ? a : i === 1 ? this.lp4(this.xi, 0, mo, this.cLo) : i === 2 ? this.lp4(this.xi, 8, this.hp4(this.xi, 4, mo, this.cLo), this.cHi) : this.hp4(this.xi, 12, mo, this.cHi) * 2;
      x = Math.abs(x); e[i] = x > e[i] ? e[i] + (x - e[i]) * 0.02 : e[i] * this.relE;
      x = e[i] / (g.thr * 2); x = x > 1 ? 1 : x; this.fol[i] += (x - this.fol[i]) * 0.02;
    }
    run = this.playing || this.held > 0; var beats = this.pos * bpf, nl = 0, nr = 0; this.chn.bpm = this.bpm; this.chn.run(l, r); this.iL = this.chn.tl; this.iR = this.chn.tr; l = this.chn.ol; r = this.chn.or; this.bt = beats;
    if ((this.clock & 15) === 0) this.brv = 0.5 - 0.5 * Math.cos(6.2831853 * ((beats / g.bcyc + 0.12) % 1));
    for (q = 0; q < WA_L; q++) {
      L = this.L[q]; this.layer(L, beats, bpf, run); this.dly(L); this.rvb(L);
      nl += this.oL; nr += this.oR; L.msq += (this.oL * this.oL + this.oR * this.oR) * 0.5;
      // what the other layers hear of this one: an onset detector (triggers) and a follower (choke)
      x = Math.abs(this.oL) + Math.abs(this.oR); L.ef += (x - L.ef) * this.cF; L.es += (x - L.es) * this.cS;
      if (L.eh > 0) L.eh--;
      else if ((L.ef > L.es * 2 && L.ef > 0.008) || (L.val > 0.5 && L.pvl <= 0.5 && L.ef > 0.004)) { L.eh = (sr * 0.12) | 0; this.trigger(3 + q); }
      L.pvl = L.val; x = L.lev > 0 ? L.ef / (0.12 * L.lev) : 0; x = x > 1 ? 1 : x; L.sf += (x - L.sf) * (x > L.sf ? this.cF : this.cR);
    }
    // bus of the layers: Warmth (saturation at a matched level)
    if (g.heat > 0) { nl = Math.tanh(nl * this.hk) * this.hg; nr = Math.tanh(nr * this.hk) * this.hg; }
    l *= g.dry; r *= g.dry; nl *= g.noise; nr *= g.noise;
    if (fx.to) { nl += l; nr += r; l = 0; r = 0; }
    bl[j] = nl; br[j] = nr; cl[j] = l; cr[j] = r; this.clock++; if (run) this.pos++;
  }
  this.chn.flush();
  if (fx.order) { this.fxRun(fx.sky, bl, br, n); this.fxRun(fx.tape, bl, br, n); } else { this.fxRun(fx.tape, bl, br, n); this.fxRun(fx.sky, bl, br, n); }
  var F = this.flt, fo = g.cutoff < 19900 ? 1 : 0, fw, fy; if (fo && F.on === 0) F.s.fill(0);
  for (j = 0; j < n; j++) {
    l = cl[j]; r = cr[j]; nl = bl[j]; nr = br[j];
    F.on += (fo - F.on) * 0.004; if (!fo && F.on < 0.0001) F.on = 0;
    if (F.on > 0) { // on everything, or on the noise alone
      if ((F.c++ & 15) === 0) {
        F.lc += (Math.log(Math.max(20, Math.min(g.cutoff, sr * 0.45))) - F.lc) * 0.03; F.k += (0.765 * Math.pow(0.06, Math.max(0, Math.min(1, g.reso))) - F.k) * 0.03; F.up += (1 - 0.4 * g.reso - F.up) * 0.03; F.all += (g.fall - F.all) * 0.03; F.g = Math.tan(3.14159265 * Math.exp(F.lc) / sr);
      }
      fw = nl + l * F.all; fy = this.vcf(F.s, 0, fw, F.g, F.k) * F.up; nl += (fy - fw) * F.on;
      fw = nr + r * F.all; fy = this.vcf(F.s, 4, fw, F.g, F.k) * F.up; nr += (fy - fw) * F.on;
    }
    l = (l + nl) * g.outG; r = (r + nr) * g.outG;
    x = Math.abs(l); if (x > 0.8) l = (l > 0 ? 1 : -1) * (0.8 + 0.2 * Math.tanh((x - 0.8) / 0.2));
    x = Math.abs(r); if (x > 0.8) r = (r > 0 ? 1 : -1) * (0.8 + 0.2 * Math.tanh((x - 0.8) / 0.2));
    if (l !== l || r !== r) { l = 0; r = 0; this.reset(); }
    oL[off + j] = l; oR[off + j] = r;
    m[0] += l * l; m[1] += r * r; l = Math.abs(l); r = Math.abs(r); if (l > m[2]) m[2] = l; if (r > m[3]) m[3] = r;
    if (++this.bc >= 1024) {
      this.bc = 0; m[0] = Math.sqrt(m[0] / 1024); m[1] = Math.sqrt(m[1] / 1024); m[5] = this.trigs; m[6] = this.fol[0]; m[7] = run ? this.pos * bpf : -1;
      for (q = 0; q < WA_L; q++) { L = this.L[q]; var z = 8 + q * 8; m[z] = L.ph; m[z + 1] = L.val; m[z + 2] = L.tv; m[z + 3] = L.pv; m[z + 4] = Math.sqrt(L.msq / 1024); m[z + 5] = L.gate; m[z + 6] = L.gv; m[z + 7] = L.lfv; L.msq = 0; }
      z = 8 + WA_L * 8; m[z] = fx.tape.e.pk * fx.tape.f; m[z + 1] = fx.tape.f > 0 ? fx.tape.e.A.vNow : 0; m[z + 2] = fx.sky.e.peak * fx.sky.f; m[z + 3] = this.brv; m[z + 4] = this.file.f > 0 ? this.file.pos : -1; fx.tape.e.pk = 0; fx.sky.e.peak = 0;
      if (this.post) this.post(new Float32Array(m)); m.fill(0);
    }
  }
};
WAEngine.prototype.reset = function () {
  for (var i = 0; i < WA_L; i++) { this.clearLayer(this.L[i]); this.L[i].val = 0; }
  this.fx.tape.re = true; this.fx.sky.re = true; this.fx.tape.f = 0; this.fx.sky.f = 0;
  this.flt.s.fill(0);
};
