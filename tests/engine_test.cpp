// Offline runner for tests/parity.js: reads scenarios (plain numbers, see parity.js), renders them through the native
// engine and writes the stereo output as raw float32 (L R interleaved), one file per scenario.
// Usage: engine_test <input.f32> <scenario.txt> <output.f32> [<scenario.txt> <output.f32> ...]
//        engine_test --analyse <file.f32> <rate> <tempo>      prints what waAnalyse finds
#include "WAEngine.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <new>
#include <string>

// the audio thread must not allocate: every call of new while the engine runs is counted
static bool g_watch = false; static long g_news = 0;
void* operator new (std::size_t n) { if (g_watch) ++g_news; if (void* p = std::malloc (n ? n : 1)) return p; throw std::bad_alloc(); }
void operator delete (void* p) noexcept { if (g_watch && p) ++g_news; std::free (p); }
void operator delete (void* p, std::size_t) noexcept { if (g_watch && p) ++g_news; std::free (p); }

namespace
{
struct Event { int at, kind; double a, b; };

void readFig (std::istream& f, wa::Fig& u)
{
    f >> u.flow >> u.steps >> u.bars; u.st.resize ((size_t) (u.steps * u.bars));
    for (auto& s : u.st) { f >> s.n; for (int i = 0; i < s.n; ++i) for (auto& x : s.e[i].v) f >> x; }
}
// the order is that of KEYS in parity.js
void read (std::istream& f, wa::Settings& s)
{
    auto& g = s.g; auto& T = s.T; auto& K = s.K; auto& c = s.ic.c;
    f >> s.bpm >> s.fresh >> s.to >> s.order;
    f >> g.inG >> g.dry >> g.noise >> g.outG >> g.thr >> g.react >> g.xlo >> g.xhi >> g.heat >> g.breathe >> g.bcyc >> g.morph >> g.key >> g.scale >> g.chord >> g.lead >> g.input >> g.root >> g.cutoff >> g.reso >> g.fall;
    f >> c.on >> c.dr >> c.cp >> c.hp >> c.lp >> c.rs >> c.ch >> c.cr >> c.lo >> c.md >> c.mf >> c.hi >> c.et >> c.ef >> c.eo >> c.es >> c.em >> c.rt >> c.rd >> c.rm >> c.pn >> c.wd;
    f >> s.ic.tr >> s.ic.sp >> s.ic.ar >> s.ic.af >> s.ic.fu >> s.ic.fb >> s.ic.fo >> s.ic.fn;
    for (int i = 0; i < wa::WA_L; ++i)
    {
        auto& l = s.L[i];
        f >> l.on >> l.pq >> l.keys >> l.tex >> l.band >> l.mode >> l.src >> l.chk >> l.lfs >> l.arp >> l.av >> l.ar >> l.ryt;
        for (auto m : { &wa::LayerP::lev, &wa::LayerP::pan, &wa::LayerP::p1, &wa::LayerP::p2, &wa::LayerP::cut, &wa::LayerP::tamt, &wa::LayerP::width, &wa::LayerP::tuned, &wa::LayerP::ring, &wa::LayerP::pitch, &wa::LayerP::pamt, &wa::LayerP::rel, &wa::LayerP::atk, &wa::LayerP::dec, &wa::LayerP::sus, &wa::LayerP::res,
                        &wa::LayerP::lfr, &wa::LayerP::lfp, &wa::LayerP::lff, &wa::LayerP::lfa, &wa::LayerP::follow, &wa::LayerP::depth, &wa::LayerP::chaos, &wa::LayerP::rate, &wa::LayerP::hz, &wa::LayerP::g1, &wa::LayerP::g2, &wa::LayerP::cha,
                        &wa::LayerP::ryd, &wa::LayerP::rys, &wa::LayerP::ryo, &wa::LayerP::rym, &wa::LayerP::vry, &wa::LayerP::aac0, &wa::LayerP::asw, &wa::LayerP::aoc, &wa::LayerP::dyt, &wa::LayerP::dyf, &wa::LayerP::dyo, &wa::LayerP::dys, &wa::LayerP::dym, &wa::LayerP::sm }) f >> l.*m;
        for (auto* t : { l.A, l.G, l.T, l.P, l.A2, l.G2, l.T2, l.P2 }) for (int k = 0; k < wa::WA_N; ++k) f >> t[k];
        f >> l.hasFig; if (l.hasFig) readFig (f, s.fig[i]);
    }
    f >> T.on >> T.sync >> T.link >> T.mode >> T.divA >> T.divB >> T.type >> T.inGain >> T.rateA >> T.rateB >> T.off >> T.fb >> T.echo >> T.reverb >> T.mix >> T.width
      >> T.bass >> T.treble >> T.mid >> T.hpf >> T.lpf >> T.flutter >> T.noise;
    f >> K.on >> K.freeze >> K.machine >> K.decay >> K.size >> K.a >> K.b >> K.tone >> K.predelay >> K.duck >> K.mix >> K.lowend >> K.width >> K.diffusion >> K.moddepth >> K.modrate >> K.gx >> K.gy >> K.out;
}
std::vector<float> readRaw (const char* path)
{
    std::ifstream f (path, std::ios::binary | std::ios::ate); std::vector<float> v; if (! f) return v;
    v.resize ((size_t) f.tellg() / sizeof (float)); f.seekg (0); f.read (reinterpret_cast<char*> (v.data()), (std::streamsize) (v.size() * sizeof (float))); return v;
}
} // namespace

