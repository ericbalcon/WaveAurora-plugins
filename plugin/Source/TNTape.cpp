#include "TNTape.h"

namespace tn
{
namespace
{
constexpr double PI = 3.14159265358979323846, TWO_PI = 2 * PI, LN10_20 = 2.302585092994046 / 20, SQRT1_2 = 0.7071067811865476;
constexpr int NT = 8, NPH = 128;
//                         H1 H2 H3 REV
const int MODES[12][4] = { { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 }, { 0, 1, 1, 0 }, { 1, 0, 0, 1 }, { 0, 1, 0, 1 },
                           { 0, 0, 1, 1 }, { 1, 1, 0, 1 }, { 0, 1, 1, 1 }, { 1, 0, 1, 1 }, { 1, 1, 1, 1 }, { 0, 0, 0, 1 } };
const double DIV[10] = { 1.0 / 16, 1.0 / 8, 1.0 / 6, 1.0 / 4, 1.0 / 3, 3.0 / 8, 1.0 / 2, 2.0 / 3, 3.0 / 4, 1 }; // note values of head 1, in beats

double besselI0 (double x) { double s = 1, t = 1; for (int k = 1; k < 40; ++k) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; if (t < 1e-13 * s) break; } return s; }
double lncosh (double x) { const double a = x < 0 ? -x : x; return a - 0.6931471805599453 + std::log1p (std::exp (-2 * a)); }

struct SincTable
{
    double h[(NPH + 1) * NT];
    SincTable()
    {
        const double beta = 6.0, i0b = besselI0 (beta);
        for (int p = 0; p <= NPH; ++p)
        {
            const double f = (double) p / NPH; double sum = 0;
            for (int k = 0; k < NT; ++k)
            {
                const double t = (k - 3) - f, u = t / 4;
                const double w = std::abs (u) < 1 ? besselI0 (beta * std::sqrt (1 - u * u)) / i0b : 0;
                const double s = std::abs (t) < 1e-12 ? 1 : std::sin (PI * t) / (PI * t);
                h[p * NT + k] = s * w; sum += s * w;
            }
            for (int k = 0; k < NT; ++k) h[p * NT + k] /= sum;
        }
    }
};
const SincTable SINC;
} // namespace

// RBJ biquad, transposed direct form II, two channels of state
void BQ::lp (double f, double q, double sr) { const double w = TWO_PI * std::min (f, sr * 0.47) / sr, c = std::cos (w), al = std::sin (w) / (2 * q); set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al); }
void BQ::hp (double f, double q, double sr) { const double w = TWO_PI * std::min (f, sr * 0.47) / sr, c = std::cos (w), al = std::sin (w) / (2 * q); set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al); }
void BQ::peak (double f, double q, double db, double sr) { const double A = std::exp (db * LN10_20 / 2), w = TWO_PI * std::min (f, sr * 0.47) / sr, c = std::cos (w), al = std::sin (w) / (2 * q); set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A); }
void BQ::loShelf (double f, double db, double sr)
{
    const double A = std::exp (db * LN10_20 / 2), w = TWO_PI * f / sr, c = std::cos (w), k = 2 * std::sqrt (A) * std::sin (w) * SQRT1_2;
    set (A * ((A + 1) - (A - 1) * c + k), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - k), (A + 1) + (A - 1) * c + k, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - k);
}
void BQ::hiShelf (double f, double db, double sr)
{
    const double A = std::exp (db * LN10_20 / 2), w = TWO_PI * std::min (f, sr * 0.45) / sr, c = std::cos (w), k = 2 * std::sqrt (A) * std::sin (w) * SQRT1_2;
    set (A * ((A + 1) + (A - 1) * c + k), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - k), (A + 1) - (A - 1) * c + k, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - k);
}

double Sat::run (double x)
{
    const double F = lncosh (x), d = x - x1;
    const double y = (d > 1e-5 || d < -1e-5) ? (F - F1) / d : std::tanh (0.5 * (x + x1));
    x1 = x; F1 = F; return y;
}

