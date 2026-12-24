#pragma once
#include "WAEngine.h"
#include "WAState.h"
#include "WAUserFile.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>

/** WaveAurora: the sound comes only from the native engine (wa::WAEngine, a port of web/src/dsp.js).
    The interface (the web page in a WebView) edits the state S (layers, curves, FX, globals) and draws what the
    engine reports. It never plays audio itself. */
class WAProcessor : public juce::AudioProcessor,
                    private juce::VST3ClientExtensions,
                    private juce::Timer
{
public:
    WAProcessor();
    ~WAProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override { pendingReset = true; }
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    using juce::AudioProcessor::processBlockBypassed;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;
    juce::VST3ClientExtensions* getVST3ClientExtensions() override { return this; }

    // ---- interface bridge (message thread)
    /** Event uiState. changes: the paths ("L0.cut") the page changed since its last message; anything else keeps the
        plug-in's own value, so that an edit on the page never undoes the host's automation. Void: take everything. */
    void handleUiState (const juce::String& json, const juce::var& changes, bool fresh);
    void handlePreset (const juce::String& type, const juce::var& m);
    void handleUiError (const juce::var& m);
    void handleNote (const juce::var& m);            // computer keys: {n, v}, v = 0 releases
    void openAudioFile();
    void dropAudioFile (const juce::var& m);         // {name, data: base64}
    void setPreview (bool on) { preview = on; }      // the page's PLAY button, when the host's transport is stopped
    void fireTrigger() { pendingTrig = true; }
    juce::var restoreInfo() const;                   // what the page gets after 'hello'
    juce::var takeMeters();                          // meter blocks since the last call (void when none)
    juce::var transportInfo() const;
    void postToUi (const juce::String& event, const juce::var& payload);
    std::vector<std::pair<juce::String, juce::var>> takeUiMessages();
    std::atomic<bool> restorePending { false };
    std::atomic<bool> pageLoaded { false };    // the page has said hello
    bool listensToInput() const { return listens.load(); } // the side chain, or the audio input of the application

    std::atomic<double> editorScale { 0.0 };   // saved with the project
    static constexpr int nativeW = 1600, nativeH = 900;

    static juce::File supportDir();            // ~/Library/Application Support/TripperMusic/WaveAurora (Win: %APPDATA%)
    static juce::File presetsDir();            // Documents/TripperMusic/WaveAurora/Presets
    static juce::var loadSettings();
    static void saveSetting (const juce::String& key, const juce::var& value);

    // tests
    juce::AudioProcessorValueTreeState& params() { return apvts; }
    juce::String stateJson() const;
    void pollHostChanges() { timerCallback(); }   // what the 30 Hz timer does

private:
    static BusesProperties buses();
    bool getPluginHasMainInput() const override { return false; }   // the input is a side chain
    void timerCallback() override;
    void pushToEngine (bool fresh, bool setRoot);     // compile S and hand it to the audio thread
    void syncParamsFromState (const juce::Array<juce::var>* only = nullptr);   // S -> host parameters; only: these paths
    void applyInput();                                // ui.src, ui.bpm, ui.fi -> input sound, tempo
    void midiMessage (const juce::MidiMessage&);      // audio thread
    void sendPresetList();
    void loadAudio (std::unique_ptr<juce::InputStream> in, const juce::String& name);
    juce::var fileInfo() const;                       // the user's file for the page: name, tempo, key, drawing

    juce::AudioProcessorValueTreeState apvts;
    std::vector<std::atomic<float>*> raw;
    std::vector<float> known;                         // values S has: anything else comes from the host. message thread
    std::vector<float> live;                          // values the engine has. audio thread

    // the page's state {state: S, sel, tab, cur, src, bpm, fi: {bpm, off, beats, key, minor, match}}; under uiLock
    juce::var ui; bool soloInput = false;
    mutable juce::CriticalSection uiLock;

    std::unique_ptr<wa::WAEngine> engine;
    double sr = 0; int blockSize = 512;
    juce::SpinLock cfgLock;
    std::unique_ptr<wa::Live> pending { new wa::Live() }, scratch { new wa::Live() }, work { new wa::Live() };
    bool pendingDirty = false, pendingFresh = false;

    std::atomic<bool> syncing { false };              // knobs and curves of a new state reach the engine together
    std::atomic<bool> pendingTrig { false }, pendingReset { false }, preview { false };
    std::atomic<double> pageBpm { 120.0 }, curBpm { 120.0 };
    std::atomic<bool> hostTempo { false }, hostPlaying { false };
    std::atomic<bool> listens { true };                // to the side chain / audio input
    std::atomic<int> playedNote { -1 }; std::atomic<float> ccCutoff { -1 }, ccReso { -1 };
    std::atomic<int> notesSeen { 0 };
    bool wasPlaying = false, pedal = false, heldByPedal[128] {};   // audio thread
    std::vector<float> inL, inR, outL, outR;
    juce::AbstractFifo keyFifo { 256 }; int keyBuf[256] {};        // computer keys, page -> audio thread

    wa::UserFile file;
    juce::AbstractFifo meterFifo { 8192 };
    std::vector<float> meterBuf = std::vector<float> (8192);
    juce::CriticalSection outLock; std::vector<std::pair<juce::String, juce::var>> outbox;
    std::unique_ptr<juce::FileChooser> chooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WAProcessor)
};
