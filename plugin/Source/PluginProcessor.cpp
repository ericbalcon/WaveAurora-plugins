#include "PluginProcessor.h"
#include "BinaryData.h"
#include "PluginEditor.h"

namespace
{
constexpr const char* kExt = ".waur";
juce::var obj() { return juce::var (new juce::DynamicObject()); }
void put (juce::var& o, const juce::Identifier& k, const juce::var& v) { if (auto* d = o.getDynamicObject()) d->setProperty (k, v); }
juce::var toast (const juce::String& m) { auto o = obj(); put (o, "m", m); return o; }

juce::var initUi() { return juce::JSON::parse (juce::String::fromUTF8 (BinaryData::init_state_json, BinaryData::init_state_jsonSize)); }

/** Plain value <-> 0..1, the way the page's knobs turn (log for frequencies and times). */
juce::NormalisableRange<float> rangeOf (const wa::ParamSpec& s)
{
    const auto a = (float) s.min, b = (float) s.max;
    if (! s.log) return { a, b };
    return { a, b, [] (float lo, float hi, float n) { return lo * std::exp (n * std::log (hi / lo)); },
                   [] (float lo, float hi, float v) { return std::log (v / lo) / std::log (hi / lo); },
                   [] (float lo, float hi, float v) { return juce::jlimit (lo, hi, v); } };
}

juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l; const auto S = initUi().getProperty ("state", {});
    for (const auto& s : wa::paramSpecs())
    {
        const ParameterID id { s.id, 1 }; const double def = wa::getValue (S, s, s.min);
        if (s.kind == wa::Kind::toggle) l.add (std::make_unique<AudioParameterBool> (id, s.name, def > 0.5));
        else if (s.kind == wa::Kind::choice || s.kind == wa::Kind::list) l.add (std::make_unique<AudioParameterChoice> (id, s.name, s.choices, roundToInt (s.toHost (def))));
        else if (s.kind == wa::Kind::integer) l.add (std::make_unique<AudioParameterInt> (id, s.name, (int) s.min, (int) s.max, roundToInt (def), AudioParameterIntAttributes().withLabel (s.unit == wa::Unit::octaves ? "oct" : "st")));
        else l.add (std::make_unique<AudioParameterFloat> (id, s.name, rangeOf (s), (float) def, AudioParameterFloatAttributes().withStringFromValueFunction ([&s] (float v, int) { return s.text (v); })));
    }
    return l;
}
} // namespace

//==============================================================================
juce::AudioProcessor::BusesProperties WAProcessor::buses()
{
    return BusesProperties()
        .withInput ("Side Chain", juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true);
}

WAProcessor::WAProcessor() : AudioProcessor (buses()), apvts (*this, nullptr, "WaveAurora", layout())
{
    for (const auto& s : wa::paramSpecs()) raw.push_back (apvts.getRawParameterValue (s.id));
    live.assign (raw.size(), -1e9f);
    ui = initUi();
    // a plug-in listens to its side chain, the application to nothing (a microphone would howl)
    if (ui.getProperty ("src", {}).toString() == "host" && wrapperType == wrapperType_Standalone) put (ui, "src", "none");
    applyInput();
    syncParamsFromState();
    pushToEngine (true, true);
    startTimerHz (30);
}
WAProcessor::~WAProcessor() { stopTimer(); }

bool WAProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
    const auto in = layouts.getMainInputChannelSet();
    return in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo() || in.isDisabled();
}

void WAProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    blockSize = juce::jlimit (32, 8192, samplesPerBlock > 0 ? samplesPerBlock : 512);
    for (auto* b : { &inL, &inR, &outL, &outR }) b->assign ((size_t) blockSize, 0.0f);
    if (engine != nullptr && juce::exactlyEqual (sampleRate, sr)) { pendingReset = true; return; }
    sr = sampleRate;
    auto e = std::make_unique<wa::WAEngine> (sr);
    e->post = [this] (const float* d, int n)
    {   // audio thread: copy into the FIFO (no allocation, no lock); dropped when the editor is not reading
        int s1, n1, s2, n2;
        meterFifo.prepareToWrite (n, s1, n1, s2, n2);
        if (n1 + n2 < n) return;
        std::copy (d, d + n1, meterBuf.begin() + s1); std::copy (d + n1, d + n, meterBuf.begin() + s2);
        meterFifo.finishedWrite (n);
    };
    engine = std::move (e); wasPlaying = false; pedal = false; std::fill (std::begin (heldByPedal), std::end (heldByPedal), false);
    { const juce::ScopedLock l (uiLock); file.publish (sr); } pushToEngine (true, true); // the new engine gets the sound and the settings at its first block
}