//==============================================================================
TapeLoop::TapeLoop (double sampleRate, uint32_t sd) : sr (sampleRate), D1 (0.1 * sampleRate) // head 1 sits 0.1 s of tape away at nominal speed (v = 1)
{
    int size = 1024; while (size < 1.8 * sr + 64) size <<= 1;
    mask = size - 1; maxT = size - 16;
    buf.assign ((size_t) size, 0.0); pos.assign ((size_t) size, 0.0);
    kH = 1 - std::exp (-1 / (0.012 * sr));
    seed = sd;
    phW = (seed % 7) * 0.9; phF = (seed % 5) * 1.3; phG = (seed % 3) * 2.1;
    kN = 1 - std::exp (-TWO_PI * 35 / sr); kD = 1 - std::exp (-TWO_PI * 0.3 / sr);
    nScale = std::sqrt (sr / 48000);
    hp.hp (65, 0.707, sr);
    start (1);
}

// empty tape, already at speed v
void TapeLoop::start (double speed)
{
    std::fill (buf.begin(), buf.end(), 0.0); wi = 0; P = 0; v = speed; vNow = speed;
    for (int k = 0; k <= mask; ++k) pos[(size_t) ((-k) & mask)] = -k * v;
    for (int k = 0; k < 3; ++k) { T[k] = (k + 1) * D1 / v; hg[k] = hgT[k]; }
    lp.clear(); hp.clear(); sat.clear();
}

double TapeLoop::rnd() { seed = seed * 1664525u + 1013904223u; return seed / 2147483648.0 - 1; }

// advance the tape by one sample and return what the active playback heads read
double TapeLoop::play (double vT, double kV, double fl, double nAmp)
{
    v += (vT - v) * kV;
    double sp = v;
    if (fl > 0)
    {
        const double r = rnd();
        nz += (r - nz) * kN; drift += (rnd() - drift) * kD;
        phW += TWO_PI * (0.55 + 60 * nScale * drift) / sr; if (phW > TWO_PI) phW -= TWO_PI;
        phF += TWO_PI * 9.3 / sr; if (phF > TWO_PI) phF -= TWO_PI;
        phG += TWO_PI * 23.7 / sr; if (phG > TWO_PI) phG -= TWO_PI;
        sp *= 1 + fl * (0.0030 * std::sin (phW) + 0.0010 * std::sin (phF) + 0.0004 * std::sin (phG) + 0.016 * nScale * nz);
    }
    vNow = sp;
    wi = (wi + 1) & mask; P += sp; double out = 0; pos[(size_t) wi] = P;
    for (int k = 0; k < 3; ++k)
    {
        const double target = P - (k + 1) * D1; double t = T[k];
        for (int it = 0; it < 2; ++it)
        {
            const double r = wi - t; const int i0 = (int) std::floor (r); const double fr = r - i0;
            const double p0 = pos[(size_t) (i0 & mask)], sl = pos[(size_t) ((i0 + 1) & mask)] - p0;
            t += ((p0 + fr * sl) - target) / (sl > 1e-4 ? sl : 1e-4);
            if (t < 8) t = 8; else if (t > maxT) t = maxT;
        }
        T[k] = t;
        const double g = hg[k] += (hgT[k] - hg[k]) * kH;
        if (g < 1e-6 && hgT[k] == 0) continue;
        const double r = wi - t; const int i0 = (int) std::floor (r); const double ph = (r - i0) * NPH; const int pi = (int) ph; const double pf = ph - pi;
        const int o = pi * NT, b = i0 - 3; double acc = 0;
        for (int j = 0; j < NT; ++j) { const double c0 = SINC.h[o + j]; acc += buf[(size_t) ((b + j) & mask)] * (c0 + pf * (SINC.h[o + NT + j] - c0)); }
        out += g * acc;
    }
    if (nAmp > 0) out += nAmp * rnd();
    return hp.run (lp.run (out, 0), 0);
}

void TapeLoop::write (double x) { const double y = 0.7 * sat.run (x * 1.4285714285714286); buf[(size_t) wi] = (y < 1e-20 && y > -1e-20) ? 0 : y; } // ceiling about -3 dBFS

