cmake_minimum_required(VERSION 3.22)

if(APPLE AND NOT DEFINED CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS Universal Binary architectures")
endif()
if(APPLE AND NOT DEFINED CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS deployment target")
endif()

project(VesperB2 VERSION 1.0.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_options($<$<CXX_COMPILER_ID:MSVC>:/utf-8>)

# Use local third_party/JUCE if present, otherwise fetch JUCE 8 cleanly via FetchContent
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/JUCE/CMakeLists.txt")
    message(STATUS "Using local JUCE at third_party/JUCE")
    add_subdirectory(third_party/JUCE)
else()
    message(STATUS "Fetching JUCE 8.0.17-security via FetchContent")
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.17-security
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

# Collect CC0 WAV sample assets (91 tonewheels + 12 key-clicks + 2 Leslie cabinet IRs) & Don-Key branding
file(GLOB_RECURSE VESPER_SAMPLE_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/samples/tonewheels/*.wav"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/samples/clicks/*.wav"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/samples/cabinet/*.wav"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/branding/don-key-icon-256.png"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/branding/CREDITS.txt"
)

juce_add_binary_data(VesperB2Samples
    NAMESPACE VesperSamples
    SOURCES ${VESPER_SAMPLE_FILES}
)
set_target_properties(VesperB2Samples PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

# Determine plugin formats per platform
set(VESPER_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND VESPER_FORMATS AU)
endif()

juce_add_plugin(VesperB2
    COMPANY_NAME "Don-Key"
    COMPANY_WEBSITE "https://github.com/manueljcamargop/vesper-b2-vst3"
    BUNDLE_ID "com.donkey.organb2"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE DnKy
    PLUGIN_CODE DkB2
    FORMATS ${VESPER_FORMATS}
    PRODUCT_NAME "Don-Key Organ B-2"
    VST3_CATEGORIES "Instrument|Synth"
)

juce_generate_juce_header(VesperB2)

set(VESPER_DSP_SOURCES
    source/dsp/SampleBank.cpp
    source/dsp/TonewheelEngine.cpp
    source/dsp/ScannerVibrato.cpp
    source/dsp/TubePreamp.cpp
    source/dsp/LeslieSpeaker.cpp
    source/dsp/SpringReverb.cpp
    source/presets/Presets.cpp
)

set(VESPER_UI_SOURCES
    source/ui/HammondLookAndFeel.cpp
    source/ui/DrawbarComponent.cpp
    source/ui/PresetKeysComponent.cpp
    source/ui/VibratoControls.cpp
    source/ui/OrganKeyboardComponent.cpp
    source/ui/ConsoleRackComponent.cpp
)

target_sources(VesperB2 PRIVATE
    source/PluginProcessor.cpp
    source/PluginEditor.cpp
    ${VESPER_DSP_SOURCES}
    ${VESPER_UI_SOURCES}
)

target_include_directories(VesperB2 PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/source
)

target_compile_definitions(VesperB2 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(VesperB2
    PRIVATE
        VesperB2Samples
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# Standalone DSP & Sample Integrity Test Runner
enable_testing()
add_executable(VesperB2Tests
    tests/DspTests.cpp
    ${VESPER_DSP_SOURCES}
)
target_include_directories(VesperB2Tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/source
)
target_compile_definitions(VesperB2Tests PRIVATE
    JUCE_STANDALONE_APPLICATION=1
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
)
target_link_libraries(VesperB2Tests PRIVATE
    VesperB2Samples
    juce::juce_audio_basics
    juce::juce_audio_formats
    juce::juce_core
    juce::juce_dsp
)
add_test(NAME VesperB2DspTests COMMAND VesperB2Tests)
