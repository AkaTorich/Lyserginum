# Lyserginum - a bass line synthesizer modelled on its circuit (VST3 + standalone) on JUCE 8.
# Build: build.cmd (Windows, Visual Studio 2026, from a mapped drive: JUCE tools dislike Cyrillic paths).
cmake_minimum_required(VERSION 3.22)

project(Lyserginum VERSION 0.1.2 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set_property(GLOBAL PROPERTY USE_FOLDERS YES)

# JUCE lives once in Code\Libraries for all the plugins; build.cmd maps that folder to a drive letter and passes it here.
set(OVK_LIBRARIES "${CMAKE_SOURCE_DIR}/../../Libraries" CACHE PATH "Code\\Libraries: JUCE")
add_subdirectory(${OVK_LIBRARIES}/JUCE ${CMAKE_BINARY_DIR}/JUCE)

# The window's fonts: LyserginumPanel for the lettering (drawn by tools/FontMaker) and Afterglow for the display
# (a copy of Code\Libraries\PluginDesign\Afterglow)
file(GLOB LYSERGINUM_FONTS CONFIGURE_DEPENDS fonts/*.ttf)
juce_add_binary_data(LyserginumFonts HEADER_NAME LyserginumFonts.h NAMESPACE lyserginumfonts SOURCES ${LYSERGINUM_FONTS})

# What the plugin carries: the factory banks (data/banks), written to Documents\Lyserginum\Banks when their files are
# missing or come from an older issue (Code\Libraries\PresetMenu). Patterns are not carried: data/patterns is copied
# to Documents\Lyserginum\Patterns, where src/plugin/presets.cpp reads them.
file(GLOB LYSERGINUM_BANKS CONFIGURE_DEPENDS data/banks/*.lyserginumbank)
juce_add_binary_data(LyserginumBanks HEADER_NAME LyserginumBanks.h NAMESPACE lyserginumbanks SOURCES ${LYSERGINUM_BANKS})

# The libraries the synths of the line share, one copy each in Code\Libraries: the ARP tab, the presets' memory and
# the PRESETS tab, the look made of pictures
add_subdirectory(${OVK_LIBRARIES}/Arpeggiator ${CMAKE_BINARY_DIR}/Arpeggiator)
add_subdirectory(${OVK_LIBRARIES}/PresetMenu ${CMAKE_BINARY_DIR}/PresetMenu)
add_subdirectory(${OVK_LIBRARIES}/SkinLibrary ${CMAKE_BINARY_DIR}/SkinLibrary)

# Code shared by the plugin and the test program:
#   src/engine        the circuit model: parts, the filter, the envelopes, the voice
#   src/seq           the step sequencer's pattern and what plays the voice
#   src/plugin        the plugin: parameters, the memory's form, the processor
#   src/ui            the window
file(GLOB_RECURSE LYSERGINUM_SOURCES CONFIGURE_DEPENDS src/*.cpp)
list(REMOVE_ITEM LYSERGINUM_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/plugin/plugin_entry.cpp)

set(LYSERGINUM_DEFINES
    LYSERGINUM_VERSION="${PROJECT_VERSION}"
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    # No Direct2D inside the plugin (a patch in Code/Libraries/JUCE, see JUCE-patches.md there): a Direct3D device costs
    # about 50 MB for as long as the plugin's file is loaded
    OVK_NO_DIRECT2D=1)

set(LYSERGINUM_MODULES
    juce::juce_audio_basics juce::juce_audio_formats juce::juce_audio_processors juce::juce_audio_utils juce::juce_core
    juce::juce_data_structures juce::juce_events juce::juce_graphics juce::juce_gui_basics)

function(lyserginum_common target)
    target_sources(${target} PRIVATE ${LYSERGINUM_SOURCES})
    target_include_directories(${target} PRIVATE src)
    target_compile_definitions(${target} PRIVATE ${LYSERGINUM_DEFINES})
    target_link_libraries(${target} PRIVATE ${LYSERGINUM_MODULES} LyserginumBanks LyserginumFonts Arpeggiator PresetMenu SkinLibrary
        juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
    if(MSVC)
        # /fp:fast as in Wanderer: the circuit model is arithmetic from end to end
        target_compile_options(${target} PRIVATE /MP /fp:fast /bigobj /W3 /wd4100 /wd4244 /wd4267 /wd4305)
    endif()
endfunction()

# The plugin: a VST3 instrument, a standalone app and, on macOS, an Audio Unit
set(LYSERGINUM_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND LYSERGINUM_FORMATS AU)
endif()
juce_add_plugin(Lyserginum
    PRODUCT_NAME "Lyserginum"
    COMPANY_NAME "AkaTorich"
    BUNDLE_ID "com.ovk.lyserginum"
    PLUGIN_MANUFACTURER_CODE Ovkx
    PLUGIN_CODE Lysg
    FORMATS ${LYSERGINUM_FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    COPY_PLUGIN_AFTER_BUILD FALSE)
target_sources(Lyserginum PRIVATE src/plugin/plugin_entry.cpp)
lyserginum_common(Lyserginum)

# Sound and window checks without a DAW
file(GLOB LYSERGINUM_TESTS CONFIGURE_DEPENDS tests/*.cpp)
juce_add_console_app(LyserginumTest PRODUCT_NAME "LyserginumTest")
target_sources(LyserginumTest PRIVATE ${LYSERGINUM_TESTS})
target_compile_definitions(LyserginumTest PRIVATE JUCE_STANDALONE_APPLICATION=1 JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_USE_MP3AUDIOFORMAT=1)
lyserginum_common(LyserginumTest)
