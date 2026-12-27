cmake_minimum_required(VERSION 3.22)
cmake_policy(SET CMP0141 NEW)
set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "Embedded")
project(Larus VERSION 1.0.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Add JUCE 8 (uses local third_party/JUCE if present, otherwise fetches JUCE 8 automatically via FetchContent!)
if(EXISTS "${CMAKE_SOURCE_DIR}/third_party/JUCE/CMakeLists.txt")
    add_subdirectory(third_party/JUCE)
else()
    include(FetchContent)
    message(STATUS "Larus: third_party/JUCE not found locally — fetching JUCE 8.0.6 via FetchContent...")
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.6
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

# Configure clean-room FST VST2 headers so JUCE builds VST2/VSTi (.dll) alongside VST3 & Standalone
set(LARUS_FORMATS VST3 Standalone)
if(EXISTS "${CMAKE_SOURCE_DIR}/third_party/FST/fst/aeffectx.h")
    file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/vst2_sdk/pluginterfaces/vst2.x")
    file(COPY
        "${CMAKE_SOURCE_DIR}/third_party/FST/fst/aeffect.h"
        "${CMAKE_SOURCE_DIR}/third_party/FST/fst/aeffectx.h"
        "${CMAKE_SOURCE_DIR}/third_party/FST/fst/fst.h"
        DESTINATION "${CMAKE_BINARY_DIR}/vst2_sdk/pluginterfaces/vst2.x"
    )
    juce_set_vst2_sdk_path("${CMAKE_BINARY_DIR}/vst2_sdk")
    list(APPEND LARUS_FORMATS VST)
    message(STATUS "Larus: VST2 (VSTi) support ENABLED via FST headers")
else()
    message(WARNING "Larus: FST headers not found; building VST3 and Standalone only")
endif()

juce_add_plugin(Larus
    COMPANY_NAME "Larus Audio"
    BUNDLE_ID "com.larusaudio.larus"
    PLUGIN_MANUFACTURER_CODE Lrus
    PLUGIN_CODE Lsyn
    FORMATS ${LARUS_FORMATS}
    PRODUCT_NAME "Larus"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST2_CATEGORY kPlugCategSynth
    VST3_CATEGORIES Instrument Synth
)

set(LARUS_CORE_SOURCES
    Source/DSP/Parameters.h
    Source/DSP/SynthModelProfiles.h
    Source/DSP/AudioAnalyzer.h
    Source/DSP/WavetableBank.h
    Source/DSP/WavetableBank.cpp
    Source/DSP/WavetableOscillator.h
    Source/DSP/GranularSampler.h
    Source/DSP/SynthFilter.h
    Source/DSP/Modulation.h
    Source/DSP/CustomLfoCurve.h
    Source/DSP/ArpChordEngine.h
    Source/DSP/FXRack.h
    Source/DSP/LarusSynthEngine.h
    Source/DSP/LarusSynthEngine.cpp
    Source/Presets/FactoryPresets.h
    Source/Presets/FactoryPresets.cpp
    Source/Presets/PresetManager.h
    Source/AI/GeminiClient.h
    Source/AI/GeminiClient.cpp
    Source/UI/SynthwaveLookAndFeel.h
    Source/UI/SynthwaveLookAndFeel.cpp
    Source/UI/SynthwaveKeyboard.h
    Source/UI/Visualizers.h
    Source/UI/KnobBox.h
    Source/UI/OscPanel.h
    Source/UI/MainSynthPage.h
    Source/UI/ClassicSynthDeck.h
    Source/UI/ClassicSynthDeck.cpp
    Source/UI/ArpChordPage.h
    Source/UI/FXRackPage.h
    Source/UI/ModMatrixPage.h
    Source/UI/AIStudioPage.h
    Source/UI/WavetableEditorModal.h
    Source/PluginProcessor.h
    Source/PluginProcessor.cpp
    Source/PluginEditor.h
    Source/PluginEditor.cpp
)

target_sources(Larus PRIVATE ${LARUS_CORE_SOURCES})

target_compile_definitions(Larus PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_DIRECT2D=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    FST_DONT_DEPRECATE_UNKNOWN=1
)

target_link_libraries(Larus
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

if(WIN32)
    target_link_libraries(Larus PRIVATE winhttp)
endif()

if(MSVC)
    target_compile_options(Larus PRIVATE $<$<CONFIG:Release>:/O2 /Oi /Ot /fp:fast>)
endif()

# Automatic post-build copy to dist/ and default system VST3 directory (C:\Program Files\Common Files\VST3)
option(LARUS_INSTALL_VST3_TO_SYSTEM "Copy Larus.vst3 to C:/Program Files/Common Files/VST3 after build" ON)

if(TARGET Larus_VST3)
    set(LARUS_VST3_BUNDLE_DIR "${CMAKE_BINARY_DIR}/Larus_artefacts/$<CONFIG>/VST3/Larus.vst3")
    add_custom_command(TARGET Larus_VST3 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_SOURCE_DIR}/dist/VST3"
        COMMAND ${CMAKE_COMMAND} -E remove_directory "${CMAKE_SOURCE_DIR}/dist/VST3/Larus.vst3"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${LARUS_VST3_BUNDLE_DIR}"
            "${CMAKE_SOURCE_DIR}/dist/VST3/Larus.vst3"
        COMMENT "Copying Larus.vst3 to dist/VST3"
    )
    if(WIN32 AND LARUS_INSTALL_VST3_TO_SYSTEM)
        set(LARUS_SYSTEM_VST3_DIR "C:/Program Files/Common Files/VST3")
        add_custom_command(TARGET Larus_VST3 POST_BUILD
            COMMAND ${CMAKE_COMMAND}
                "-DSRC_BUNDLE=${LARUS_VST3_BUNDLE_DIR}"
                "-DDST_DIR=${LARUS_SYSTEM_VST3_DIR}"
                -P "${CMAKE_SOURCE_DIR}/cmake/CopyVst3ToSystem.cmake"
            COMMENT "Installing Larus.vst3 to ${LARUS_SYSTEM_VST3_DIR}"
        )
    endif()
endif()

if(TARGET Larus_VST)
    add_custom_command(TARGET Larus_VST POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_SOURCE_DIR}/dist/VSTi"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:Larus_VST>"
            "${CMAKE_SOURCE_DIR}/dist/VSTi/Larus.dll"
        COMMENT "Copying Larus.dll (VSTi) to dist/VSTi"
    )