int main (int argc, char** argv)
{
    if (argc == 5 && std::string (argv[1]) == "--analyse")
    {
        const auto x = readRaw (argv[2]); std::vector<float> l, r; for (size_t i = 0; i + 1 < x.size(); i += 2) { l.push_back (x[i]); r.push_back (x[i + 1]); }
        const auto a = wa::waAnalyse (l, r, std::atof (argv[3]), std::atof (argv[4]));
        std::printf ("{\"bpm\":%.9g,\"off\":%.9g,\"beats\":%.9g,\"sure\":%s,\"key\":%d,\"minor\":%s,\"dur\":%.9g}\n", a.bpm, a.off, a.beats, a.sure ? "true" : "false", a.key, a.minor ? "true" : "false", a.dur); return 0;
    }
    if (argc < 4) { std::fprintf (stderr, "usage: engine_test in.f32 scenario.txt out.f32 ...\n"); return 2; }
    for (int arg = 2; arg + 1 < argc; arg += 2)
    {
        std::ifstream f (argv[arg]);
        double sr, bpm; int n, chunk, play, file, nStates, nEvents;
        f >> sr >> bpm >> n >> chunk >> play >> file >> nStates >> nEvents;
        std::vector<std::pair<int, wa::Settings>> states ((size_t) nStates);
        for (auto& s : states) { f >> s.first; read (f, s.second); }
        std::vector<Event> ev ((size_t) nEvents); for (auto& e : ev) f >> e.at >> e.kind >> e.a >> e.b;
        if (! f) { std::fprintf (stderr, "bad scenario %s\n", argv[arg]); return 2; }
        auto in = readRaw (argv[1]); if (in.size() < (size_t) n * 2) { std::fprintf (stderr, "bad input\n"); return 2; }
        std::vector<float> iL ((size_t) n), iR ((size_t) n), oL ((size_t) n), oR ((size_t) n);
        for (size_t i = 0; i < (size_t) n; ++i) { iL[i] = in[i * 2]; iR[i] = in[i * 2 + 1]; }
        wa::FileAudio own; own.l.assign (iL.begin(), iL.begin() + n / 2); own.r.assign (iR.begin(), iR.begin() + n / 2); own.m.resize (own.l.size()); for (size_t i = 0; i < own.m.size(); ++i) own.m[i] = (float) ((double) own.l[i] + own.r[i]);
        if (file) { std::fill (iL.begin(), iL.end(), 0.0f); std::fill (iR.begin(), iR.end(), 0.0f); } // the user's file instead of the live input
        auto e = std::make_unique<wa::WAEngine> (sr);
        e->setBpm (bpm); e->transport (play != 0, true); if (file) e->file.load (&own);
        size_t si = 0, ei = 0; const auto t0 = std::chrono::steady_clock::now(); g_news = 0; g_watch = true;
        for (int pos = 0; pos < n; pos += chunk)
        {
            while (si < states.size() && states[si].first <= pos) e->setState (states[si++].second);
            for (; ei < ev.size() && ev[ei].at <= pos; ++ei)
            {
                const auto& x = ev[ei];
                if (x.kind == 0) e->trigger (2); else if (x.kind == 1) e->noteOn (x.a, x.b); else if (x.kind == 2) e->noteOff (x.a);
                else if (x.kind == 3) e->setBpm (x.b); else if (x.kind == 4) e->transport (x.a != 0, x.b != 0); else e->panic();
            }
            e->process (iL.data() + pos, iR.data() + pos, oL.data() + pos, oR.data() + pos, std::min (chunk, n - pos));
        }
        g_watch = false; const double s = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        std::printf ("{\"allocations\":%ld,\"cpu\":%.4f}\n", g_news, s / (n / sr));
        in.resize ((size_t) n * 2); for (size_t i = 0; i < (size_t) n; ++i) { in[i * 2] = oL[i]; in[i * 2 + 1] = oR[i]; }
        std::FILE* fo = std::fopen (argv[arg + 1], "wb"); std::fwrite (in.data(), sizeof (float), in.size(), fo); std::fclose (fo);
    }
    return 0;
}
