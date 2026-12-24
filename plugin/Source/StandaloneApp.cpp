// The application (macOS, Windows): JUCE's standalone window, except that it opens the audio input only when
// "Audio input" is chosen in the page, and starts the audio after the window. JUCE's own application opens the input at
// launch: macOS then asks for the microphone before any window, for an input that most sounds do not use.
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
        // The window first, the audio a moment later: macOS asks for the microphone, and waits for the answer, even to play
        // through a device that merely has inputs (an audio interface). The page itself needs
        // this thread to load, so the audio also waits for it.
        wanted = findSetup (*settings);
        const juce::XmlElement none ("DEVICESETUP");
        settings->setValue (setupKey, &none);
        window = std::make_unique<juce::StandaloneFilterWindow> (getApplicationName(),
            juce::LookAndFeel::getDefaultLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId), settings, false);
        settings->setValue (setupKey, wanted.get());
        window->setVisible (true);
        startTimerHz (5);
    }

    void shutdown() override
    {
        stopTimer();
        window = nullptr;
        if (wanted != nullptr) properties.getUserSettings()->setValue (setupKey, wanted.get()); // closed before the audio started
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
    /** The devices to open at launch: an output and no input. The output is the one the user chose, else the system's. */
    std::unique_ptr<juce::XmlElement> findSetup (juce::PropertySet& settings)
    {
        settings.setValue (muteKey, false); // nothing to mute, so no warning at the top of the window
        auto xml = settings.getXmlValue (setupKey);
        const auto ours = settings.getXmlValue (autoSetupKey);
        if (xml != nullptr && ! (ours != nullptr && xml->isEquivalentTo (ours.get(), true)))
        {
            const auto in = xml->getStringAttribute (inputAttr);
            if (in.isNotEmpty()) settings.setValue (inputKey, in);
            xml->removeAttribute (inputAttr); xml->removeAttribute (inChansAttr);
            if (xml->getStringAttribute (outputAttr).isNotEmpty()) { chosenByUser = true; settings.removeValue (autoSetupKey); return xml; }
        }
        auto fresh = std::make_unique<juce::XmlElement> ("DEVICESETUP");
        juce::AudioDeviceManager probe; // lists the devices without opening one
        for (auto* type : probe.getAvailableDeviceTypes())
        {
            const auto names = type->getDeviceNames (false);
            if (names.isEmpty()) continue;
            fresh->setAttribute ("deviceType", type->getTypeName());
            fresh->setAttribute (outputAttr, names[juce::jmax (0, type->getDefaultDeviceIndex (false))]);
            break;
        }
        if (xml != nullptr) // the MIDI keyboards stay
            for (auto* m : xml->getChildWithTagNameIterator ("MIDIINPUT")) fresh->addChildElement (new juce::XmlElement (*m));
        settings.setValue (autoSetupKey, fresh.get());
        return fresh;
    }

    void startAudio()
    {
        auto* settings = properties.getUserSettings();
        wanted = nullptr;
        settings->setValue ("pageLoaded", loadedAt > 0); // for the build's checks
        properties.saveIfNeeded();                       // now: a question of macOS may hold what follows
        window->pluginHolder->reloadAudioDeviceState (true, {}, nullptr);
        // unless the user changes it, the next launch looks for the system's output again
        if (auto xml = window->getDeviceManager().createStateXml(); ! chosenByUser && xml != nullptr)
            for (auto* key : { setupKey, autoSetupKey }) settings->setValue (key, xml.get()); // both now: a crash must not look like a choice
    }

    void timerCallback() override
    {
        auto* p = dynamic_cast<WAProcessor*> (window->getAudioProcessor()); // another one after "Reset to default state"
        if (wanted != nullptr)
        {   // a second after the page has loaded, for its pictures; after ten seconds in any case
            ++ticks;
            if (loadedAt == 0 && p != nullptr && p->pageLoaded.load()) loadedAt = ticks;
            if (ticks >= 50 || (loadedAt > 0 && ticks >= loadedAt + 5)) startAudio();
            return;
        }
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
    std::unique_ptr<juce::XmlElement> wanted; // until the audio starts
    int ticks = 0, loadedAt = 0;
    bool chosenByUser = false, listening = false, opened = false;
};
}

juce::JUCEApplicationBase* juce_CreateApplication();
juce::JUCEApplicationBase* juce_CreateApplication() { return new WAStandaloneApp(); }
