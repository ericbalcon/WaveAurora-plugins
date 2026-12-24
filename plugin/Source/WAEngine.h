#pragma once
// WaveAurora DSP engine. The bodies of the methods are translated from web/src/dsp.js by tools/port_dsp.js into WAEngineGen.cpp
// (same names, same random draws in the same order). This header gives the types; the translator reads it, so keep one simple declaration style.
// Constructors, settings and tables are in WAEngine.cpp. tests/parity.js checks that both engines sound the same.
// No allocation after construction, no lock: process() is safe on the audio thread.
#include "TNSky.h"
#include "TNTape.h"
#include <array>
#include <functional>
#include <memory>
#include <vector>

namespace wa
{
using tn::Sky; using tn::SkyP; using tn::Tape; using tn::TapeP;
constexpr int WA_N = 513, WA_L = 4, WA_V = 6, WA_G = 36, WA_P = 5, WA_HV = 28, WA_IV = 28, WA_IB = 4096, WA_INPUTS = 72, WA_FIGN = 104;

// ---------------------------------------------------------------- tables
struct Ins { double v[11] {}; double p[6][3] {}; int np = 0; };           // an instrument of the loops; p = partials of a struck one
struct Ev { double v[5] {}; int n = 4; };                                 // a note of a loop: [scale step?, rung, strength, steps held, (exact note)]
struct EvList { const Ev* e = nullptr; int n = 0; };
struct Track { const Ins* I = nullptr; std::vector<Ev> pool; std::vector<EvList> ev; double lev = 1, pan = 0, oct = 0, sp = 4, last = -1; };
struct Loop { std::vector<Track> tr; double room = 0, lev = 1, ag = 1; int at = -1; };
struct FEv { int v[5] {}; };                                              // a note of a figure: [kind, rung, strength, neighbour, steps held]
struct FStep { FEv e[16]; int n = 0; };
struct Fig { int flow = 5, steps = 16, bars = 1; std::vector<FStep> st; const FStep* at (int bar, int j) const { return &st[(size_t) (bar * steps + j)]; } };
struct Chord { int n = 0; double v[8] {}; };

const std::vector<Fig>& figures();
std::vector<Loop> makeLoops();

// ---------------------------------------------------------------- settings, as in the page's compiled()
struct LayerP
{
    bool on = false, pq = false, keys = false;
    int tex = 0, band = 0, mode = 0, src = 0, chk = 0, lfs = 0, arp = 0, av = 0, ar = 5, ryt = 1;
    double lev = 0.5, pan = 0, p1 = 0.5, p2 = 0.5, cut = 0.7, tamt = 0, width = 1, tuned = 0, ring = 0.5, pitch = 0, pamt = 0, rel = 0.3, atk = 0.05, dec = 0.5, sus = 1, res = 0;
    double lfr = 4, lfp = 0, lff = 0, lfa = 0, follow = 0, depth = 1, chaos = 0, rate = 4, hz = 1, g1 = 0, g2 = 0, cha = 1;
    double ryd = 3, rys = 0.6, ryo = 0.6, rym = 0, vry = 0, aac0 = 0.6, asw = 0, aoc = 0, dyt = 0.75, dyf = 0.4, dyo = 0.5, dys = 0.8, dym = 0, sm = 0;
    float A[WA_N] {}, G[WA_N] {}, T[WA_N] {}, P[WA_N] {}, A2[WA_N] {}, G2[WA_N] {}, T2[WA_N] {}, P2[WA_N] {};
    bool hasFig = false;                                                  // plays the arpeggio drawn by the user
};

struct Globals
{
    double inG = 1, dry = 1, noise = 1, outG = 1, thr = 0.06, react = 0.12, xlo = 200, xhi = 2500, heat = 0, breathe = 0, bcyc = 8, morph = 0, key = 9, root = 57, cutoff = 20000, reso = 0, fall = 1;
    int scale = 1, chord = 1, lead = 1, input = -1;
};

struct ChanP                                                              // the channel strip of the input sound
{
    double on = 1, dr = 0, cp = 0, hp = 20, lp = 20000, rs = 0, ch = 0, cr = 0.6, lo = 0, md = 0, mf = 1000, hi = 0, et = 0.75, ef = 0.35, eo = 0.6, es = 0.7, em = 0, rt = 1, rd = 3, rm = 0, pn = 0, wd = 1;
};
struct InputP { ChanP c; double tr = 0, sp = 1, fb = 0, fo = 0, fn = 0; int ar = 0, af = 5; bool fu = false; };

struct Settings
{
    bool newFigs = true;                                                  // fig[] holds figures the engine has not taken yet
    Globals g; LayerP L[WA_L]; Fig fig[WA_L]; InputP ic; TapeP T; SkyP K;
    int to = 0, order = 0;
    bool fresh = false;                                                   // another preset: both FX start again, empty
    double bpm = 0;                                                       // 0 = keep the current tempo
};

// ---------------------------------------------------------------- state
struct Layer : LayerP
{
    Fig figU; int i = 0; double nt = -1, lfph = 0, lfv = 0, lfz = 0, rg = 1, ge = 1, gsm = 1, nk = 0, smc = 0, q1 = 0.5, q2 = 0.5, gv = 0.5, ef = 0, es = 0, sf = 0, pvl = 0; int gst = 0, eh = 0;
    float vd[WA_V] {}, vs[WA_V] {}, vn[WA_V] {};
    double ph = 0, fph = 0, cyc = -1, trigClock = -1e12, val = 0, tv = 0.5, pv = 0.5, gate = 0; bool fired = false; float rnd[9] {};
    float s[80] {}, op[WA_V * WA_P] {}, oi[WA_V * WA_P] {}, vp[WA_V * WA_P] {}, od[WA_V * WA_P] {}, sn[WA_V] {}, sc[WA_V] {}, sg[WA_V] {}, sfq[WA_V] {};
    double step = -1, fd = 1, root = 0, lr = 0, damp = 0, atc = 0.001; int hn = 0, held = 0, cnt = 0;
    float k[64] {}, xs[16] {}, fs[4] {}, fk[3] {};
    float ga[WA_G] {}, gp[WA_G] {}, gf[WA_G] {}, gd[WA_G] {}, gw[WA_G] {}, gl[WA_G] {}, gr[WA_G] {}, gq[WA_G] {}; int gi = 0; double gz = 0;
    float dl[2048] {}, pat[1024] {}; int dw = 0, pi = 0;
    std::vector<float> cl[WA_V], cr[WA_V]; int w = 0;
    float dt[WA_V] {}, d[WA_V] {}, g[WA_V] {}, zl[WA_V] {}, zr[WA_V] {}, hl[WA_V] {}, hr[WA_V] {}, hc[WA_V] {}, ve[WA_V] {};
    double f = 110, ratio = 1, dcc = 0.1, aac = 0.1, arc = 0.1, lfn = 0;
    std::unique_ptr<Sky> rv; double rmx = 0, rst = -1, rsd = -1, rss = -1, rso = -1; bool ru = false; int rk = 0, rn = 0, rc = 0, rw = 0; // the reverb of the layer
    float ri[64] {}, rj[64] {}, ro[64] {}, rq[64] {}, rx[64] {}, ry[64] {}, ru1[32] {}, ru2[32] {};
    double vb = -1, shf = 0, solo = -1; int vsh = 0, vl = 3, aj = 0; uint8_t kk[WA_V] {};
    float osg[WA_V] {}, osn[WA_V] {}, wv[WA_V] {}, age[WA_V] {}, gcr[WA_V] {}, gct[WA_V] {}, fq[WA_V] {};
    float bx[64] {}, by[64] {}, bc[64] {}, bs[64] {}, bd[64] {}, bg[16] {}, bl8[8] {}, sf5[5] {};
    bool aon = false, hbd = false, nn1 = false; float asg[WA_V] {}, asn[WA_V] {}, avd[WA_V] {}, avt[WA_V] {}, aqn[24] {}, aqt[24] {}, aqv[24] {}, aqd[24] {};
    std::vector<float> yl, yr; float yz[4] {}; int yp = 0, yc = 0; double yd = 0, yt = 0, yk = 0.3, yx = 0, yf = 0, ys = 0, yw = 0;
    double ho = 0, hr0 = -1, hr1 = -1, bend = 1; std::vector<float> hs[WA_HV]; int hw[WA_HV] {}, hi[WA_HV] {}, hwt[WA_HV] {}, hal[WA_HV] {}, hct = 0; uint8_t hdm[WA_HV] {};
    float hn0[WA_HV] {}, hf[WA_HV] {}, hg[WA_HV] {}, hz1[WA_HV] {}, hx[WA_HV] {}, ha[WA_HV] {}, he[WA_HV] {}, hpl[WA_HV] {}, hpr[WA_HV] {}, hq0[WA_HV] {}, hq1[WA_HV] {}, hq2[WA_HV] {}, hq3[WA_HV] {}, ht[WA_HV] {};
    double cal = 1, msq = 0, tL = 0, tR = 0, relc = 0;
};

struct Voice { double note = -1, vel = 0, age = 0, f = 110; int gate = 0; };
struct Filter { float s[8] {}; double lc = 9.903487552536127, k = 0.765, on = 0, all = 1, up = 1, g = 0; int c = 0; };
struct TapeM { Tape e; bool on = false, re = false, used = false; double f = 0; TapeP next; explicit TapeM (double r) : e (r) {} };
struct SkyM { Sky e; bool on = false, re = false, used = false, set = false; double f = 0; SkyP next; explicit SkyM (double r) : e (r) {} };
struct Fx { int to = 0, order = 0; TapeM tape; SkyM sky; explicit Fx (double r) : tape (r), sky (r) {} };

struct InVoice
{
    int on = 0, k = 0, np = 0, st = 0, rel = 0, t = 0; const Ins* I = nullptr;
    double f = 0, a = 0, gl = 0.7, gr = 0.7, sw = 0, sd = 0, na = 0, nd = 0, w = 0, d = 0, env = 0, len = 0, g = 0, cr = 0;
    float ph[6] {}, s[12] {}, c[6] {}, pr[6] {}, pa[6] {}, pd[6] {}, b[WA_IB] {};
};

class WAEngine;

/** The loops that come with the synth: 28 voices and a small wooden hall. */
class WAInput
{
public:
    WAInput (double sampleRate, WAEngine* engine);
    double rand();
    double uni();
    void select (int id);
    void joinIn (double beats, double bpm);
    void restart();
    double note (const Ev* E, double oct);
    void hit (Track* T, const Ev* E, double spb);
    void arp (double beats, double bpm);
    void wait (double n, double v, double t, double d);
    double voice (InVoice* v, bool ctl);
    void run (double beats, double bpm, bool play, bool ctl);