void WAProcessor::midiMessage (const juce::MidiMessage& m)
{
    auto& e = *engine; const int n = m.getNoteNumber();
    if (m.isNoteOn()) { heldByPedal[n] = false; e.noteOn (n, m.getFloatVelocity()); playedNote = n; ++notesSeen; }
    else if (m.isNoteOff()) { if (pedal) heldByPedal[n] = true; else e.noteOff (n); }
    else if (m.isAllNotesOff() || m.isAllSoundOff()) { e.panic(); std::fill (std::begin (heldByPedal), std::end (heldByPedal), false); }
    else if (m.isController())
    {
        const int c = m.getControllerNumber(); const double v = m.getControllerValue() / 127.0;
        if (c == 64) { pedal = v >= 0.5; if (! pedal) for (int i = 0; i < 128; ++i) if (heldByPedal[i]) { heldByPedal[i] = false; e.noteOff (i); } }
        else if (c == 74) { e.g.cutoff = 30 * std::pow (20000.0 / 30, v); ccCutoff = (float) e.g.cutoff; }   // the timer moves the parameters
        else if (c == 71) { e.g.reso = v; ccReso = (float) v; }
    }
}

void WAProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples(), nOut = buffer.getNumChannels();
    const int nIn = juce::jmin (getMainBusNumInputChannels(), nOut);
    if (engine == nullptr || total <= 0) { buffer.clear(); return; }
    auto& e = *engine;
    if (pendingReset.exchange (false)) { e.panic(); e.reset(); }

    // settings. Curves and buttons come from the page (try-lock: never wait here), knobs straight from the parameters,
    // so automation is followed block by block, in a bounce too
    bool changed = false; const bool frozen = syncing.load();
    {
        const juce::SpinLock::ScopedTryLockType l (cfgLock);
        if (l.isLocked() && pendingDirty && ! frozen) { std::swap (work, pending); work->s.fresh = pendingFresh; pendingDirty = pendingFresh = false; changed = true; }
    }
    file.pull (e.file);
    const auto& specs = wa::paramSpecs();
    if (! frozen) for (size_t i = 0; i < raw.size(); ++i)
    {
        const float v = raw[i]->load (std::memory_order_relaxed);
        if (changed || ! juce::exactlyEqual (v, live[i])) { live[i] = v; specs[i].apply (*work, specs[i].fromHost (v)); changed = true; }
    }
    if (changed)
    {
        if (! work->setRoot) work->s.g.root = e.g.root; // the last note played stays the tuning
        wa::finish (*work); e.setState (work->s); work->s.fresh = false; work->setRoot = false;
    }

    // tempo and position: the host's when it gives them, else the page's
    bool hasTempo = false, playingNow = false, hasPpq = false; double ppq = 0;
    if (auto* ph = getPlayHead())
        if (const auto p = ph->getPosition())
        {
            if (const auto b = p->getBpm()) if (*b > 1) { e.setBpm (*b); hasTempo = true; }
            playingNow = p->getIsPlaying();
            if (const auto q = p->getPpqPosition()) { ppq = *q; hasPpq = true; }
        }
    if (! hasTempo) { e.setBpm (pageBpm.load()); playingNow = false; }
    if (playingNow) preview = false;
    const bool run = playingNow || preview.load();
    if (run != wasPlaying) { e.transport (run, run); wasPlaying = run; }
    if (playingNow && hasPpq) e.pos = juce::jmax (0.0, ppq) * 60.0 / e.bpm * sr;
    hostTempo = hasTempo; hostPlaying = playingNow; curBpm = e.bpm;

    if (pendingTrig.exchange (false)) e.trigger (2);
    {   // computer keys
        int s1, n1, s2, n2; keyFifo.prepareToRead (keyFifo.getNumReady(), s1, n1, s2, n2);
        for (int k = 0; k < n1 + n2; ++k)
        {
            const int x = keyBuf[k < n1 ? s1 + k : s2 + k - n1], note = x & 127, vel = x >> 7;
            midiMessage (vel > 0 ? juce::MidiMessage::noteOn (1, note, (juce::uint8) vel) : juce::MidiMessage::noteOff (1, note));
        }
        keyFifo.finishedRead (n1 + n2);
    }

    const bool in = listens.load() && nIn > 0; int done = 0;
    const auto render = [&] (int upTo)
    {
        while (done < upTo)
        {
            const int k = juce::jmin (blockSize, upTo - done);
            if (in)
            {
                std::copy_n (buffer.getReadPointer (0, done), k, inL.begin());
                std::copy_n (buffer.getReadPointer (nIn > 1 ? 1 : 0, done), k, inR.begin());
            }
            else { std::fill_n (inL.begin(), k, 0.0f); std::fill_n (inR.begin(), k, 0.0f); }
            e.process (inL.data(), inR.data(), outL.data(), outR.data(), k);
            if (nOut > 0) std::copy_n (outL.begin(), k, buffer.getWritePointer (0, done));
            if (nOut > 1) std::copy_n (outR.begin(), k, buffer.getWritePointer (1, done));
            done += k;
        }
    };
    for (const auto meta : midi) { render (juce::jlimit (0, total, meta.samplePosition)); midiMessage (meta.getMessage()); } // at its sample
    render (total);
    for (int c = 2; c < nOut; ++c) buffer.clear (c, 0, total);
}

void WAProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) { buffer.clear(); } // never let the side chain through

//==============================================================================
void WAProcessor::pushToEngine (bool fresh, bool setRoot)
{
    const juce::ScopedLock ul (uiLock); // also guards scratch: hosts may call prepareToPlay from another thread
    wa::compileState (ui.getProperty ("state", {}), *scratch);
    const auto src = ui.getProperty ("src", "host").toString(); const auto fi = ui.getProperty ("fi", {});
    scratch->s.g.input = src.startsWith ("in") ? juce::jlimit (-1, wa::WA_INPUTS - 1, src.substring (2).getIntValue()) : -1;
    scratch->s.ic.fu = src == "file" && file.loaded();
    scratch->s.ic.fb = juce::jlimit (30.0, 300.0, wa::num (fi.getProperty ("bpm", 120), 120)); scratch->s.ic.fo = juce::jmax (0.0, wa::num (fi.getProperty ("off", 0), 0)); scratch->s.ic.fn = juce::jmax (0.25, wa::num (fi.getProperty ("beats", 4), 4));
    scratch->fileKey = juce::jlimit (-1, 11, (int) wa::num (fi.getProperty ("key", -1), -1)); scratch->fileMinor = wa::num (fi.getProperty ("minor", false), 0) > 0.5; scratch->match = wa::num (fi.getProperty ("match", false), 0) > 0.5;
    scratch->soloInput = soloInput; scratch->setRoot = setRoot;
    wa::finish (*scratch);
    const juce::SpinLock::ScopedLockType l (cfgLock);
    if (pendingDirty && pending->setRoot && ! setRoot) { scratch->setRoot = true; } // not picked up yet
    std::swap (pending, scratch); pendingDirty = true; pendingFresh = pendingFresh || fresh;
}

void WAProcessor::syncParamsFromState (const juce::Array<juce::var>* only)
{
    const auto& specs = wa::paramSpecs(); known.resize (specs.size());
    std::vector<float> want (specs.size());
    { const juce::ScopedLock l (uiLock); const auto S = ui.getProperty ("state", {}); for (size_t i = 0; i < specs.size(); ++i) want[i] = specs[i].toHost (wa::getValue (S, specs[i], specs[i].min)); }
    for (size_t i = 0; i < specs.size(); ++i)
    {
        if (only != nullptr && ! only->contains (specs[i].path)) continue; // the host may just have moved it: the timer will tell
        auto* p = apvts.getParameter (specs[i].id);
        if (std::abs (raw[i]->load() - want[i]) > 1e-6f * (1 + std::abs (want[i])))
        {
            p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (want[i])); p->endChangeGesture();
        }
        known[i] = raw[i]->load();
    }
}

void WAProcessor::applyInput()
{
    const juce::ScopedLock l (uiLock);
    const double bpm = wa::num (ui.getProperty ("bpm", 72), 72); if (bpm >= 20 && bpm <= 400) pageBpm = bpm;
    listens = ui.getProperty ("src", "host").toString() == "host";
}

