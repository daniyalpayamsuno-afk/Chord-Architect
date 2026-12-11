cmake_minimum_required(VERSION 3.22)
project(ChordArchitect VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(CHORD_ARCHITECT_MODEL_ONLY "Build the portable composition tests without JUCE" OFF)
include(CTest)
if(BUILD_TESTING)
    add_executable(chord-model-test Tests/ModelTest.cpp)
    target_include_directories(chord-model-test PRIVATE Source)
    add_test(NAME chord-model COMMAND chord-model-test)
endif()
if(CHORD_ARCHITECT_MODEL_ONLY)
    return()
endif()

if(APPLE)
    set(plugin_format AU)
    set(is_synth FALSE)
    set(is_midi_effect TRUE)
elseif(WIN32)
    if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8 OR CMAKE_GENERATOR_PLATFORM MATCHES "[Aa][Rr][Mm]")
        message(FATAL_ERROR "Select a Windows x64 toolchain (Visual Studio -A x64).")
    endif()
    set(plugin_format VST3)
    set(is_synth TRUE)
    set(is_midi_effect FALSE)
else()
    message(FATAL_ERROR "Use Windows x64 for VST3 or macOS for AU. Portable tests can use CHORD_ARCHITECT_MODEL_ONLY.")
endif()

set(CHORD_ARCHITECT_JUCE_PATH "" CACHE PATH "Optional JUCE 8.0.8 source checkout")
if(CHORD_ARCHITECT_JUCE_PATH)
    add_subdirectory("${CHORD_ARCHITECT_JUCE_PATH}" "${CMAKE_BINARY_DIR}/JUCE")
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.8 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(ChordArchitect
    COMPANY_NAME "D.A PRODUCTION"
    BUNDLE_ID "com.daproduction.chordarchitect"
    PLUGIN_MANUFACTURER_CODE DaPr
    PLUGIN_CODE ChAr
    PRODUCT_NAME "CHORD ARCHITECT"
    FORMATS ${plugin_format}
    IS_SYNTH ${is_synth}
    IS_MIDI_EFFECT ${is_midi_effect}
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    VST3_CATEGORIES Instrument
    COPY_PLUGIN_AFTER_BUILD FALSE)

set(art "${CMAKE_CURRENT_SOURCE_DIR}/Assets")
set(embedded "${CMAKE_CURRENT_BINARY_DIR}/EmbeddedArtwork")
file(MAKE_DIRECTORY "${embedded}")
function(chord_asset type name relative)
    configure_file("${art}/${relative}" "${embedded}/${name}.${type}" COPYONLY)
    set(chord_art_files ${chord_art_files} "${embedded}/${name}.${type}" PARENT_SCOPE)
endfunction()
chord_asset(png panel Backgrounds/chord-architect-bg-panel-clean@3x.png)
chord_asset(png moodcap Controls/Mood/chord-architect-control-mood-cap@3x.png)
chord_asset(png moodsocket Controls/Mood/chord-architect-control-mood-socket@3x.png)
chord_asset(png moodpointer Controls/Mood/chord-architect-control-mood-pointer@3x.png)
chord_asset(png smallcap Controls/Shared/chord-architect-control-compact-cap@3x.png)
chord_asset(png smallsocket Controls/Shared/chord-architect-control-compact-socket@3x.png)
chord_asset(png smallpointer Controls/Shared/chord-architect-control-compact-pointer@3x.png)
chord_asset(png fadercap Controls/Tension/chord-architect-control-tension-cap@3x.png)
chord_asset(png fadertrack Controls/Tension/chord-architect-control-tension-track@3x.png)
chord_asset(png generatekey Buttons/chord-architect-button-generate-idle@3x.png)
chord_asset(svg lock Icons/chord-architect-icon-lock.svg)
chord_asset(svg unlock Icons/chord-architect-icon-unlock.svg)
chord_asset(svg selector Controls/Shared/chord-architect-selector-housing.svg)
chord_asset(svg card Chord-Cards/chord-architect-card-frame.svg)
chord_asset(svg action Buttons/chord-architect-button-secondary.svg)
juce_add_binary_data(ChordArtwork HEADER_NAME ChordArtwork.h NAMESPACE ChordArtwork SOURCES ${chord_art_files})
set_target_properties(ChordArtwork PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_sources(ChordArchitect PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
# UI strings contain UTF-8 glyphs; force source decoding on MSVC to prevent mojibake.
target_compile_options(ChordArchitect PRIVATE "$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")
target_compile_definitions(ChordArchitect PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(ChordArchitect PRIVATE ChordArtwork juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
