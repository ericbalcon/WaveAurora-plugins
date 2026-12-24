#include "WAState.h"
#include "WATables.h"
#include <algorithm>
#include <cmath>

namespace wa
{
double num (const juce::var& v, double def)
{
    if (v.isBool()) return (bool) v ? 1.0 : 0.0;
    if (v.isInt() || v.isInt64() || v.isDouble()) { const double d = (double) v; return std::isfinite (d) ? d : def; }
    return def;
}
namespace
{
double lin (double dB) { return std::pow (10.0, dB / 20); }
double shapeU (double u, double t)
{
    if (t == 0) return u;
    const double e = std::pow (2.0, std::abs (t) * 3.3);
    return t > 0 ? std::pow (u, e) : 1 - std::pow (1 - u, e);
}
juce::var holderOf (const juce::var& S, const juce::String& path)
{
    const auto h = path.upToFirstOccurrenceOf (".", false, false);
    if (h == "g") return S.getProperty ("g", {});
    if (h == "fx") return S.getProperty ("fx", {});
    if (h == "T" || h == "K") return S.getProperty ("fx", {}).getProperty (juce::Identifier (h), {});
    const int i = h.substring (1).getIntValue();
    const auto* a = S.getProperty ("L", {}).getArray();
    return a != nullptr && i < a->size() ? a->getReference (i) : juce::var();
}
juce::Identifier keyOf (const juce::String& path) { return juce::Identifier (path.fromFirstOccurrenceOf (".", false, false)); }
} // namespace

const std::vector<ParamSpec>& paramSpecs()
{
    static const std::vector<ParamSpec> specs = []
    {
        std::vector<ParamSpec> v; juce::String idPre, namePre, pathPre;
        using Fn = std::function<void (Live&, double)>;
        auto add = [&] (const char* key, const char* name, double mn, double mx, Kind k, Unit u, bool lg, Fn f, juce::StringArray ch = {})
        {
            ParamSpec p; p.id = idPre + key; p.name = namePre + name; p.path = pathPre + key; p.min = mn; p.max = mx; p.kind = k; p.unit = u; p.log = lg; p.apply = std::move (f); p.choices = std::move (ch);
            v.push_back (std::move (p));
        };
        // a menu whose entries stand for numbers (note lengths, speeds)
        auto addList = [&] (const char* key, const char* name, Fn f, juce::StringArray ch, std::vector<double> values)
        {
            jassert ((size_t) ch.size() == values.size());
            ParamSpec p; p.id = idPre + key; p.name = namePre + name; p.path = pathPre + key; p.kind = Kind::list; p.unit = Unit::plain; p.apply = std::move (f); p.choices = std::move (ch);
            p.min = *std::min_element (values.begin(), values.end()); p.max = *std::max_element (values.begin(), values.end()); p.values = std::move (values);
            v.push_back (std::move (p));
        };
        // tests/ui_mock.js reads the lines below and compares every range with the page's knobs: keep one parameter per line
        const auto R = Kind::real; const auto I = Kind::integer; const auto C = Kind::choice; const auto B = Kind::toggle;
        const juce::StringArray onOff { "Off", "On" }, spaces { "Room", "Hall", "Plate", "Halo", "Nebula", "Blossom", "Tide", "Echoes", "Geometry" }, flows { "1 in 2", "1 / beat", "1.5 / beat", "2 / beat", "3 / beat", "4 / beat", "6 / beat", "8 / beat" };
        juce::StringArray figs, inFigs { "As written" }; for (int i = 0; i < WA_FIGN; ++i) { figs.add (FIG_NAMES[i]); inFigs.add (FIG_NAMES[i]); }
        pathPre = "g.";
        const auto G = [] (double Globals::* m) -> Fn { return [m] (Live& l, double x) { l.s.g.*m = x; }; };
        const auto GI = [] (int Globals::* m) -> Fn { return [m] (Live& l, double x) { l.s.g.*m = (int) x; }; };
        add ("cutoff", "Cutoff", 30, 20000, R, Unit::hz, true, G (&Globals::cutoff));
        add ("reso", "Resonance", 0, 1, R, Unit::percent, false, G (&Globals::reso));
        add ("fall", "Filter target", 0, 1, C, Unit::plain, false, G (&Globals::fall), { "Layers", "All" });
        add ("morph", "Morph", 0, 1, R, Unit::percent, false, G (&Globals::morph));
        add ("breathe", "Breathe", 0, 1, R, Unit::percent, false, G (&Globals::breathe));
        addList ("bcyc", "Breath length", G (&Globals::bcyc), { "1 bar", "2 bars", "4 bars", "8 bars" }, { 4, 8, 16, 32 });
        add ("heat", "Warmth", 0, 1, R, Unit::percent, false, G (&Globals::heat));
        add ("noise", "Layers", -40, 20, R, Unit::dB, false, [] (Live& l, double x) { l.s.g.noise = lin (x); });
        add ("outG", "Output", -24, 12, R, Unit::dB, false, [] (Live& l, double x) { l.s.g.outG = lin (x); });
        add ("inG", "Input gain", -24, 24, R, Unit::dB, false, [] (Live& l, double x) { l.s.g.inG = lin (x); });
        add ("dry", "Dry", 0, 1, R, Unit::percent, false, G (&Globals::dry));
        add ("thr", "Threshold", -48, 0, R, Unit::dB, false, [] (Live& l, double x) { l.s.g.thr = lin (x); });
        add ("react", "Recovery", 0.02, 1, R, Unit::sec, true, G (&Globals::react));
        add ("xlo", "Low / Mid split", 40, 1000, R, Unit::hz, true, G (&Globals::xlo));
        add ("xhi", "Mid / High split", 600, 12000, R, Unit::hz, true, G (&Globals::xhi));
        add ("key", "Key", 0, 11, C, Unit::plain, false, G (&Globals::key), { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" });
        add ("scale", "Scale", 0, 6, C, Unit::plain, false, GI (&Globals::scale), { "Aeolian", "Dorian", "Phrygian", "Ionian", "Lydian", "Mixolydian", "Harmonic minor" });
        add ("chord", "Chord", 0, 7, C, Unit::plain, false, GI (&Globals::chord), { "Single note", "Open fifths", "Triad", "Sus 2", "Sus 4", "Seventh", "Wide ninth", "Full ninth" });
        add ("lead", "Leading layer", 0, 4, C, Unit::plain, false, GI (&Globals::lead), { "None", "Layer 1", "Layer 2", "Layer 3", "Layer 4" });
        namePre = "Input ";
        const auto H = [] (double ChanP::* m) -> Fn { return [m] (Live& l, double x) { l.s.ic.c.*m = x; }; };
        add ("iOn", "Channel", 0, 1, C, Unit::plain, false, H (&ChanP::on), onOff);
        add ("iTr", "Pitch", -24, 24, I, Unit::semi, false, [] (Live& l, double x) { l.pitch = x; });
        addList ("iSp", "Speed", [] (Live& l, double x) { l.s.ic.sp = x; }, { "Original (file only)", "Half", "Normal", "Double" }, { 0, 0.5, 1, 2 });
        add ("iAr", "Arpeggio", 0, 104, C, Unit::plain, false, [] (Live& l, double x) { l.s.ic.ar = (int) x; }, inFigs);
        add ("iAf", "Arpeggio flow", 0, 7, C, Unit::plain, false, [] (Live& l, double x) { l.s.ic.af = (int) x; }, flows);
        add ("iDr", "Drive", 0, 1, R, Unit::percent, false, H (&ChanP::dr));
        add ("iCp", "Compressor", 0, 1, R, Unit::percent, false, H (&ChanP::cp));
        add ("iHp", "Low cut", 20, 2000, R, Unit::hz, true, H (&ChanP::hp));
        add ("iLp", "High cut", 300, 20000, R, Unit::hz, true, H (&ChanP::lp));
        add ("iRs", "Cut resonance", 0, 1, R, Unit::percent, false, H (&ChanP::rs));
        add ("iCh", "Chorus depth", 0, 1, R, Unit::percent, false, H (&ChanP::ch));
        add ("iCr", "Chorus rate", 0.05, 6, R, Unit::hz, true, H (&ChanP::cr));
        add ("iLo", "EQ low", -18, 18, R, Unit::dB, false, H (&ChanP::lo));
        add ("iMd", "EQ mid", -18, 18, R, Unit::dB, false, H (&ChanP::md));
        add ("iMf", "EQ mid freq", 150, 7000, R, Unit::hz, true, H (&ChanP::mf));
        add ("iHi", "EQ high", -18, 18, R, Unit::dB, false, H (&ChanP::hi));
        addList ("iEt", "Echo time", H (&ChanP::et), { "1/2", "1/4 .", "1/4", "1/8 .", "1/4 T", "1/8", "1/8 T", "1/16" }, { 2, 1.5, 1, 0.75, 2.0 / 3, 0.5, 1.0 / 3, 0.25 });
        add ("iEf", "Echo repeats", 0, 0.95, R, Unit::percent, false, H (&ChanP::ef));
        add ("iEo", "Echo tone", 0, 1, R, Unit::percent, false, H (&ChanP::eo));
        add ("iEs", "Echo ping-pong", 0, 1, R, Unit::percent, false, H (&ChanP::es));
        add ("iEm", "Echo mix", 0, 1, R, Unit::percent, false, H (&ChanP::em));
        add ("iRt", "Reverb type", 0, 8, C, Unit::plain, false, H (&ChanP::rt), spaces);
        add ("iRd", "Reverb decay", 0.3, 30, R, Unit::sec, true, H (&ChanP::rd));
        add ("iRm", "Reverb mix", 0, 1, R, Unit::percent, false, H (&ChanP::rm));
        add ("iPn", "Pan", -1, 1, R, Unit::bipolar, false, H (&ChanP::pn));
        add ("iWd", "Width", 0, 2, R, Unit::percent, false, H (&ChanP::wd));
        for (int i = 0; i < NL; ++i)
        {
            const auto n = juce::String (i + 1); idPre = "l" + n + "_"; namePre = "Layer " + n + " "; pathPre = "L" + juce::String (i) + ".";
            const auto D = [i] (double LayerP::* m) -> Fn { return [i, m] (Live& l, double x) { l.s.L[i].*m = x; }; };
            const auto N = [i] (int LayerP::* m) -> Fn { return [i, m] (Live& l, double x) { l.s.L[i].*m = (int) x; }; };
            add ("on", "On", 0, 1, B, Unit::plain, false, [i] (Live& l, double x) { l.on[i] = x > 0.5; });
            add ("solo", "Solo", 0, 1, B, Unit::plain, false, [i] (Live& l, double x) { l.solo[i] = x > 0.5; });
            add ("tex", "Voice", 0, 22, C, Unit::plain, false, N (&LayerP::tex), { "Angels", "Monks", "Throat", "Kulning", "Breath", "Whisper", "Violins", "Cellos", "Harp", "Drum", "Wind", "Rain", "Ice", "Fire", "Input", "Fiddle", "Flute", "Horns", "Pipes", "Bells", "Dulcimer", "Glass", "Sea" });
            add ("lev", "Level", -40, 12, R, Unit::dB, false, [i] (Live& l, double x) { l.s.L[i].lev = x <= -40 ? 0 : lin (x); });
            add ("pan", "Pan", -1, 1, R, Unit::bipolar, false, D (&LayerP::pan));
            add ("p1", "Gesture 1", 0, 1, R, Unit::percent, false, D (&LayerP::p1));
            add ("p2", "Gesture 2", 0, 1, R, Unit::percent, false, D (&LayerP::p2));
            add ("pitch", "Transpose", -24, 24, I, Unit::semi, false, D (&LayerP::pitch));
            add ("tuned", "Strings", 0, 1, R, Unit::percent, false, D (&LayerP::tuned));
            add ("ring", "Ring", 0, 1, R, Unit::ringSec, false, D (&LayerP::ring));
            add ("cut", "Cutoff", 0, 1, R, Unit::toneHz, false, D (&LayerP::cut));
            add ("res", "Resonance", 0, 1, R, Unit::percent, false, D (&LayerP::res));
            add ("atk", "Attack", 0.005, 6, R, Unit::sec, true, D (&LayerP::atk));
            add ("dec", "Decay", 0.02, 8, R, Unit::sec, true, D (&LayerP::dec));
            add ("sus", "Sustain", 0, 1, R, Unit::percent, false, D (&LayerP::sus));
            add ("rel", "Release", 0.02, 4, R, Unit::sec, true, D (&LayerP::rel));
            add ("keys", "Play by keys", 0, 1, B, Unit::plain, false, [i] (Live& l, double x) { l.s.L[i].keys = x > 0.5; });
            add ("lfs", "LFO shape", 0, 4, C, Unit::plain, false, N (&LayerP::lfs), { "Sine", "Triangle", "Saw", "Square", "Random" });
            add ("lfr", "LFO rate", 0.05, 20, R, Unit::hz, true, D (&LayerP::lfr));
            add ("lfp", "LFO to pitch", 0, 1, R, Unit::percent, false, D (&LayerP::lfp));
            add ("lff", "LFO to cutoff", -1, 1, R, Unit::bipolar, false, D (&LayerP::lff));
            add ("lfa", "LFO to level", 0, 1, R, Unit::percent, false, D (&LayerP::lfa));
            add ("chaos", "Chaos", 0, 1, R, Unit::percent, false, D (&LayerP::chaos));
            add ("follow", "Fill - Follow", -1, 1, R, Unit::bipolar, false, D (&LayerP::follow));
            add ("chk", "Choke by", 0, 4, C, Unit::plain, false, N (&LayerP::chk), { "Off", "Layer 1", "Layer 2", "Layer 3", "Layer 4" });
            add ("band", "Band", 0, 3, C, Unit::plain, false, N (&LayerP::band), { "Full", "Low", "Mid", "High" });
            add ("width", "Width", 0, 2, R, Unit::percent, false, D (&LayerP::width));
            add ("mode", "Curve mode", 0, 3, C, Unit::plain, false, N (&LayerP::mode), { "Sync", "Free", "Trig", "Once" });
            addList ("rate", "Curve cycle", D (&LayerP::rate), { "16 bars", "8 bars", "4 bars", "2 bars", "1 bar", "1/2 .", "1/2", "1/2 T", "1/4 .", "1/4", "1/4 T", "1/8 .", "1/8", "1/8 T", "1/16", "1/16 T", "1/32" }, { 64, 32, 16, 8, 4, 3, 2, 4.0 / 3, 1.5, 1, 2.0 / 3, 0.75, 0.5, 1.0 / 3, 0.25, 1.0 / 6, 0.125 });
            add ("hz", "Curve speed (free)", 0.05, 40, R, Unit::hz, true, D (&LayerP::hz));
            add ("src", "Curve trigger", 0, 6, C, Unit::plain, false, N (&LayerP::src), { "MIDI notes", "Audio hits", "MIDI + audio", "Layer 1", "Layer 2", "Layer 3", "Layer 4" });
            add ("depth", "Level curve depth", 0, 1, R, Unit::percent, false, D (&LayerP::depth));
            add ("sm", "Level curve smooth", 0, 200, R, Unit::ms, false, D (&LayerP::sm));
            add ("g1", "Curve to gesture 1", -1, 1, R, Unit::bipolar, false, D (&LayerP::g1));
            add ("g2", "Curve to gesture 2", -1, 1, R, Unit::bipolar, false, D (&LayerP::g2));
            add ("tamt", "Curve to cutoff", -1, 1, R, Unit::bipolar, false, D (&LayerP::tamt));
            add ("pamt", "Pitch curve range", 0, 24, I, Unit::semi, false, D (&LayerP::pamt));
            add ("pq", "Pitch curve in scale", 0, 1, B, Unit::plain, false, [i] (Live& l, double x) { l.s.L[i].pq = x > 0.5; });
            add ("av", "Arpeggio", 0, 1, C, Unit::plain, false, N (&LayerP::av), { "Hold", "Arpeggio" });
            add ("arp", "Arpeggio figure", 0, 103, C, Unit::plain, false, N (&LayerP::arp), figs);
            add ("ar", "Arpeggio flow", 0, 7, C, Unit::plain, false, N (&LayerP::ar), flows);
            add ("aoc", "Arpeggio octave", -2, 2, I, Unit::octaves, false, D (&LayerP::aoc));
            add ("asw", "Arpeggio swing", 0, 1, R, Unit::percent, false, D (&LayerP::asw));
            add ("aac0", "Arpeggio accent", 0, 1, R, Unit::percent, false, D (&LayerP::aac0));
            add ("vry", "Arpeggio vary", 0, 1, R, Unit::percent, false, D (&LayerP::vry));
            addList ("dyt", "Delay time", D (&LayerP::dyt), { "1/2", "1/4 .", "1/4", "1/8 .", "1/4 T", "1/8", "1/8 T", "1/16 .", "1/16" }, { 2, 1.5, 1, 0.75, 2.0 / 3, 0.5, 1.0 / 3, 0.375, 0.25 });
            add ("dyf", "Delay repeats", 0, 0.95, R, Unit::percent, false, D (&LayerP::dyf));
            add ("dyo", "Delay tone", 0, 1, R, Unit::percent, false, D (&LayerP::dyo));
            add ("dys", "Delay ping-pong", 0, 1, R, Unit::percent, false, D (&LayerP::dys));
            add ("dym", "Delay mix", 0, 1, R, Unit::percent, false, D (&LayerP::dym));
            add ("ryt", "Reverb type", 0, 8, C, Unit::plain, false, N (&LayerP::ryt), spaces);
            add ("ryd", "Reverb decay", 0.3, 30, R, Unit::sec, true, D (&LayerP::ryd));
            add ("rys", "Reverb size", 0, 1, R, Unit::percent, false, D (&LayerP::rys));
            add ("ryo", "Reverb tone", 0, 1, R, Unit::percent, false, D (&LayerP::ryo));
            add ("rym", "Reverb mix", 0, 1, R, Unit::percent, false, D (&LayerP::rym));
        }
        const auto T = [] (double TapeP::* m) -> Fn { return [m] (Live& l, double x) { l.s.T.*m = x; }; };
        const auto TI = [] (int TapeP::* m) -> Fn { return [m] (Live& l, double x) { l.s.T.*m = (int) x; }; };
        const auto TB = [] (bool TapeP::* m) -> Fn { return [m] (Live& l, double x) { l.s.T.*m = x > 0.5; }; };
        const juce::StringArray divs { "1/64", "1/32", "1/16 T", "1/16", "1/8 T", "1/16 .", "1/8", "1/4 T", "1/8 .", "1/4" };
        idPre = "tape_"; namePre = "Tape "; pathPre = "T.";
        add ("on", "On", 0, 1, B, Unit::plain, false, TB (&TapeP::on));
        add ("mode", "Heads", 1, 12, C, Unit::plain, false, TI (&TapeP::mode), { "Head 1", "Head 2", "Head 3", "Heads 2+3", "1 + spring", "2 + spring", "3 + spring", "1+2 + spring", "2+3 + spring", "1+3 + spring", "1+2+3 + spring", "Spring only" });
        add ("sync", "Sync", 0, 1, B, Unit::plain, false, TB (&TapeP::sync));
        add ("link", "Link", 0, 1, B, Unit::plain, false, TB (&TapeP::link));
        add ("type", "Stereo", 0, 2, C, Unit::plain, false, TI (&TapeP::type), { "Left / right", "Ping-pong", "Mid / side" });
        add ("divA", "Rate (synced)", 0, 9, C, Unit::plain, false, TI (&TapeP::divA), divs);
        add ("divB", "Rate R (synced)", 0, 9, C, Unit::plain, false, TI (&TapeP::divB), divs);
        add ("rateA", "Rate (free)", 30, 500, R, Unit::ms, true, T (&TapeP::rateA));
        add ("rateB", "Rate R (free)", 30, 500, R, Unit::ms, true, T (&TapeP::rateB));
        add ("fb", "Intensity", 0, 100, R, Unit::plain, false, T (&TapeP::fb));
        add ("echo", "Echo", 0, 100, R, Unit::plain, false, T (&TapeP::echo));
        add ("reverb", "Spring", 0, 100, R, Unit::plain, false, T (&TapeP::reverb));
        add ("flutter", "Flutter", 0, 100, R, Unit::plain, false, T (&TapeP::flutter));
        add ("noise", "Hiss", 0, 100, R, Unit::plain, false, T (&TapeP::noise));
        add ("treble", "Treble", -12, 12, R, Unit::dB, false, T (&TapeP::treble));
        add ("mix", "Mix", 0, 100, R, Unit::plain, false, T (&TapeP::mix));
        add ("off", "Offset", -20, 20, R, Unit::plain, false, T (&TapeP::off));
        add ("width", "Width", 0, 200, R, Unit::plain, false, T (&TapeP::width));
        add ("inGain", "Drive", -24, 24, R, Unit::dB, false, T (&TapeP::inGain));
        add ("bass", "Bass", -12, 12, R, Unit::dB, false, T (&TapeP::bass));
        add ("mid", "Mid", -12, 12, R, Unit::dB, false, T (&TapeP::mid));
        add ("hpf", "Low cut", 20, 1200, R, Unit::hz, true, T (&TapeP::hpf));
        add ("lpf", "High cut", 800, 20000, R, Unit::hz, true, T (&TapeP::lpf));
        const auto K = [] (double SkyP::* m) -> Fn { return [m] (Live& l, double x) { l.s.K.*m = x; }; };
        idPre = "sky_"; namePre = "Sky "; pathPre = "K.";
        add ("on", "On", 0, 1, B, Unit::plain, false, [] (Live& l, double x) { l.s.K.on = x > 0.5; });
        add ("machine", "Machine", 0, 8, C, Unit::plain, false, [] (Live& l, double x) { l.s.K.machine = (int) x; }, spaces);
        add ("freeze", "Freeze", 0, 1, B, Unit::plain, false, [] (Live& l, double x) { l.s.K.freeze = x > 0.5; });
        add ("decay", "Decay", 0, 1, R, Unit::skyDecay, false, K (&SkyP::decay));
        add ("size", "Size", 0, 1, R, Unit::percent, false, K (&SkyP::size));
        add ("a", "Control A", 0, 1, R, Unit::percent, false, K (&SkyP::a));
        add ("b", "Control B", 0, 1, R, Unit::percent, false, K (&SkyP::b));
        add ("tone", "Tone", 0, 1, R, Unit::percent, false, K (&SkyP::tone));
        add ("predelay", "Pre-delay", 0, 1, R, Unit::percent, false, K (&SkyP::predelay));
        add ("duck", "Duck", 0, 1, R, Unit::percent, false, K (&SkyP::duck));
        add ("mix", "Mix", 0, 1, R, Unit::percent, false, K (&SkyP::mix));
        add ("lowend", "Low end", 0, 1, R, Unit::percent, false, K (&SkyP::lowend));
        add ("width", "Width", 0, 1, R, Unit::percent, false, K (&SkyP::width));
        add ("diffusion", "Diffusion", 0, 1, R, Unit::percent, false, K (&SkyP::diffusion));
        add ("out", "Level", 0, 1, R, Unit::skyDB, false, K (&SkyP::out));
        add ("moddepth", "Mod depth", 0, 1, R, Unit::percent, false, K (&SkyP::moddepth));
        add ("modrate", "Mod rate", 0, 1, R, Unit::percent, false, K (&SkyP::modrate));
        add ("gx", "Listener X", 0, 1, R, Unit::percent, false, K (&SkyP::gx));
        add ("gy", "Listener Y", 0, 1, R, Unit::percent, false, K (&SkyP::gy));
        idPre = "fx_"; namePre = "FX "; pathPre = "fx.";
        add ("to", "Target", 0, 1, C, Unit::plain, false, [] (Live& l, double x) { l.s.to = (int) x; }, { "Layers", "Everything" });
        add ("order", "Order", 0, 1, C, Unit::plain, false, [] (Live& l, double x) { l.s.order = (int) x; }, { "Tape > Sky", "Sky > Tape" });
        return v;
    }();
    return specs;
}

float ParamSpec::toHost (double v) const
{
    if (kind == Kind::choice) return (float) juce::roundToInt (v - min);
    if (kind != Kind::list) return (float) v;
    size_t best = 0; for (size_t i = 1; i < values.size(); ++i) if (std::abs (values[i] - v) < std::abs (values[best] - v)) best = i;
    return (float) best;
}

juce::String ParamSpec::text (double v) const
{
    const auto hzText = [] (double f) { return f >= 1000 ? juce::String (f / 1000, 1) + " kHz" : f < 40 ? juce::String (f, 2) + " Hz" : juce::String (juce::roundToInt (f)) + " Hz"; };
    const auto secText = [] (double s) { return s < 1 ? juce::String (juce::roundToInt (s * 1000)) + " ms" : juce::String (s, 1) + " s"; };
    const juce::String plus (v > 0 ? "+" : "");
    switch (unit)
    {
        case Unit::percent:  return juce::String (juce::roundToInt (v * 100)) + " %";
        case Unit::bipolar:  return plus + juce::String (juce::roundToInt (v * 100)) + " %";
        case Unit::dB:       return plus + juce::String (v, 1) + " dB";
        case Unit::hz:       return hzText (v);
        case Unit::ms:       return juce::String (juce::roundToInt (v)) + " ms";
        case Unit::sec:      return secText (v);
        case Unit::semi:     return plus + juce::String (juce::roundToInt (v)) + " st";
        case Unit::octaves:  return plus + juce::String (juce::roundToInt (v)) + " oct";
        case Unit::toneHz:   return hzText (60 * std::pow (300.0, v));
        case Unit::ringSec:  return secText (0.04 * std::pow (120.0, v));
        case Unit::skyDecay: return secText (0.2 * std::pow (300.0, v));
        case Unit::skyDB:    return juce::String (-24 + 36 * v, 1) + " dB";
        case Unit::plain: break;
    }
    return juce::String (v, 1);
}

void compileCurve (const juce::var& pts, float* T)
{
    const auto* a = pts.getArray(); const int n = a != nullptr ? a->size() : 0;
    if (n < 2) { for (int i = 0; i < WA_N; ++i) T[i] = n == 1 ? (float) num (a->getReference (0).getProperty ("y", 0), 0) : 0.5f; return; }
    std::vector<double> X ((size_t) n), Y ((size_t) n), B ((size_t) n);
    for (int i = 0; i < n; ++i)
    {
        const auto& p = a->getReference (i); const auto k = (size_t) i;
        X[k] = num (p.getProperty ("x", 0), 0); Y[k] = num (p.getProperty ("y", 0), 0); B[k] = num (p.getProperty ("t", 0), 0);
    }
    for (int i = 0; i <= 512; ++i)
    {
        const double x = i / 512.0; size_t j = 0;
        while (j < (size_t) n - 2 && X[j + 1] <= x) ++j;
        const double w = X[j + 1] - X[j]; double y = Y[j + 1];
        if (w > 1e-9) { double u = (x - X[j]) / w; u = u < 0 ? 0 : u > 1 ? 1 : u; y = Y[j] + (Y[j + 1] - Y[j]) * shapeU (u, B[j]); }
        T[i] = (float) y;
    }
}

bool compileFigure (const juce::var& ud, Fig& o)
{
    // {g: steps in a bar, b: bars, n: [[step, rung, steps held, strength, kind, neighbour]]}
    const auto* n = ud.getProperty ("n", {}).getArray(); if (n == nullptr) return false;
    const int g = juce::jlimit (1, 64, (int) num (ud.getProperty ("g", 16), 16)), b = juce::jlimit (1, 4, (int) num (ud.getProperty ("b", 1), 1)), m = g * b;
    o.flow = 5; o.steps = g; o.bars = b; o.st.assign ((size_t) m, {});
    struct Q { int v[6]; }; std::vector<Q> q;
    for (int i = 0; i < juce::jmin (400, n->size()); ++i)
    {
        const auto& e = n->getReference (i); if (! e.isArray() || e.size() < 4) continue;
        Q x; for (int k = 0; k < 6; ++k) x.v[k] = k < e.size() ? (int) num (e[k], 0) : 0;
        if (x.v[0] < 0 || x.v[0] >= m) continue;
        q.push_back (x);
    }
    std::stable_sort (q.begin(), q.end(), [] (const Q& a, const Q& c) { return a.v[1] < c.v[1]; });
    for (const auto& x : q)
    {
        auto& s = o.st[(size_t) x.v[0]]; if (s.n >= (int) std::size (s.e)) continue;
        const int vals[] { juce::jlimit (0, 3, x.v[4]), juce::jlimit (0, 10, x.v[1]), juce::jlimit (0, 2, x.v[3]), x.v[5] != 0 ? 1 : 0, juce::jlimit (1, m, x.v[2]) };
        std::copy (std::begin (vals), std::end (vals), s.e[s.n++].v);
    }
    return true;
}

void compileState (const juce::var& S, Live& o)
{
    for (const auto& p : paramSpecs()) p.apply (o, getValue (S, p, p.min));
    o.s.g.root = juce::jlimit (0.0, 127.0, num (S.getProperty ("g", {}).getProperty ("root", 57), 57));
    o.s.bpm = 0; o.s.fresh = false; o.s.newFigs = true;
    const auto* ls = S.getProperty ("L", {}).getArray();
    for (int i = 0; i < NL; ++i)
    {
        const auto l = ls != nullptr && i < ls->size() ? ls->getReference (i) : juce::var(); auto& d = o.s.L[i];
        d.cha = juce::jlimit (0.0, 1.0, num (l.getProperty ("cha", 0.8), 0.8));
        d.hasFig = compileFigure (l.getProperty ("ud", {}), o.s.fig[i]);
        const std::pair<const char*, float*> curves[] { { "A", d.A }, { "G", d.G }, { "T", d.T }, { "P", d.P }, { "A2", d.A2 }, { "G2", d.G2 }, { "T2", d.T2 }, { "P2", d.P2 } };
        for (const auto& c : curves) compileCurve (l.getProperty (c.first, {}), c.second);
    }
    finish (o);
}

void finish (Live& l)
{
    bool any = false; for (int i = 0; i < NL; ++i) any = any || (l.on[i] && l.solo[i]);
    for (int i = 0; i < NL; ++i) l.s.L[i].on = l.on[i] && (! any || l.solo[i]);
    if (l.soloInput) { l.s.g.dry = 1; l.s.g.noise = 0; }
    double shift = 0;
    if (l.s.ic.fu && l.match && l.fileKey >= 0)
    {   // the user's file goes to the key of the piece by the shortest way (ui.html keyShift())
        const bool minor = l.s.g.scale < 3 || l.s.g.scale == 6; int a = l.fileKey; if (l.fileMinor != minor) a += minor ? 9 : 3;
        shift = (((int) l.s.g.key - a) % 12 + 18) % 12 - 6;
    }
    l.s.ic.tr = juce::jlimit (-24.0, 24.0, l.pitch + shift);
}

double getValue (const juce::var& S, const ParamSpec& p, double fallback) { return juce::jlimit (p.min, p.max, num (holderOf (S, p.path).getProperty (keyOf (p.path), {}), fallback)); }

juce::var setValue (juce::var& S, const ParamSpec& p, double v)
{
    juce::var x = v;
    if (p.kind == Kind::toggle) x = v > 0.5; else if (p.kind == Kind::choice || p.kind == Kind::integer) x = juce::roundToInt (v);
    if (auto* o = holderOf (S, p.path).getDynamicObject()) o->setProperty (keyOf (p.path), x);
    return x;
}

void fillMissing (juce::var& v, const juce::var& base)
{
    if (auto* b = base.getDynamicObject())
    {
        if (v.getDynamicObject() == nullptr) { v = base.clone(); return; }
        for (const auto& p : b->getProperties())
        {
            auto x = v.getProperty (p.name, {});
            if (x.isVoid() || x.isUndefined()) x = p.value.clone(); else if (p.value.isObject()) fillMissing (x, p.value); else continue;
            v.getDynamicObject()->setProperty (p.name, x);
        }
    }
    else if (const auto* ba = base.getArray())
    {
        // the four layers; a curve is a list of points and is kept as it is
        auto* a = v.getArray(); if (a == nullptr) { v = base.clone(); return; }
        if (ba->size() != NL || ! ba->getReference (0).hasProperty ("tex")) return;
        for (int i = 0; i < NL; ++i) { if (i >= a->size()) a->add (ba->getReference (i).clone()); else fillMissing (a->getReference (i), ba->getReference (i)); }
    }
}
bool validState (const juce::var& S) { return S.getProperty ("g", {}).isObject() && S.getProperty ("L", {}).isArray(); }
} // namespace wa
