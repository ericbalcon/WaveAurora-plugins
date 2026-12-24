#include "WAUserFile.h"
#include <cmath>

namespace wa
{
bool UserFile::decode (std::unique_ptr<juce::InputStream> in)
{
    if (in == nullptr) return false;
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    const std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (std::move (in)));
    if (r == nullptr || r->sampleRate < 8000 || r->numChannels < 1 || r->lengthInSamples < 2048) return false;
    const int n = (int) std::min (r->lengthInSamples, (juce::int64) (maxSeconds * r->sampleRate));
    juce::AudioBuffer<float> a (2, n); a.clear();
    if (! r->read (&a, 0, n, 0, true, true)) return false;
    if (r->numChannels == 1) a.copyFrom (1, 0, a, 0, 0, n);
    sound = std::move (a); rate = r->sampleRate; cut = r->lengthInSamples > n;
    return true;
}

bool UserFile::load (std::unique_ptr<juce::InputStream> in, const juce::String& name, double nearBpm, juce::String& error)
{
    if (! decode (std::move (in))) { error = "This audio file can't be read"; return false; }
    fileName = name; data.reset();
    {
        juce::FlacAudioFormat f; std::unique_ptr<juce::OutputStream> out = std::make_unique<juce::MemoryOutputStream> (data, false);
        const auto w = f.createWriterFor (out, juce::AudioFormatWriterOptions {}.withSampleRate (rate).withNumChannels (2).withBitsPerSample (16).withQualityOptionIndex (5));
        if (w == nullptr || ! w->writeFromAudioSampleBuffer (sound, 0, sound.getNumSamples())) { data.reset(); error = "This audio file can't be kept with the project"; return false; }
    }
    const int n = sound.getNumSamples(); const float *l = sound.getReadPointer (0), *r = sound.getReadPointer (1);
    found = waAnalyse (std::vector<float> (l, l + n), std::vector<float> (r, r + n), rate, nearBpm);
    return true;
}

bool UserFile::restore (const juce::MemoryBlock& flac, const juce::String& name)
{
    if (! decode (std::make_unique<juce::MemoryInputStream> (flac, false))) return false;
    data = flac; fileName = name; return true;
}

juce::var UserFile::peaks() const
{
    juce::Array<juce::var> o; const int n = sound.getNumSamples(); if (n < 1) return o;
    const double w = n / 832.0;
    for (int i = 0; i < 832; ++i)
    {
        const int a = (int) std::floor (i * w), len = juce::jmax (1, juce::jmin (n, (int) std::ceil ((i + 1) * w)) - a);
        o.add (juce::roundToInt (1000 * juce::jmax (sound.getMagnitude (0, a, len), sound.getMagnitude (1, a, len))) / 1000.0);
    }
    return o;
}

void UserFile::publish (double sampleRate)
{
    if (! loaded() || sampleRate < 1000) return;
    auto f = std::make_unique<FileAudio>(); f->rate = sampleRate;
    const int n = sound.getNumSamples(), m = juce::exactlyEqual (rate, sampleRate) ? n : juce::jmax (32, juce::roundToInt (n * sampleRate / rate));
    for (int c = 0; c < 2; ++c)
    {
        auto& d = c == 0 ? f->l : f->r; const float* s = sound.getReadPointer (c); d.assign ((size_t) m, 0.0f);
        if (m == n) { std::copy (s, s + n, d.begin()); continue; }
        // the resampler is late by its latency: feed it silence at the end and drop the start
        const double ratio = rate / sampleRate; juce::WindowedSincInterpolator q; const int late = juce::roundToInt (q.getBaseLatency() / ratio);
        std::vector<float> in (s, s + n), out ((size_t) (m + late)); in.resize ((size_t) (std::ceil ((m + late) * ratio) + 512), 0.0f);
        q.process (ratio, in.data(), out.data(), m + late); std::copy (out.begin() + late, out.end(), d.begin());
    }
    f->m.resize ((size_t) m); for (size_t i = 0; i < f->m.size(); ++i) f->m[i] = f->l[i] + f->r[i];
    const juce::SpinLock::ScopedLockType g (lock);
    std::swap (next, f); fresh = true;          // what was there is freed here, off the audio thread
}

void UserFile::pull (WAFile& file)
{
    const juce::SpinLock::ScopedTryLockType g (lock);
    if (! g.isLocked() || ! fresh) return;
    fresh = false; std::swap (next, playing); file.load (playing.get());
}
} // namespace wa
