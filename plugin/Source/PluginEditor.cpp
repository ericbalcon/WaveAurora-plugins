#include "PluginEditor.h"
#include "BinaryData.h"

namespace
{
// Fixed scales only: free resizing blurs the interface.
constexpr double kScales[] = { 0.5, 0.6, 0.7, 0.8, 0.9, 1.0, 1.1, 1.25 };
}

WAEditor::WAEditor (WAProcessor& p)
    : AudioProcessorEditor (p), proc (p), web (makeOptions())
{
    setOpaque (true);
    addAndMakeVisible (web);
    // saved scale of the project, else the last size chosen, else the largest fixed scale that fits (max 100 %)
    const double fit = fitScale();
    double s = proc.editorScale.load();
    if (s < 0.45 || s > fit + 0.001)
    {
        const double last = (double) WAProcessor::loadSettings().getProperty ("editorScale", 1.0);
        const double want = last >= 0.45 ? last : 1.0; double best = kScales[0];
        for (double c : kScales) if (c <= juce::jmin (want, fit) + 0.001) best = c;
        s = best;
    }
    setResizable (false, false);
    setSize ((int) std::lround (WAProcessor::nativeW * s), (int) std::lround (WAProcessor::nativeH * s));
    // load the page only once the WebView has its size (old macOS WebKit may lay it out at 0 x 0 otherwise)
    web.goToURL (juce::WebBrowserComponent::getResourceProviderRoot());
    startTimerHz (30);
}

WAEditor::~WAEditor() { stopTimer(); }

void WAEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colour (0xffd3d5d8)); }

void WAEditor::resized()
{
    web.setBounds (getLocalBounds());
    proc.editorScale = getWidth() / (double) WAProcessor::nativeW;
}

juce::WebBrowserComponent::Options WAEditor::makeOptions()
{
    using Options = juce::WebBrowserComponent::Options;
    auto pr = [this] (const juce::String& t) { return [this, t] (const juce::var& m) { proc.handlePreset (t, m); }; };
    return Options {}
        .withBackend (Options::Backend::webview2)
        .withWinWebView2Options (Options::WinWebView2 {}
                                     .withUserDataFolder (juce::File::getSpecialLocation (juce::File::tempDirectory)
                                                              .getChildFile ("WaveAurora_WebView2_" JucePlugin_VersionString))) // one folder per version
        .withNativeIntegrationEnabled()
        .withKeepPageLoadedWhenBrowserIsHidden()
        .withResourceProvider ([this] (const juce::String& url) { return getResource (url); })
        .withEventListener ("hello", [this] (const juce::var&) { pageReady = true; proc.pageLoaded = true; sendRestore(); })
        .withEventListener ("uiState", [this] (const juce::var& m) { proc.handleUiState (m.getProperty ("json", {}).toString(), m.getProperty ("ch", {}), (bool) m.getProperty ("fresh", false)); })
        .withEventListener ("trig", [this] (const juce::var&) { proc.fireTrigger(); })
        .withEventListener ("note", [this] (const juce::var& m) { proc.handleNote (m); })
        .withEventListener ("preview", [this] (const juce::var& m) { proc.setPreview ((bool) m.getProperty ("on", false)); })
        .withEventListener ("scale", [this] (const juce::var& m) { setScale ((double) m.getProperty ("v", 1.0)); })
        .withEventListener ("audioOpen", [this] (const juce::var&) { proc.openAudioFile(); })
        .withEventListener ("audioDrop", [this] (const juce::var& m) { proc.dropAudioFile (m); })
        .withEventListener ("uiError", [this] (const juce::var& m) { proc.handleUiError (m); })
        .withEventListener ("presetList", pr ("presetList"))
        .withEventListener ("presetLoad", pr ("presetLoad"))
        .withEventListener ("presetSave", pr ("presetSave"))
        .withEventListener ("presetDelete", pr ("presetDelete"))
        .withEventListener ("presetExport", pr ("presetExport"))
        .withEventListener ("presetImport", pr ("presetImport"));
}

std::optional<juce::WebBrowserComponent::Resource> WAEditor::getResource (const juce::String& url)
{
    const auto path = url.fromFirstOccurrenceOf (juce::WebBrowserComponent::getResourceProviderRoot(), false, false);
    if (path.isEmpty() || path == "/" || path == "index.html" || path == "/index.html" || url == "/")
    {
        const auto* bytes = reinterpret_cast<const std::byte*> (BinaryData::waveaurora_html);
        return juce::WebBrowserComponent::Resource { std::vector<std::byte> (bytes, bytes + BinaryData::waveaurora_htmlSize), "text/html" };
    }
    return std::nullopt;
}

void WAEditor::emit (const juce::String& event, const juce::var& v)
{
    if (! v.isVoid()) web.emitEventIfBrowserIsVisible (event, v);
}

double WAEditor::fitScale() const
{
    auto& displays = juce::Desktop::getInstance().getDisplays();
    const auto* d = isShowing() ? displays.getDisplayForRect (getScreenBounds()) : displays.getPrimaryDisplay();
    const auto area = d != nullptr ? d->userBounds.toNearestInt() : juce::Rectangle<int> (0, 0, 1920, 1080);
    return juce::jmin ((area.getWidth() - 20) / (double) WAProcessor::nativeW, (area.getHeight() - 90) / (double) WAProcessor::nativeH);
}

void WAEditor::setScale (double s)
{
    double best = kScales[0]; for (double c : kScales) if (std::abs (c - s) < std::abs (best - s)) best = c;
    WAProcessor::saveSetting ("editorScale", best);
    setSize ((int) std::lround (WAProcessor::nativeW * best), (int) std::lround (WAProcessor::nativeH * best));
}

void WAEditor::sendRestore()
{
    auto r = proc.restoreInfo(); r.getDynamicObject()->setProperty ("scale", proc.editorScale.load());
    emit ("restore", r);
    emit ("transport", proc.transportInfo());
}

void WAEditor::timerCallback()
{
    if (! pageReady)
    {
        // no 'hello' after 4 s: load the page again (at most 3 times)
        if (++waitTicks % 120 == 0 && waitTicks <= 360)
            web.goToURL (juce::WebBrowserComponent::getResourceProviderRoot());
        proc.takeMeters(); // keep the FIFO moving
        return;
    }
    if (proc.restorePending.exchange (false)) sendRestore();
    for (const auto& m : proc.takeUiMessages()) emit (m.first, m.second);
    emit ("meter", proc.takeMeters());
    if (++tick % 3 == 0) emit ("transport", proc.transportInfo());
}
