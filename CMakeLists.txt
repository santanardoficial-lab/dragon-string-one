cmake_minimum_required(VERSION 3.22)
project(DragonStringOne VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Runtime estatico: el usuario final no necesita instalar Visual C++ Redistributable
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

set(JUCE_PATH "" CACHE PATH "Carpeta local de JUCE (opcional)")
if(JUCE_PATH)
    add_subdirectory("${JUCE_PATH}" juce)
elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
else()
    message(STATUS "Descargando JUCE 8.0.14 desde github.com/juce-framework/JUCE ...")
    include(FetchContent)
    set(FETCHCONTENT_QUIET OFF)
    FetchContent_Declare(juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.14
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()

juce_add_plugin(DragonStringOne
    COMPANY_NAME "Dragon"
    PLUGIN_MANUFACTURER_CODE Drgn
    PLUGIN_CODE Dso1
    FORMATS VST3
    PRODUCT_NAME "DragonStringOne"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    VST3_CATEGORIES Instrument Synth
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_generate_juce_header(DragonStringOne)
juce_add_binary_data(DragonAssets SOURCES Assets/Background.png)

target_sources(DragonStringOne PRIVATE
    Source/Parameters.cpp Source/Voice.cpp Source/SynthEngine.cpp Source/Effects.cpp
    Source/PresetManager.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)

target_compile_definitions(DragonStringOne PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(DragonStringOne
    PRIVATE DragonAssets juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags)

option(DRAGON_TESTS "Compilar la prueba de audio" OFF)
if(DRAGON_TESTS)
    add_executable(DragonTest Tests/AudioTest.cpp)
    target_link_libraries(DragonTest PRIVATE DragonStringOne)
    target_include_directories(DragonTest PRIVATE Source
        $<TARGET_PROPERTY:DragonStringOne,INCLUDE_DIRECTORIES>)
    target_compile_definitions(DragonTest PRIVATE
        $<TARGET_PROPERTY:DragonStringOne,COMPILE_DEFINITIONS>)
endif()
