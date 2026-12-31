cmake_minimum_required(VERSION 3.22)
cmake_policy(SET CMP0141 NEW)
set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "Embedded")
project(Larus VERSION 1.4.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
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

# === Pro Open-Source Audio DSP & UI Libraries (MIT / BSD-3) ===
# Uses local third_party/ if present, otherwise auto-fetches cleanly via FetchContent!
include(FetchContent)

# 1. Signalsmith DSP + Signalsmith Linear + Signalsmith Stretch (MIT, header-only)
if(EXISTS "${CMAKE_SOURCE_DIR}/third_party/signalsmith-dsp/include")
    set(LARUS_SIGNALSMITH_DSP_INC "${CMAKE_SOURCE_DIR}/third_party/signalsmith-dsp/include")
else()
    FetchContent_Declare(signalsmith_dsp GIT_REPOSITORY https://github.com/Signalsmith-Audio/dsp.git GIT_TAG main GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(signalsmith_dsp)
    set(LARUS_SIGNALSMITH_DSP_INC "${signalsmith_dsp_SOURCE_DIR}/include")
endif()

if(EXISTS "${CMAKE_SOURCE_DIR}/third_party/signalsmith-linear/include")
    set(LARUS_SIGNALSMITH_LINEAR_INC "${CMAKE_SOURCE_DIR}/third_party/signalsmith-linear/include")
else()
    FetchContent_Declare(signalsmith_linear GIT_REPOSITORY https://github.com/Signalsmith-Audio/linear.git GIT_TAG main GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(signalsmith_linear)
    set(LARUS_SIGNALSMITH_LINEAR_INC "${signalsmith_linear_SOURCE_DIR}/include")
endif()

if(EXISTS "${CMAKE_SOURCE_DIR}/third_party/signalsmith-stretch/include")
    set(LARUS_SIGNALSMITH_STRETCH_INC "${CMAKE_SOURCE_DIR}/third_party/signalsmith-stretch/include")
else()
    FetchContent_Declare(signalsmith_stretch GIT_REPOSITORY https://github.com/Signalsmith-Audio/signalsmith-stretch.git GIT_TAG main GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(signalsmith_stretch)
    set(LARUS_SIGNALSMITH_STRETCH_INC "${signalsmith_stretch_SOURCE_DIR}/include")
endif()

# 2. RTNeural (BSD-3, pure C++ STL backend for zero-allocation real-time neural analog saturation!)
set(RTNEURAL_STL ON CACHE BOOL "" FORCE)
set(RTNEURAL_EIGEN OFF CACHE BOOL "" FORCE)
set(RTNEURAL_XSIMD OFF CACHE BOOL "" FORCE)
if(EXISTS "${CMAKE_SOURCE_DIR}/third_party/RTNeural/CMakeLists.txt")
    add_subdirectory(third_party/RTNeural EXCLUDE_FROM_ALL)
else()
    FetchContent_Declare(RTNeural GIT_REPOSITORY https://github.com/jatinchowdhury18/RTNeural.git GIT_TAG main GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(RTNeural)
endif()

# 3. Voxengo r8brain-free-src (MIT, header-only 24-bit audiophile sample rate converter!)
if(EXISTS "${CMAKE_SOURCE_DIR}/third_party/r8brain-free-src/CDSPResampler.h")
    set(LARUS_R8BRAIN_INC "${CMAKE_SOURCE_DIR}/third_party/r8brain-free-src")
else()
    FetchContent_Declare(r8brain GIT_REPOSITORY https://github.com/avaneev/r8brain-free-src.git GIT_TAG master GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(r8brain)
    set(LARUS_R8BRAIN_INC "${r8brain_SOURCE_DIR}")
endif()

# 4. Cycfi Q DSP Library (MIT, header-only BACF pitch detector & modern C++ DSP primitives!)
if(EXISTS "${CMAKE_SOURCE_DIR}/third_party/cycfi-q/q_lib/include/q/pitch/pitch_detector.hpp")
    set(LARUS_CYCFI_Q_INC "${CMAKE_SOURCE_DIR}/third_party/cycfi-q/q_lib/include")
    set(LARUS_CYCFI_INFRA_INC "${CMAKE_SOURCE_DIR}/third_party/cycfi-q/infra/include")
else()
    FetchContent_Declare(cycfi_q GIT_REPOSITORY https://github.com/cycfi/q.git GIT_TAG master GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(cycfi_q)
    set(LARUS_CYCFI_Q_INC "${cycfi_q_SOURCE_DIR}/q_lib/include")
    set(LARUS_CYCFI_INFRA_INC "${cycfi_q_SOURCE_DIR}/infra/include")
endif()

# 5. Sudara melatonin_blur (MIT JUCE module: SIMD-accelerated DropShadow & InnerShadow!)
if(EXISTS "${CMAKE_SOURCE_DIR}/third_party/melatonin_blur/melatonin_blur.h")
    set(LARUS_MELATONIN_BLUR_DIR "${CMAKE_SOURCE_DIR}/third_party/melatonin_blur")
else()
    FetchContent_Declare(melatonin_blur GIT_REPOSITORY https://github.com/sudara/melatonin_blur.git GIT_TAG main GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(melatonin_blur)
    set(LARUS_MELATONIN_BLUR_DIR "${melatonin_blur_SOURCE_DIR}")
endif()
juce_add_module("${LARUS_MELATONIN_BLUR_DIR}")

# 6. FigBug/Gin (BSD-3 JUCE modules: gin + gin_graphics for photorealistic hardware StackBlur & Vignette!)
if(EXISTS "${CMAKE_SOURCE_DIR}/third_party/Gin/modules")
    set(LARUS_GIN_MODULES "${CMAKE_SOURCE_DIR}/third_party/Gin/modules")
else()
    FetchContent_Declare(Gin GIT_REPOSITORY https://github.com/FigBug/Gin.git GIT_TAG master GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(Gin)
    set(LARUS_GIN_MODULES "${gin_SOURCE_DIR}/modules")
endif()

# 7. CHIMERA Physical-Modeling Vocal Synth (MIT Rust staticlib via chimera_ffi!)
set(LARUS_CHIMERA_LIB "${CMAKE_SOURCE_DIR}/third_party/chimera_ffi/target/release/chimera_ffi.lib")
if(NOT EXISTS "${LARUS_CHIMERA_LIB}")
    message(FATAL_ERROR "Larus: chimera_ffi.lib not found at ${LARUS_CHIMERA_LIB}. Build third_party/chimera_ffi with cargo --release first.")
endif()
# Compatibility patch for MSVC 2019 where std::bit_width returns unsigned instead of int
set(LARUS_GIN_MIPMAP_CPP "${LARUS_GIN_MODULES}/gin_graphics/images/gin_mipmap.cpp")
if(EXISTS "${LARUS_GIN_MIPMAP_CPP}")
    file(READ "${LARUS_GIN_MIPMAP_CPP}" _gin_mm)
    string(REPLACE "std::min (std::bit_width (unsigned (ratio)) - 1, int (images.size()) - 1)"
                   "std::min (int (std::bit_width (unsigned (ratio))) - 1, int (images.size()) - 1)" _gin_mm_fixed "${_gin_mm}")
    if(NOT _gin_mm STREQUAL _gin_mm_fixed)
        file(WRITE "${LARUS_GIN_MIPMAP_CPP}" "${_gin_mm_fixed}")
    endif()
endif()
juce_add_module("${LARUS_GIN_MODULES}/gin")
juce_add_module("${LARUS_GIN_MODULES}/gin_graphics")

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

# Real Blender 4.3 Cycles OptiX Ray-Traced 3D Hardware Button & Control PNG Sprites (Arturia V-Collection Pipeline!)
file(GLOB LARUS_BUTTON_PNGS CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/Assets/Buttons/*.png")
juce_add_binary_data(LarusButtonAssets
    HEADER_NAME "LarusButtonAssets.h"
    NAMESPACE LarusBtnAssets
    SOURCES ${LARUS_BUTTON_PNGS}
)

file(GLOB LARUS_HARDWARE_PNGS CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/Assets/Hardware/*.png")
juce_add_binary_data(LarusHardwareAssets
    HEADER_NAME "LarusHardwareAssets.h"
    NAMESPACE LarusHwAssets
    SOURCES ${LARUS_HARDWARE_PNGS}
)

file(GLOB LARUS_TEXTURE_JPGS CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/Assets/Textures/*.jpg")
juce_add_binary_data(LarusTextureAssets
    HEADER_NAME "LarusTextureAssets.h"
    NAMESPACE LarusTexAssets
    SOURCES ${LARUS_TEXTURE_JPGS}
)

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
    Source/DSP/ProDSPModules.h
    Source/DSP/ChimeraVocalBridge.h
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
    Source/UI/ArturiaButtonSprites.h
    Source/UI/ArturiaHardwareSprites.h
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
    NOMINMAX=1
    MELATONIN_BLUR_USE_DIRECT2D=0
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_DIRECT2D=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    FST_DONT_DEPRECATE_UNKNOWN=1
)

target_include_directories(Larus PRIVATE
    "${LARUS_SIGNALSMITH_DSP_INC}"
    "${LARUS_SIGNALSMITH_LINEAR_INC}"
    "${LARUS_SIGNALSMITH_STRETCH_INC}"
    "${LARUS_R8BRAIN_INC}"
    "${LARUS_CYCFI_Q_INC}"
    "${LARUS_CYCFI_INFRA_INC}"
)

target_link_libraries(Larus
    PRIVATE
        LarusButtonAssets
        LarusHardwareAssets
        LarusTextureAssets
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_dsp
        juce::juce_gui_extra
        RTNeural
        gin
        gin_graphics
        melatonin_blur
        "${LARUS_CHIMERA_LIB}"
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

if(WIN32)
    target_link_libraries(Larus PRIVATE winhttp ws2_32 userenv ntdll bcrypt advapi32 synchronization)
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
    NOMINMAX=1
    MELATONIN_BLUR_USE_DIRECT2D=0
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_DIRECT2D=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_STANDALONE_APPLICATION=1
    JucePlugin_Name="Larus"
    JucePlugin_Desc="Larus AI Wavetable Synthesizer"
    JucePlugin_Manufacturer="Larus Audio"
    JucePlugin_VersionString="1.4.0"
)
target_include_directories(LarusTests PRIVATE
    "${LARUS_SIGNALSMITH_DSP_INC}"
    "${LARUS_SIGNALSMITH_LINEAR_INC}"
    "${LARUS_SIGNALSMITH_STRETCH_INC}"
    "${LARUS_R8BRAIN_INC}"
    "${LARUS_CYCFI_Q_INC}"
    "${LARUS_CYCFI_INFRA_INC}"
)

target_link_libraries(LarusTests PRIVATE
    LarusButtonAssets
    LarusHardwareAssets
    LarusTextureAssets
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_dsp
    juce::juce_gui_extra
    RTNeural
    gin
    gin_graphics
    melatonin_blur
    "${LARUS_CHIMERA_LIB}"
)
if(WIN32)
    target_link_libraries(LarusTests PRIVATE winhttp psapi ws2_32 userenv ntdll bcrypt advapi32 synchronization)
endif()

if(MSVC)
    target_compile_options(LarusTests PRIVATE $<$<CONFIG:Release>:/O2 /Oi /Ot /fp:fast>)
endif()

# Self-contained Windows GUI Setup Installer (Larus-v1.4.0-Windows-Setup.exe)
set(LARUS_PAYLOAD_ZIP "${CMAKE_BINARY_DIR}/LarusPayload.zip")
if(WIN32 AND EXISTS "${LARUS_PAYLOAD_ZIP}")
    configure_file("${CMAKE_SOURCE_DIR}/Installer/LarusSetup.rc.in" "${CMAKE_BINARY_DIR}/LarusSetup.rc" @ONLY)
    juce_add_gui_app(LarusSetup
        PRODUCT_NAME "Larus-v1.4.0-Windows-Setup"
        COMPANY_NAME "Larus Audio"
        BUNDLE_ID "com.larusaudio.setup"
        VERSION "1.4.0"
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
            "${CMAKE_SOURCE_DIR}/dist/Release/Larus-v1.4.0-Windows-Setup.exe"
        COMMENT "Copying Larus-v1.4.0-Windows-Setup.exe to dist/Release"
    )
endif()
