// WaveTape by Eric Tripper: three-head tape echo + spring reverb, 64-bit floats. Same maths as the WaveTape engine.
// Tape: the record head writes at a fixed rate; the tape position P(t) is the running integral of the tape speed
//   (motor inertia + wow and flutter). Each playback head sits at a fixed distance on the tape, so its delay solves
//   P(t - T) = P(t) - d (Newton, tracked from sample to sample). Reads use an 8-tap Kaiser-windowed sinc.
//   The record path is a tanh with first-order antiderivative anti-aliasing.
// Springs: three feedback delay loops, each holding a cascade of stretched all-pass filters (the chirp).
// Left out here: the LFO, the inertia knob (fixed at 250 ms), the frequency and Q of the EQ peak (1 kHz, Q 1).
var TNTape = (function () {
var LN10_20 = Math.LN10 / 20, TWO_PI = 2 * Math.PI, NT = 8, NPH = 128;
//           H1 H2 H3 REV
var MODES = [[1,0,0,0],[0,1,0,0],[0,0,1,0],[0,1,1,0],[1,0,0,1],[0,1,0,1],[0,0,1,1],[1,1,0,1],[0,1,1,1],[1,0,1,1],[1,1,1,1],[0,0,0,1]];
var DIV = [1/16, 1/8, 1/6, 1/4, 1/3, 3/8, 1/2, 2/3, 3/4, 1]; // note values of head 1, in beats

function besselI0(x) { var s = 1, t = 1; for (var k = 1; k < 40; k++) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; if (t < 1e-13 * s) break; } return s; }
function lncosh(x) { var a = x < 0 ? -x : x; return a - 0.6931471805599453 + Math.log1p(Math.exp(-2 * a)); }
var SINC = (function () {
  var h = new Float64Array((NPH + 1) * NT), beta = 6.0, i0b = besselI0(beta), k;
  for (var p = 0; p <= NPH; p++) {
    var f = p / NPH, sum = 0;
    for (k = 0; k < NT; k++) {
      var t = (k - 3) - f, u = t / 4;
      var w = Math.abs(u) < 1 ? besselI0(beta * Math.sqrt(1 - u * u)) / i0b : 0;
      var s = Math.abs(t) < 1e-12 ? 1 : Math.sin(Math.PI * t) / (Math.PI * t);
      h[p * NT + k] = s * w; sum += s * w;
    }
    for (k = 0; k < NT; k++) h[p * NT + k] /= sum;
  }
  return h;
})();

// RBJ biquad, transposed direct form II, two channels of state
function BQ() { this.b0 = 1; this.b1 = 0; this.b2 = 0; this.a1 = 0; this.a2 = 0; this.z1 = new Float64Array(2); this.z2 = new Float64Array(2); }
BQ.prototype.run = function (x, ch) { var y = this.b0 * x + this.z1[ch]; this.z1[ch] = this.b1 * x - this.a1 * y + this.z2[ch]; this.z2[ch] = this.b2 * x - this.a2 * y; return y; };
BQ.prototype.flush = function () { for (var c = 0; c < 2; c++) { if (Math.abs(this.z1[c]) < 1e-25) this.z1[c] = 0; if (Math.abs(this.z2[c]) < 1e-25) this.z2[c] = 0; } };
BQ.prototype.clear = function () { this.z1.fill(0); this.z2.fill(0); };
BQ.prototype.set = function (b0, b1, b2, a0, a1, a2) { this.b0 = b0 / a0; this.b1 = b1 / a0; this.b2 = b2 / a0; this.a1 = a1 / a0; this.a2 = a2 / a0; };
BQ.prototype.flat = function () { this.b0 = 1; this.b1 = 0; this.b2 = 0; this.a1 = 0; this.a2 = 0; };
BQ.prototype.lp = function (f, q, sr) { var w = TWO_PI * Math.min(f, sr * 0.47) / sr, c = Math.cos(w), al = Math.sin(w) / (2 * q); this.set((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al); };
BQ.prototype.hp = function (f, q, sr) { var w = TWO_PI * Math.min(f, sr * 0.47) / sr, c = Math.cos(w), al = Math.sin(w) / (2 * q); this.set((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al); };
BQ.prototype.peak = function (f, q, db, sr) { var A = Math.exp(db * LN10_20 / 2), w = TWO_PI * Math.min(f, sr * 0.47) / sr, c = Math.cos(w), al = Math.sin(w) / (2 * q); this.set(1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A); };
BQ.prototype.loShelf = function (f, db, sr) { var A = Math.exp(db * LN10_20 / 2), w = TWO_PI * f / sr, c = Math.cos(w), k = 2 * Math.sqrt(A) * Math.sin(w) * Math.SQRT1_2;
  this.set(A * ((A + 1) - (A - 1) * c + k), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - k), (A + 1) + (A - 1) * c + k, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - k); };
BQ.prototype.hiShelf = function (f, db, sr) { var A = Math.exp(db * LN10_20 / 2), w = TWO_PI * Math.min(f, sr * 0.45) / sr, c = Math.cos(w), k = 2 * Math.sqrt(A) * Math.sin(w) * Math.SQRT1_2;
  this.set(A * ((A + 1) + (A - 1) * c + k), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - k), (A + 1) - (A - 1) * c + k, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - k); };

function Sat() { this.x1 = 0; this.F1 = 0; }
Sat.prototype.run = function (x) { var F = lncosh(x), d = x - this.x1; var y = (d > 1e-5 || d < -1e-5) ? (F - this.F1) / d : Math.tanh(0.5 * (x + this.x1)); this.x1 = x; this.F1 = F; return y; };

function Tape(sr, seed) {
  this.sr = sr; this.D1 = 0.1 * sr; // head 1 sits 0.1 s of tape away at nominal speed (v = 1)
  var size = 1024; while (size < 1.8 * sr + 64) size <<= 1;
  this.mask = size - 1; this.maxT = size - 16;
  this.buf = new Float64Array(size); this.pos = new Float64Array(size);
  this.T = new Float64Array(3); this.hg = new Float64Array(3); this.hgT = new Float64Array(3);
  this.kH = 1 - Math.exp(-1 / (0.012 * sr));
  this.seed = seed >>> 0;
  this.phW = (seed % 7) * 0.9; this.phF = (seed % 5) * 1.3; this.phG = (seed % 3) * 2.1;
  this.nz = 0; this.drift = 0;
  this.kN = 1 - Math.exp(-TWO_PI * 35 / sr); this.kD = 1 - Math.exp(-TWO_PI * 0.3 / sr);
  this.nScale = Math.sqrt(sr / 48000);
  this.lp = new BQ(); this.hp = new BQ(); this.hp.hp(65, 0.707, sr); this.sat = new Sat();
  this.start(1);
}
// empty tape, already at speed v
Tape.prototype.start = function (v) {
  this.buf.fill(0); this.wi = 0; this.P = 0; this.v = v; this.vNow = v;
  for (var k = 0; k <= this.mask; k++) this.pos[(-k) & this.mask] = -k * v;
  for (k = 0; k < 3; k++) { this.T[k] = (k + 1) * this.D1 / v; this.hg[k] = this.hgT[k]; }
  this.lp.clear(); this.hp.clear(); this.sat.x1 = 0; this.sat.F1 = 0;
};
Tape.prototype.rnd = function () { this.seed = (Math.imul(this.seed, 1664525) + 1013904223) >>> 0; return this.seed / 2147483648 - 1; };
// advance the tape by one sample and return what the active playback heads read
Tape.prototype.play = function (vT, kV, fl, nAmp) {
  var sr = this.sr, mask = this.mask, pos = this.pos, buf = this.buf, r, i0, fr;
  this.v += (vT - this.v) * kV;
  var v = this.v;
  if (fl > 0) {
    r = this.rnd();
    this.nz += (r - this.nz) * this.kN; this.drift += (this.rnd() - this.drift) * this.kD;
    this.phW += TWO_PI * (0.55 + 60 * this.nScale * this.drift) / sr; if (this.phW > TWO_PI) this.phW -= TWO_PI;
    this.phF += TWO_PI * 9.3 / sr; if (this.phF > TWO_PI) this.phF -= TWO_PI;
    this.phG += TWO_PI * 23.7 / sr; if (this.phG > TWO_PI) this.phG -= TWO_PI;
    v *= 1 + fl * (0.0030 * Math.sin(this.phW) + 0.0010 * Math.sin(this.phF) + 0.0004 * Math.sin(this.phG) + 0.016 * this.nScale * this.nz);
  }
  this.vNow = v;
  var wi = this.wi = (this.wi + 1) & mask, P = this.P += v, out = 0; pos[wi] = P;
  var T = this.T, hg = this.hg, hgT = this.hgT, kH = this.kH, maxT = this.maxT;
  for (var k = 0; k < 3; k++) {
    var target = P - (k + 1) * this.D1, t = T[k];
    for (var it = 0; it < 2; it++) {
      r = wi - t; i0 = Math.floor(r); fr = r - i0;
      var p0 = pos[i0 & mask], sl = pos[(i0 + 1) & mask] - p0;
      t += ((p0 + fr * sl) - target) / (sl > 1e-4 ? sl : 1e-4);
      if (t < 8) t = 8; else if (t > maxT) t = maxT;
    }
    T[k] = t;
    var g = hg[k] += (hgT[k] - hg[k]) * kH;
    if (g < 1e-6 && hgT[k] === 0) continue;
    r = wi - t; i0 = Math.floor(r); var ph = (r - i0) * NPH, pi = ph | 0, pf = ph - pi, o = pi * NT, b = i0 - 3, acc = 0;
    for (var j = 0; j < NT; j++) { var c0 = SINC[o + j]; acc += buf[(b + j) & mask] * (c0 + pf * (SINC[o + NT + j] - c0)); }
    out += g * acc;
  }
  if (nAmp > 0) out += nAmp * this.rnd();
  return this.hp.run(this.lp.run(out, 0), 0);
};
Tape.prototype.write = function (x) { var y = 0.7 * this.sat.run(x * 1.4285714285714286); this.buf[this.wi] = (y < 1e-20 && y > -1e-20) ? 0 : y; }; // ceiling about -3 dBFS

function Spring(sr, Td, sign, seed) {
  var K = this.K = Math.max(1, Math.round(sr / 8400)), M = this.M = 50, a = this.a = 0.62;
  this.fc = sr / (2 * K);
  this.ap = new Float64Array(M * K); this.api = 0;
  var L = Td * sr - M * K * (1 - a) / (1 + a), size = 256; while (size < L + 64) size <<= 1;
  this.dl = new Float64Array(size); this.dmask = size - 1; this.dw = 0; this.L = L;
  this.g = sign * Math.pow(10, -3 * Td / 2.4); // about 2.4 s RT60
  this.lpz = 0; this.lpk = 1 - Math.exp(-TWO_PI * 3300 / sr);
  this.seed = seed >>> 0; this.mt = 0; this.ms = 0; this.mc = 0; this.mEvery = Math.round(0.21 * sr);
  this.mk = 1 - Math.exp(-1 / (0.12 * sr)); this.depth = 3 * sr / 48000;
}
Spring.prototype.clear = function () { this.ap.fill(0); this.dl.fill(0); this.lpz = 0; };
Spring.prototype.run = function (x) {
  if (--this.mc <= 0) { this.mc = this.mEvery; this.seed = (Math.imul(this.seed, 1664525) + 1013904223) >>> 0; this.mt = this.seed / 2147483648 - 1; }
  this.ms += (this.mt - this.ms) * this.mk;
  var r = this.dw - (this.L + this.depth * this.ms), i0 = Math.floor(r), fr = r - i0, dl = this.dl, dm = this.dmask;
  var d0 = dl[i0 & dm], fb = d0 + fr * (dl[(i0 + 1) & dm] - d0);
  this.lpz += (fb - this.lpz) * this.lpk;
  var v = x + this.g * this.lpz + 1e-18, ap = this.ap, K = this.K, a = this.a, n = this.M * K;
  for (var idx = this.api; idx < n; idx += K) { var d = ap[idx], w = v - a * d; ap[idx] = w; v = a * w + d; }
  if (++this.api === K) this.api = 0;
  dl[this.dw] = v; this.dw = (this.dw + 1) & dm;
  return v;
};

function TapeFx(sr) {
  this.sr = sr;
  this.p = { inGain: 0, mode: 5, rateA: 180, rateB: 180, divA: 6, divB: 6, sync: true, link: true, off: 0, fb: 45, echo: 70, reverb: 45, mix: 35, type: 0, width: 100, bass: 0, treble: 0, mid: 0, hpf: 20, lpf: 20000, flutter: 25, noise: 10 };
  this.kS = 1 - Math.exp(-1 / (0.015 * sr));
  this.s = new Float64Array(7); this.t = new Float64Array(7); // in, fb, echo, rev, dry, wet, width: smoothed value and target
  this.A = new Tape(sr, 1234567); this.B = new Tape(sr, 7654321);
  this.eqHP = new BQ(); this.eqPk = new BQ(); this.eqLP = new BQ(); this.bass = new BQ(); this.treb = new BQ();
  this.sp = [new Spring(sr, 0.0437, 1, 11), new Spring(sr, 0.0563, -1, 23), new Spring(sr, 0.0689, 1, 37)];
  this.rSat = new Sat(); this.rHP = new BQ(); this.rHP.hp(140, 0.707, sr);
  var fcR = Math.min(this.sp[0].fc * 0.9, sr * 0.45);
  this.rLP1 = new BQ(); this.rLP1.lp(fcR, 0.5412, sr); this.rLP2 = new BQ(); this.rLP2.lp(fcR, 1.3066, sr);
  this.kV = 1 - Math.exp(-1 / (sr * 0.25)); this.bpm = 120; this.started = false; this.pk = 0;
}
TapeFx.prototype.set = function (p, bpm) { for (var k in p) this.p[k] = p[k]; this.bpm = bpm; };
// milliseconds of head 1. Sync: a note value, halved until it fits on the tape at slow tempos
TapeFx.prototype.time = function (ms, div) {
  if (this.p.sync) { ms = DIV[div] * 60000 / this.bpm; while (ms > 500.5) ms *= 0.5; }
  return Math.min(500, Math.max(30, ms));
};
TapeFx.prototype.clear = function () {
  this.started = false; var l = [this.eqHP, this.eqPk, this.eqLP, this.bass, this.treb, this.rHP, this.rLP1, this.rLP2];
  for (var i = 0; i < l.length; i++) l[i].clear(); for (i = 0; i < 3; i++) this.sp[i].clear(); this.rSat.x1 = 0; this.rSat.F1 = 0; this.pk = 0;
};
TapeFx.prototype.derive = function () {
  var p = this.p, sr = this.sr, t = this.t, md = MODES[p.mode - 1], nh = Math.max(1, md[0] + md[1] + md[2]), k, a;
  for (k = 0; k < 3; k++) { this.A.hgT[k] = md[k]; this.B.hgT[k] = md[k]; }
  t[0] = Math.exp(p.inGain * LN10_20);
  t[1] = 1.3 * (p.fb / 100) / Math.pow(nh, 0.8); // several heads sum partly in phase: keep the runaway point close
  t[2] = 1.6 * (p.echo / 100) * (p.echo / 100) / Math.sqrt(nh);
  t[3] = md[3] ? 1.6 * (p.reverb / 100) * (p.reverb / 100) : 0;
  a = p.mix / 100 * Math.PI / 2; t[4] = Math.cos(a); t[5] = Math.sin(a); t[6] = p.width / 100;
  var tA = this.time(p.rateA, p.divA), tB = p.link ? tA : this.time(p.rateB, p.divB);
  this.vTA = 100 / tA; this.vTB = 100 / Math.min(500, Math.max(30, tB * (1 + p.off / 100)));
  this.fl = 3 * Math.pow(p.flutter / 100, 1.6); this.nAmp = 0.02 * (p.noise / 100) * (p.noise / 100);
  var top = Math.min(10000, sr * 0.45);
  this.A.lp.lp(Math.min(top, Math.max(1800, 4800 * Math.pow(this.A.v, 0.4))), 0.62, sr);
  this.B.lp.lp(Math.min(top, Math.max(1800, 4800 * Math.pow(this.B.v, 0.4))), 0.62, sr);
  if (p.hpf > 20.5) this.eqHP.hp(p.hpf, 0.707, sr); else this.eqHP.flat();
  this.eqPk.peak(1000, 1, p.mid, sr);
  if (p.lpf < 19900) this.eqLP.lp(p.lpf, 0.707, sr); else this.eqLP.flat();
  this.bass.loShelf(160, p.bass, sr); this.treb.hiShelf(3200, p.treble, sr);
  if (!this.started) { this.started = true; for (k = 0; k < 7; k++) this.s[k] = t[k]; this.A.start(this.vTA); this.B.start(this.vTB); }
};
TapeFx.prototype.process = function (iL, iR, oL, oR, n) {
  this.derive();
  var kS = this.kS, A = this.A, B = this.B, type = this.p.type, s = this.s, t = this.t, sp = this.sp, vTA = this.vTA, vTB = this.vTB, kV = this.kV, fl = this.fl, nAmp = this.nAmp;
  var spring = t[3] > 0 || s[3] > 1e-5, pk = 0;
  for (var i = 0; i < n; i++) {
    for (var k = 0; k < 7; k++) s[k] += (t[k] - s[k]) * kS;
    var rawL = iL[i], rawR = iR[i], xL = rawL * s[0], xR = rawR * s[0];
    xL = this.eqLP.run(this.eqPk.run(this.eqHP.run(xL, 0), 0), 0); xR = this.eqLP.run(this.eqPk.run(this.eqHP.run(xR, 1), 1), 1);
    // tape echo. type: 0 = L / R, 1 = ping-pong, 2 = M / S
    var aIn = type === 0 ? xL : (xL + xR) * 0.5, bIn = type === 0 ? xR : type === 1 ? 0 : (xL - xR) * 0.5;
    var pA = A.play(vTA, kV, fl, nAmp), pB = B.play(vTB, kV, fl, nAmp), g = s[1];
    if (type === 1) { A.write(aIn + g * pB); B.write(g * pA); } else { A.write(aIn + g * pA); B.write(bIn + g * pB); }
    var eL = type === 2 ? pA + pB : pA, eR = type === 2 ? pA - pB : pB, rL = 0, rR = 0;
    eL = this.treb.run(this.bass.run(eL, 0), 0) * s[2]; eR = this.treb.run(this.bass.run(eR, 1), 1) * s[2];
    if (spring) {
      var rin = this.rHP.run(this.rSat.run((xL + xR) * 0.5), 0) * 0.5, y0 = sp[0].run(rin), y1 = sp[1].run(rin), y2 = sp[2].run(rin);
      rL = this.rLP2.run(this.rLP1.run(y0 + 0.55 * y1 - 0.15 * y2, 0), 0) * s[3];
      rR = this.rLP2.run(this.rLP1.run(y2 + 0.55 * y1 - 0.15 * y0, 1), 1) * s[3];
    }
    var wL = eL + rL, wR = eR + rR, mid = (wL + wR) * 0.5, side = (wL - wR) * 0.5 * s[6];
    wL = mid + side; wR = mid - side; oL[i] = rawL * s[4] + wL * s[5]; oR[i] = rawR * s[4] + wR * s[5];
    wL = Math.abs(wL); wR = Math.abs(wR); if (wL > pk) pk = wL; if (wR > pk) pk = wR;
  }
  if (pk > this.pk) this.pk = pk;
  A.lp.flush(); A.hp.flush(); B.lp.flush(); B.hp.flush(); this.eqHP.flush(); this.eqPk.flush(); this.eqLP.flush(); this.bass.flush(); this.treb.flush(); this.rHP.flush(); this.rLP1.flush(); this.rLP2.flush();
};
return TapeFx;
})();
