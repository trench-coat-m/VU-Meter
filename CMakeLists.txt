cmake_minimum_required(VERSION 3.22)
project(VUMeter VERSION 0.1.0 LANGUAGES C CXX)

add_subdirectory(external/JUCE)
juce_add_plugin(VUMeter
    COMPANY_NAME "trench-coat-m"
    BUNDLE_ID "io.github.trench-coat-m.vumeter"
    PLUGIN_MANUFACTURER_CODE Trcm
    PLUGIN_CODE Vum1
    FORMATS VST3
    VST3_CATEGORIES Fx Analyzer
    PRODUCT_NAME "VU Meter")

target_sources(VUMeter PRIVATE Source/PluginProcessor.cpp Source/MeterEditor.cpp)
target_compile_features(VUMeter PRIVATE cxx_std_17)
target_compile_definitions(VUMeter PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(VUMeter PRIVATE juce::juce_audio_processors
    PUBLIC juce::juce_recommended_config_flags)

include(CTest)
if(BUILD_TESTING)
    add_executable(VuDetectorTests Tests/VuDetectorTests.cpp)
    target_include_directories(VuDetectorTests PRIVATE Source)
    target_compile_features(VuDetectorTests PRIVATE cxx_std_17)
    add_test(NAME VuDetector COMMAND VuDetectorTests)
endif()
