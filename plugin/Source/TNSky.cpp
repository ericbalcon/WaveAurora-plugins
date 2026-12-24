#include "TNSky.h"
#include <algorithm>

namespace tn
{
namespace
{
constexpr double PI = 3.14159265358979323846;
const double BASE_MS[16] = { 29.7, 37.1, 41.1, 43.7, 53.0, 59.9, 67.7, 73.3, 79.3, 83.9, 89.3, 97.1, 101.9, 107.3, 113.9, 127.1 };
const double AP_MS[16] = { 1.13, 1.71, 2.33, 1.31, 2.93, 1.97, 3.11, 2.13, 1.53, 2.71, 3.37, 1.23, 2.51, 1.83, 3.71, 2.23 };
const int SGN_L[16] = { 1, -1, 1, 1, -1, 1, -1, -1, 1, 1, -1, 1, -1, 1, 1, -1 };
const int SGN_R[16] = { 1, 1, -1, 1, 1, -1, -1, 1, -1, 1, 1, -1, 1, -1, 1, -1 };
const int IN_SGN[16] = { 1, 1, -1, 1, -1, -1, 1, -1, 1, -1, 1, 1, -1, 1, -1, 1 };
const double DIFF_MS_L[4] = { 4.77, 3.59, 12.73, 9.30 }, DIFF_MS_R[4] = { 4.93, 3.71, 13.27, 8.87 }, BLOOM_MS[4] = { 61, 97, 149, 211 };
const double ER_L[8] = { 4.3, 7.9, 11.7, 16.1, 21.3, 27.9, 35.3, 44.1 }, ER_R[8] = { 5.1, 9.3, 13.1, 18.7, 23.9, 31.1, 39.7, 48.3 };
// machines: ROOM HALL PLATE HALO NEBULA BLOSSOM TIDE ECHOES GEOMETRY. smallest and largest size, inline diffusion, deepest modulation (ms)
const double MACH[9][4] = { { .12, .5, .5, .4 }, { .45, 1.3, .55, .8 }, { .22, .65, .8, .5 }, { .5, 1.4, .6, 1 }, { .9, 2.4, .8, 2 },
                            { .5, 1.5, .6, 1 }, { .45, 1.3, .6, .9 }, { .4, 1.2, .55, .7 }, { .15, .9, .5, .35 } };
const double INTERVALS[7][2] = { { 0.5, 0 }, { 0.7492, 0 }, { 1.3348, 0 }, { 1.4983, 0 }, { 2, 0 }, { 2, 2.9966 }, { 2, 4 } };
const double SHAPES[4][2] = { { 1, 1 }, { 1, 1.6 }, { 1, 3.2 }, { 2.6, 1 } };

int pow2 (double n) { int p = 1; while (p < n) p <<= 1; return p; }
double clamp (double v, double a, double b) { return v < a ? a : v > b ? b : v; }
double read (const float* buf, int mask, int w, double d) // linear
{
    const double pos = w - d; const int i = (int) std::floor (pos); const double f = pos - i, a = buf[i & mask], b = buf[(i + 1) & mask];
    return a + (b - a) * f;
}
double readH (const float* buf, int mask, int w, double d) // cubic hermite
{
    const double pos = w - d; const int i = (int) std::floor (pos); const double f = pos - i;
    const double xm = buf[(i - 1) & mask], x0 = buf[i & mask], x1 = buf[(i + 1) & mask], x2 = buf[(i + 2) & mask];
    const double c1 = 0.5 * (x1 - xm), c2 = xm - 2.5 * x0 + 2 * x1 - 0.5 * x2, c3 = 0.5 * (x2 - xm) + 1.5 * (x0 - x1);
    return ((c3 * f + c2) * f + c1) * f + x0;
}
// smoothing written for blocks of 128 samples, at the same speed for any block length (a host may send fewer)
double per (double k, int n) { return n == 128 ? k : 1 - std::pow (1 - k, n / 128.0); }
void biq (double* o, bool hi, double f, double q, double fs)
{
    const double w = 2 * PI * std::min (f, fs * 0.45) / fs, c = std::cos (w), al = std::sin (w) / (2 * q), a0 = 1 + al;
    o[0] = (hi ? (1 + c) / 2 : (1 - c) / 2) / a0; o[1] = (hi ? -(1 + c) : 1 - c) / a0; o[2] = o[0]; o[3] = (-2 * c) / a0; o[4] = (1 - al) / a0;
}
double eq (const double* c, double* f, double x) { const double y = c[0] * x + c[1] * f[0] + c[2] * f[1] - c[3] * f[2] - c[4] * f[3]; f[1] = f[0]; f[0] = x; f[3] = f[2]; f[2] = y; return y; }
int roundJs (double x) { return (int) std::floor (x + 0.5); }
void zero (std::vector<float>& v) { std::fill (v.begin(), v.end(), 0.0f); }
} // namespace

void Sky::Allpass::init (int size) { b.assign ((size_t) pow2 (size), 0.0f); m = (int) b.size() - 1; w = 0; }
double Sky::Allpass::runFrac (double x, double d, double g) { const double r = read (b.data(), m, w, d), v = x + g * r; b[(size_t) w] = (float) v; w = (w + 1) & m; return r - g * v; }
double Sky::Allpass::run (double x, int d, double g) { const double r = b[(size_t) ((w - d) & m)], v = x + g * r; b[(size_t) w] = (float) v; w = (w + 1) & m; return r - g * v; }

double Sky::Shifter::run (const float* buf, int mask, int wr, double ratio)
{
    double q = p - (ratio - 1) / G;
    if (q < 0) q += 1; else if (q >= 1) q -= 1;
    p = q;
    const double p2 = q + 0.5 >= 1 ? q - 0.5 : q + 0.5, s1 = std::sin (PI * q), s2 = std::sin (PI * p2);
    return read (buf, mask, wr, q * G + 2) * s1 * s1 + read (buf, mask, wr, p2 * G + 2) * s2 * s2;
}

Sky::Sky (double sampleRate) : fs (sampleRate)
{
    const int L = pow2 (std::ceil (fs * (0.1271 * 2.6 + 0.012)) + 8);
    mask = L - 1;
    for (int i = 0; i < N; ++i) { lines[i].assign ((size_t) L, 0.0f); ap[i].init ((int) std::ceil (fs * 0.005)); apD[i] = roundJs (AP_MS[i] * fs / 1000); }
    for (int i = 0; i < N; ++i) { mA[i] = rnd() * 2 - 1; mB[i] = rnd() * 2 - 1; mPh[i] = rnd(); mRate[i] = 0.6 + 0.8 * rnd(); mDepthJ[i] = 0.6 + 0.8 * rnd(); }
    for (int k = 0; k < 4; ++k)
    {
        dL[k].init ((int) std::ceil (fs * DIFF_MS_L[k] / 1000 * 2.7)); dR[k].init ((int) std::ceil (fs * DIFF_MS_R[k] / 1000 * 2.7));
        bL[k].init ((int) std::ceil (fs * BLOOM_MS[k] / 1000 * 2.05)); bR[k].init ((int) std::ceil (fs * BLOOM_MS[k] / 1000 * (2.05 * 1.08)));
    }
    PD = pow2 (std::ceil (fs * 1.4)); pdL.assign ((size_t) PD, 0.0f); pdR.assign ((size_t) PD, 0.0f);
    SH = pow2 (std::ceil (fs * 0.2)); shBuf.assign ((size_t) SH, 0.0f);
    sh1.G = sh2.G = roundJs (fs * 0.075); sh1.p = 0; sh2.p = 0.27;
    EB = pow2 (std::ceil (fs * 2.6)); eL.assign ((size_t) EB, 0.0f); eR.assign ((size_t) EB, 0.0f); eTime = 0.35 * fs;
    clear();
}

double Sky::rnd() { seed = seed * 1664525u + 1013904223u; return seed / 4294967296.0; }

void Sky::clear() // empty tail; the next set() starts without a glide
{
    for (auto& l : lines) zero (l);
    for (auto& x : ap) zero (x.b);
    for (int k = 0; k < 4; ++k) { zero (dL[k].b); zero (dR[k].b); zero (bL[k].b); zero (bR[k].b); }
    for (auto& f : F) std::fill (f, f + 4, 0.0);
    zero (pdL); zero (pdR); zero (shBuf); zero (eL); zero (eR);
    std::fill (lpLow, lpLow + N, 0.0); std::fill (damp, damp + N, 0.0); bloomLp[0] = bloomLp[1] = eLp[0] = eLp[1] = 0;
    shimFb = shHp = shLp = envF = envS = envDuck = 0; armed = true; swellG = 1; peak = 0; inited = false; erInit = false; rampInit = false;
}

// knobs (0..1, as on the WaveSky faceplate) to engine settings
void Sky::set (const SkyP& v)
{
    const int mc = std::max (0, std::min (8, v.machine)); const double* m = MACH[mc]; auto& e = p; const double A = v.a, B = v.b;
    e.delayScale = m[0] + (m[1] - m[0]) * v.size; e.decay = 0.2 * std::pow (300.0, v.decay); e.predelay = 0.5 * v.predelay * v.predelay;
    e.diffusion = v.diffusion; e.inlineDiff = m[2] * (0.4 + 0.6 * v.diffusion); e.mix = v.mix;
    e.highRatio = 0.08 + 0.92 * std::pow (v.tone, 1.3); e.hiCut = 1200 * std::pow (15.0, v.tone);
    e.lowRatio = 0.5 * std::pow (4.0, v.lowend); e.lowCut = v.lowend < 0.5 ? 20 + (0.5 - v.lowend) * 2 * 400 : 20;
    e.modDepth = m[3] * std::pow (v.moddepth, 1.3); e.modRate = 0.05 * std::pow (60.0, v.modrate); e.width = v.width;
    e.er = 0; e.erScale = 0.4 + 0.8 * v.size; e.shimmer = 0; e.shimRatio1 = 2; e.shimRatio2 = 2; e.shimMix2 = 0; e.erMode = 0; e.bloom = 0; e.bloomTime = 0.5;
    e.swellOn = false; e.swellTime = 0.8; e.swellDry = 0; e.echoLevel = 0; e.echoTime = 0.35; e.echoFb = 0.4;
    switch (mc)
    {
        case 0: case 1: e.er = A; e.shimmer = B * 0.85; break;
        case 2: e.inlineDiff = 0.4 + 0.6 * A; e.shimmer = B * 0.85; break;
        case 3: { e.shimmer = A; const double* q = INTERVALS[std::max (0, std::min (6, (int) std::floor (B * 7)))]; e.shimRatio1 = q[0]; if (q[1] != 0) { e.shimRatio2 = q[1]; e.shimMix2 = 1; } break; }
        case 4: e.bloom = A * 0.85; e.bloomTime = 0.4 + 0.5 * A; e.modDepth *= 1 + 2 * B; e.modRate *= 1 + B; e.diffusion = std::min (1.0, e.diffusion + 0.15); break;
        case 5: e.bloom = A; e.bloomTime = B; break;
        case 6: e.swellOn = true; e.swellTime = 0.05 * std::pow (80.0, A); e.swellDry = B; break;
        case 7: e.echoLevel = 0.85; e.echoTime = 0.04 * std::pow (30.0, A); e.echoFb = B * 0.95; break;
        default: e.er = 1; e.erMode = 1; room (v);
    }
    e.duck = v.duck; e.freeze = v.freeze ? 1 : 0; e.outGain = std::pow (10.0, (-24 + 36 * v.out) / 20);
    if (! inited)
    {
        inited = true; s.mix = e.mix; s.out = e.outGain; s.width = e.width; s.er = e.er; s.shimmer = e.shimmer; s.bloom = e.bloom; s.echo = e.echoLevel; s.duck = e.duck; s.freeze = 0;
        pdCur = e.predelay * fs; eTime = e.echoTime * fs; for (int i = 0; i < N; ++i) len[i] = BASE_MS[i] * e.delayScale * fs / 1000;
    }
}

// GEOMETRY: the 32 strongest echoes of a room with a source near one wall and a listener at (gx, gy)
void Sky::room (const SkyP& v)
{
    const double* sh = SHAPES[std::max (0, std::min (3, (int) std::floor (v.a * 4)))]; const double base = 3 + 24 * std::pow (v.size, 1.2);
    const double W = base * std::sqrt (sh[0] / sh[1]), L = base * std::sqrt (sh[1] / sh[0]), H = std::min (W, L) * 0.55 + 2.2;
    const double r = 0.35 + 0.6 * v.b, sx = W * 0.5, sy = L * 0.12, sz = 1.5, lx = W * clamp (v.gx, 0.04, 0.96), ly = L * clamp (v.gy, 0.04, 0.96), lz = 1.5;
    const double fx = sx - lx, fy = sy - ly; double fn = std::sqrt (fx * fx + fy * fy); if (fn == 0) fn = 1;
    const double ux = fx / fn, uy = fy / fn; double d0 = std::sqrt (fx * fx + fy * fy); if (d0 == 0) d0 = 0.3;
    struct Im { double g, d, p; } im[300]; int cnt = 0;
    for (int mx = -2; mx <= 2; ++mx) for (int kx = 0; kx < 2; ++kx)
    {
        const double ix = 2 * mx * W + (kx ? -sx : sx); const int ox = std::abs (2 * mx - kx);
        for (int my = -2; my <= 2; ++my) for (int ky = 0; ky < 2; ++ky)
        {
            const double iy = 2 * my * L + (ky ? -sy : sy); const int oy = std::abs (2 * my - ky);
            for (int kz = 0; kz < 3; ++kz)
            {
                const double iz = kz == 0 ? sz : kz == 1 ? -sz : 2 * H - sz; const int order = ox + oy + (kz ? 1 : 0); if (order == 0 || order > 4) continue;
                const double dx = ix - lx, dy = iy - ly, dz = iz - lz, d = std::sqrt (dx * dx + dy * dy + dz * dz), delay = (d - d0) / 343; if (delay <= 0 || delay > 0.6) continue;
                double h = std::sqrt (dx * dx + dy * dy); if (h == 0) h = 1;
                const Im x { std::pow (r, order) * d0 / d, delay, clamp ((ux * dy - uy * dx) / h, -1, 1) };
                // insertion keeps the order of equal echoes, like the page's sort, without allocating
                int j = cnt++; while (j > 0 && im[j - 1].g < x.g) { im[j] = im[j - 1]; --j; }
                im[j] = x;
            }
        }
    }
    const int n = std::min (32, cnt); double e2 = 0; for (int i = 0; i < n; ++i) e2 += im[i].g * im[i].g;
    const double norm = (0.55 + 0.45 * r) / std::sqrt (e2 != 0 ? e2 : 1);
    for (int i = 0; i < 32; ++i)
    {
        if (i >= n) { tGL[i] = 0; tGR[i] = 0; continue; }
        const double G = im[i].g * norm, q = im[i].p; tGL[i] = G * std::sqrt ((1 - q) / 2); tGR[i] = G * std::sqrt ((1 + q) / 2);
        tDL[i] = (im[i].d + std::max (0.0, q) * 0.00065) * fs; tDR[i] = (im[i].d + std::max (0.0, -q) * 0.00065) * fs;
    }
    if (! erInit) { erInit = true; for (int i = 0; i < 32; ++i) { cDL[i] = tDL[i]; cDR[i] = tDR[i]; cGL[i] = tGL[i]; cGR[i] = tGR[i]; } }
}

void Sky::updateBlock (int n)
{
    const double fz = s.freeze, kl = per (0.04, n);
    biq (hp, true, std::max (15.0, p.lowCut), 0.707, fs); biq (lp, false, std::max (500.0, p.hiCut), 0.707, fs);
    for (int i = 0; i < N; ++i) // line lengths move slowly to avoid strong pitch artefacts
    {
        const double next = len[i] + (BASE_MS[i] * p.delayScale * fs / 1000 - len[i]) * kl;
        lenInc[i] = (next - len[i]) / n;
        const double lenS = (next + apD[i] + p.modDepth * fs / 1000 * mDepthJ[i] + 2) / fs, dec = std::max (0.05, p.decay);
        const double gm = std::pow (10.0, -3 * lenS / dec), gl = std::pow (10.0, -3 * lenS / (dec * p.lowRatio)), gh = std::pow (10.0, -3 * lenS / (dec * p.highRatio));
        gMid[i] = gm + (1 - gm) * fz; gLow[i] = gl + (1 - gl) * fz;
        const double r = std::min (1.0, gh / gm); aD[i] = (1 - r) / (1 + r) * (1 - fz);
    }
}

void Sky::ramp (double* arr, double* inc, int i, double tgt, int n) const { if (! rampInit) { arr[i] = tgt; inc[i] = 0; } else inc[i] = (tgt - arr[i]) * per (0.12, n) / n; }

void Sky::process (const float* iL, const float* iR, float* oL, float* oR, int n)
{
    const double sm = per (0.15, n), k12 = per (0.12, n);
    s.mix += (p.mix - s.mix) * sm; s.out += (p.outGain - s.out) * sm; s.width += (p.width - s.width) * sm;
    s.freeze += (p.freeze - s.freeze) * per (0.05, n); s.er += (p.er - s.er) * sm; s.shimmer += (p.shimmer - s.shimmer) * sm;
    s.bloom += (p.bloom - s.bloom) * sm; s.echo += (p.echoLevel - s.echo) * sm; s.duck += (p.duck - s.duck) * sm;
    updateBlock (n);
    const double aLow = std::exp (-2 * PI * 250 / fs), modInc = p.modRate / fs;
    double *dDL = ri[0], *dDR = ri[1], *bDL = ri[2], *bDR = ri[3];
    const double dScaleIn = std::min (1.6, std::max (0.5, std::sqrt (p.delayScale))), bTime = 0.35 + 1.65 * p.bloomTime;
    ramp (rs, rsInc, 0, p.modDepth * fs / 1000, n); ramp (rs, rsInc, 1, p.erScale, n); ramp (rs, rsInc, 2, std::min (0.78, p.diffusion * 0.78), n);
    ramp (rs, rsInc, 3, std::min (0.7, p.inlineDiff * 0.7), n); ramp (rs, rsInc, 4, 0.5 + 0.25 * s.bloom, n);
    for (int k = 0; k < 4; ++k)
    {
        ramp (cDiffL, dDL, k, DIFF_MS_L[k] * dScaleIn * fs / 1000, n); ramp (cDiffR, dDR, k, DIFF_MS_R[k] * dScaleIn * fs / 1000, n);
        ramp (cBloomL, bDL, k, BLOOM_MS[k] * bTime * fs / 1000, n); ramp (cBloomR, bDR, k, BLOOM_MS[k] * bTime * 1.08 * fs / 1000, n);
    }
    rampInit = true;
    // the Geometry walls and listener are louder than in WaveSky: there they hide behind the tail
    const double erOut = p.erMode == 1 ? 3 : 1, pdTarget = p.predelay * fs, erGain = s.er * 0.55;
    if (p.erMode == 1) for (int k = 0; k < 32; ++k) { cDL[k] += (tDL[k] - cDL[k]) * k12; cDR[k] += (tDR[k] - cDR[k]) * k12; cGL[k] += (tGL[k] - cGL[k]) * k12; cGR[k] += (tGR[k] - cGR[k]) * k12; }
    const bool echoOn = s.echo > 0.001; const double eTgt = std::min (2.4, std::max (0.03, p.echoTime)) * fs, ca = std::exp (-2 * PI * 3500 / fs), fbk = std::min (0.97, p.echoFb); const int em = EB - 1;
    const bool shimOn = s.shimmer > 0.001; const double ah = std::exp (-2 * PI * 300 / fs), al = std::exp (-2 * PI * 7000 / fs); const int sM = SH - 1;
    const double fzIn = 1 - s.freeze, swellK = 1 / (std::max (0.03, p.swellTime) * fs); const int pm = PD - 1;
    const double aF = std::exp (-1 / (0.001 * fs)), rF = std::exp (-1 / (0.03 * fs)), aS = std::exp (-1 / (0.04 * fs)), rS = std::exp (-1 / (0.4 * fs)), aDk = std::exp (-1 / (0.01 * fs)), rDk = std::exp (-1 / (0.3 * fs));
    const double mixW = std::min (1.0, 2 * s.mix), mixD = std::min (1.0, 2 * (1 - s.mix)), sW = s.width * 2; double pkk = 0;
    for (int t = 0; t < n; ++t)
    {
        for (int k = 0; k < 5; ++k) rs[k] += rsInc[k];
        for (int k = 0; k < 4; ++k) { cDiffL[k] += dDL[k]; cDiffR[k] += dDR[k]; cBloomL[k] += bDL[k]; cBloomR[k] += bDR[k]; }
        for (int i = 0; i < N; ++i) len[i] += lenInc[i];
        const double modSamp = rs[0], erSc = rs[1], diffG = rs[2], inlG = rs[3], bG = rs[4]; double xl = iL[t], xr = iR[t]; const double dryl = xl, dryr = xr; double g, a, b, v, m, d;
        // envelopes
        const double ax = std::max (std::abs (xl), std::abs (xr));
        envF = ax > envF ? aF * envF + (1 - aF) * ax : rF * envF + (1 - rF) * ax;
        const double prevS = envS;
        envS = envF > envS ? aS * envS + (1 - aS) * envF : rS * envS + (1 - rS) * envF;
        envDuck = ax > envDuck ? aDk * envDuck + (1 - aDk) * ax : rDk * envDuck + (1 - rDk) * ax;
        // swell
        double swellDry = 1;
        if (p.swellOn)
        {
            if (armed && envF > 0.004 && envF > prevS * 2.2) { swellG = 0; armed = false; }
            if (! armed && envF < envS * 1.15) armed = true;
            swellG = std::min (1.0, swellG + swellK);
            g = swellG * swellG * (3 - 2 * swellG); xl *= g; xr *= g; swellDry = 1 - p.swellDry + p.swellDry * g;
        }
        // tape echo, 2 heads
        double echoL = 0, echoR = 0;
        if (echoOn)
        {
            eTime += (eTgt - eTime) * 0.00005; wow += 0.00002;
            const double T = eTime * (1 + 0.0025 * std::sin (wow * 6.28 * 0.6 * 48000 / fs) + 0.0008 * std::sin (wow * 6.28 * 7.3 * 48000 / fs));
            const double h1L = read (eL.data(), em, eW, T), h1R = read (eR.data(), em, eW, T * 1.01), h2L = read (eL.data(), em, eW, T * 1.5), h2R = read (eR.data(), em, eW, T * 1.5 * 0.99);
            eLp[0] = ca * eLp[0] + (1 - ca) * h1R; eLp[1] = ca * eLp[1] + (1 - ca) * h1L; // crossed
            eL[(size_t) eW] = (float) (xl + std::tanh (eLp[0] * fbk * 1.1) / 1.1); eR[(size_t) eW] = (float) (xr + std::tanh (eLp[1] * fbk * 1.1) / 1.1);
            eW = (eW + 1) & em; echoL = (h1L + 0.55 * h2L) * s.echo; echoR = (h1R + 0.55 * h2R) * s.echo;
        }
        // predelay, early reflections
        pdCur += (pdTarget - pdCur) * 0.0005;
        const int pw = pdW; const double pdc = pdCur; double erl = 0, err = 0; pdL[(size_t) pw] = (float) (xl + echoL); pdR[(size_t) pw] = (float) (xr + echoR);
        const float *bl = pdL.data(), *br = pdR.data();
        const double pl = read (bl, pm, pw, pdc), pr = read (br, pm, pw, pdc);
        if (erGain > 0.0005)
        {
            if (p.erMode == 1)
            {
                for (int k = 0; k < 32; ++k) { if (cGL[k] > 1e-5) erl += cGL[k] * read (bl, pm, pw, pdc + cDL[k]); if (cGR[k] > 1e-5) err += cGR[k] * read (br, pm, pw, pdc + cDR[k]); }
                erl *= erGain * 1.6; err *= erGain * 1.6;
            }
            else
            {
                g = 1;
                for (int k = 0; k < 8; ++k) { erl += g * read (bl, pm, pw, pdc + ER_L[k] * erSc * fs / 1000) * (k & 1 ? -1 : 1); err += g * read (br, pm, pw, pdc + ER_R[k] * erSc * fs / 1000) * (k & 1 ? 1 : -1); g *= 0.8; }
                erl *= erGain; err *= erGain;
            }
        }
        pdW = (pw + 1) & pm;
        // injection, input diffusion, bloom
        double jl = (pl + erl * 0.6) * fzIn + shimFb, jr = (pr + err * 0.6) * fzIn + shimFb;
        jl += (t & 1) ? 1e-15 : -1e-15;
        for (int k = 0; k < 4; ++k) { jl = dL[k].runFrac (jl, cDiffL[k], diffG); jr = dR[k].runFrac (jr, cDiffR[k], diffG); }
        if (s.bloom > 0.001)
        {
            a = jl; b = jr; for (int k = 0; k < 4; ++k) { a = bL[k].runFrac (a, cBloomL[k], bG); b = bR[k].runFrac (b, cBloomR[k], bG); }
            bloomLp[0] = 0.6 * bloomLp[0] + 0.4 * a; bloomLp[1] = 0.6 * bloomLp[1] + 0.4 * b;
            jl = jl * (1 - s.bloom) + bloomLp[0] * s.bloom * 1.05; jr = jr * (1 - s.bloom) + bloomLp[1] * s.bloom * 1.05;
        }
        // FDN read: modulation, two-band decay, damping
        const int wp = w; double yl = 0, yr = 0;
        for (int i = 0; i < N; ++i)
        {
            double ph = mPh[i] + modInc * mRate[i];
            if (ph >= 1) { ph -= 1; mA[i] = mB[i]; mB[i] = rnd() * 2 - 1; }
            mPh[i] = ph; m = mA[i] + (mB[i] - mA[i]) * ph * ph * (3 - 2 * ph);
            v = ap[i].run (readH (lines[i].data(), mask, wp, len[i] + (1 + m) * modSamp * mDepthJ[i] + 2), apD[i], inlG);
            lpLow[i] = aLow * lpLow[i] + (1 - aLow) * v;
            v = gMid[i] * v + (gLow[i] - gMid[i]) * lpLow[i];
            damp[i] = (1 - aD[i]) * v + aD[i] * damp[i]; vec[i] = v = damp[i];
            yl += v * SGN_L[i]; yr += v * SGN_R[i];
        }
        // Hadamard 16, normalized
        for (int h = 1; h < N; h <<= 1) for (int i = 0; i < N; i += h << 1) for (int j = i; j < i + h; ++j) { a = vec[j]; b = vec[j + h]; vec[j] = a + b; vec[j + h] = a - b; }
        for (int i = 0; i < N; ++i)
        {
            v = vec[i] * 0.25 + ((i & 1) ? jr : jl) * IN_SGN[i] * 0.5; a = v < 0 ? -v : v;
            if (a > 1.2) v = (v < 0 ? -1 : 1) * (1.2 + std::tanh (a - 1.2) * 0.8);
            lines[i][(size_t) wp] = (float) v;
        }
        w = (wp + 1) & mask; yl *= 0.25; yr *= 0.25;
        // shimmer, in the loop
        if (shimOn)
        {
            m = (yl + yr) * 0.5; shHp = ah * shHp + (1 - ah) * m; shBuf[(size_t) shW] = (float) (m - shHp);
            v = sh1.run (shBuf.data(), sM, shW, p.shimRatio1);
            if (p.shimMix2 > 0.001) v = v * (1 - p.shimMix2 * 0.5) + sh2.run (shBuf.data(), sM, shW, p.shimRatio2) * p.shimMix2 * 0.7;
            shW = (shW + 1) & sM; shLp = al * shLp + (1 - al) * v; shimFb = shLp * s.shimmer * 0.9 * fzIn;
        }
        else shimFb = 0;
        // wet bus: EQ, width, duck
        double wl = eq (lp, F[2], eq (hp, F[0], (yl + erl * erOut) * 0.35 + echoL * 0.45)), wr = eq (lp, F[3], eq (hp, F[1], (yr + err * erOut) * 0.35 + echoR * 0.45));
        m = (wl + wr) * 0.5; d = (wl - wr) * 0.5 * sW; wl = m + d; wr = m - d;
        g = mixW / (1 + s.duck * 25 * envDuck); a = (dryl * swellDry * mixD + wl * g) * s.out; b = (dryr * swellDry * mixD + wr * g) * s.out;
        oL[t] = (float) a; oR[t] = (float) b; wl = std::abs (wl); wr = std::abs (wr); if (wl > pkk) pkk = wl; if (wr > pkk) pkk = wr;
    }
    if (pkk > peak) peak = pkk;
}
} // namespace tn
