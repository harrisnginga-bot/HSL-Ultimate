cmake_minimum_required(VERSION 3.22)

project(TapeBrake VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Sur Mac, binaire universel Apple Silicon + Intel.
if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
endif()
if(APPLE AND NOT CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)
endif()

option(TAPEBRAKE_COPY_AFTER_BUILD
       "Copier le plugin dans le dossier plugins de l'utilisateur après le build"
       OFF)

# JUCE est téléchargé automatiquement au premier configure (rien à installer
# à la main). Version épinglée pour des builds reproductibles.
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.10
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

# VST3 partout (Mac + Windows, reconnu par Ableton), AU en plus sur Mac.
set(TAPEBRAKE_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND TAPEBRAKE_FORMATS AU)
endif()

juce_add_plugin(TapeBrake
    COMPANY_NAME            "Leon Audio"
    BUNDLE_ID               com.leonaudio.tapebrake
    PLUGIN_MANUFACTURER_CODE Leon
    PLUGIN_CODE             TpBk
    FORMATS                 ${TAPEBRAKE_FORMATS}
    PRODUCT_NAME            "Tape Brake"
    IS_SYNTH                FALSE
    NEEDS_MIDI_INPUT        FALSE
    NEEDS_MIDI_OUTPUT       FALSE
    IS_MIDI_EFFECT          FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD ${TAPEBRAKE_COPY_AFTER_BUILD}
    VST3_CATEGORIES         Fx Modulation
    AU_MAIN_TYPE            kAudioUnitType_Effect)

juce_generate_juce_header(TapeBrake)

target_sources(TapeBrake PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(TapeBrake PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(TapeBrake
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
# Note : pas de LTO pour l'instant, builds CI plus rapides et plus fiables ;
# le DSP est léger, le gain serait négligeable.
