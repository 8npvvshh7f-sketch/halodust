cmake_minimum_required(VERSION 3.22)
project(Halodust VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Use -DJUCE_DIR=/path/to/JUCE for a local copy, otherwise it is downloaded.
set(JUCE_DIR "" CACHE PATH "Local JUCE checkout")
if(JUCE_DIR)
  add_subdirectory("${JUCE_DIR}" juce)
else()
  include(FetchContent)
  FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                       GIT_TAG 2c30378c68f3a28774cb91b27bd2321992767d96)
  FetchContent_MakeAvailable(juce)
endif()

set(FORMATS VST3)
if(APPLE)
  set(FORMATS VST3 AU Standalone)
elseif(WIN32)
  set(FORMATS VST3 Standalone)
endif()

juce_add_plugin(Halodust
  COMPANY_NAME "Halodust Audio"
  PLUGIN_MANUFACTURER_CODE Hldt
  PLUGIN_CODE Hdst
  BUNDLE_ID com.halodust.halodust
  FORMATS ${FORMATS}
  PRODUCT_NAME "Halodust"
  VST3_CATEGORIES Fx Modulation
  MICROPHONE_PERMISSION_ENABLED TRUE)

target_sources(Halodust PRIVATE plugin/Processor.cpp plugin/Editor.cpp)
target_compile_definitions(Halodust PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0
  JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XINPUT=0)
target_link_libraries(Halodust
  PRIVATE juce::juce_audio_processors juce::juce_gui_basics
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

option(HALODUST_TESTS "Build engine, host and screenshot tests" OFF)
if(HALODUST_TESTS)
  add_executable(dsp_test tests/dsp_test.cpp)

  juce_add_console_app(host_test)
  target_sources(host_test PRIVATE tests/host_test.cpp)
  target_compile_definitions(host_test PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
    JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XINPUT=0)
  target_link_libraries(host_test PRIVATE juce::juce_audio_processors juce::juce_recommended_config_flags)

  add_executable(screenshot tests/screenshot.cpp)
  target_link_libraries(screenshot PRIVATE Halodust)
  target_include_directories(screenshot PRIVATE $<TARGET_PROPERTY:Halodust,INCLUDE_DIRECTORIES>)
  target_compile_definitions(screenshot PRIVATE $<TARGET_PROPERTY:Halodust,COMPILE_DEFINITIONS>)
endif()