    double sr; WAEngine* e; int id = -1, seed = 4711, at = -1, ar = 0, af = 5, ntr = 0; double oL = 0, oR = 0, room = 0, lev = 1, ag = 1, tp = 0, sp = 1, al = -1, ao = 0, ak = -1, quiet = 0; bool join = false;
    std::vector<Loop> loops; Track* tr = nullptr; InVoice V[WA_IV]; Layer fl;
    float qn[24] {}, qt[24] {}, qv[24] {}, qd[24] {}, cp[8] {}; std::vector<float> rb[4]; int ri[4] {}; float rl[4] {};
};

/** Its channel strip: drive, compressor, cuts, chorus, EQ, echo, reverb, pan, width. */
class WAChannel
{
public:
    explicit WAChannel (double sampleRate);
    void set (const ChanP& d);
    void clear();
    void eq (int o, int kind, double f, double db, double Q);
    double bq (int o, int z, double x);
    double sv (int o, int z, double x, bool hi);
    void svc (int o, double f, double k);
    void glide();
    void ctl();
    void run (double l, double r);
    void flush();

    double sr; ChanP p, q; bool want = false, act = false, first = true, ru = false; double dk = 1.5, dg = 0.5, et = 0.5, ec = 0.5, gl = 0.5, gr2 = 0.5, f = 0, bpm = 120, cph = 0, ed, env = 0, gr = 1, tl = 0, tr = 0, ol = 0, or_ = 0, rst = -1, rsd = -1;
    float s[32] {}, c[32] {}, cl[4096] {}, cr[4096] {}, ri[128] {}, rj[128] {}, ro[128] {}, rq[128] {}; int cnt = 0, cw = 0, ew = 0, rk = 0; std::vector<float> el, er; Sky rv;
};

/** The user's audio file, played at any speed and any pitch, locked to the beat. The sound belongs to the caller. */
struct FileAudio { std::vector<float> l, r, m; double rate = 48000; };
class WAFile
{
public:
    explicit WAFile (double sampleRate);
    void load (const FileAudio* f);
    void set (const InputP& d);
    double wrap (double x);
    double rd (const float* B, double x);
    double seek (double nx, double want);
    void run (double beats, bool play);

