cmake_minimum_required(VERSION 3.22)

project(Polyspectral VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Versión mínima de macOS")
endif()

include(FetchContent)

FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.8
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

FetchContent_Declare(clap-juce-extensions
    GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
    GIT_TAG 7adee3a1bd4684d4caa5601100e364abccff4b4d
    GIT_SUBMODULES_RECURSE TRUE)
FetchContent_MakeAvailable(clap-juce-extensions)

set(POLY_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND POLY_FORMATS AU)
endif()

juce_add_plugin(Polyspectral
    PRODUCT_NAME "Polyspectral"
    COMPANY_NAME "Lautaro Martin Vieyra"
    BUNDLE_ID "ar.lautarovieyra.polyspectral"
    PLUGIN_MANUFACTURER_CODE Lmvy
    PLUGIN_CODE Plsp
    FORMATS ${POLY_FORMATS}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Analyzer
    AU_MAIN_TYPE kAudioUnitType_Effect)

clap_juce_extensions_plugin(TARGET Polyspectral
    CLAP_ID "ar.lautarovieyra.polyspectral"
    CLAP_FEATURES audio-effect analyzer stereo mono)

juce_add_binary_data(PolyspectralData
    HEADER_NAME BinaryData.h
    NAMESPACE BinaryData
    SOURCES
        Resources/fonts/Archivo-Regular.ttf
        Resources/fonts/Archivo-SemiBold.ttf
        Resources/fonts/Archivo-ExtraBold.ttf
        Resources/fonts/IBMPlexMono-Regular.ttf
        Resources/fonts/IBMPlexMono-Medium.ttf)

set(POLY_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Hub.cpp
    Source/Viewer.cpp
    Source/ReaperLink.cpp)
target_sources(Polyspectral PRIVATE ${POLY_SOURCES})

# the VST3 SDK's basic interface, to talk to REAPER (only headers: nothing else of the SDK is built here)
set(POLY_VST3_SDK ${juce_SOURCE_DIR}/modules/juce_audio_processors/format_types/VST3_SDK)
target_include_directories(Polyspectral PRIVATE ${POLY_VST3_SDK})

target_compile_definitions(Polyspectral PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Polyspectral
    PRIVATE
        PolyspectralData
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Prueba del motor sin JUCE (se ejecuta en la compilación automática)
add_executable(polyspectral_engine_test tests/EngineTest.cpp)
target_include_directories(polyspectral_engine_test PRIVATE Source)
enable_testing()
add_test(NAME motor COMMAND polyspectral_engine_test)

# Captura de la interfaz, prueba de varias pistas juntas y prueba como la carga un DAW
# (solo desarrollo y compilación automática)
option(POLY_SNAPSHOT "Compilar la herramienta de captura y la prueba de anfitrión" OFF)
if(POLY_SNAPSHOT)
    juce_add_console_app(polyspectral_snapshot PRODUCT_NAME "polyspectral_snapshot")
    target_sources(polyspectral_snapshot PRIVATE tests/Snapshot.cpp ${POLY_SOURCES})
    target_include_directories(polyspectral_snapshot PRIVATE Source ${POLY_VST3_SDK})
    target_compile_definitions(polyspectral_snapshot PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_VersionString="0.1.0" JUCE_STANDALONE_APPLICATION=1 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(polyspectral_snapshot PRIVATE PolyspectralData juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)

    juce_add_console_app(polyspectral_hosttest PRODUCT_NAME "polyspectral_hosttest")
    target_sources(polyspectral_hosttest PRIVATE tests/HostTest.cpp)
    target_compile_definitions(polyspectral_hosttest PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_PLUGINHOST_VST3=1 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(polyspectral_hosttest PRIVATE juce::juce_audio_processors juce::juce_recommended_config_flags)
endif()