void WAProcessor::handleUiState (const juce::String& json, const juce::var& changes, bool fresh)
{
    auto v = juce::JSON::parse (json);
    if (! wa::validState (v.getProperty ("state", {}))) return;
    wa::fillMissing (v, initUi());
    bool root = true;
    {
        const juce::ScopedLock l (uiLock);
        if (const auto* ch = changes.getArray())
        {
            const auto old = ui.getProperty ("state", {}); auto S = v.getProperty ("state", {});
            for (const auto& s : wa::paramSpecs()) if (! ch->contains (s.path)) wa::setValue (S, s, wa::getValue (old, s, s.min));
            root = ch->contains ("g.root");
            if (! root) { auto g = S.getProperty ("g", {}); put (g, "root", old.getProperty ("g", {}).getProperty ("root", 57)); }
        }
        soloInput = (bool) v.getProperty ("solo", false); if (auto* o = v.getDynamicObject()) o->removeProperty ("solo"); // only while the menu is open
        ui = v;
    }
    applyInput();
    syncing = true; syncParamsFromState (changes.getArray()); pushToEngine (fresh, root); syncing = false;
}

void WAProcessor::timerCallback()
{
    const auto& specs = wa::paramSpecs();
    if (known.size() != specs.size()) return;
    for (auto [cc, id] : { std::pair<std::atomic<float>*, const char*> { &ccCutoff, "cutoff" }, { &ccReso, "reso" } })
    {
        const float v = cc->exchange (-1.0f);
        if (v >= 0) { auto* p = apvts.getParameter (id); p->setValueNotifyingHost (p->convertTo0to1 (v)); }
    }
    // host automation, a control surface: the engine already has the values, S and the page follow
    juce::Array<juce::var> diff; bool drawn = false;
    {
        const juce::ScopedLock l (uiLock); auto S = ui.getProperty ("state", {});
        for (size_t i = 0; i < specs.size(); ++i)
        {
            const float v = raw[i]->load(); if (juce::exactlyEqual (v, known[i])) continue;
            if (specs[i].path.endsWith (".arp"))
            {   // the host chose a figure: it replaces the one drawn on the page
                if (auto* ls = S.getProperty ("L", {}).getArray()) { auto& la = ls->getReference (specs[i].path[1] - '0'); if (la.getProperty ("ud", {}).isObject()) { put (la, "ud", {}); drawn = true; } }
            }
            known[i] = v; diff.add (juce::Array<juce::var> { specs[i].path, wa::setValue (S, specs[i], specs[i].fromHost (v)) });
        }
        const int n = playedNote.exchange (-1);
        if (n >= 0) { auto g = S.getProperty ("g", {}); put (g, "root", n); diff.add (juce::Array<juce::var> { juce::var ("g.root"), juce::var (n) }); }
    }
    if (! diff.isEmpty()) { auto o = obj(); put (o, "v", diff); postToUi ("pv", o); }
    if (drawn) pushToEngine (false, false);
}

juce::String WAProcessor::stateJson() const { const juce::ScopedLock l (uiLock); return juce::JSON::toString (ui, true); }

juce::var WAProcessor::restoreInfo() const
{
    auto o = obj();
    put (o, "json", stateJson()); put (o, "file", fileInfo());
    put (o, "kind", wrapperType == wrapperType_Standalone ? "app" : "synth");
    return o;
}

juce::var WAProcessor::takeMeters()
{
    const int n = meterFifo.getNumReady(), take = n - n % wa::WAEngine::mstride;
    if (take <= 0) return {};
    juce::Array<juce::var> a; a.ensureStorageAllocated (take);
    int s1, n1, s2, n2;
    meterFifo.prepareToRead (take, s1, n1, s2, n2);
    for (int i = 0; i < n1; ++i) a.add (meterBuf[(size_t) (s1 + i)]);
    for (int i = 0; i < n2; ++i) a.add (meterBuf[(size_t) (s2 + i)]);
    meterFifo.finishedRead (take);
    auto o = obj(); put (o, "data", a);
    return o;
}

juce::var WAProcessor::transportInfo() const
{
    auto o = obj();
    put (o, "bpm", curBpm.load()); put (o, "host", hostTempo.load()); put (o, "playing", hostPlaying.load()); put (o, "preview", preview.load()); put (o, "notes", notesSeen.load());
    return o;
}