    double sr; const float* l = nullptr; const float* r = nullptr; const float* m = nullptr; int n = 0, H, c = 0, use = 0; double oL = 0, oR = 0, a = 0, b = 0, x = 0, f = 0, pos = 0, rt = 1, tr = 0, sp = 1, bpm = 120, off = 0, beats = 4, len = 1, o0 = 0; bool first = true;
    std::vector<float> win; double zz[2048] {};
};

class WAEngine
{
public:
    /** Meter block: 8 globals, 8 per layer, 5 for the FX, the breath and the file. post receives one every 1024 samples (audio thread). */
    static constexpr int mstride = 8 + WA_L * 8 + 5;
    explicit WAEngine (double sampleRate);

    void setState (Settings& s);                                          // msg 'state'. Swaps the drawn figures with s (once), so nothing is freed here
    void transport (bool isPlaying, bool again);                          // msg 'transport'
    void setBpm (double b);                                               // msg 'bpm'
    void trigger (int kind);                                              // 0 MIDI, 1 audio hit, 2 the TRIG button, 3 + n layer n
    void noteOn (double n, double vel);
    void noteOff (double n);
    void panic();
    void process (const float* iL, const float* iR, float* oL, float* oR, int n);
    void reset();

    std::function<void (const float*, int)> post;
    double sr, bpm = 120, pos = 0, clock = 0; bool playing = false; int held = 0;
    Globals g; WAFile file; Layer L[WA_L];

