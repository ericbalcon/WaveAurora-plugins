// The application (macOS, Windows): JUCE's standalone window, except that it opens the audio input only when
// "Audio input" is chosen in the page. JUCE's own application opens it at launch: macOS then asks for the microphone
// before showing the window, for an input that most sounds do not use.
#include "PluginProcessor.h"
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>

namespace
{
constexpr auto setupKey = "audioSetup";             // JUCE's: the audio devices, saved when the application quits
constexpr auto autoSetupKey = "autoAudioSetup";     // ours: the same, as chosen by this file and not by the user
constexpr auto inputKey = "lastAudioInput";
constexpr auto muteKey = "shouldMuteInput";         // JUCE's
constexpr auto outputAttr = "audioOutputDeviceName", inputAttr = "audioInputDeviceName", inChansAttr = "audioDeviceInChans";

class WAStandaloneApp final : public juce::JUCEApplication,
                              private juce::Timer
{
public:
    WAStandaloneApp()
    {
        // the same file as JUCE's own application
        juce::PropertiesFile::Options o;
        o.applicationName = getApplicationName(); o.filenameSuffix = ".settings"; o.osxLibrarySubFolder = "Application Support";
       #if JUCE_LINUX || JUCE_BSD
        o.folderName = "~/.config";
       #endif
        properties.setStorageParameters (o);
    }

    const juce::String getApplicationName() override { return JucePlugin_Name; }
    const juce::String getApplicationVersion() override { return JucePlugin_VersionString; }
    bool moreThanOneInstanceAllowed() override { return true; }

    void initialise (const juce::String&) override
    {
        if (juce::Desktop::getInstance().getDisplays().displays.isEmpty()) { quit(); return; }
        auto* settings = properties.getUserSettings();
        const bool chosenHere = prepareSetup (*settings);
        window = std::make_unique<juce::StandaloneFilterWindow> (getApplicationName(),
            juce::LookAndFeel::getDefaultLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId), settings, false);
        // unless the user changes it, the next launch looks for the default output again
        if (auto xml = window->getDeviceManager().createStateXml(); chosenHere && xml != nullptr) settings->setValue (autoSetupKey, xml.get());
        else settings->removeValue (autoSetupKey);
        window->setVisible (true);
        startTimerHz (5);
    }

    void shutdown() override
    {
        stopTimer();
        window = nullptr;
        properties.saveIfNeeded();
    }

    void systemRequestedQuit() override
    {
        if (window != nullptr) window->pluginHolder->savePluginState();
        if (juce::ModalComponentManager::getInstance()->cancelAllModalComponents())
            juce::Timer::callAfterDelay (100, [] { if (auto* app = juce::JUCEApplicationBase::getInstance()) app->systemRequestedQuit(); });
        else
            quit();
    }

private:
    /** Writes the devices to open at launch: an output and no input. True when the output is the system's default one,
        false when the user chose it. */
    static bool prepareSetup (juce::PropertySet& settings)
    {
        settings.setValue (muteKey, false); // nothing to mute, so no warning at the top of the window
        auto xml = settings.getXmlValue (setupKey);
        const auto ours = settings.getXmlValue (autoSetupKey);
        if (xml != nullptr && ! (ours != nullptr && xml->isEquivalentTo (ours.get(), true)))
        {
            const auto in = xml->getStringAttribute (inputAttr);
            if (in.isNotEmpty()) settings.setValue (inputKey, in);
            xml->removeAttribute (inputAttr); xml->removeAttribute (inChansAttr);
            if (xml->getStringAttribute (outputAttr).isNotEmpty()) { settings.setValue (setupKey, xml.get()); return false; }
        }
        juce::AudioDeviceManager probe;
        probe.initialiseWithDefaultDevices (0, 2);
        juce::XmlElement fresh ("DEVICESETUP");
        fresh.setAttribute ("deviceType", probe.getCurrentAudioDeviceType());
        fresh.setAttribute (outputAttr, probe.getAudioDeviceSetup().outputDeviceName);
        if (xml != nullptr) // the MIDI keyboards stay
            for (auto* m : xml->getChildWithTagNameIterator ("MIDIINPUT")) fresh.addChildElement (new juce::XmlElement (*m));
        settings.setValue (setupKey, &fresh);
        return true;
    }

    void timerCallback() override
    {
        auto* p = dynamic_cast<WAProcessor*> (window->getAudioProcessor()); // another one after "Reset to default state"
        const bool want = p != nullptr && p->listensToInput();
        if (want == listening) return;
        listening = want;
        want ? openInput() : closeInput();
    }

    void openInput()
    {
        auto& dm = window->getDeviceManager();
        const auto before = dm.getAudioDeviceSetup();
        auto* type = dm.getCurrentDeviceTypeObject();
        if (before.inputDeviceName.isNotEmpty() || type == nullptr) return; // the user has opened one already
        const auto names = type->getDeviceNames (true);
        const auto last = properties.getUserSettings()->getValue (inputKey);
        auto s = before;
        s.inputDeviceName = ! type->hasSeparateInputsAndOutputs() ? before.outputDeviceName
                          : names.contains (last) ? last : names[type->getDefaultDeviceIndex (true)];
        s.useDefaultInputChannels = true;
        if (s.inputDeviceName.isEmpty()) return;
        // muted until the user says otherwise: a microphone next to loudspeakers howls. The window shows why.
        window->pluginHolder->getMuteInputValue().setValue (true);
        if (dm.setAudioDeviceSetup (s, false).isNotEmpty())
        {
            window->pluginHolder->getMuteInputValue().setValue (false);
            dm.setAudioDeviceSetup (before, false); // these two devices do not work together: keep the sound
            return;
        }
        opened = true;
    }

    void closeInput()
    {
        if (! std::exchange (opened, false)) return;
        auto& dm = window->getDeviceManager();
        auto s = dm.getAudioDeviceSetup();
        s.inputDeviceName = {}; s.inputChannels.clear(); s.useDefaultInputChannels = true;
        dm.setAudioDeviceSetup (s, false);
        window->pluginHolder->getMuteInputValue().setValue (false);
    }

    juce::ApplicationProperties properties;
    std::unique_ptr<juce::StandaloneFilterWindow> window;
    bool listening = false, opened = false;
};
}

juce::JUCEApplicationBase* juce_CreateApplication();
juce::JUCEApplicationBase* juce_CreateApplication() { return new WAStandaloneApp(); }
