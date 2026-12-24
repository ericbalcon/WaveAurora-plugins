#include "WAEngine.h"
#include "WAMath.h"
#include "WATables.h"

// The part of the engine that is written by hand: tables, constructors, settings, and the three reverbs. The rest is WAEngineGen.cpp.
namespace wa
{
// ---------------------------------------------------------------- tables
const std::vector<Fig>& figures()
{
    static const std::vector<Fig> all = []
    {
        std::vector<Fig> v ((size_t) WA_FIGN); const signed char* d = FIG_DATA;
        for (auto& f : v)
        {
            f.flow = *d++; f.steps = *d++; f.bars = *d++; f.st.resize ((size_t) (f.steps * f.bars));
            for (auto& s : f.st) { s.n = *d++; for (int i = 0; i < s.n; ++i) for (auto& x : s.e[i].v) x = *d++; }
        }
        return v;
    }();
    return all;
}

static const std::vector<Ins>& instruments()
{
    static const std::vector<Ins> all = []
    {
        std::vector<Ins> v ((size_t) INS_N); const double* d = INS_DATA;
        for (auto& I : v) { for (auto& x : I.v) x = *d++; I.np = (int) *d++; for (int i = 0; i < I.np; ++i) for (auto& x : I.p[i]) x = *d++; }
        return v;
    }();
    return all;
}

std::vector<Loop> makeLoops()
{
    std::vector<Loop> v ((size_t) WA_INPUTS); const double* d = LOOP_DATA;
    for (auto& l : v)
    {
        l.room = *d++; l.lev = *d++; l.at = (int) *d++; l.ag = *d++; l.tr.resize ((size_t) *d++);
        for (auto& t : l.tr)
        {
            t.I = &instruments()[(size_t) *d++]; t.lev = *d++; t.pan = *d++; t.oct = *d++; t.sp = *d++; t.ev.resize ((size_t) *d++);
            const double* s = d; int total = 0; for (size_t i = 0; i < t.ev.size(); ++i) { const int n = (int) *s++; total += n; s += 4 * n; }
            t.pool.reserve ((size_t) total);
            for (auto& e : t.ev) { e.n = (int) *d++; e.e = t.pool.data() + t.pool.size(); for (int i = 0; i < e.n; ++i) { Ev x; for (int j = 0; j < 4; ++j) x.v[j] = *d++; t.pool.push_back (x); } }
        }
    }
    return v;
}

// ---------------------------------------------------------------- the loops
WAInput::WAInput (double sampleRate, WAEngine* engine) : sr (sampleRate), e (engine), loops (makeLoops())
{
    static const int ks[] = { 1687, 1933, 2239, 2571 };
    for (int i = 0; i < 4; ++i) rb[i].assign ((size_t) (ks[i] * sr / 48000), 0);
}
void WAInput::select (int k)
{
    if (k == id) return;
    ak = -1; fill (qt, 0); for (auto& v : V) if (v.on) v.rel = 1;
    if (k < 0 || k >= (int) loops.size()) { id = -1; at = -1; ag = 1; tr = nullptr; ntr = 0; return; }
    id = k; Loop& l = loops[(size_t) k]; at = l.at; ag = l.ag; room = l.room; lev = l.lev; tr = l.tr.data(); ntr = (int) l.tr.size(); restart(); join = true;
}

// ---------------------------------------------------------------- the channel strip
WAChannel::WAChannel (double sampleRate) : sr (sampleRate), ed (0.4 * sampleRate), rv (sampleRate)
{
    size_t n = 65536; while (n < sr * 3.1) n *= 2; el.assign (n, 0); er.assign (n, 0);
}
void WAChannel::set (const ChanP& d)
{
    q = d;
    want = q.on > 0 && (q.dr > 0 || q.cp > 0 || q.hp > 20.5 || q.lp < 19900 || q.ch > 0 || q.lo != 0 || q.md != 0 || q.hi != 0 || q.em > 0 || q.rm > 0 || q.pn != 0 || q.wd != 1);
}
void WAChannel::glide()
{
    if (first) { p = q; return; }
    static constexpr double ChanP::* lin[] = { &ChanP::on, &ChanP::dr, &ChanP::cp, &ChanP::rs, &ChanP::ch, &ChanP::cr, &ChanP::lo, &ChanP::md, &ChanP::hi, &ChanP::et, &ChanP::ef, &ChanP::eo, &ChanP::es, &ChanP::em, &ChanP::rt, &ChanP::rd, &ChanP::rm, &ChanP::pn, &ChanP::wd };
    static constexpr double ChanP::* log[] = { &ChanP::hp, &ChanP::lp, &ChanP::mf };
    for (auto m : lin) p.*m += (q.*m - p.*m) * 0.02;
    for (auto m : log) p.*m *= std::pow (q.*m / p.*m, 0.02);
}
static SkyP hall (int machine, double seconds, double size, double a, double b, double tone, double predelay, double moddepth)
{
    SkyP p; p.machine = machine; p.decay = std::log (seconds / 0.2) / std::log (300.0); p.size = size; p.a = a; p.b = b; p.tone = tone; p.predelay = predelay; p.duck = 0; p.mix = 1; p.lowend = 0.4; p.width = 0.6;
    p.diffusion = 0.8; p.moddepth = moddepth; p.modrate = 0.4; p.gx = 0.5; p.gy = 0.7; p.out = 2.0 / 3; p.freeze = false; return p;
}
// once per block: the reverb works on what the channel has just played, and is heard one block later
void WAChannel::flush()
{
    const int n = rk; rk = 0; if (n == 0) return;
    if (! act || (q.rm < 0.0005 && p.rm < 0.0005)) { if (ru) { ru = false; rv.clear(); rst = -1; } return; }
    const int k = std::clamp (i32 (q.rt), 0, 8);
    if (k != rst || q.rd != rsd) { const double* M = WA_SK[k]; if (rst >= 0 && rst != k) rv.clear(); rst = k; rsd = q.rd; rv.set (hall (k, q.rd, M[0], M[1], M[2], M[3], 0.18, M[4])); }
    rv.process (ri, rj, ro, rq, n); ru = true;
}

// ---------------------------------------------------------------- the user's file
WAFile::WAFile (double sampleRate) : sr (sampleRate), H (i32 (sampleRate * 0.03))
{
    win.resize ((size_t) H); for (int i = 0; i < H; ++i) win[(size_t) i] = (float) (0.5 - 0.5 * std::cos (3.14159265 * i / H));
}
void WAFile::load (const FileAudio* p)
{
    first = true; if (p == nullptr || p->m.size() < 16) { l = r = m = nullptr; n = 0; oL = oR = 0; return; }
    l = p->l.data(); r = p->r.data(); m = p->m.data(); n = (int) p->m.size();
}
void WAFile::set (const InputP& d) { use = d.fu ? 1 : 0; tr = d.tr; sp = d.sp; if (d.fb > 0) bpm = d.fb; off = d.fo; if (d.fn > 0) beats = d.fn; }

// ---------------------------------------------------------------- the engine
static const double WA_PAN[] = { 0, -0.8, 0.8, 0.42, -0.45 };

WAEngine::WAEngine (double sampleRate)
    : sr (sampleRate), file (sampleRate), relF (std::exp (-1 / (0.03 * sampleRate))), slowC (1 - std::exp (-1 / (0.25 * sampleRate))),
      size (sampleRate > 100000 ? 16384 : sampleRate > 50000 ? 8192 : 4096), mask (size - 1), inp (sampleRate, this), chn (sampleRate), fx (sampleRate)
{
    figures(); flt.lc = std::log (20000.0);
    for (int i = 0; i < WA_L; ++i)
    {
        Layer& a = L[i]; a.i = i; a.cnt = i * 4; const auto n = (size_t) size;
        for (int v = 0; v < WA_V; ++v) { a.cl[v].assign (n, 0); a.cr[v].assign (n, 0); a.dt[v] = a.d[v] = 400; }
        size_t m = 65536; while (m < sr * 2.6) m *= 2; a.yl.assign (m, 0); a.yr.assign (m, 0);
        for (auto& h : a.hs) h.assign (n >> 1, 0);
        for (auto& x : a.pat) x = (float) rand();
        fill (a.A, 1); fill (a.G, 0.5); fill (a.T, 0.5); fill (a.P, 0.5); fill (a.A2, 1); fill (a.G2, 0.5); fill (a.T2, 0.5); fill (a.P2, 0.5);
        for (int v = 0; v < WA_V * WA_P; ++v) { a.op[v] = (float) uni(); a.vp[v] = (float) uni(); }
        a.rv = std::make_unique<Sky> (sr / 2);
    }
    for (int i = 0; i < WA_P; ++i) { pl[i] = (float) std::cos ((WA_PAN[i] + 1) * 0.78539816); pr[i] = (float) std::sin ((WA_PAN[i] + 1) * 0.78539816); }
    setX(); setG();
}

void WAEngine::setState (Settings& d)
{
    g = d.g; chn.set (d.ic.c); file.set (d.ic); inp.tp = d.ic.tr; inp.sp = d.ic.sp > 0 ? d.ic.sp : 1; inp.ar = d.ic.ar; inp.af = d.ic.af;
    inp.select (g.input); setX(); setG(); if (d.bpm > 0) bpm = d.bpm;
    setFx (d);
    for (int i = 0; i < WA_L; ++i)
    {
        Layer& a = L[i]; LayerP& s = d.L[i]; int now = a.tex;
        if (s.on && ! a.on) { now = s.tex; a.nt = -1; clearLayer (&a); } else if (s.tex != a.tex) { if (a.on) a.nt = s.tex; else now = s.tex; } else a.nt = -1;
        static_cast<LayerP&> (a) = s; a.tex = now; if (s.hasFig && d.newFigs) std::swap (a.figU, d.fig[i]);
        a.smc = s.sm > 0 ? std::exp (-1 / (s.sm * 0.001 * sr)) : 0;
    }
    d.newFigs = false;
}

void WAEngine::transport (bool isPlaying, bool again)
{
    playing = isPlaying; if (! again) return;
    inp.restart(); file.first = true; pos = 0; for (auto& a : L) { a.cyc = -1; a.step = -1; a.hn = 0; a.fph = 0; a.trigClock = -1e12; a.fired = false; }
}
void WAEngine::setBpm (double b) { bpm = b; fx.tape.e.bpm = b; }
void WAEngine::panic() { for (auto& v : V) v.gate = 0; held = 0; }

// d.T, d.K: knobs of WaveTape and WaveSky. fresh = another preset: both start again, empty
void WAEngine::setFx (const Settings& d)
{
    auto& t = fx.tape; auto& k = fx.sky; fx.to = d.to; fx.order = d.order;
    t.on = d.T.on; t.next = d.T; k.on = d.K.on;
    if (d.fresh) { t.re = true; k.re = true; } else if (k.set && k.next.machine != d.K.machine) k.re = true;
    k.next = d.K; k.set = true;
    if (! t.re) t.e.set (d.T, bpm);
    if (! k.re) k.e.set (d.K);
}
// one machine, in place on l / r. It fades out before it is emptied or switched off, so nothing clicks
template <class M, class Set> static void fxRun (M& o, float* l, float* r, float* a, float* b, int n, double sr, Set&& start)
{
    if (o.f == 0)
    {
        if (o.re || ! o.on) { o.used = false; o.re = false; }
        if (! o.on) return;
        if (! o.used) { o.e.clear(); start(); }
    }
    const double tg = o.on && ! o.re ? 1 : 0, st = 1 / (0.012 * sr); double f = o.f; o.used = true;
    o.e.process (l, r, a, b, n);
    for (int i = 0; i < n; ++i)
    {
        if (f < tg) { f += st; if (f > 1) f = 1; } else if (f > tg) { f -= st; if (f < 0) f = 0; }
        l[i] = (float) (l[i] + ((double) a[i] - l[i]) * f); r[i] = (float) (r[i] + ((double) b[i] - r[i]) * f);
    }
    o.f = f;
}
void WAEngine::fxTape (float* l, float* r, int n) { fxRun (fx.tape, l, r, wl, wr, n, sr, [this] { fx.tape.e.set (fx.tape.next, bpm); }); }
void WAEngine::fxSky (float* l, float* r, int n) { fxRun (fx.sky, l, r, wl, wr, n, sr, [this] { fx.sky.e.set (fx.sky.next); }); }

// the reverb of a layer runs at half the sample rate, 64 slow samples at a time
void WAEngine::rvRun (Layer* a)
{
    if (a->rym <= 0 && a->rmx < 0.0004) { a->ru = false; a->rmx = 0; a->rst = -1; a->rv->clear(); return; }
    const int k = std::clamp (a->ryt, 0, 8);
    if (k != a->rst || a->ryd != a->rsd || a->rys != a->rss || a->ryo != a->rso)
    {
        const double* M = WA_SK[k]; if (a->rst >= 0 && a->rst != k) a->rv->clear(); a->rst = k; a->rsd = a->ryd; a->rss = a->rys; a->rso = a->ryo;
        a->rv->set (hall (k, a->ryd, a->rys, M[1], M[2], a->ryo, 0.15, M[4]));
    }
    a->rv->process (a->ri, a->rj, a->ro, a->rq, 64);
}

const Fig* WAEngine::figOf (Layer* a, int p)
{
    if (a != nullptr && a->hasFig && ! a->figU.st.empty()) return &a->figU;
    const auto& all = figures(); return &all[p >= 0 && p < (int) all.size() ? (size_t) p : 0];
}
void WAEngine::send() { if (post) post (mb, mstride); fill (mb, 0); }
} // namespace wa
