cmake_minimum_required(VERSION 3.22)

# Minimum macOS target (matches upstream Dexed)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum OS X deployment version")

project(TlmSignatureKeys VERSION 0.1.0)

set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

if(CMAKE_BUILD_TYPE STREQUAL "Release")
    set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE INTERNAL "")
endif()

# Dexed's Logger derives DEXED_VERSION from DEXED_ID
add_compile_definitions(DEXED_ID=TLM010)

# ---------------------------------------------------------------------------
# Dependencies, fetched at configure time (pinned to the exact commits
# upstream Dexed uses, so the audio engine is bit-identical to upstream).
# ---------------------------------------------------------------------------
include(FetchContent)

FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        dabd5ad13cd869cba41046947fffc8e5ce5cd662)
FetchContent_Declare(mtsesp
    GIT_REPOSITORY https://github.com/ODDSound/MTS-ESP.git
    GIT_TAG        803c3aab3d43dfaea430a1084ab31b606f5cd72c)
FetchContent_Declare(tuninglib
    GIT_REPOSITORY https://github.com/surge-synthesizer/tuning-library.git
    GIT_TAG        6fa04a024dc9174eebba3b5703f2bbc5fa23fb9e)

FetchContent_MakeAvailable(JUCE mtsesp tuninglib)

add_subdirectory(source)