//==============================================================================
Spring::Spring (double sr, double Td, double sign, uint32_t sd)
{
    K = std::max (1, (int) std::floor (sr / 8400 + 0.5)); M = 50; a = 0.62;
    fc = sr / (2 * K);
    ap.assign ((size_t) (M * K), 0.0);
    L = Td * sr - M * K * (1 - a) / (1 + a); int size = 256; while (size < L + 64) size <<= 1;
    dl.assign ((size_t) size, 0.0); dmask = size - 1;
    g = sign * std::pow (10.0, -3 * Td / 2.4); // about 2.4 s RT60
    lpk = 1 - std::exp (-TWO_PI * 3300 / sr);
    seed = sd; mEvery = (int) std::floor (0.21 * sr + 0.5);
    mk = 1 - std::exp (-1 / (0.12 * sr)); depth = 3 * sr / 48000;
}
void Spring::clear() { std::fill (ap.begin(), ap.end(), 0.0); std::fill (dl.begin(), dl.end(), 0.0); lpz = 0; }
double Spring::run (double x)
{
    if (--mc <= 0) { mc = mEvery; seed = seed * 1664525u + 1013904223u; mt = seed / 2147483648.0 - 1; }
    ms += (mt - ms) * mk;
    const double r = dw - (L + depth * ms); const int i0 = (int) std::floor (r); const double fr = r - i0;
    const double d0 = dl[(size_t) (i0 & dmask)], fb = d0 + fr * (dl[(size_t) ((i0 + 1) & dmask)] - d0);
    lpz += (fb - lpz) * lpk;
    double v = x + g * lpz + 1e-18; const int n = M * K;
    for (int idx = api; idx < n; idx += K) { const double d = ap[(size_t) idx], w = v - a * d; ap[(size_t) idx] = w; v = a * w + d; }
    if (++api == K) api = 0;
    dl[(size_t) dw] = v; dw = (dw + 1) & dmask;
    return v;
}

//==============================================================================
Tape::Tape (double sampleRate)
    : sr (sampleRate), A (sampleRate, 1234567u), B (sampleRate, 7654321u),
      sp { Spring (sampleRate, 0.0437, 1, 11u), Spring (sampleRate, 0.0563, -1, 23u), Spring (sampleRate, 0.0689, 1, 37u) }
{
    kS = 1 - std::exp (-1 / (0.015 * sr));
    rHP.hp (140, 0.707, sr);
    const double fcR = std::min (sp[0].fc * 0.9, sr * 0.45);
    rLP1.lp (fcR, 0.5412, sr); rLP2.lp (fcR, 1.3066, sr);
    kV = 1 - std::exp (-1 / (sr * 0.25));
}

// milliseconds of head 1. Sync: a note value, halved until it fits on the tape at slow tempos
double Tape::time (double ms, int div) const
{
    if (p.sync) { ms = DIV[std::max (0, std::min (9, div))] * 60000 / bpm; while (ms > 500.5) ms *= 0.5; }
    return std::min (500.0, std::max (30.0, ms));
}

void Tape::clear()
{
    started = false;
    for (BQ* q : { &eqHP, &eqPk, &eqLP, &bass, &treb, &rHP, &rLP1, &rLP2 }) q->clear();
    for (auto& x : sp) x.clear();
    rSat.clear(); pk = 0;
}

