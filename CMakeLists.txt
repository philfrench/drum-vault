cmake_minimum_required(VERSION 3.22)

# The build number comes from GitHub Actions; it is the "N" in version 0.N and is what the updater compares.
if(DEFINED ENV{GITHUB_RUN_NUMBER})
    set(DV_BUILD_NUMBER $ENV{GITHUB_RUN_NUMBER})
else()
    set(DV_BUILD_NUMBER 0)
endif()

project(DrumVault VERSION 0.${DV_BUILD_NUMBER})

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Universal binary isn't needed: Drum Vault is for Apple Silicon Macs.
if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "" FORCE)
endif()
set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "")

# Use a local JUCE checkout if JUCE_DIR is given, otherwise download it.
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    set(DV_FORMATS AU Standalone)
else()
    set(DV_FORMATS Standalone)   # Linux/Windows builds are only used to check the code compiles
endif()

juce_add_plugin(DrumVault
    PRODUCT_NAME "Drum Vault"
    COMPANY_NAME "Phil French"
    BUNDLE_ID com.philfrench.drumvault
    PLUGIN_MANUFACTURER_CODE Phfr
    PLUGIN_CODE Drvt
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    COPY_PLUGIN_AFTER_BUILD FALSE
    FORMATS ${DV_FORMATS})

target_sources(DrumVault PRIVATE
    Source/Grooves.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Updater.cpp
    Source/AUList.cpp
    Source/MidiLibrary.cpp)

target_compile_definitions(DrumVault PUBLIC
    DV_BUILD_NUMBER=${DV_BUILD_NUMBER}
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_PLUGINHOST_AU=1
    JUCE_PLUGINHOST_VST3=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(DrumVault
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Optional checks: cmake -DDV_TESTS=ON, then run DrumVaultTests
option(DV_TESTS "Build the Drum Vault checks" OFF)
if(DV_TESTS)
    juce_add_console_app(DrumVaultTests PRODUCT_NAME "DrumVaultTests")
    target_sources(DrumVaultTests PRIVATE tests/ProcessorTest.cpp Source/Grooves.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/Updater.cpp Source/AUList.cpp Source/MidiLibrary.cpp)
    target_compile_definitions(DrumVaultTests PRIVATE DV_BUILD_NUMBER=${DV_BUILD_NUMBER} JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_PLUGINHOST_AU=1 JUCE_PLUGINHOST_VST3=0 JucePlugin_Name="Drum\ Vault" JUCE_STANDALONE_APPLICATION=1)
    target_link_libraries(DrumVaultTests PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_recommended_config_flags)
endif()

# The kit stack, stress-tested with a stand-in plugin that can be slow, missing or busy
if(DV_TESTS)
    juce_add_console_app(DrumVaultHostingTests PRODUCT_NAME "DrumVaultHostingTests")
    target_sources(DrumVaultHostingTests PRIVATE tests/HostingTest.cpp Source/Grooves.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/Updater.cpp Source/AUList.cpp Source/MidiLibrary.cpp)
    target_compile_definitions(DrumVaultHostingTests PRIVATE DV_BUILD_NUMBER=${DV_BUILD_NUMBER} JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_PLUGINHOST_AU=1 JUCE_PLUGINHOST_VST3=0 JUCE_MODAL_LOOPS_PERMITTED=1 JucePlugin_Name="Drum\ Vault" JUCE_STANDALONE_APPLICATION=1)
    target_link_libraries(DrumVaultHostingTests PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_recommended_config_flags)

    juce_add_console_app(DrumVaultScreenshot PRODUCT_NAME "DrumVaultScreenshot")
    target_sources(DrumVaultScreenshot PRIVATE tests/Screenshot.cpp Source/Grooves.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/Updater.cpp Source/AUList.cpp Source/MidiLibrary.cpp)
    target_compile_definitions(DrumVaultScreenshot PRIVATE DV_BUILD_NUMBER=${DV_BUILD_NUMBER} JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_PLUGINHOST_AU=1 JUCE_PLUGINHOST_VST3=0 JUCE_MODAL_LOOPS_PERMITTED=1 JucePlugin_Name="Drum\ Vault" JUCE_STANDALONE_APPLICATION=1)
    target_link_libraries(DrumVaultScreenshot PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_recommended_config_flags)
endif()