endif()

if(TARGET Larus_Standalone)
    add_custom_command(TARGET Larus_Standalone POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_SOURCE_DIR}/dist/Standalone"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:Larus_Standalone>"
            "${CMAKE_SOURCE_DIR}/dist/Standalone/Larus.exe"
        COMMENT "Copying Larus.exe (Standalone) to dist/Standalone"
    )
endif()

# Automated verification test runner
add_executable(LarusTests
    Tests/LarusTests.cpp
    ${LARUS_CORE_SOURCES}
)
target_compile_definitions(LarusTests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_DIRECT2D=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_STANDALONE_APPLICATION=1
    JucePlugin_Name="Larus"
    JucePlugin_Desc="Larus AI Wavetable Synthesizer"
    JucePlugin_Manufacturer="Larus Audio"
    JucePlugin_VersionString="1.0.1"
)
target_link_libraries(LarusTests PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_dsp
    juce::juce_gui_extra
)
if(WIN32)
    target_link_libraries(LarusTests PRIVATE winhttp psapi)
endif()

if(MSVC)
    target_compile_options(LarusTests PRIVATE $<$<CONFIG:Release>:/O2 /Oi /Ot /fp:fast>)
endif()

# Self-contained Windows GUI Setup Installer (Larus-v1.0.1-Windows-Setup.exe)
set(LARUS_PAYLOAD_ZIP "${CMAKE_BINARY_DIR}/LarusPayload.zip")
if(WIN32 AND EXISTS "${LARUS_PAYLOAD_ZIP}")
    configure_file("${CMAKE_SOURCE_DIR}/Installer/LarusSetup.rc.in" "${CMAKE_BINARY_DIR}/LarusSetup.rc" @ONLY)
    juce_add_gui_app(LarusSetup
        PRODUCT_NAME "Larus-v1.0.1-Windows-Setup"
        COMPANY_NAME "Larus Audio"
        BUNDLE_ID "com.larusaudio.setup"
        VERSION "1.0.1"
    )
    target_sources(LarusSetup PRIVATE
        Installer/LarusSetup.cpp
        "${CMAKE_BINARY_DIR}/LarusSetup.rc"
    )
    target_compile_definitions(LarusSetup PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_DIRECT2D=0
        JUCE_REPORT_APP_USAGE=0
    )
    target_link_libraries(LarusSetup PRIVATE
        juce::juce_gui_basics
        juce::juce_core
        ole32
        shell32
        uuid
    )
    if(MSVC)
        set_target_properties(LarusSetup PROPERTIES
            LINK_FLAGS "/MANIFESTUAC:\"level='requireAdministrator' uiAccess='false'\""
        )
    endif()
    add_custom_command(TARGET LarusSetup POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_SOURCE_DIR}/dist/Release"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:LarusSetup>"
            "${CMAKE_SOURCE_DIR}/dist/Release/Larus-v1.0.1-Windows-Setup.exe"
        COMMENT "Copying Larus-v1.0.1-Windows-Setup.exe to dist/Release"
    )
endif()
