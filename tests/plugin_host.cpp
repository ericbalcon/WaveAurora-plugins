// Loads the INSTALLED WaveAurora (AU and VST3) the way a DAW does (JUCE's AU / VST3 hosting,
// the same Apple / Steinberg APIs Logic and Live use) and checks: the start-up sound with the song playing at 96 BPM,
// silence once it stops, a MIDI note played with the song stopped, and the side chain heard at the output.
// Usage: plugin_host <plugin path> ...
#include <juce_audio_processors/juce_audio_processors.h>
#include <cstdio>

struct Head : juce::AudioPlayHead
{
    double ppq = 0; double bpm = 96; bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (playing);
        return p;
    }
};

static bool runCase (juce::AudioPluginInstance& p, const char* name, juce::AudioChannelSet in)
{
    p.releaseResources();
    auto l = p.getBusesLayout();
    if (l.inputBuses.size() > 0) l.inputBuses.getReference (0) = in;
    if (l.outputBuses.size() > 0) l.outputBuses.getReference (0) = juce::AudioChannelSet::stereo();
    if (! p.setBusesLayout (l)) { std::printf ("  %-24s layout refused\n", name); return false; }
    const double sr = 44100; const int bs = 512;
    Head head; p.setPlayHead (&head); p.setRateAndBufferSizeDetails (sr, bs); p.prepareToPlay (sr, bs);
    const int nIn = p.getTotalNumInputChannels(), nOut = p.getTotalNumOutputChannels(), nMain = p.getBusCount (true) > 0 ? p.getChannelCountOfBus (true, 0) : 0;
    double ph = 0;
    auto run = [&] (double seconds, float tone, int noteOn, int noteOff)
    {
        juce::AudioBuffer<float> buf (juce::jmax (nIn, nOut, 2), bs); double e = 0; long n = 0;
        for (int b = 0, blocks = (int) (sr * seconds / bs); b < blocks; ++b)
        {
            juce::MidiBuffer midi; buf.clear();
            if (b == 0 && noteOn > 0) midi.addEvent (juce::MidiMessage::noteOn (1, noteOn, (juce::uint8) 100), 0);
            if (b == 0 && noteOff > 0) midi.addEvent (juce::MidiMessage::noteOff (1, noteOff), 0);
            for (int i = 0; i < bs; ++i) { ph += 110.0 / sr; for (int c = 0; c < nMain; ++c) buf.setSample (c, i, tone * (float) std::sin (6.283185307179586 * ph)); }
            p.processBlock (buf, midi);
            if (head.playing) head.ppq += bs / sr * head.bpm / 60.0;
            for (int i = 0; i < bs; ++i) { const double o = 0.5 * (buf.getSample (0, i) + buf.getSample (juce::jmin (1, nOut - 1), i)); e += o * o; ++n; }
        }
        return 10 * std::log10 (e / (double) juce::jmax (1L, n) + 1e-20);
    };
    run (4, 0, 0, 0); const double song = run (4, 0, 0, 0);
    head.playing = false; run (25, 0, 0, 0); const double stopped = run (1, 0, 0, 0);
    run (2, 0, 57, 0); const double note = run (2, 0, 0, 0); run (25, 0, 0, 57); const double track = run (1, 0.3f, 0, 0);
    p.releaseResources(); p.setPlayHead (nullptr);
    const bool ok = song > -34 && song < -8 && stopped < -60 && note > -36 && (nMain == 0 || track > -20);
    std::printf ("  %-24s in %d ch (main %d), out %d ch: song playing %6.1f dB, stopped %6.1f dB, MIDI note %6.1f dB, track input %6.1f dB  %s\n", name, nIn, nMain, nOut, song, stopped, note, track, ok ? "OK" : "FAILED");
    return ok;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    juce::AudioPluginFormatManager fm;
   #if JUCE_MAC
    fm.addFormat (std::make_unique<juce::AudioUnitPluginFormat>());
   #endif
    fm.addFormat (std::make_unique<juce::VST3PluginFormat>());
    int bad = 0;
    for (int a = 1; a < argc; ++a)
    {
        const juce::String path (argv[a]);
        juce::OwnedArray<juce::PluginDescription> found;
        for (auto* f : fm.getFormats())
            if (f->fileMightContainThisPluginType (path)) f->findAllTypesForFile (found, path);
        if (found.isEmpty()) { std::printf ("%s: no plug-in found\n", path.toRawUTF8()); ++bad; continue; }
        for (auto* d : found)
        {
            juce::String err;
            auto inst = fm.createPluginInstance (*d, 44100, 512, err);
            if (inst == nullptr) { std::printf ("%s (%s): can't open: %s\n", d->name.toRawUTF8(), d->pluginFormatName.toRawUTF8(), err.toRawUTF8()); ++bad; continue; }
            std::printf ("%s %s (%s)\n", d->name.toRawUTF8(), d->version.toRawUTF8(), d->pluginFormatName.toRawUTF8());
            if (! runCase (*inst, "stereo track", juce::AudioChannelSet::stereo())) ++bad;
            if (! runCase (*inst, "mono track", juce::AudioChannelSet::mono())) ++bad;
        }
    }
    std::printf (bad ? "hosted plug-in test FAILED\n" : "hosted plug-in test OK\n");
    return bad ? 1 : 0;
}