void Tape::derive()
{
    const int* md = MODES[std::max (1, std::min (12, p.mode)) - 1]; const int nh = std::max (1, md[0] + md[1] + md[2]);
    for (int k = 0; k < 3; ++k) { A.hgT[k] = md[k]; B.hgT[k] = md[k]; }
    t[0] = std::exp (p.inGain * LN10_20);
    t[1] = 1.3 * (p.fb / 100) / std::pow ((double) nh, 0.8); // several heads sum partly in phase: keep the runaway point close
    t[2] = 1.6 * (p.echo / 100) * (p.echo / 100) / std::sqrt ((double) nh);
    t[3] = md[3] ? 1.6 * (p.reverb / 100) * (p.reverb / 100) : 0;
    const double a = p.mix / 100 * PI / 2; t[4] = std::cos (a); t[5] = std::sin (a); t[6] = p.width / 100;
    const double tA = time (p.rateA, p.divA), tB = p.link ? tA : time (p.rateB, p.divB);
    vTA = 100 / tA; vTB = 100 / std::min (500.0, std::max (30.0, tB * (1 + p.off / 100)));
    fl = 3 * std::pow (p.flutter / 100, 1.6); nAmp = 0.02 * (p.noise / 100) * (p.noise / 100);
    const double top = std::min (10000.0, sr * 0.45);
    A.lp.lp (std::min (top, std::max (1800.0, 4800 * std::pow (A.v, 0.4))), 0.62, sr);
    B.lp.lp (std::min (top, std::max (1800.0, 4800 * std::pow (B.v, 0.4))), 0.62, sr);
    if (p.hpf > 20.5) eqHP.hp (p.hpf, 0.707, sr); else eqHP.flat();
    eqPk.peak (1000, 1, p.mid, sr);
    if (p.lpf < 19900) eqLP.lp (p.lpf, 0.707, sr); else eqLP.flat();
    bass.loShelf (160, p.bass, sr); treb.hiShelf (3200, p.treble, sr);
    if (! started) { started = true; for (int k = 0; k < 7; ++k) s[k] = t[k]; A.start (vTA); B.start (vTB); }
}

void Tape::process (const float* iL, const float* iR, float* oL, float* oR, int n)
{
    derive();
    const int type = p.type;
    const bool spring = t[3] > 0 || s[3] > 1e-5; double peak = 0;
    for (int i = 0; i < n; ++i)
    {
        for (int k = 0; k < 7; ++k) s[k] += (t[k] - s[k]) * kS;
        const double rawL = iL[i], rawR = iR[i]; double xL = rawL * s[0], xR = rawR * s[0];
        xL = eqLP.run (eqPk.run (eqHP.run (xL, 0), 0), 0); xR = eqLP.run (eqPk.run (eqHP.run (xR, 1), 1), 1);
        // tape echo. type: 0 = L / R, 1 = ping-pong, 2 = M / S
        const double aIn = type == 0 ? xL : (xL + xR) * 0.5, bIn = type == 0 ? xR : type == 1 ? 0 : (xL - xR) * 0.5;
        const double pA = A.play (vTA, kV, fl, nAmp), pB = B.play (vTB, kV, fl, nAmp), g = s[1];
        if (type == 1) { A.write (aIn + g * pB); B.write (g * pA); } else { A.write (aIn + g * pA); B.write (bIn + g * pB); }
        double eL = type == 2 ? pA + pB : pA, eR = type == 2 ? pA - pB : pB, rL = 0, rR = 0;
        eL = treb.run (bass.run (eL, 0), 0) * s[2]; eR = treb.run (bass.run (eR, 1), 1) * s[2];
        if (spring)
        {
            const double rin = rHP.run (rSat.run ((xL + xR) * 0.5), 0) * 0.5, y0 = sp[0].run (rin), y1 = sp[1].run (rin), y2 = sp[2].run (rin);
            rL = rLP2.run (rLP1.run (y0 + 0.55 * y1 - 0.15 * y2, 0), 0) * s[3];
            rR = rLP2.run (rLP1.run (y2 + 0.55 * y1 - 0.15 * y0, 1), 1) * s[3];
        }
        double wL = eL + rL, wR = eR + rR; const double m = (wL + wR) * 0.5, side = (wL - wR) * 0.5 * s[6];
        wL = m + side; wR = m - side; oL[i] = (float) (rawL * s[4] + wL * s[5]); oR[i] = (float) (rawR * s[4] + wR * s[5]);
        wL = std::abs (wL); wR = std::abs (wR); if (wL > peak) peak = wL; if (wR > peak) peak = wR;
    }
    if (peak > pk) pk = peak;
    for (BQ* q : { &A.lp, &A.hp, &B.lp, &B.hp, &eqHP, &eqPk, &eqLP, &bass, &treb, &rHP, &rLP1, &rLP2 }) q->flush();
}
} // namespace tn