void WAProcessor::postToUi (const juce::String& event, const juce::var& payload)
{
    const juce::ScopedLock l (outLock);
    if (outbox.size() > 200) outbox.erase (outbox.begin());
    outbox.emplace_back (event, payload);
}
std::vector<std::pair<juce::String, juce::var>> WAProcessor::takeUiMessages()
{
    const juce::ScopedLock l (outLock);
    std::vector<std::pair<juce::String, juce::var>> r; r.swap (outbox);
    return r;
}

void WAProcessor::handleNote (const juce::var& m)
{
    const int n = juce::jlimit (0, 127, (int) m.getProperty ("n", 60)), v = juce::jlimit (0, 127, juce::roundToInt ((double) m.getProperty ("v", 0.0) * 127));
    int s1, n1, s2, n2; keyFifo.prepareToWrite (1, s1, n1, s2, n2);
    if (n1 + n2 < 1) return;
    keyBuf[n1 > 0 ? s1 : s2] = n | (v << 7); keyFifo.finishedWrite (1);
}

//==============================================================================
juce::var WAProcessor::fileInfo() const
{
    if (! file.loaded()) return {};
    juce::var o; { const juce::ScopedLock l (uiLock); o = ui.getProperty ("fi", {}).clone(); }
    if (! o.isObject()) o = obj();
    put (o, "name", file.name()); put (o, "dur", file.seconds()); put (o, "pk", file.peaks());
    return o;
}
void WAProcessor::loadAudio (std::unique_ptr<juce::InputStream> in, const juce::String& name)
{
    juce::String error; bool ok; { const juce::ScopedLock l (uiLock); ok = file.load (std::move (in), name, curBpm.load(), error); }
    if (! ok) { postToUi ("toast", toast (error)); return; }
    const auto& a = file.analysis(); auto fi = obj();
    put (fi, "bpm", a.bpm); put (fi, "off", a.off); put (fi, "beats", a.beats); put (fi, "key", a.key); put (fi, "minor", a.minor); put (fi, "sure", a.sure); put (fi, "match", a.key >= 0);
    { const juce::ScopedLock l (uiLock); put (ui, "src", "file"); put (ui, "fi", fi); if (auto s = ui.getProperty ("state", {}); s.isObject()) put (s, "inp", juce::String()); }
    { const juce::ScopedLock l (uiLock); if (sr > 0) file.publish (sr); }
    applyInput(); pushToEngine (false, false);
    postToUi ("audioLoaded", fileInfo());
    if (file.shortened()) postToUi ("toast", toast ("Only the first minute of this file is used, and kept in the project"));
}
void WAProcessor::openAudioFile()
{
    chooser = std::make_unique<juce::FileChooser> ("Choose the input sound", juce::File::getSpecialLocation (juce::File::userMusicDirectory), "*.wav;*.aif;*.aiff;*.mp3;*.flac;*.ogg;*.m4a");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
    {
        const auto f = fc.getResult(); if (! f.existsAsFile()) return;
        loadAudio (f.createInputStream(), f.getFileName());
    });
}
void WAProcessor::dropAudioFile (const juce::var& m)
{
    juce::MemoryBlock data; bool ok; { juce::MemoryOutputStream out (data, false); ok = juce::Base64::convertFromBase64 (out, m.getProperty ("data", {}).toString()); }
    loadAudio (ok ? std::make_unique<juce::MemoryInputStream> (data, true) : nullptr, m.getProperty ("name", {}).toString());
}

//==============================================================================
juce::File WAProcessor::supportDir()
{
    auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    dir = dir.getChildFile ("Application Support");
   #endif
    return dir.getChildFile ("TripperMusic").getChildFile ("WaveAurora");
}
juce::File WAProcessor::presetsDir()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("TripperMusic").getChildFile ("WaveAurora").getChildFile ("Presets");
}
juce::var WAProcessor::loadSettings()
{
    const auto f = supportDir().getChildFile ("Settings.json");
    if (! f.existsAsFile() || f.getSize() > 100000) return obj();
    const auto v = juce::JSON::parse (f.loadFileAsString());
    return v.isObject() ? v : obj();
}
void WAProcessor::saveSetting (const juce::String& key, const juce::var& value)
{
    auto s = loadSettings(); put (s, key, value);
    supportDir().createDirectory(); supportDir().getChildFile ("Settings.json").replaceWithText (juce::JSON::toString (s));
}

