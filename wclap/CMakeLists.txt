# The MDA plugins as WCLAPs, see circuit-forge/cmake/circuit-forge.cmake for the two configurations. One configuration builds one
# of the 24 (CIRCUIT_FORGE_BUNDLE). Title and description are in port.toml. No submodules are needed.
cmake_minimum_required(VERSION 3.25)
project(mda-wclap LANGUAGES C CXX ASM)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CIRCUIT_FORGE "${CMAKE_CURRENT_LIST_DIR}/../../circuit-forge" CACHE PATH "circuit-forge checkout")
set(CIRCUIT_FORGE_BUNDLE "mda-ambience" CACHE STRING "one of the names below")

# bundle | folder of the original | width | height of the editor | CLAP features
set(PLUGINS
    "mda-ambience|Ambience|428|180|reverb"
    "mda-bandisto|Bandisto|428|400|distortion"
    "mda-beatbox|BeatBox|428|400|drum"
    "mda-degrade|Degrade|428|340|distortion,bitcrusher"
    "mda-delay|Delay|428|260|delay"
    "mda-detune|Detune|428|180|chorus,pitch-shifter"
    "mda-dither|Dither|428|220|mastering,utility"
    "mda-dx10|DX10|500|1000|instrument,synthesizer,fm"
    "mda-dynamics|Dynamics|428|400|compressor,limiter,gate"
    "mda-envelope|Envelope|428|180|utility"
    "mda-epiano|EPiano|428|400|instrument,sampler,piano"
    "mda-image|Image|428|260|utility,mixing"
    "mda-jx10|JX10|500|1000|instrument,synthesizer,analog"
    "mda-limiter|Limiter|428|220|limiter"
    "mda-loudness|Loudness|428|140|equalizer"
    "mda-overdrive|Overdrive|428|140|distortion"
    "mda-piano|Piano|428|400|instrument,sampler,piano"
    "mda-rezfilter|RezFilter|428|400|filter"
    "mda-ringmod|RingMod|428|180|ring-modulator"
    "mda-shepard|Shepard|428|140|synthesizer"
    "mda-splitter|Splitter|428|300|utility"
    "mda-stereo|Stereo|428|260|utility,mixing"
    "mda-subsynth|SubSynth|428|260|equalizer"
    "mda-testtone|TestTone|428|340|utility"
)

set(FOLDER "")
foreach(plugin IN LISTS PLUGINS)
    if(plugin MATCHES "^${CIRCUIT_FORGE_BUNDLE}\\|(.*)\\|(.*)\\|(.*)\\|(.*)$")
        set(FOLDER "${CMAKE_MATCH_1}")
        set(WIDTH "${CMAKE_MATCH_2}")
        set(HEIGHT "${CMAKE_MATCH_3}")
        set(FEATURES "${CMAKE_MATCH_4}")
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
target_compile_definitions(plugin_processor PRIVATE $<$<NOT:$<STREQUAL:${CIRCUIT_FORGE_VARIANT},editor>>:MDA_HEADLESS=1>)
target_compile_options(plugin_processor PRIVATE -w)
target_link_libraries(plugin_processor PUBLIC circuit_forge_juce)

if(CIRCUIT_FORGE_VARIANT STREQUAL "editor")
    circuit_forge_binary_data(WEB_FONTS WebFonts "${CIRCUIT_FORGE}/.toolchains/fonts/DejaVuSans.ttf"
        "${CIRCUIT_FORGE}/.toolchains/fonts/DejaVuSans-Bold.ttf")
    set(PAGE "${CMAKE_CURRENT_BINARY_DIR}/page/index.html")
    configure_file("${CMAKE_CURRENT_LIST_DIR}/index.html.in" "${PAGE}" @ONLY)

    add_executable(plugin_editor editor.cpp ${WEB_FONTS})
    target_include_directories(plugin_editor PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
    target_link_libraries(plugin_editor PRIVATE plugin_processor)
    circuit_forge_editor(plugin_editor BUNDLE "${BUNDLE}" PAGE "${PAGE}")
else()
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
        "MDA_PROCESSOR=${PROCESSOR};MDA_WIDTH=${WIDTH};MDA_HEIGHT=${HEIGHT};MDA_FOLDER=\"${FOLDER}\";MDA_DESCRIPTION=\"${DESCRIPTION}\";MDA_FEATURES=\"${FEATURE_STRINGS}\"")
    if(FEATURES MATCHES "instrument") # the four with factory programs
        target_compile_definitions(plugin_module PRIVATE JUCE_WEBCLAP_PROGRAMS=1)
    endif()
    set_source_files_properties("${CIRCUIT_FORGE}/modules/wclap_juce/plugin.cpp" PROPERTIES COMPILE_DEFINITIONS createPluginFilter=createGuardedPlugin)
    circuit_forge_module(plugin_module BUNDLE "${BUNDLE}")
    add_custom_command(TARGET plugin_module POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy "${ROOT}/LICENSE.txt" "${BUNDLE}/LICENSE.txt" VERBATIM)
endif()
