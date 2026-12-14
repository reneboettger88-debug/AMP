cmake_minimum_required(VERSION 3.22)
project(GitarrenAmp VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(GA_BUILD_TESTS "Offline-Tests der Audio-Engine bauen" ON)
option(GA_BUILD_VST3 "Zusaetzlich ein VST3-Plugin bauen" ON)
set(ASIO_SDK_DIR "" CACHE PATH "Pfad zum Steinberg ASIO SDK (Ordner mit common/iasiodrv.h). Leer = ohne ASIO")

# ---------------------------------------------------------------------------
# Abhaengigkeiten (feste Versionen)
# ---------------------------------------------------------------------------
include(FetchContent)
FetchContent_Declare(juce
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG        8.0.6
  GIT_SHALLOW    TRUE)
FetchContent_Declare(namcore
  GIT_REPOSITORY https://github.com/sdatkinson/NeuralAmpModelerCore.git
  GIT_TAG        a17870c
  GIT_SUBMODULES_RECURSE TRUE
  SOURCE_SUBDIR  kein-cmake)   # nur Quellen holen; NAMs eigenes CMake baut Tools, die wir nicht brauchen
FetchContent_MakeAvailable(juce namcore)

set(NAM_DIR ${namcore_SOURCE_DIR})
set(DSPTOOLS_DIR ${NAM_DIR}/Dependencies/AudioDSPTools)
file(GLOB NAM_SOURCES ${NAM_DIR}/NAM/*.cpp ${NAM_DIR}/NAM/*/*.cpp ${NAM_DIR}/NAM/*/*/*.cpp)

# OBJECT statt STATIC: NAM registriert seine Architekturen ueber statische Objekte,
# die ein Linker bei einer statischen Bibliothek wegwerfen wuerde.
add_library(nam_core OBJECT ${NAM_SOURCES})
target_include_directories(nam_core PUBLIC ${NAM_DIR} ${DSPTOOLS_DIR}/dsp)
target_include_directories(nam_core SYSTEM PUBLIC
  ${NAM_DIR}/Dependencies/eigen ${NAM_DIR}/Dependencies/nlohmann)
target_compile_definitions(nam_core PUBLIC NAM_SAMPLE_FLOAT NAM_ENABLE_A2_FAST)
if(MSVC)
  target_compile_definitions(nam_core PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN _USE_MATH_DEFINES)
  target_compile_options(nam_core PRIVATE /bigobj $<$<CONFIG:Release>:/O2>)
else()
  target_compile_options(nam_core PRIVATE $<$<CONFIG:Release>:-O3>)
endif()
set_target_properties(nam_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

# Gemeinsame DSP-Quellen fuer App und Tests
set(GA_DSP_SOURCES
  Source/dsp/NamModel.cpp
  Source/dsp/AmpEngine.cpp
  Source/dsp/BuiltinAmp.cpp
  Source/dsp/BuiltinCabs.cpp)

# ---------------------------------------------------------------------------
# Mitgelieferte Amps und Boxen (werden in die EXE eingebaut)
# ---------------------------------------------------------------------------
file(GLOB GA_FACTORY_FILES CONFIGURE_DEPENDS
  ${CMAKE_CURRENT_SOURCE_DIR}/Factory/Amps/*.nam
  ${CMAKE_CURRENT_SOURCE_DIR}/Factory/Cabs/*.wav)
juce_add_binary_data(GitarrenAmpFactoryData
  HEADER_NAME BinaryData.h
  NAMESPACE BinaryData
  SOURCES ${GA_FACTORY_FILES})
set_target_properties(GitarrenAmpFactoryData PROPERTIES POSITION_INDEPENDENT_CODE ON)

# Oberflaeche: René-Modular-Logo und Frakturschrift (UnifrakturMaguntia, SIL OFL)
juce_add_binary_data(GitarrenAmpUiData
  HEADER_NAME UiData.h
  NAMESPACE UiData
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/Resources/logo.png
    ${CMAKE_CURRENT_SOURCE_DIR}/Resources/UnifrakturMaguntia.ttf)
set_target_properties(GitarrenAmpUiData PROPERTIES POSITION_INDEPENDENT_CODE ON)

# ---------------------------------------------------------------------------
# Standalone-App und VST3-Plugin
# ---------------------------------------------------------------------------
set(GA_FORMATS Standalone)
if(GA_BUILD_VST3)
  list(APPEND GA_FORMATS VST3)
endif()

juce_add_plugin(GitarrenAmp
  PRODUCT_NAME "GitarrenAmp"
  COMPANY_NAME "Rene Modular"
  ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Resources/icon.png"
  BUNDLE_ID "de.renemodular.gitarrenamp"
  PLUGIN_MANUFACTURER_CODE Rmod
  PLUGIN_CODE GAmp
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  NEEDS_MIDI_OUTPUT FALSE
  MICROPHONE_PERMISSION_ENABLED TRUE
  MICROPHONE_PERMISSION_TEXT "GitarrenAmp braucht den Audioeingang fuer die Gitarre."
  VST3_CATEGORIES Fx Distortion
  COPY_PLUGIN_AFTER_BUILD FALSE
  FORMATS ${GA_FORMATS})

target_sources(GitarrenAmp PRIVATE
  Source/PluginProcessor.cpp
  Source/PluginEditor.cpp
  Source/presets/FactoryResources.cpp
  Source/ui/RmTheme.cpp
  Source/ui/AmpArt.cpp
  ${GA_DSP_SOURCES})
target_include_directories(GitarrenAmp PRIVATE Source)

target_compile_definitions(GitarrenAmp PUBLIC
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0
  JUCE_USE_WIN_WEBVIEW2=0)

if(ASIO_SDK_DIR)
  target_compile_definitions(GitarrenAmp PUBLIC JUCE_ASIO=1)
  target_include_directories(GitarrenAmp PRIVATE ${ASIO_SDK_DIR}/common)
  message(STATUS "ASIO aktiviert: ${ASIO_SDK_DIR}")
else()
  message(STATUS "ASIO aus (ASIO_SDK_DIR nicht gesetzt) - WASAPI/DirectSound bleiben verfuegbar")
endif()

target_link_libraries(GitarrenAmp
  PRIVATE
    nam_core
    GitarrenAmpFactoryData
    GitarrenAmpUiData
    juce::juce_audio_utils
    juce::juce_dsp
  PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)

# JUCE packt den App-Code in eine statische Bibliothek (GitarrenAmp_SharedCode). Aus der
# nimmt der Linker nur Objektdateien, auf die etwas verweist - die NAM-Architekturen
# (WaveNet, LSTM, A2 ...) registrieren sich aber nur ueber statische Objekte und fielen
# dabei weg ("No config parser registered"). Darum die NAM-Objekte direkt in jedes Format.
foreach(fmt IN LISTS GA_FORMATS)
  target_sources(GitarrenAmp_${fmt} PRIVATE $<TARGET_OBJECTS:nam_core>)
endforeach()

# ---------------------------------------------------------------------------
# Offline-Tests (ohne Audiogeraet)
# ---------------------------------------------------------------------------
if(GA_BUILD_TESTS)
  juce_add_console_app(EngineTest PRODUCT_NAME "EngineTest")
  target_sources(EngineTest PRIVATE tests/EngineTest.cpp tests/FactoryResourcesDisk.cpp ${GA_DSP_SOURCES})
  target_include_directories(EngineTest PRIVATE Source)
  target_compile_definitions(EngineTest PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
    GA_NAM_EXAMPLES="${NAM_DIR}/example_models"
    GA_NAM_AUDIO="${NAM_DIR}/example_audio"
    GA_FACTORY_DIR="${CMAKE_CURRENT_SOURCE_DIR}/Factory")
  target_link_libraries(EngineTest PRIVATE
    nam_core juce::juce_dsp juce::juce_audio_formats
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
  enable_testing()
  add_test(NAME EngineTest COMMAND EngineTest)
endif()