void WAProcessor::sendPresetList()
{
    juce::Array<juce::var> names;
    auto files = presetsDir().findChildFiles (juce::File::findFiles, false, juce::String ("*") + kExt); files.sort();
    for (const auto& f : files) names.add (f.getFileNameWithoutExtension());
    auto o = obj(); put (o, "names", names); postToUi ("presetList", o);
}

void WAProcessor::handlePreset (const juce::String& t, const juce::var& m)
{
    const auto name = juce::File::createLegalFileName (m.getProperty ("name", {}).toString().trim()).substring (0, 40);
    const auto preset = presetsDir().getChildFile (name + kExt), docs = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);
    if (t == "presetList") sendPresetList();
    else if (t == "presetLoad")
    {
        auto o = obj(); put (o, "name", name); put (o, "data", preset.existsAsFile() && preset.getSize() < 2000000 ? juce::var (preset.loadFileAsString()) : juce::var());
        postToUi ("presetData", o);
    }
    else if (t == "presetSave" && name.isNotEmpty())
    {
        presetsDir().createDirectory(); const bool ok = preset.replaceWithText (m.getProperty ("data", {}).toString());
        if (! ok) postToUi ("toast", toast ("Can't write the preset in " + presetsDir().getFullPathName()));
        auto o = obj(); put (o, "ok", ok); postToUi ("presetSaved", o);
    }
    else if (t == "presetDelete" && name.isNotEmpty()) { preset.deleteFile(); postToUi ("presetSaved", obj()); }
    else if (t == "presetExport")
    {
        const auto data = m.getProperty ("data", {}).toString();
        chooser = std::make_unique<juce::FileChooser> ("Export the WaveAurora preset", docs.getChildFile ((name.isEmpty() ? juce::String ("preset") : name) + kExt), juce::String ("*") + kExt);
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this, data] (const juce::FileChooser& fc)
        {
            const auto f = fc.getResult(); if (f == juce::File()) return;
            postToUi ("toast", toast (f.replaceWithText (data) ? "Exported " + f.getFileName() : "Can't write " + f.getFullPathName()));
        });
    }
    else if (t == "presetImport")
    {
        chooser = std::make_unique<juce::FileChooser> ("Import a WaveAurora preset", docs, juce::String ("*") + kExt + ";*.json");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
        {
            const auto f = fc.getResult(); if (! f.existsAsFile() || f.getSize() > 2000000) return;
            auto o = obj(); put (o, "name", f.getFileName()); put (o, "data", f.loadFileAsString()); postToUi ("presetImported", o);
        });
    }
}

void WAProcessor::handleUiError (const juce::var& m)
{
    // script errors of the interface (old WebKit diagnostics)
    const auto f = supportDir().getChildFile ("ui-errors.txt"); f.getParentDirectory().createDirectory();
    if (f.getSize() < 200000)
        f.appendText (juce::Time::getCurrentTime().toString (true, true) + "  " + m.getProperty ("msg", {}).toString() + " (line " + m.getProperty ("line", {}).toString() + ")\n");
}

//==============================================================================
void WAProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::XmlElement x ("WaveAurora");
    x.setAttribute ("version", JucePlugin_VersionString); x.setAttribute ("editorScale", editorScale.load());
    x.setAttribute ("ui", stateJson());
    if (file.loaded()) { x.setAttribute ("audioName", file.name()); x.setAttribute ("audio", file.flac().toBase64Encoding()); }
    copyXmlToBinary (x, destData);
}
void WAProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto x = getXmlFromBinary (data, sizeInBytes);
    if (x == nullptr || ! x->hasTagName ("WaveAurora")) return;
    auto v = juce::JSON::parse (x->getStringAttribute ("ui"));
    if (! wa::validState (v.getProperty ("state", {}))) return;
    wa::fillMissing (v, initUi());
    { const juce::ScopedLock l (uiLock); file.clear();
    if (x->hasAttribute ("audio")) { juce::MemoryBlock mb; if (mb.fromBase64Encoding (x->getStringAttribute ("audio")) && file.restore (mb, x->getStringAttribute ("audioName")) && sr > 0) file.publish (sr); }
    ui = v; soloInput = false; }
    editorScale = x->getDoubleAttribute ("editorScale", 0.0);
    applyInput();
    syncing = true; syncParamsFromState(); pushToEngine (true, true); syncing = false;
    restorePending = true;
}

juce::AudioProcessorEditor* WAProcessor::createEditor() { return new WAEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new WAProcessor(); }
