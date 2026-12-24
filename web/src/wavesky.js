// WaveSky by Eric Tripper: ambient reverb machine. Same maths as the WaveSky engine.
// 16-line FDN (Hadamard), input diffusion, modulated delays + inline allpass, two-band decay, early reflections,
// in-loop shimmer (2 voices), bloom cascade, auto-swell, tape echoes, room model, freeze, ducking, wet EQ and width.
// Left out here: the motion LFO. The output has no clipper of its own: the plug-in's output has one.
var TNSky = (function () {
var N = 16;
var BASE_MS = [29.7, 37.1, 41.1, 43.7, 53.0, 59.9, 67.7, 73.3, 79.3, 83.9, 89.3, 97.1, 101.9, 107.3, 113.9, 127.1];
var AP_MS = [1.13, 1.71, 2.33, 1.31, 2.93, 1.97, 3.11, 2.13, 1.53, 2.71, 3.37, 1.23, 2.51, 1.83, 3.71, 2.23];
var SGN_L = [1, -1, 1, 1, -1, 1, -1, -1, 1, 1, -1, 1, -1, 1, 1, -1];
var SGN_R = [1, 1, -1, 1, 1, -1, -1, 1, -1, 1, 1, -1, 1, -1, 1, -1];
var IN_SGN = [1, 1, -1, 1, -1, -1, 1, -1, 1, -1, 1, 1, -1, 1, -1, 1];
var DIFF_MS_L = [4.77, 3.59, 12.73, 9.30], DIFF_MS_R = [4.93, 3.71, 13.27, 8.87], BLOOM_MS = [61, 97, 149, 211];
var ER_L = [4.3, 7.9, 11.7, 16.1, 21.3, 27.9, 35.3, 44.1], ER_R = [5.1, 9.3, 13.1, 18.7, 23.9, 31.1, 39.7, 48.3];
// machines: ROOM HALL PLATE HALO NEBULA BLOSSOM TIDE ECHOES GEOMETRY. smallest and largest size, inline diffusion, deepest modulation (ms)
var MACH = [[.12, .5, .5, .4], [.45, 1.3, .55, .8], [.22, .65, .8, .5], [.5, 1.4, .6, 1], [.9, 2.4, .8, 2], [.5, 1.5, .6, 1], [.45, 1.3, .6, .9], [.4, 1.2, .55, .7], [.15, .9, .5, .35]];
var INTERVALS = [[0.5, 0], [0.7492, 0], [1.3348, 0], [1.4983, 0], [2, 0], [2, 2.9966], [2, 4]];
var SHAPES = [[1, 1], [1, 1.6], [1, 3.2], [2.6, 1]];

function pow2(n) { var p = 1; while (p < n) p <<= 1; return p; }
function clamp(v, a, b) { return v < a ? a : v > b ? b : v; }
function read(buf, mask, w, d) { // linear
  var pos = w - d, i = Math.floor(pos), f = pos - i, a = buf[i & mask], b = buf[(i + 1) & mask];
  return a + (b - a) * f;
}
function readH(buf, mask, w, d) { // cubic hermite
  var pos = w - d, i = Math.floor(pos), f = pos - i, xm = buf[(i - 1) & mask], x0 = buf[i & mask], x1 = buf[(i + 1) & mask], x2 = buf[(i + 2) & mask];
  var c1 = 0.5 * (x1 - xm), c2 = xm - 2.5 * x0 + 2 * x1 - 0.5 * x2, c3 = 0.5 * (x2 - xm) + 1.5 * (x0 - x1);
  return ((c3 * f + c2) * f + c1) * f + x0;
}
// smoothing written for blocks of 128 samples, at the same speed for any block length (a host may send fewer)
function per(k, n) { return n === 128 ? k : 1 - Math.pow(1 - k, n / 128); }
function biq(o, hi, f, q, fs) {
  var w = 2 * Math.PI * Math.min(f, fs * 0.45) / fs, c = Math.cos(w), al = Math.sin(w) / (2 * q), a0 = 1 + al;
  o[0] = (hi ? (1 + c) / 2 : (1 - c) / 2) / a0; o[1] = (hi ? -(1 + c) : 1 - c) / a0; o[2] = o[0]; o[3] = (-2 * c) / a0; o[4] = (1 - al) / a0;
}
function eq(c, f, x) { var y = c[0] * x + c[1] * f[0] + c[2] * f[1] - c[3] * f[2] - c[4] * f[3]; f[1] = f[0]; f[0] = x; f[3] = f[2]; f[2] = y; return y; }

function Allpass(size) { this.b = new Float32Array(pow2(size)); this.m = this.b.length - 1; this.w = 0; }
Allpass.prototype.runFrac = function (x, d, g) { var r = read(this.b, this.m, this.w, d), v = x + g * r; this.b[this.w] = v; this.w = (this.w + 1) & this.m; return r - g * v; };
Allpass.prototype.run = function (x, d, g) { var r = this.b[(this.w - d) & this.m], v = x + g * r; this.b[this.w] = v; this.w = (this.w + 1) & this.m; return r - g * v; };

function Shifter(fs, p) { this.G = Math.round(fs * 0.075); this.p = p; }
Shifter.prototype.run = function (buf, mask, w, ratio) {
  var G = this.G, p = this.p - (ratio - 1) / G;
  if (p < 0) p += 1; else if (p >= 1) p -= 1;
  this.p = p;
  var p2 = p + 0.5 >= 1 ? p - 0.5 : p + 0.5, s1 = Math.sin(Math.PI * p), s2 = Math.sin(Math.PI * p2);
  return read(buf, mask, w, p * G + 2) * s1 * s1 + read(buf, mask, w, p2 * G + 2) * s2 * s2;
};
function aps(ms, fs, k) { return ms.map(function (m) { return new Allpass(Math.ceil(fs * m / 1000 * k)); }); }

function Sky(fs) {
  var i; this.fs = fs; this.p = {}; this.er = null;
  this.lenInc = new Float64Array(N);
  this.cDiffL = new Float64Array(4); this.cDiffR = new Float64Array(4); this.cBloomL = new Float64Array(4); this.cBloomR = new Float64Array(4);
  this.rs = new Float64Array(5); this.rsInc = new Float64Array(5); // ramped: mod depth, early scale, diffusion, inline diffusion, bloom g
  this.ri = [new Float64Array(4), new Float64Array(4), new Float64Array(4), new Float64Array(4)];
  this.tDL = new Float64Array(32); this.tDR = new Float64Array(32); this.tGL = new Float64Array(32); this.tGR = new Float64Array(32);
  this.cDL = new Float64Array(32); this.cDR = new Float64Array(32); this.cGL = new Float64Array(32); this.cGR = new Float64Array(32);
  var L = pow2(Math.ceil(fs * (0.1271 * 2.6 + 0.012)) + 8);
  this.mask = L - 1; this.w = 0; this.lines = []; this.ap = []; this.apD = [];
  for (i = 0; i < N; i++) { this.lines.push(new Float32Array(L)); this.ap.push(new Allpass(Math.ceil(fs * 0.005))); this.apD.push(Math.round(AP_MS[i] * fs / 1000)); }
  this.len = new Float64Array(N); this.lpLow = new Float64Array(N); this.damp = new Float64Array(N);
  this.gMid = new Float64Array(N); this.gLow = new Float64Array(N); this.aD = new Float64Array(N);
  this.mA = new Float64Array(N); this.mB = new Float64Array(N); this.mPh = new Float64Array(N); this.mRate = new Float64Array(N); this.mDepthJ = new Float64Array(N);
  this.seed = 12345;
  for (i = 0; i < N; i++) { this.mA[i] = this.rnd() * 2 - 1; this.mB[i] = this.rnd() * 2 - 1; this.mPh[i] = this.rnd(); this.mRate[i] = 0.6 + 0.8 * this.rnd(); this.mDepthJ[i] = 0.6 + 0.8 * this.rnd(); }
  this.vec = new Float64Array(N); this.out = new Float64Array(N);
  this.dL = aps(DIFF_MS_L, fs, 2.7); this.dR = aps(DIFF_MS_R, fs, 2.7); this.bL = aps(BLOOM_MS, fs, 2.05); this.bR = aps(BLOOM_MS, fs, 2.05 * 1.08);
  this.PD = pow2(Math.ceil(fs * 1.4)); this.pdL = new Float32Array(this.PD); this.pdR = new Float32Array(this.PD); this.pdW = 0; this.pdCur = 0;
  this.SH = pow2(Math.ceil(fs * 0.2)); this.shBuf = new Float32Array(this.SH); this.shW = 0; this.sh1 = new Shifter(fs, 0); this.sh2 = new Shifter(fs, 0.27);
  this.EB = pow2(Math.ceil(fs * 2.6)); this.eL = new Float32Array(this.EB); this.eR = new Float32Array(this.EB); this.eW = 0; this.eTime = 0.35 * fs; this.wow = 0;
  this.bloomLp = new Float64Array(2); this.eLp = new Float64Array(2);
  this.F = [new Float64Array(4), new Float64Array(4), new Float64Array(4), new Float64Array(4)]; this.hp = new Float64Array(5); this.lp = new Float64Array(5);
  this.s = {}; this.peak = 0; this.freeze = 0; this.clear();
}
Sky.prototype.rnd = function () { this.seed = (Math.imul(this.seed, 1664525) + 1013904223) >>> 0; return this.seed / 4294967296; };
Sky.prototype.clear = function () { // empty tail; the next set() starts without a glide
  var z = function (a) { a.b.fill(0); }, y = function (a) { a.fill(0); };
  this.lines.forEach(y); this.ap.forEach(z); this.dL.forEach(z); this.dR.forEach(z); this.bL.forEach(z); this.bR.forEach(z); this.F.forEach(y);
  [this.pdL, this.pdR, this.shBuf, this.eL, this.eR, this.lpLow, this.damp, this.bloomLp, this.eLp].forEach(y);
  this.shimFb = 0; this.shHp = 0; this.shLp = 0; this.envF = 0; this.envS = 0; this.envDuck = 0; this.armed = true; this.swellG = 1; this.peak = 0; this.inited = false; this.erInit = false; this.rampInit = false;
};
// knobs (0..1, as on the WaveSky faceplate) to engine settings
Sky.prototype.set = function (v) {
  var m = MACH[v.machine], e = this.p, A = v.a, B = v.b, q, i;
  e.delayScale = m[0] + (m[1] - m[0]) * v.size; e.decay = 0.2 * Math.pow(300, v.decay); e.predelay = 0.5 * v.predelay * v.predelay;
  e.diffusion = v.diffusion; e.inlineDiff = m[2] * (0.4 + 0.6 * v.diffusion); e.mix = v.mix;
  e.highRatio = 0.08 + 0.92 * Math.pow(v.tone, 1.3); e.hiCut = 1200 * Math.pow(15, v.tone);
  e.lowRatio = 0.5 * Math.pow(4, v.lowend); e.lowCut = v.lowend < 0.5 ? 20 + (0.5 - v.lowend) * 2 * 400 : 20;
  e.modDepth = m[3] * Math.pow(v.moddepth, 1.3); e.modRate = 0.05 * Math.pow(60, v.modrate); e.width = v.width;
  e.er = 0; e.erScale = 0.4 + 0.8 * v.size; e.shimmer = 0; e.shimRatio1 = 2; e.shimRatio2 = 2; e.shimMix2 = 0; e.erMode = 0; e.bloom = 0; e.bloomTime = 0.5;
  e.swellOn = 0; e.swellTime = 0.8; e.swellDry = 0; e.echoLevel = 0; e.echoTime = 0.35; e.echoFb = 0.4;
  switch (v.machine) {
    case 0: case 1: e.er = A; e.shimmer = B * 0.85; break;
    case 2: e.inlineDiff = 0.4 + 0.6 * A; e.shimmer = B * 0.85; break;
    case 3: e.shimmer = A; q = INTERVALS[Math.min(6, Math.floor(B * 7))]; e.shimRatio1 = q[0]; if (q[1]) { e.shimRatio2 = q[1]; e.shimMix2 = 1; } break;
    case 4: e.bloom = A * 0.85; e.bloomTime = 0.4 + 0.5 * A; e.modDepth *= 1 + 2 * B; e.modRate *= 1 + B; e.diffusion = Math.min(1, e.diffusion + 0.15); break;
    case 5: e.bloom = A; e.bloomTime = B; break;
    case 6: e.swellOn = 1; e.swellTime = 0.05 * Math.pow(80, A); e.swellDry = B; break;
    case 7: e.echoLevel = 0.85; e.echoTime = 0.04 * Math.pow(30, A); e.echoFb = B * 0.95; break;
    default: e.er = 1; e.erMode = 1; this.room(v);
  }
  e.duck = v.duck; e.freeze = v.freeze ? 1 : 0; e.outGain = Math.pow(10, (-24 + 36 * v.out) / 20);
  if (!this.inited) {
    this.inited = true; q = this.s; q.mix = e.mix; q.out = e.outGain; q.width = e.width; q.er = e.er; q.shimmer = e.shimmer; q.bloom = e.bloom; q.echo = e.echoLevel; q.duck = e.duck; q.freeze = 0;
    this.pdCur = e.predelay * this.fs; this.eTime = e.echoTime * this.fs; for (i = 0; i < N; i++) this.len[i] = BASE_MS[i] * e.delayScale * this.fs / 1000;
  }
};
// GEOMETRY: the 32 strongest echoes of a room with a source near one wall and a listener at (gx, gy)
Sky.prototype.room = function (v) {
  var sh = SHAPES[Math.min(3, Math.floor(v.a * 4))], base = 3 + 24 * Math.pow(v.size, 1.2), W = base * Math.sqrt(sh[0] / sh[1]), L = base * Math.sqrt(sh[1] / sh[0]), H = Math.min(W, L) * 0.55 + 2.2;
  var r = 0.35 + 0.6 * v.b, sx = W * 0.5, sy = L * 0.12, sz = 1.5, lx = W * clamp(v.gx, 0.04, 0.96), ly = L * clamp(v.gy, 0.04, 0.96), lz = 1.5;
  var fx = sx - lx, fy = sy - ly, fn = Math.sqrt(fx * fx + fy * fy) || 1, ux = fx / fn, uy = fy / fn, d0 = Math.sqrt(fx * fx + fy * fy) || 0.3, im = [], i;
  for (var mx = -2; mx <= 2; mx++) for (var kx = 0; kx < 2; kx++) { var ix = 2 * mx * W + (kx ? -sx : sx), ox = Math.abs(2 * mx - kx);
    for (var my = -2; my <= 2; my++) for (var ky = 0; ky < 2; ky++) { var iy = 2 * my * L + (ky ? -sy : sy), oy = Math.abs(2 * my - ky);
      for (var kz = 0; kz < 3; kz++) {
        var iz = kz === 0 ? sz : kz === 1 ? -sz : 2 * H - sz, order = ox + oy + (kz ? 1 : 0); if (order === 0 || order > 4) continue;
        var dx = ix - lx, dy = iy - ly, dz = iz - lz, d = Math.sqrt(dx * dx + dy * dy + dz * dz), delay = (d - d0) / 343; if (delay <= 0 || delay > 0.6) continue;
        im.push([Math.pow(r, order) * d0 / d, delay, clamp((ux * dy - uy * dx) / (Math.sqrt(dx * dx + dy * dy) || 1), -1, 1)]);
      } } }
  im.sort(function (a, b) { return b[0] - a[0]; });
  var n = Math.min(32, im.length), e2 = 0; for (i = 0; i < n; i++) e2 += im[i][0] * im[i][0];
  var norm = (0.55 + 0.45 * r) / Math.sqrt(e2 || 1);
  for (i = 0; i < 32; i++) {
    if (i >= n) { this.tGL[i] = 0; this.tGR[i] = 0; continue; }
    var G = im[i][0] * norm, p = im[i][2]; this.tGL[i] = G * Math.sqrt((1 - p) / 2); this.tGR[i] = G * Math.sqrt((1 + p) / 2);
    this.tDL[i] = (im[i][1] + Math.max(0, p) * 0.00065) * this.fs; this.tDR[i] = (im[i][1] + Math.max(0, -p) * 0.00065) * this.fs;
  }
  if (!this.erInit) { this.erInit = true; this.cDL.set(this.tDL); this.cDR.set(this.tDR); this.cGL.set(this.tGL); this.cGR.set(this.tGR); }
};
Sky.prototype.updateBlock = function (n) {
  var p = this.p, fs = this.fs, fz = this.s.freeze, kl = per(0.04, n);
  biq(this.hp, true, Math.max(15, p.lowCut), 0.707, fs); biq(this.lp, false, Math.max(500, p.hiCut), 0.707, fs);
  for (var i = 0; i < N; i++) { // line lengths move slowly to avoid strong pitch artefacts
    var next = this.len[i] + (BASE_MS[i] * p.delayScale * fs / 1000 - this.len[i]) * kl;
    this.lenInc[i] = (next - this.len[i]) / n;
    var lenS = (next + this.apD[i] + p.modDepth * fs / 1000 * this.mDepthJ[i] + 2) / fs, dec = Math.max(0.05, p.decay);
    var gm = Math.pow(10, -3 * lenS / dec), gl = Math.pow(10, -3 * lenS / (dec * p.lowRatio)), gh = Math.pow(10, -3 * lenS / (dec * p.highRatio));
    this.gMid[i] = gm + (1 - gm) * fz; this.gLow[i] = gl + (1 - gl) * fz;
    var r = Math.min(1, gh / gm); this.aD[i] = (1 - r) / (1 + r) * (1 - fz);
  }
};
Sky.prototype.ramp = function (arr, inc, i, tgt, n) { if (!this.rampInit) { arr[i] = tgt; inc[i] = 0; } else inc[i] = (tgt - arr[i]) * per(0.12, n) / n; };
Sky.prototype.process = function (iL, iR, oL, oR, n) {
  var p = this.p, fs = this.fs, s = this.s, sm = per(0.15, n), k12 = per(0.12, n), i, j, k, h, a, b, v, g, m, d;
  s.mix += (p.mix - s.mix) * sm; s.out += (p.outGain - s.out) * sm; s.width += (p.width - s.width) * sm;
  s.freeze += (p.freeze - s.freeze) * per(0.05, n); s.er += (p.er - s.er) * sm; s.shimmer += (p.shimmer - s.shimmer) * sm;
  s.bloom += (p.bloom - s.bloom) * sm; s.echo += (p.echoLevel - s.echo) * sm; s.duck += (p.duck - s.duck) * sm;
  this.updateBlock(n);
  var lines = this.lines, mask = this.mask, vec = this.vec, out = this.out, lenArr = this.len, lenInc = this.lenInc, gMid = this.gMid, gLow = this.gLow, aD = this.aD, lpLow = this.lpLow, damp = this.damp;
  var aLow = Math.exp(-2 * Math.PI * 250 / fs), rs = this.rs, ri = this.rsInc, modInc = p.modRate / fs, ap = this.ap, apD = this.apD;
  var cDiffL = this.cDiffL, cDiffR = this.cDiffR, cBloomL = this.cBloomL, cBloomR = this.cBloomR, dDL = this.ri[0], dDR = this.ri[1], bDL = this.ri[2], bDR = this.ri[3];
  var dScaleIn = Math.min(1.6, Math.max(0.5, Math.sqrt(p.delayScale))), bTime = 0.35 + 1.65 * p.bloomTime;
  this.ramp(rs, ri, 0, p.modDepth * fs / 1000, n); this.ramp(rs, ri, 1, p.erScale, n); this.ramp(rs, ri, 2, Math.min(0.78, p.diffusion * 0.78), n); this.ramp(rs, ri, 3, Math.min(0.7, p.inlineDiff * 0.7), n); this.ramp(rs, ri, 4, 0.5 + 0.25 * s.bloom, n);
  for (k = 0; k < 4; k++) {
    this.ramp(cDiffL, dDL, k, DIFF_MS_L[k] * dScaleIn * fs / 1000, n); this.ramp(cDiffR, dDR, k, DIFF_MS_R[k] * dScaleIn * fs / 1000, n);
    this.ramp(cBloomL, bDL, k, BLOOM_MS[k] * bTime * fs / 1000, n); this.ramp(cBloomR, bDR, k, BLOOM_MS[k] * bTime * 1.08 * fs / 1000, n);
  }
  this.rampInit = true;
  // the Geometry walls and listener are louder than in WaveSky: there they hide behind the tail
  var erOut = p.erMode === 1 ? 3 : 1, pdTarget = p.predelay * fs, erGain = s.er * 0.55, cDL = this.cDL, cDR = this.cDR, cGL = this.cGL, cGR = this.cGR;
  if (p.erMode === 1) for (k = 0; k < 32; k++) { cDL[k] += (this.tDL[k] - cDL[k]) * k12; cDR[k] += (this.tDR[k] - cDR[k]) * k12; cGL[k] += (this.tGL[k] - cGL[k]) * k12; cGR[k] += (this.tGR[k] - cGR[k]) * k12; }
  var echoOn = s.echo > 0.001, eTgt = Math.min(2.4, Math.max(0.03, p.echoTime)) * fs, em = this.EB - 1, ca = Math.exp(-2 * Math.PI * 3500 / fs), fbk = Math.min(0.97, p.echoFb);
  var shimOn = s.shimmer > 0.001, ah = Math.exp(-2 * Math.PI * 300 / fs), al = Math.exp(-2 * Math.PI * 7000 / fs), sM = this.SH - 1;
  var fzIn = 1 - s.freeze, swellK = 1 / (Math.max(0.03, p.swellTime) * fs), pm = this.PD - 1, pdL = this.pdL, pdR = this.pdR;
  var aF = Math.exp(-1 / (0.001 * fs)), rF = Math.exp(-1 / (0.03 * fs)), aS = Math.exp(-1 / (0.04 * fs)), rS = Math.exp(-1 / (0.4 * fs)), aDk = Math.exp(-1 / (0.01 * fs)), rDk = Math.exp(-1 / (0.3 * fs));
  var mixW = Math.min(1, 2 * s.mix), mixD = Math.min(1, 2 * (1 - s.mix)), sW = s.width * 2, peak = 0;
  for (var t = 0; t < n; t++) {
    for (k = 0; k < 5; k++) rs[k] += ri[k];
    for (k = 0; k < 4; k++) { cDiffL[k] += dDL[k]; cDiffR[k] += dDR[k]; cBloomL[k] += bDL[k]; cBloomR[k] += bDR[k]; }
    for (i = 0; i < N; i++) lenArr[i] += lenInc[i];
    var modSamp = rs[0], erSc = rs[1], diffG = rs[2], inlG = rs[3], bG = rs[4], xl = iL[t], xr = iR[t], dryl = xl, dryr = xr;
    // envelopes
    var ax = Math.max(Math.abs(xl), Math.abs(xr));
    this.envF = ax > this.envF ? aF * this.envF + (1 - aF) * ax : rF * this.envF + (1 - rF) * ax;
    var prevS = this.envS;
    this.envS = this.envF > this.envS ? aS * this.envS + (1 - aS) * this.envF : rS * this.envS + (1 - rS) * this.envF;
    this.envDuck = ax > this.envDuck ? aDk * this.envDuck + (1 - aDk) * ax : rDk * this.envDuck + (1 - rDk) * ax;
    // swell
    var swellDry = 1;
    if (p.swellOn) {
      if (this.armed && this.envF > 0.004 && this.envF > prevS * 2.2) { this.swellG = 0; this.armed = false; }
      if (!this.armed && this.envF < this.envS * 1.15) this.armed = true;
      this.swellG = Math.min(1, this.swellG + swellK);
      g = this.swellG * this.swellG * (3 - 2 * this.swellG); xl *= g; xr *= g; swellDry = 1 - p.swellDry + p.swellDry * g;
    }
    // tape echo, 2 heads
    var echoL = 0, echoR = 0;
    if (echoOn) {
      this.eTime += (eTgt - this.eTime) * 0.00005; this.wow += 0.00002;
      var T = this.eTime * (1 + 0.0025 * Math.sin(this.wow * 6.28 * 0.6 * 48000 / fs) + 0.0008 * Math.sin(this.wow * 6.28 * 7.3 * 48000 / fs));
      var h1L = read(this.eL, em, this.eW, T), h1R = read(this.eR, em, this.eW, T * 1.01), h2L = read(this.eL, em, this.eW, T * 1.5), h2R = read(this.eR, em, this.eW, T * 1.5 * 0.99);
      this.eLp[0] = ca * this.eLp[0] + (1 - ca) * h1R; this.eLp[1] = ca * this.eLp[1] + (1 - ca) * h1L; // crossed
      this.eL[this.eW] = xl + Math.tanh(this.eLp[0] * fbk * 1.1) / 1.1; this.eR[this.eW] = xr + Math.tanh(this.eLp[1] * fbk * 1.1) / 1.1;
      this.eW = (this.eW + 1) & em; echoL = (h1L + 0.55 * h2L) * s.echo; echoR = (h1R + 0.55 * h2R) * s.echo;
    }
    // predelay, early reflections
    this.pdCur += (pdTarget - this.pdCur) * 0.0005;
    var pw = this.pdW, pdc = this.pdCur, erl = 0, err = 0; pdL[pw] = xl + echoL; pdR[pw] = xr + echoR;
    var pl = read(pdL, pm, pw, pdc), pr = read(pdR, pm, pw, pdc);
    if (erGain > 0.0005) {
      if (p.erMode === 1) {
        for (k = 0; k < 32; k++) { if (cGL[k] > 1e-5) erl += cGL[k] * read(pdL, pm, pw, pdc + cDL[k]); if (cGR[k] > 1e-5) err += cGR[k] * read(pdR, pm, pw, pdc + cDR[k]); }
        erl *= erGain * 1.6; err *= erGain * 1.6;
      } else {
        g = 1;
        for (k = 0; k < 8; k++) { erl += g * read(pdL, pm, pw, pdc + ER_L[k] * erSc * fs / 1000) * (k & 1 ? -1 : 1); err += g * read(pdR, pm, pw, pdc + ER_R[k] * erSc * fs / 1000) * (k & 1 ? 1 : -1); g *= 0.8; }
        erl *= erGain; err *= erGain;
      }
    }
    this.pdW = (pw + 1) & pm;
    // injection, input diffusion, bloom
    var jl = (pl + erl * 0.6) * fzIn + this.shimFb, jr = (pr + err * 0.6) * fzIn + this.shimFb;
    jl += (t & 1) ? 1e-15 : -1e-15;
    for (k = 0; k < 4; k++) { jl = this.dL[k].runFrac(jl, cDiffL[k], diffG); jr = this.dR[k].runFrac(jr, cDiffR[k], diffG); }
    if (s.bloom > 0.001) {
      a = jl; b = jr; for (k = 0; k < 4; k++) { a = this.bL[k].runFrac(a, cBloomL[k], bG); b = this.bR[k].runFrac(b, cBloomR[k], bG); }
      this.bloomLp[0] = 0.6 * this.bloomLp[0] + 0.4 * a; this.bloomLp[1] = 0.6 * this.bloomLp[1] + 0.4 * b;
      jl = jl * (1 - s.bloom) + this.bloomLp[0] * s.bloom * 1.05; jr = jr * (1 - s.bloom) + this.bloomLp[1] * s.bloom * 1.05;
    }
    // FDN read: modulation, two-band decay, damping
    var w = this.w, yl = 0, yr = 0;
    for (i = 0; i < N; i++) {
      var ph = this.mPh[i] + modInc * this.mRate[i];
      if (ph >= 1) { ph -= 1; this.mA[i] = this.mB[i]; this.mB[i] = this.rnd() * 2 - 1; }
      this.mPh[i] = ph; m = this.mA[i] + (this.mB[i] - this.mA[i]) * ph * ph * (3 - 2 * ph);
      v = ap[i].run(readH(lines[i], mask, w, lenArr[i] + (1 + m) * modSamp * this.mDepthJ[i] + 2), apD[i], inlG);
      lpLow[i] = aLow * lpLow[i] + (1 - aLow) * v;
      v = gMid[i] * v + (gLow[i] - gMid[i]) * lpLow[i];
      damp[i] = (1 - aD[i]) * v + aD[i] * damp[i]; vec[i] = v = damp[i];
      yl += v * SGN_L[i]; yr += v * SGN_R[i];
    }
    // Hadamard 16, normalized
    for (h = 1; h < N; h <<= 1) for (i = 0; i < N; i += h << 1) for (j = i; j < i + h; j++) { a = vec[j]; b = vec[j + h]; vec[j] = a + b; vec[j + h] = a - b; }
    for (i = 0; i < N; i++) {
      v = vec[i] * 0.25 + ((i & 1) ? jr : jl) * IN_SGN[i] * 0.5; a = v < 0 ? -v : v;
      if (a > 1.2) v = (v < 0 ? -1 : 1) * (1.2 + Math.tanh(a - 1.2) * 0.8);
      lines[i][w] = v;
    }
    this.w = (w + 1) & mask; yl *= 0.25; yr *= 0.25;
    // shimmer, in the loop
    if (shimOn) {
      m = (yl + yr) * 0.5; this.shHp = ah * this.shHp + (1 - ah) * m; this.shBuf[this.shW] = m - this.shHp;
      v = this.sh1.run(this.shBuf, sM, this.shW, p.shimRatio1);
      if (p.shimMix2 > 0.001) v = v * (1 - p.shimMix2 * 0.5) + this.sh2.run(this.shBuf, sM, this.shW, p.shimRatio2) * p.shimMix2 * 0.7;
      this.shW = (this.shW + 1) & sM; this.shLp = al * this.shLp + (1 - al) * v; this.shimFb = this.shLp * s.shimmer * 0.9 * fzIn;
    } else this.shimFb = 0;
    // wet bus: EQ, width, duck
    var wl = eq(this.lp, this.F[2], eq(this.hp, this.F[0], (yl + erl * erOut) * 0.35 + echoL * 0.45)), wr = eq(this.lp, this.F[3], eq(this.hp, this.F[1], (yr + err * erOut) * 0.35 + echoR * 0.45));
    m = (wl + wr) * 0.5; d = (wl - wr) * 0.5 * sW; wl = m + d; wr = m - d;
    g = mixW / (1 + s.duck * 25 * this.envDuck); a = (dryl * swellDry * mixD + wl * g) * s.out; b = (dryr * swellDry * mixD + wr * g) * s.out;
    oL[t] = a; oR[t] = b; wl = Math.abs(wl); wr = Math.abs(wr); if (wl > peak) peak = wl; if (wr > peak) peak = wr;
  }
  if (peak > this.peak) this.peak = peak;
};
return Sky;
})();
