#pragma once
// WaveSky by Eric Tripper: a line-by-line port of web/src/wavesky.js (16-line FDN reverb, nine machines).
// Any change goes in both files; tests/parity.js checks that they agree.
#include <cmath>
#include <cstdint>
#include <vector>

namespace tn
{
/** The knobs of WaveSky (0..1), as on the page (S.fx.K). */
struct SkyP
{
    bool on = false, freeze = false; int machine = 1;
    double decay = 0.5, size = 0.5, a = 0.4, b = 0, tone = 0.6, predelay = 0.2, duck = 0, mix = 0.4, lowend = 0.5, width = 0.5;
    double diffusion = 0.7, moddepth = 0.45, modrate = 0.45, gx = 0.5, gy = 0.7, out = 2.0 / 3;
};

class Sky
{
public:
    explicit Sky (double sampleRate);
    void clear();
    void set (const SkyP& v);
    void process (const float* iL, const float* iR, float* oL, float* oR, int n);
    double peak = 0;

private:
    static constexpr int N = 16;
    struct Allpass
    {
        std::vector<float> b; int m = 0, w = 0;
        void init (int size);
        double runFrac (double x, double d, double g);
        double run (double x, int d, double g);
    };
    struct Shifter { double G = 0, p = 0; double run (const float* buf, int mask, int w, double ratio); };
    struct Eng // engine settings, from the knobs
    {
        double delayScale = 1, decay = 1, predelay = 0, diffusion = 0, inlineDiff = 0, mix = 0, highRatio = 1, hiCut = 20000, lowRatio = 1, lowCut = 20;
        double modDepth = 0, modRate = 0, width = 0, er = 0, erScale = 1, shimmer = 0, shimRatio1 = 2, shimRatio2 = 2, shimMix2 = 0, bloom = 0, bloomTime = 0.5;
        double swellTime = 0.8, swellDry = 0, echoLevel = 0, echoTime = 0.35, echoFb = 0.4, duck = 0, freeze = 0, outGain = 1;
        int erMode = 0; bool swellOn = false;
    } p;
    struct Smooth { double mix = 0, out = 0, width = 0, er = 0, shimmer = 0, bloom = 0, echo = 0, duck = 0, freeze = 0; } s;

    double rnd();
    void room (const SkyP& v);
    void updateBlock (int n);
    void ramp (double* arr, double* inc, int i, double tgt, int n) const;

    double fs; uint32_t seed = 12345;
    double lenInc[N] {}, cDiffL[4] {}, cDiffR[4] {}, cBloomL[4] {}, cBloomR[4] {}, rs[5] {}, rsInc[5] {}, ri[4][4] {};
    double tDL[32] {}, tDR[32] {}, tGL[32] {}, tGR[32] {}, cDL[32] {}, cDR[32] {}, cGL[32] {}, cGR[32] {};
    int mask, w = 0; std::vector<float> lines[N]; Allpass ap[N]; int apD[N] {};
    double len[N] {}, lpLow[N] {}, damp[N] {}, gMid[N] {}, gLow[N] {}, aD[N] {}, mA[N] {}, mB[N] {}, mPh[N] {}, mRate[N] {}, mDepthJ[N] {};
    double vec[N] {};
    Allpass dL[4], dR[4], bL[4], bR[4];
    int PD, SH, EB; std::vector<float> pdL, pdR, shBuf, eL, eR;
    int pdW = 0, shW = 0, eW = 0; double pdCur = 0, eTime, wow = 0;
    Shifter sh1, sh2;
    double bloomLp[2] {}, eLp[2] {}, F[4][4] {}, hp[5] {}, lp[5] {};
    double shimFb = 0, shHp = 0, shLp = 0, envF = 0, envS = 0, envDuck = 0, swellG = 1;
    bool armed = true, inited = false, erInit = false, rampInit = false;
};
} // namespace tn
