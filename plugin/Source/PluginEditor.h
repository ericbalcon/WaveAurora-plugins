#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

/** The interface is the WaveAurora web page (plugin/Resources/waveaurora.html) in a WebView.
    It never plays sound: it sends its state to the native engine and draws what the engine reports. */
class WAEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit WAEditor (WAProcessor&);
    ~WAEditor() override;
    void resized() override;
    void paint (juce::Graphics&) override;

private:
    juce::WebBrowserComponent::Options makeOptions();
    std::optional<juce::WebBrowserComponent::Resource> getResource (const juce::String& url);
    void timerCallback() override;
    void sendRestore();
    void setScale (double s);
    double fitScale() const;
    void emit (const juce::String& event, const juce::var& v);

    WAProcessor& proc;
    juce::WebBrowserComponent web;
    bool pageReady = false;
    int waitTicks = 0, tick = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WAEditor)
};
