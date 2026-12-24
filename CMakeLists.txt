cmake_minimum_required(VERSION 3.22)

# macOS: Intel builds must load on 10.13+ (the arm64 slice is 11.0 by nature). Set BEFORE project(),
# never raise it: an 11.0 target gives "OpenAComponent: result: -1" in Logic on Catalina.
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")

# Bump VERSION at every release: Logic then revalidates only this plug-in (never delete the AU caches).
project(WAVEAURORA VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# JUCE 8.0.15 (or a local checkout with -DWAVEAURORA_JUCE_DIR=...)
set(WAVEAURORA_JUCE_DIR "" CACHE PATH "Local JUCE checkout (empty: download JUCE 8.0.15)")
if(WAVEAURORA_JUCE_DIR)
    add_subdirectory(${WAVEAURORA_JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.15
        GIT_SHALLOW    ON)
    FetchContent_MakeAvailable(JUCE)
endif()

# waveaurora.html: the interface, made by tools/build.py. init_state.json: the start-up sound, so that a new
# instance sounds right before its editor is ever opened.
juce_add_binary_data(WaveAuroraData SOURCES
    plugin/Resources/waveaurora.html plugin/Resources/init_state.json)
set_target_properties(WaveAuroraData PROPERTIES POSITION_INDEPENDENT_CODE ON)

set(WA_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND WA_FORMATS AU)
endif()

# An instrument played by MIDI, that can listen to a side chain. Codes: never change them after a release.
# Trip is Eric's manufacturer code for the Wave plug-ins.
juce_add_plugin(WaveAurora
    COMPANY_NAME              "Eric Tripper"
    COMPANY_WEBSITE           "https://erictrippermusic.com"
    BUNDLE_ID                 com.trippermusic.waveaurora
    PLUGIN_MANUFACTURER_CODE  Trip
    PLUGIN_CODE               Waur
    PRODUCT_NAME              "WaveAurora"
    PLUGIN_NAME               "WaveAurora"
    ICON_BIG                  "${CMAKE_CURRENT_SOURCE_DIR}/plugin/Resources/icon.png"
    DESCRIPTION               "Nordic choir and soundscape synthesizer"
    FORMATS                   ${WA_FORMATS}
    IS_SYNTH                  TRUE
    NEEDS_MIDI_INPUT          TRUE
    NEEDS_MIDI_OUTPUT         FALSE
    IS_MIDI_EFFECT            FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    NEEDS_WEB_BROWSER         TRUE
    NEEDS_WEBVIEW2            TRUE
    COPY_PLUGIN_AFTER_BUILD   FALSE
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "WaveAurora can make its voices follow the sound of your audio input."
    VST3_CATEGORIES           Instrument Synth
    AU_MAIN_TYPE              kAudioUnitType_MusicDevice)
target_sources(WaveAurora PRIVATE
    plugin/Source/WAEngine.cpp
    plugin/Source/WAEngineGen.cpp
    plugin/Source/WATables.cpp
    plugin/Source/TNTape.cpp
    plugin/Source/TNSky.cpp
    plugin/Source/WAState.cpp
    plugin/Source/WAUserFile.cpp
    plugin/Source/PluginProcessor.cpp
    plugin/Source/PluginEditor.cpp)
target_sources(WaveAurora_Standalone PRIVATE plugin/Source/StandaloneApp.cpp)
target_include_directories(WaveAurora PRIVATE plugin/Source)
target_compile_definitions(WaveAurora PUBLIC
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_WEB_BROWSER=1
    JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1
    JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1)
if(MSVC)
    target_compile_options(WaveAurora PRIVATE /utf-8)
else()
    # the engine is a translation of web/src/*.js: its exact compares and its names are the page's
    set_source_files_properties(plugin/Source/WAEngine.cpp plugin/Source/WAEngineGen.cpp plugin/Source/WATables.cpp plugin/Source/TNTape.cpp plugin/Source/TNSky.cpp PROPERTIES COMPILE_OPTIONS
        "-Wno-float-equal;-Wno-sign-conversion;-Wno-conversion;-Wno-shadow;-Wno-misleading-indentation;-Wno-unknown-warning-option;-Wno-implicit-float-conversion;-Wno-unused-but-set-variable")
    set_source_files_properties(plugin/Source/WAState.cpp plugin/Source/WAUserFile.cpp plugin/Source/PluginEditor.cpp PROPERTIES COMPILE_OPTIONS "-Wno-float-equal")
endif()
target_link_libraries(WaveAurora
    PRIVATE
        WaveAuroraData
        juce::juce_audio_utils
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Host-side test (CI / local): the processor driven like a DAW does, without editor or audio device
option(WAVEAURORA_HOST_TEST "Build tests/host_test.cpp against the plug-in code" OFF)
if(WAVEAURORA_HOST_TEST)
    add_executable(WaveAuroraHostTest tests/host_test.cpp)
    target_link_libraries(WaveAuroraHostTest PRIVATE WaveAurora)
    target_include_directories(WaveAuroraHostTest PRIVATE $<TARGET_PROPERTY:WaveAurora,INCLUDE_DIRECTORIES>)
    target_compile_definitions(WaveAuroraHostTest PRIVATE $<TARGET_PROPERTY:WaveAurora,COMPILE_DEFINITIONS>)
endif()

# macOS CI: hosts the installed AU and VST3 binaries like a DAW does (tests/plugin_host.cpp)
option(WAVEAURORA_PLUGIN_HOST "Build tests/plugin_host.cpp (AU + VST3 hosting)" OFF)
if(WAVEAURORA_PLUGIN_HOST)
    juce_add_console_app(WaveAuroraPluginHost PRODUCT_NAME "WaveAuroraPluginHost")
    target_sources(WaveAuroraPluginHost PRIVATE tests/plugin_host.cpp)
    target_compile_definitions(WaveAuroraPluginHost PRIVATE $<$<PLATFORM_ID:Darwin>:JUCE_PLUGINHOST_AU=1> JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(WaveAuroraPluginHost PRIVATE juce::juce_audio_processors juce::juce_gui_extra juce::juce_recommended_config_flags)
    if(APPLE)
        target_link_libraries(WaveAuroraPluginHost PRIVATE "-framework CoreAudioKit" "-framework AudioToolbox")
    endif()
endif()
