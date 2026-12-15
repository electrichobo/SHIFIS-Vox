cmake_minimum_required(VERSION 3.24)
project(SHIFISVox VERSION 0.1.3 LANGUAGES C CXX)

option(SHIFIS_BUILD_PLUGIN "Build the VST3 plugin" ON)
include(CTest)

add_library(shifis_dsp STATIC src/VoiceChain.cpp src/Restoration.cpp)
target_include_directories(shifis_dsp PUBLIC src)
target_compile_features(shifis_dsp PUBLIC cxx_std_20)
set_target_properties(shifis_dsp PROPERTIES POSITION_INDEPENDENT_CODE ON)

if(BUILD_TESTING)
    add_executable(shifis_dsp_tests tests/VoiceChainTests.cpp)
    target_link_libraries(shifis_dsp_tests PRIVATE shifis_dsp)
    add_test(NAME shifis.dsp COMMAND shifis_dsp_tests)
endif()

if(SHIFIS_BUILD_PLUGIN)
    include(FetchContent)
    FetchContent_Declare(JUCE
        URL https://codeload.github.com/juce-framework/JUCE/zip/refs/tags/8.0.18-security
        URL_HASH SHA256=d0c0dca9db3f38da33f85059c1dd1c60e9e0bc4638b7867e187e85c2b0fdbb17
        DOWNLOAD_EXTRACT_TIMESTAMP FALSE)
    FetchContent_MakeAvailable(JUCE)
    juce_add_plugin(SHIFISVox
        COMPANY_NAME "SHIFIS"
        BUNDLE_ID "com.shifis.vox"
        PLUGIN_MANUFACTURER_CODE Shfs
        PLUGIN_CODE SVox
        FORMATS VST3
        VST3_CATEGORIES Fx Dynamics
        EDITOR_WANTS_KEYBOARD_FOCUS TRUE
        PRODUCT_NAME "SHIFIS-Vox")
    target_sources(SHIFISVox PRIVATE src/Plugin.cpp src/Console.cpp)
    target_compile_definitions(SHIFISVox PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_USE_WIN_WEBVIEW2=0 JUCE_MODAL_LOOPS_PERMITTED=0)
    target_link_libraries(SHIFISVox PRIVATE shifis_dsp juce::juce_audio_processors
        juce::juce_recommended_config_flags)
    if(BUILD_TESTING)
        add_executable(shifis_plugin_tests tests/PluginTests.cpp)
        target_include_directories(shifis_plugin_tests PRIVATE "${juce_SOURCE_DIR}/modules")
        target_compile_definitions(shifis_plugin_tests PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
        target_link_libraries(shifis_plugin_tests PRIVATE SHIFISVox shifis_dsp)
        add_test(NAME shifis.plugin COMMAND shifis_plugin_tests)
    endif()
endif()
