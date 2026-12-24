// Drives the plug-in processor the way a DAW does (no editor, no audio device) and checks: the start-up sound, notes, the
// stopped transport, the side chain, host automation against page edits, projects (settings and the user's audio file),
// the built-in input sounds, the preview, bypass and block sizes.
#include "PluginProcessor.h"
#include <cstdio>
#include <map>
#include <set>

static int fails = 0;
static void check (bool ok, const char* what) { std::printf ("%s %s\n", ok ? "ok  " : "FAIL", what); if (! ok) ++fails; }

struct Head : juce::AudioPlayHead
{
    double ppq = 0, bpm = 120; bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (playing); return p; }
};

/** A processor inside a pretend DAW. */
struct Host
{
    WAProcessor p; Head head; int bs; double sr; double phase = 0;
    explicit Host (int blockSize = 512, double rate = 44100) : bs (blockSize), sr (rate) { p.setPlayHead (&head); p.setRateAndBufferSizeDetails (sr, bs); p.prepareToPlay (sr, bs); }
    ~Host() { p.setPlayHead (nullptr); }
    /** Renders; tone = level of a 110 Hz sine at the input. Returns the output level in dB; the left samples go to out. */
    double run (double seconds, float tone = 0, juce::MidiBuffer first = {}, std::vector<float>* out = nullptr)
    {
        juce::AudioBuffer<float> b (2, bs); double e = 0; long n = 0; bool bad = false;
        for (int k = 0, blocks = (int) (seconds * sr / bs); k < blocks; ++k)
        {
            for (int i = 0; i < bs; ++i) { phase += 110 / sr; const float s = tone * (float) std::sin (6.283185307 * phase); b.setSample (0, i, s); b.setSample (1, i, s); }
            juce::MidiBuffer m; if (k == 0) m = first;
            p.processBlock (b, m);
            if (head.playing) head.ppq += bs / sr * head.bpm / 60;
            for (int i = 0; i < bs; ++i) { const float s = b.getSample (0, i); if (! std::isfinite (s) || std::abs (s) > 1.01f) bad = true; e += s * s; ++n; if (out) out->push_back (s); }
        }
        if (bad) check (false, "samples are finite and below 0 dBFS");
        return 10 * std::log10 (e / (double) juce::jmax (1L, n) + 1e-20);
    }
    double get (const char* id) { auto* q = p.params().getParameter (id); return q->convertFrom0to1 (q->getValue()); }
    void set (const char* id, float v) { auto* q = p.params().getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
    juce::var ui() { return juce::JSON::parse (p.stateJson()); }
};
static juce::MidiBuffer note (int n, bool on, int at = 0) { juce::MidiBuffer m; m.addEvent (on ? juce::MidiMessage::noteOn (1, n, (juce::uint8) 100) : juce::MidiMessage::noteOff (1, n), at); return m; }
static void put (juce::var o, const char* k, const juce::var& v) { o.getDynamicObject()->setProperty (k, v); }
/** The knob moves sent to the page since the last call; bad counts what is not [path, value]. */
static juce::StringArray moves (WAProcessor& p, int& bad)
{
    juce::StringArray r;
    for (auto& m : p.takeUiMessages())
        if (m.first == "pv") { const auto v = juce::JSON::parse (juce::JSON::toString (m.second))["v"]; for (int i = 0; i < v.size(); ++i) { if (v[i].size() == 2 && v[i][0].isString() && ! v[i][1].isArray()) r.add (v[i][0].toString()); else { ++bad; std::printf ("     sent to the page: %s\n", juce::JSON::toString (v[i], true).toRawUTF8()); } } }
    return r;
}
static juce::var layer (const juce::var& ui, int i) { return ui["state"]["L"][i]; }
static double diff (const std::vector<float>& a, const std::vector<float>& b, size_t from = 0) { double e = 0, d = 0; for (size_t i = from; i < juce::jmin (a.size(), b.size()); ++i) { e += a[i] * a[i]; d += (a[i] - b[i]) * (a[i] - b[i]); } return 10 * std::log10 (d / (e + 1e-20) + 1e-20); }

int main()
{
    std::setvbuf (stdout, nullptr, _IONBF, 0);
    juce::ScopedJuceInitialiser_GUI init;
    std::printf ("host test: %s\n", JucePlugin_Name);
    {
        Host h;
        check (h.p.getName() == JucePlugin_Name && h.p.acceptsMidi() && ! h.p.producesMidi(), "name and MIDI input");
        std::set<juce::String> names; for (auto* q : h.p.getParameters()) names.insert (q->getName (100));
        check (names.size() == (size_t) h.p.getParameters().size() && names.size() == wa::paramSpecs().size(), "every parameter has its own name");
        std::printf ("     %d parameters\n", (int) names.size());
        check (h.ui()["state"]["name"].toString() == "Northern lights", "starts with Northern lights");
        h.run (4); const double a = h.run (4); std::printf ("     start-up sound, song playing, no input: %.1f dB\n", a);
        check (a > -32 && a < -8, "the start-up sound plays without its editor");
        h.head.playing = false; h.run (25); const double q = h.run (1); std::printf ("     song stopped for 25 s: %.1f dB\n", q);
        check (q < -60, "stopping the song stops the sound");
        h.run (2, 0, note (57, true)); const double n1 = h.run (2); std::printf ("     note held, song stopped: %.1f dB\n", n1);
        check (n1 > -36, "a held note plays with the song stopped");
        h.p.pollHostChanges(); check ((int) h.ui()["state"]["g"]["root"] == 57, "a note moves the root");
        int bad = 0; check (moves (h.p, bad).contains ("g.root") && bad == 0, "and the page is told");
        h.run (25, 0, note (57, false)); check (h.run (1) < -60, "releasing the note stops");
    }
    {   // the track: dry path, and layers that follow it
        Host h; auto ui = h.ui(); for (int i = 0; i < 4; ++i) put (layer (ui, i), "on", i == 0); auto l = layer (ui, 0);
        put (ui["state"]["fx"]["T"], "on", false); put (ui["state"]["fx"]["K"], "on", false); put (ui["state"]["g"], "dry", 0.0);
        put (ui, "src", "host"); put (l, "follow", 1.0); put (l, "tex", 10); put (l, "rym", 0.0); put (l, "dym", 0.0); put (l, "rel", 0.1); h.p.handleUiState (juce::JSON::toString (ui), {}, true);
        h.run (1, 0.3f); const double loud = h.run (2, 0.3f); h.run (2); const double quiet = h.run (2);
        std::printf ("     layer following the input: %.1f dB with a tone, %.1f dB in silence\n", loud, quiet);
        check (loud > quiet + 20, "a layer follows the side chain");
        put (l, "follow", -1.0); h.p.handleUiState (juce::JSON::toString (ui), {}, true);
        h.run (1, 0.3f); const double under = h.run (2, 0.3f); h.run (2); const double fill = h.run (2);
        std::printf ("     layer filling the silences: %.1f dB with a tone, %.1f dB in silence\n", under, fill);
        check (fill > under + 12, "a layer fills the silences of the side chain");
        put (ui["state"]["g"], "dry", 1.0); put (l, "on", false); put (ui["state"]["g"], "fall", 0); h.p.handleUiState (juce::JSON::toString (ui), {}, true); h.head.playing = false;
        h.run (3, 0.3f); const double dry = h.run (1, 0.3f); std::printf ("     dry sound, layers off, song stopped: %.1f dB (input -13.5 dB)\n", dry);
        check (std::abs (dry + 13.5) < 0.3, "Dry lets the side chain through unchanged");
    }
    {   // host automation and page edits together
        Host h; h.set ("cutoff", 300.0f);
        std::vector<float> a, b; h.run (2, 0, {}, &a); h.p.pollHostChanges();
        check (std::abs ((double) h.ui()["state"]["g"]["cutoff"] - 300) < 1, "host automation reaches the state the page gets");
        bool told = false; for (auto& m : h.p.takeUiMessages()) if (m.first == "pv") told = m.second["v"][0][0].toString() == "g.cutoff"; check (told, "and the page is told which knob moved");
        // the page, not aware of a newer automation value, changes another knob
        auto ui = h.ui(); h.set ("cutoff", 5000.0f); put (layer (ui, 1), "pan", 0.5);
        h.p.handleUiState (juce::JSON::toString (ui), juce::Array<juce::var> { "L1.pan" }, false); h.p.pollHostChanges();
        check (std::abs (h.get ("cutoff") - 5000) < 5 && std::abs ((double) h.ui()["state"]["g"]["cutoff"] - 5000) < 5, "a page edit never undoes the automation");
        check (std::abs ((double) layer (h.ui(), 1)["pan"] - 0.5) < 1e-6, "the page edit is kept");
        int moved = 0, back = 0; // every parameter: value -> state -> value
        for (auto& s : wa::paramSpecs()) { auto* q = h.p.params().getParameter (s.id); q->setValueNotifyingHost (q->getValue() > 0.5f ? 0.0f : 1.0f); }
        h.p.pollHostChanges(); auto st = h.ui()["state"];
        int bad = 0; const auto told2 = moves (h.p, bad); bool all = true; for (auto& s : wa::paramSpecs()) all = all && told2.contains (s.path);
        check (bad == 0 && all, "each move is sent to the page as [path, value]");
        for (auto& s : wa::paramSpecs()) { ++moved; const double v = wa::getValue (st, s, -999), w = s.fromHost ((float) h.get (s.id.toRawUTF8())); if (std::abs (v - w) < 1e-3 * (1 + std::abs (w))) ++back; else std::printf ("     %s: %g in the page, %g in the host\n", s.id.toRawUTF8(), v, w); }
        check (moved == back, "every host parameter reaches the page's state"); h.run (1, 0.2f);
    }
    {   // projects
        const juce::File wav = juce::File::createTempFile (".wav");
        {
            juce::AudioBuffer<float> s (2, 44100 * 3); for (int i = 0; i < s.getNumSamples(); ++i) for (int c = 0; c < 2; ++c) s.setSample (c, i, 0.4f * (float) std::sin (0.05 * i) * (float) std::exp (-(i % 22050) / 4000.0));
            juce::WavAudioFormat f; std::unique_ptr<juce::OutputStream> os (wav.createOutputStream());
            auto w = f.createWriterFor (os, juce::AudioFormatWriterOptions{}.withSampleRate (44100).withNumChannels (2).withBitsPerSample (16)); w->writeFromAudioSampleBuffer (s, 0, s.getNumSamples());
        }
        Host h; auto ui = h.ui(); put (ui["state"]["g"], "dry", 1.0); for (int i = 0; i < 4; ++i) put (layer (ui, i), "on", false); put (layer (ui, 2), "cut", 0.123); h.p.handleUiState (juce::JSON::toString (ui), {}, true);
        juce::MemoryBlock raw; wav.loadFileAsData (raw); auto drop = juce::var (new juce::DynamicObject()); put (drop, "name", "my sound.wav"); put (drop, "data", juce::Base64::toBase64 (raw.getData(), raw.getSize()));
        h.p.dropAudioFile (drop); check (h.ui()["src"].toString() == "file", "an audio file dropped on the page becomes the input");
        { bool told = false; for (auto& m : h.p.takeUiMessages()) if (m.first == "audioLoaded") { std::printf ("     found: %.2f BPM, first beat at %.3f s, %g beats, key %d\n", (double) m.second["bpm"], (double) m.second["off"], (double) m.second["beats"], (int) m.second["key"]); told = m.second["pk"].size() == 832 && std::abs ((double) m.second["bpm"] - 120) < 2; } check (told, "the page gets its tempo and its drawing"); }
        const double lv = h.run (2); std::printf ("     own file as input: %.1f dB\n", lv); check (lv > -40, "the file plays");
        juce::MemoryBlock mb; h.p.getStateInformation (mb); std::printf ("     project data: %d KB\n", (int) (mb.getSize() / 1024));
        Host g; g.p.setStateInformation (mb.getData(), (int) mb.getSize()); 
        check (std::abs ((double) layer (g.ui(), 2)["cut"] - 0.123) < 1e-9 && std::abs (g.get ("l3_cut") - 0.123) < 1e-4, "a project keeps the settings and the parameters");
        const double lg = g.run (2); std::printf ("     reloaded: %.1f dB\n", lg); check (std::abs (lg - lv) < 1, "a project keeps the audio file and plays without its editor");
        g.p.setStateInformation ("garbage", 7); check (std::abs (g.get ("l3_cut") - 0.123) < 1e-4, "bad project data is ignored");
        auto junk = juce::var (new juce::DynamicObject()); put (junk, "name", "x.wav"); put (junk, "data", "AAAA"); g.p.dropAudioFile (junk); check (g.run (1) > -60, "and the old one goes on"); check (g.ui()["src"].toString() == "file", "an unreadable file is refused");
        wav.deleteFile();
    }
    {   // the input sounds of the menu, played by the engine in time with the song at any tempo
        Host h; h.head.bpm = 93; auto ui = h.ui(); put (ui["state"]["g"], "dry", 1.0); for (int i = 0; i < 4; ++i) put (layer (ui, i), "on", false);
        int quiet = 0;
        for (int k = 0; k < wa::WA_INPUTS; ++k)
        {
            put (ui, "src", "in" + juce::String (k)); h.p.handleUiState (juce::JSON::toString (ui), {}, false); h.head.ppq = 0; const double lv = h.run (1.5);
            if (lv < -45 || lv > -6) { ++quiet; std::printf ("     input sound %d: %.1f dB\n", k, lv); }
        }
        check (quiet == 0, "the 72 input sounds play");
        h.head.playing = false; h.run (12); check (h.run (0.5) < -70, "the input sound stops with the song");
        h.p.setPreview (true); h.run (0.3); check (h.run (2) > -50, "Play on the page plays while the song is stopped");
        h.head.playing = true; h.run (0.3); h.head.playing = false; h.run (12); check (h.run (0.5) < -70, "the host's own stop ends the preview");
        put (ui, "src", "none"); h.p.handleUiState (juce::JSON::toString (ui), {}, false); h.head.playing = true; h.run (6); check (h.run (0.5) < -80, "None is silent");
    }
    {   // an arpeggio drawn on the page is played, stays while knobs move, and gives way to a figure chosen by the host
        std::vector<float> a, b, d; auto ud = juce::JSON::parse (R"({"g":16,"b":1,"n":[[0,0,2,2,0,0],[4,3,2,1,0,0],[8,5,2,2,0,0],[12,7,2,1,0,0]]})");
        const auto render = [&] (Host& h, bool drawn, bool move, std::vector<float>& out)
        {
            auto ui = h.ui(); for (int i = 1; i < 4; ++i) put (layer (ui, i), "on", false); auto l = layer (ui, 0); put (l, "tex", 21); put (l, "av", 1); put (l, "arp", 30); put (l, "vry", 0.0); put (l, "ud", drawn ? ud : juce::var());
            h.p.handleUiState (juce::JSON::toString (ui), {}, true); h.run (1); for (int k = 0; k < 4; ++k) { if (move) h.set ("l1_pan", 0.1f * (float) k); h.run (0.1); } h.set ("l1_pan", 0); h.run (3, 0, {}, &out);
        };
        Host x, y, z; render (x, false, false, a); render (y, true, false, b); render (z, true, true, d);
        std::printf ("     drawn arpeggio against the figure: %.1f dB; drawn, after moving a knob: %.1f dB\n", diff (a, b), diff (b, d));
        check (diff (a, b) > -12, "a drawn arpeggio is played"); check (diff (b, d) < diff (a, b) - 6, "and stays while a knob moves");
        int bad = 0; y.p.pollHostChanges(); moves (y.p, bad); y.set ("l1_arp", 5); y.p.pollHostChanges();
        check (! layer (y.ui(), 0)["ud"].isObject() && (int) layer (y.ui(), 0)["arp"] == 5 && moves (y.p, bad).contains ("L0.arp"), "a figure chosen by the host replaces it");
    }
    {   // same sound whatever the block size, notes at their sample
        std::vector<float> a, b; Host h (512), g (64); h.head.ppq = g.head.ppq = 0; h.run (3, 0, note (45, true, 0), &a); g.run (3, 0, note (45, true, 0), &b);
        double e = 0, d = 0; const size_t n = juce::jmin (a.size(), b.size()); for (size_t i = 0; i < n; ++i) { e += a[i] * a[i]; d += (a[i] - b[i]) * (a[i] - b[i]); }
        std::printf ("     blocks of 512 against 64: difference %.1f dB\n", 10 * std::log10 (d / e + 1e-20)); check (d < e * 0.01, "same sound with other block sizes");
        for (double rate : { 48000.0, 96000.0 }) { Host x (480, rate); x.run (4); const double lv = x.run (3); std::printf ("     %.0f Hz: %.1f dB\n", rate, lv); check (lv > -34 && lv < -8, "other sample rates"); }
    }
    {   // layouts and bypass
        WAProcessor p; juce::AudioProcessor::BusesLayout l; l.outputBuses.add (juce::AudioChannelSet::stereo()); l.inputBuses.add (juce::AudioChannelSet::mono()); check (p.setBusesLayout (l), "mono input accepted");
        p.prepareToPlay (44100, 256); juce::AudioBuffer<float> b (2, 256); b.clear(); for (int i = 0; i < 256; ++i) b.setSample (0, i, 0.25f); juce::MidiBuffer m; p.processBlock (b, m);
        for (int i = 0; i < 256; ++i) { b.setSample (0, i, 0.25f); b.setSample (1, i, 0.25f); } p.processBlockBypassed (b, m);
        check (std::abs (b.getSample (0, 100)) < 1e-6f, "bypassed: silent");
        l.inputBuses.getReference (0) = juce::AudioChannelSet::disabled(); check (p.setBusesLayout (l), "no side chain needed");
    }
    std::printf (fails ? "host test FAILED (%d)\n" : "host test OK\n", fails);
    return fails ? 1 : 0;
}
