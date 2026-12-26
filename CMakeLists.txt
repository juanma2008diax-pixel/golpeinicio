cmake_minimum_required(VERSION 3.22)

project(PulseArc VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(PULSEARC_BUILD_TESTS "Build automated DSP, VST3 host, and UI snapshot tests" ON)
option(PULSEARC_COPY_PLUGIN_AFTER_BUILD "Copy VST3 to system VST3 folder after build" OFF)
option(PULSEARC_ENABLE_AUTO_MANIFEST "Generate VST3 moduleinfo.json manifest" ON)
set(JUCE_SOURCE_DIR "" CACHE PATH "Optional path to a local JUCE 8 source checkout")

# Locate or fetch JUCE 8.0.18-security
if(JUCE_SOURCE_DIR AND EXISTS "${JUCE_SOURCE_DIR}/CMakeLists.txt")
    message(STATUS "Using local JUCE source directory: ${JUCE_SOURCE_DIR}")
    add_subdirectory("${JUCE_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE" EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    message(STATUS "Fetching JUCE 8.0.18-security from GitHub...")
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.18-security
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

# Shared parameter ID definitions & pure DSP / Preset / Undo sources
set(PULSEARC_DSP_SOURCES
    Source/DSP/CurveData.cpp
    Source/DSP/CurveData.h
    Source/DSP/CurveEngine.cpp
    Source/DSP/CurveEngine.h
    Source/DSP/Metering.h
    Source/DSP/SidechainDetector.cpp
    Source/DSP/SidechainDetector.h
    Source/DSP/Smoothing.h
    Source/DSP/VolumeShaper.cpp
    Source/DSP/VolumeShaper.h
    Source/Presets/PresetData.cpp
    Source/Presets/PresetData.h
    Source/Presets/PresetManager.cpp
    Source/Presets/PresetManager.h
    Source/Undo/UndoHistory.cpp
    Source/Undo/UndoHistory.h
    Source/ParameterIDs.h
)

set(PULSEARC_UI_SOURCES
    Source/UI/Theme.h
    Source/UI/CustomLookAndFeel.cpp
    Source/UI/CustomLookAndFeel.h
    Source/UI/CurveEditor.cpp
    Source/UI/CurveEditor.h
    Source/UI/MeterComponent.cpp
    Source/UI/MeterComponent.h
    Source/UI/PresetBrowser.cpp
    Source/UI/PresetBrowser.h
    Source/UI/SettingsPanel.cpp
    Source/UI/SettingsPanel.h
)

set(PULSEARC_PLUGIN_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
)

# Reusable static core target for fast unit testing & clean modular builds
add_library(PulseArcCore STATIC ${PULSEARC_DSP_SOURCES})
target_include_directories(PulseArcCore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/Source")
target_link_libraries(PulseArcCore PUBLIC juce::juce_core juce::juce_audio_basics juce::juce_data_structures)
target_compile_definitions(PulseArcCore PUBLIC
    JUCE_STRICT_REFCOUNTEDPOINTER=1
    JUCE_USE_CURL=0
    JUCE_WEB_BROWSER=0
)

if(MSVC)
    target_compile_options(PulseArcCore PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(PulseArcCore PRIVATE -Wall -Wextra -Wpedantic -Wshadow)
endif()

# Main JUCE 8 Audio Plugin (VST3 + Standalone)
set(PULSEARC_FORMATS VST3 Standalone)

juce_add_plugin(PulseArc
    COMPANY_NAME "AetherDSP"
    COMPANY_WEBSITE "https://github.com/juanma2008diax-pixel/golpeinicio"
    COMPANY_EMAIL "support@aetherdsp.example"
    BUNDLE_ID "com.aetherdsp.pulsearc"
    PLUGIN_MANUFACTURER_CODE Adsp
    PLUGIN_CODE Plar
    PRODUCT_NAME "PulseArc"
    DESCRIPTION "Professional rhythmic volume shaper and sidechain ducker"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD ${PULSEARC_COPY_PLUGIN_AFTER_BUILD}
    VST3_AUTO_MANIFEST ${PULSEARC_ENABLE_AUTO_MANIFEST}
    VST3_CATEGORIES "Fx" "Dynamics" "Tools"
    FORMATS ${PULSEARC_FORMATS}
)

juce_generate_juce_header(PulseArc)

target_sources(PulseArc PRIVATE
    ${PULSEARC_PLUGIN_SOURCES}
    ${PULSEARC_UI_SOURCES}
)

target_include_directories(PulseArc PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source")

target_compile_definitions(PulseArc PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_VST3_EMULATE_MIDI_CC_WITH_PARAMETERS=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_STRICT_REFCOUNTEDPOINTER=1
    JUCE_MODAL_LOOPS_PERMITTED=0
)

if(MSVC)
    target_compile_options(PulseArc PRIVATE /W4 /permissive- /utf-8)
    target_compile_definitions(PulseArc PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX)
else()
    target_compile_options(PulseArc PRIVATE -Wall -Wextra -Wshadow)
endif()

target_link_libraries(PulseArc
    PRIVATE
        PulseArcCore
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# Testing & verification targets
if(PULSEARC_BUILD_TESTS)
    enable_testing()

    # 1. DSP, Curve, Preset, Automation & Real-time Safety Unit Tests
    juce_add_console_app(PulseArcTests
        PRODUCT_NAME "PulseArcTests"
        COMPANY_NAME "AetherDSP"
    )
    target_sources(PulseArcTests PRIVATE
        Tests/DspUnitTests.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        ${PULSEARC_UI_SOURCES}
    )
    target_include_directories(PulseArcTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source")
    target_compile_definitions(PulseArcTests PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_STRICT_REFCOUNTEDPOINTER=1
        JUCE_MODAL_LOOPS_PERMITTED=0
        PULSEARC_HEADLESS_BUILD=1
    )
    if(MSVC)
        target_compile_options(PulseArcTests PRIVATE /W3 /permissive- /utf-8)
    else()
        target_compile_options(PulseArcTests PRIVATE -Wall -Wextra)
    endif()
    target_link_libraries(PulseArcTests PRIVATE
        PulseArcCore
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_config_flags
    )
    add_test(NAME PulseArcDspAndProcessorTests COMMAND PulseArcTests)

    # 2. Factory Preset Exporter CLI (exports embedded presets to Presets/Factory/*.pulsearc)
    juce_add_console_app(PulseArcExportPresets
        PRODUCT_NAME "PulseArcExportPresets"
        COMPANY_NAME "AetherDSP"
    )
    target_sources(PulseArcExportPresets PRIVATE Tests/ExportPresetsTool.cpp)
    target_include_directories(PulseArcExportPresets PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source")
    target_link_libraries(PulseArcExportPresets PRIVATE PulseArcCore juce::juce_recommended_config_flags)

    # 3. Actual Compiled VST3 Binary Host Validation Test
    juce_add_console_app(PulseArcVst3HostTest
        PRODUCT_NAME "PulseArcVst3HostTest"
        COMPANY_NAME "AetherDSP"
    )
    target_sources(PulseArcVst3HostTest PRIVATE Tests/Vst3HostTest.cpp)
    target_include_directories(PulseArcVst3HostTest PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source")
    target_compile_definitions(PulseArcVst3HostTest PRIVATE
        JUCE_PLUGINHOST_VST3=1
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_STRICT_REFCOUNTEDPOINTER=1
    )
    target_link_libraries(PulseArcVst3HostTest PRIVATE
        PulseArcCore
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_recommended_config_flags
    )
    add_dependencies(PulseArcVst3HostTest PulseArc_VST3)

    # 4. Headless UI Snapshot Tool (renders PluginEditor to PNG for visual inspection)
    juce_add_console_app(PulseArcUiSnapshot
        PRODUCT_NAME "PulseArcUiSnapshot"
        COMPANY_NAME "AetherDSP"
    )
    target_sources(PulseArcUiSnapshot PRIVATE
        Tests/UiSnapshotTool.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        ${PULSEARC_UI_SOURCES}
    )
    target_include_directories(PulseArcUiSnapshot PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source")
    target_compile_definitions(PulseArcUiSnapshot PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_STRICT_REFCOUNTEDPOINTER=1
        JUCE_MODAL_LOOPS_PERMITTED=0
    )
    target_link_libraries(PulseArcUiSnapshot PRIVATE
        PulseArcCore
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_config_flags
    )
endif()
