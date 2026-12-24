#pragma once
// WaveTape by Eric Tripper: a line-by-line port of web/src/wavetape.js (three-head tape echo + spring reverb).
// Any change goes in both files; tests/parity.js checks that they agree.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace tn
{
/** The knobs of WaveTape, in the page's units (S.fx.T). */
struct TapeP
{
    bool on = false, sync = true, link = true;
    int mode = 5, divA = 6, divB = 6, type = 0;
    double inGain = 0, rateA = 180, rateB = 180, off = 0, fb = 45, echo = 70, reverb = 45, mix = 35, width = 100;
    double bass = 0, treble = 0, mid = 0, hpf = 20, lpf = 20000, flutter = 25, noise = 10;
};

struct BQ
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1[2] {}, z2[2] {};
    double run (double x, int ch) { const double y = b0 * x + z1[ch]; z1[ch] = b1 * x - a1 * y + z2[ch]; z2[ch] = b2 * x - a2 * y; return y; }
    void flush() { for (int c = 0; c < 2; ++c) { if (std::abs (z1[c]) < 1e-25) z1[c] = 0; if (std::abs (z2[c]) < 1e-25) z2[c] = 0; } }
    void clear() { z1[0] = z1[1] = z2[0] = z2[1] = 0; }
    void set (double B0, double B1, double B2, double A0, double A1, double A2) { b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0; }
    void flat() { b0 = 1; b1 = b2 = a1 = a2 = 0; }
    void lp (double f, double q, double sr);
    void hp (double f, double q, double sr);
    void peak (double f, double q, double db, double sr);
    void loShelf (double f, double db, double sr);
    void hiShelf (double f, double db, double sr);
};

struct Sat { double x1 = 0, F1 = 0; double run (double x); void clear() { x1 = 0; F1 = 0; } };

struct TapeLoop
{
    TapeLoop (double sampleRate, uint32_t sd);
    void start (double speed);
    double play (double vT, double kV, double fl, double nAmp);
    void write (double x);
    double rnd();

    double sr, D1; int mask, maxT;
    std::vector<double> buf, pos;
    double T[3] {}, hg[3] {}, hgT[3] {};
    double kH; uint32_t seed; double phW, phF, phG, nz = 0, drift = 0, kN, kD, nScale;
    BQ lp, hp; Sat sat;
    int wi = 0; double P = 0, v = 1, vNow = 1;
};

struct Spring
{
    Spring (double sr, double Td, double sign, uint32_t sd);
    void clear();
    double run (double x);

    int K, M; double a, fc;
    std::vector<double> ap, dl; int api = 0, dmask = 0, dw = 0;
    double L, g, lpz = 0, lpk; uint32_t seed; double mt = 0, ms = 0; int mc = 0, mEvery; double mk, depth;
};

class Tape
{
public:
    explicit Tape (double sampleRate);
    void set (const TapeP& np, double newBpm) { p = np; bpm = newBpm; }
    void clear();
    void process (const float* iL, const float* iR, float* oL, float* oR, int n);
    double speed() const { return A.vNow; }
    double bpm = 120, pk = 0;

private:
    double time (double ms, int div) const;
    void derive();
    double sr; TapeP p; double kS, s[7] {}, t[7] {};
    TapeLoop A, B;
    BQ eqHP, eqPk, eqLP, bass, treb, rHP, rLP1, rLP2;
    Spring sp[3]; Sat rSat;
    double kV; bool started = false;
    double vTA = 1, vTB = 1, fl = 0, nAmp = 0;
};
} // namespace tn