    double rand();
    double uni();
    void coef (float* c, int o, double fc, double k);
    void setX();
    void setG();
    double svf (float* st, int o, double x, double a1, double a2, double a3);
    double vcf (float* st, int o, double x, double g, double k);
    double lp4 (float* st, int o, double x, const float* c);
    double hp4 (float* st, int o, double x, const float* c);
    void setFx (const Settings& d);
    void fxTape (float* l, float* r, int n);
    void fxSky (float* l, float* r, int n);
    double calOf (int t, double a, double b);
    void clearLayer (Layer* L);
    void spawn (Layer* L, double f, double amp, double dec, double sweep, double q);
    void grains (Layer* L);
    double degree (double n);
    double pitchOf (double d);
    double snap (double n);
    void chordOf (double a);
    double nearest (double n, double a, const float* C, int cn);
    void ens (Layer* L, bool ctl, int np, double mul, double det, double vib, double spd);
    void vowel (Layer* L, double a, bool low, double f0, double size);
    void formant (Layer* L, double l, double r, int n);
    double safe (double x, double a);
    double low (Layer* L);
    double pick (Layer* L, int i);
    int nn (Layer* L);
    void tex (Layer* L, bool ctl);
    double saw (double p, double d);
    bool onset (Layer* L, int v);
    void play (Layer* L, double w, double gr = 0);
    void ring (Layer* L);
    void bell (Layer* L, double f, double v, double a, double b);
    void ladder (Layer* L);
    int rung (int i);
    void phrase (int p, double ua, double ur, double z, double acc, double sw, double oc, Layer* L = nullptr);
    void put (double n, double v, double t, double d, double oc);
    double over (int k);
    void string (Layer* L, double n, double v, double w, double b, double hm = 0);
    void mute (Layer* L, int i, double t);
    void tuneS (Layer* L, int i);
    void arpV (Layer* L);
    void arpQ (Layer* L, double n, double v, double t, double d);
    void dly (Layer* L);
    void rvb (Layer* L);
    void rvRun (Layer* L);
    void harp (Layer* L, bool ctl);
    void strings (Layer* L, bool ctl);
    double env01 (Layer* L);
    void pluck (Layer* L, double f, double amp, double dec, double p);
    void comb (Layer* L, int v, double l, double r);
    double curve (const float* T, double p);
    void layer (Layer* L, double beats, double bpf, bool run);
    void block (const float* iL, const float* iR, float* oL, float* oR, int off, int n);
    void send();
    const Fig* figOf (Layer* L, int p);

    double att = 0.1, cF = 0.1, cS = 0.1, cR = 0.1, dmp = 0.1, gld = 0.1, eL = 0, eR = 0, wx = 0, hk = 1, hg = 1, relE = 0, relF, slowC, ef = 0, es = 0, oL = 0, oR = 0, bp = 0, brv = 1, iL = 0, iR = 0, bt = 0, age = 0;
    int seed = 22222, size, mask, hold = 0, trigs = 0, cn = 1, ln = 0, ec = 0, bc = 0;
    Filter flt; Voice V[WA_V]; float env[4] {}, fol[4] {}, xi[16] {}, cLo[3] {}, cHi[3] {}, pl[WA_P] {}, pr[WA_P] {}, ch[8] {}, cv[8] {}, lad[20] {}, pc[8] {}, en[24] {}, ev[24] {}, et[24] {}, ed[24] {};
    WAInput inp; WAChannel chn; Fx fx;
    float bl[128] {}, br[128] {}, cl[128] {}, cr[128] {}, wl[128] {}, wr[128] {}, mb[mstride] {};
};

/** Tempo, first beat, length in beats and key of a file. Not for the audio thread. near = the tempo to prefer when nothing is sure. */
struct Analysis { double bpm = 120, off = 0, beats = 4, dur = 0; bool sure = false, minor = false; int key = -1; };
Analysis waAnalyse (const std::vector<float>& l, const std::vector<float>& r, double sr, double near_);
} // namespace wa
