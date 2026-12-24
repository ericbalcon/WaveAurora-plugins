#pragma once
// The user's own audio file as the input sound: read, analysed (tempo, first beat, key), kept in the project as FLAC and
// handed to the engine at its sample rate. The built-in input sounds are played by the engine itself (WAInput).
#include "WAEngine.h"
#include <juce_audio_formats/juce_audio_formats.h>

namespace wa
{
class UserFile
{
public:
    static constexpr double maxSeconds = 60;    // what a project keeps

    // ---- message thread
    bool load (std::unique_ptr<juce::InputStream> in, const juce::String& name, double nearBpm, juce::String& error);
    bool restore (const juce::MemoryBlock& flac, const juce::String& name);
    void clear() { sound.setSize (0, 0); data.reset(); fileName = {}; }
    bool loaded() const { return sound.getNumSamples() > 0; }
    bool shortened() const { return cut; }      // longer than maxSeconds
    const juce::String& name() const { return fileName; }
    const juce::MemoryBlock& flac() const { return data; }
    const Analysis& analysis() const { return found; }
    juce::var peaks() const;                    // 832 values for the page's drawing
    double seconds() const { return sound.getNumSamples() / rate; }
    void publish (double sampleRate);           // the sound for the engine, at its rate

    // ---- audio thread
    /** Gives the engine a new sound when there is one. Never waits, never frees. */
    void pull (WAFile& f);

private:
    bool decode (std::unique_ptr<juce::InputStream> in);
    juce::AudioBuffer<float> sound; double rate = 44100; bool cut = false;
    juce::String fileName; juce::MemoryBlock data; Analysis found;
    juce::SpinLock lock; bool fresh = false;
    std::unique_ptr<FileAudio> next, playing;   // next: also the old sound, on its way back to the message thread
};
} // namespace wa
