# Acidum - a bass line synthesizer modelled on its circuit (VST3 + standalone) on JUCE 8.
# Build: build.cmd (Windows, Visual Studio 2026, from a mapped drive: JUCE tools dislike Cyrillic paths).
cmake_minimum_required(VERSION 3.22)

project(Acidum VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set_property(GLOBAL PROPERTY USE_FOLDERS YES)

# JUCE lives once in Code\Libraries for all the plugins; build.cmd maps that folder to a drive letter and passes it here.
set(OVK_LIBRARIES "${CMAKE_SOURCE_DIR}/../../Libraries" CACHE PATH "Code\\Libraries: JUCE")
add_subdirectory(${OVK_LIBRARIES}/JUCE ${CMAKE_BINARY_DIR}/JUCE)

# The window's fonts: AcidumPanel for the lettering (drawn by tools/FontMaker) and Afterglow for the display
# (a copy of Code\Libraries\PluginDesign\Afterglow)
file(GLOB ACIDUM_FONTS CONFIGURE_DEPENDS fonts/*.ttf)
juce_add_binary_data(AcidumFonts HEADER_NAME AcidumFonts.h NAMESPACE acidumfonts SOURCES ${ACIDUM_FONTS})

# What the plugin carries: the scale library of the Melody Atoms generators (read by src/melody_atoms/MusicData.cpp),
# the factory banks and the factory patterns (read by src/plugin/presets.cpp)
file(GLOB ACIDUM_BANKS CONFIGURE_DEPENDS data/banks/*.acidumbank)
file(GLOB ACIDUM_PATTERNS CONFIGURE_DEPENDS data/patterns/*.acidumpattern)
juce_add_binary_data(AcidumData SOURCES data/scales.json ${ACIDUM_BANKS} ${ACIDUM_PATTERNS})

# Code shared by the plugin and the test program:
#   src/engine        the circuit model: parts, the filter, the envelopes, the voice
#   src/seq           the step sequencer's pattern and what plays the voice
#   src/arp           the ARP tab's sequencer (from Wanderer, there from Corpuscular)
#   src/melody_atoms  the Melody Atoms melody generators (copied as they are)
#   src/plugin        the plugin: parameters, presets, the processor
#   src/ui            the window
file(GLOB_RECURSE ACIDUM_SOURCES CONFIGURE_DEPENDS src/*.cpp)
list(REMOVE_ITEM ACIDUM_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/plugin/plugin_entry.cpp)

set(ACIDUM_DEFINES
    ACIDUM_VERSION="${PROJECT_VERSION}"
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    # No Direct2D inside the plugin (a patch in Code/Libraries/JUCE, see JUCE-patches.md there): a Direct3D device costs
    # about 50 MB for as long as the plugin's file is loaded
    OVK_NO_DIRECT2D=1)

set(ACIDUM_MODULES
    juce::juce_audio_basics juce::juce_audio_formats juce::juce_audio_processors juce::juce_audio_utils juce::juce_core
    juce::juce_data_structures juce::juce_events juce::juce_graphics juce::juce_gui_basics)

function(acidum_common target)
    target_sources(${target} PRIVATE ${ACIDUM_SOURCES})
    target_include_directories(${target} PRIVATE src)
    target_compile_definitions(${target} PRIVATE ${ACIDUM_DEFINES})
    target_link_libraries(${target} PRIVATE ${ACIDUM_MODULES} AcidumData AcidumFonts
        juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
    if(MSVC)
        # /fp:fast as in Wanderer: the circuit model is arithmetic from end to end
        target_compile_options(${target} PRIVATE /MP /fp:fast /bigobj /W3 /wd4100 /wd4244 /wd4267 /wd4305)
    endif()
endfunction()

# The plugin: a VST3 instrument, a standalone app and, on macOS, an Audio Unit
set(ACIDUM_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND ACIDUM_FORMATS AU)
endif()
juce_add_plugin(Acidum
    PRODUCT_NAME "Acidum"
    COMPANY_NAME "AkaTorich"
    BUNDLE_ID "com.ovk.acidum"
    PLUGIN_MANUFACTURER_CODE Ovkx
    PLUGIN_CODE Acdm
    FORMATS ${ACIDUM_FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    COPY_PLUGIN_AFTER_BUILD FALSE)
target_sources(Acidum PRIVATE src/plugin/plugin_entry.cpp)
acidum_common(Acidum)

# Sound and window checks without a DAW
file(GLOB ACIDUM_TESTS CONFIGURE_DEPENDS tests/*.cpp)
juce_add_console_app(AcidumTest PRODUCT_NAME "AcidumTest")
target_sources(AcidumTest PRIVATE ${ACIDUM_TESTS})
target_compile_definitions(AcidumTest PRIVATE JUCE_STANDALONE_APPLICATION=1 JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_USE_MP3AUDIOFORMAT=1)
acidum_common(AcidumTest)
