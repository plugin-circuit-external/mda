# The MDA plugins as WCLAPs. One configuration builds one of the 24 (CIRCUIT_FORGE_BUNDLE). Title and description are in port.toml. No submodules are needed.
cmake_minimum_required(VERSION 3.25)
project(mda-wclap LANGUAGES C CXX ASM)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CIRCUIT_FORGE "${CMAKE_CURRENT_LIST_DIR}/../../circuit-forge" CACHE PATH "circuit-forge checkout")
set(CIRCUIT_FORGE_BUNDLE "mda-ambience" CACHE STRING "one of the names below")

# bundle | folder of the original | CLAP features
set(PLUGINS
    "mda-ambience|Ambience|reverb"
    "mda-bandisto|Bandisto|distortion"
    "mda-beatbox|BeatBox|drum"
    "mda-degrade|Degrade|distortion,bitcrusher"
    "mda-delay|Delay|delay"
    "mda-detune|Detune|chorus,pitch-shifter"
    "mda-dither|Dither|mastering,utility"
    "mda-dx10|DX10|instrument,synthesizer,fm"
    "mda-dynamics|Dynamics|compressor,limiter,gate"
    "mda-envelope|Envelope|utility"
    "mda-epiano|EPiano|instrument,sampler,piano"
    "mda-image|Image|utility,mixing"
    "mda-jx10|JX10|instrument,synthesizer,analog"
    "mda-limiter|Limiter|limiter"
    "mda-loudness|Loudness|equalizer"
    "mda-overdrive|Overdrive|distortion"
    "mda-piano|Piano|instrument,sampler,piano"
    "mda-rezfilter|RezFilter|filter"
    "mda-ringmod|RingMod|ring-modulator"
    "mda-shepard|Shepard|synthesizer"
    "mda-splitter|Splitter|utility"
    "mda-stereo|Stereo|utility,mixing"
    "mda-subsynth|SubSynth|equalizer"
    "mda-testtone|TestTone|utility"
)

set(FOLDER "")
foreach(plugin IN LISTS PLUGINS)
    if(plugin MATCHES "^${CIRCUIT_FORGE_BUNDLE}\\|(.*)\\|(.*)$")
        set(FOLDER "${CMAKE_MATCH_1}")
        set(FEATURES "${CMAKE_MATCH_2}")
    endif()
endforeach()
if(NOT FOLDER)
    message(FATAL_ERROR "wclap/CMakeLists.txt has no ${CIRCUIT_FORGE_BUNDLE}")
endif()

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS port.toml)
file(READ port.toml TEXTS)
if(NOT TEXTS MATCHES "\\[bundle\\.${CIRCUIT_FORGE_BUNDLE}\\]\ntitle = \"([^\"]+)\"\ndescription = \"([^\"]+)\"")
    message(FATAL_ERROR "wclap/port.toml has no title and description of ${CIRCUIT_FORGE_BUNDLE}")
endif()
set(NAME "${CMAKE_MATCH_1}")
set(DESCRIPTION "${CMAKE_MATCH_2}")

set(IS_SYNTH 0)
if(FEATURES MATCHES "instrument")
    set(IS_SYNTH 1)
else()
    string(PREPEND FEATURES "audio-effect,")
endif()

set(CIRCUIT_FORGE_JUCE_DEFINITIONS
    JucePlugin_Name="${NAME}" JucePlugin_Desc="${NAME}" JucePlugin_Manufacturer="audiodev.blog"
    JucePlugin_VersionString="1.1.0" JucePlugin_IsSynth=${IS_SYNTH} JucePlugin_WantsMidiInput=${IS_SYNTH}
    JucePlugin_ProducesMidiOutput=0 JucePlugin_IsMidiEffect=0 JucePlugin_EditorRequiresKeyboardFocus=0)
include("${CIRCUIT_FORGE}/cmake/circuit-forge-juce.cmake")

set(ROOT "${CMAKE_CURRENT_LIST_DIR}/..")
set(BUNDLE "${CMAKE_BINARY_DIR}/${CIRCUIT_FORGE_BUNDLE}.wclap")

add_library(plugin_processor OBJECT "${ROOT}/${FOLDER}/Source/PluginProcessor.cpp")
target_include_directories(plugin_processor PUBLIC "${CMAKE_CURRENT_LIST_DIR}/shim")
target_compile_definitions(plugin_processor PRIVATE MDA_HEADLESS=1)
target_compile_options(plugin_processor PRIVATE -w)
target_link_libraries(plugin_processor PUBLIC circuit_forge_juce)

string(REPLACE "," "\",\"" FEATURE_STRINGS "${FEATURES}")
# module.cpp puts its guard around the original's processor
file(READ "${ROOT}/${FOLDER}/Source/PluginProcessor.cpp" ORIGINAL_PROCESSOR)
if(NOT ORIGINAL_PROCESSOR MATCHES "createPluginFilter\\(\\)[ \r\n]*{[ \r\n]*return new ([A-Za-z0-9]+)")
    message(FATAL_ERROR "${CIRCUIT_FORGE_BUNDLE} has no createPluginFilter")
endif()
set(PROCESSOR "${CMAKE_MATCH_1}")
add_executable(plugin_module module.cpp "${CIRCUIT_FORGE}/modules/wclap_juce/plugin.cpp")
target_link_libraries(plugin_module PRIVATE plugin_processor)
target_include_directories(plugin_module PRIVATE "${ROOT}/${FOLDER}/Source")
set_source_files_properties(module.cpp PROPERTIES COMPILE_DEFINITIONS
    "MDA_PROCESSOR=${PROCESSOR};MDA_FOLDER=\"${FOLDER}\";MDA_DESCRIPTION=\"${DESCRIPTION}\";MDA_FEATURES=\"${FEATURE_STRINGS}\"")
if(FEATURES MATCHES "instrument") # the four with factory programs
    target_compile_definitions(plugin_module PRIVATE JUCE_WEBCLAP_PROGRAMS=1)
endif()
set_source_files_properties("${CIRCUIT_FORGE}/modules/wclap_juce/plugin.cpp" PROPERTIES COMPILE_DEFINITIONS createPluginFilter=createGuardedPlugin)
circuit_forge_page(plugin_module BUNDLE "${BUNDLE}")
circuit_forge_module(plugin_module BUNDLE "${BUNDLE}")
add_custom_command(TARGET plugin_module POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy "${ROOT}/LICENSE.txt" "${BUNDLE}/LICENSE.txt" VERBATIM)
