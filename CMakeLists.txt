# Parhelion -- a generator for trance, tracks and DJ sets (docs/PLAN.md).
#
# Layout:
#   Core/         framework-free engine (static library ParhelionCore)
#   Tools/render  parh_render: offline render, MIDI export, stems
#   Tests/        parh_selftest and the vector-path variants of parh_vectest
#   Plugin/       JUCE VST3 + Standalone (Phase 6)
#   Quest/        native OpenXR app (Phase 7)
#
# Copied from Totality's root CMakeLists.txt at 4d3c0d2 (29.09.2026), which was built after Ephemeris's; the rules are theirs.
cmake_minimum_required(VERSION 3.22)
project(Parhelion VERSION 1.5.0 LANGUAGES C CXX)

# The family's layout (01.10.2026): build/<preset>, bin/<preset>, dist/, work/ -- cmake/Family.cmake,
# CMakePresets.json and build.ps1, the same in every repository of the family.
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/Family.cmake)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# One source of truth for the version: this project() line.
add_compile_definitions(PARH_VERSION="${PROJECT_VERSION}")

option(PARH_BUILD_TOOLS "Build parh_render and the tests" ON)
# The plugin is a desktop artefact (JUCE cannot cross-compile its helper for Android).
if(ANDROID)
    option(PARH_BUILD_PLUGIN "Build the JUCE plugin (VST3 + Standalone)" OFF)
else()
    option(PARH_BUILD_PLUGIN "Build the JUCE plugin (VST3 + Standalone)" ON)
endif()
set(PARH_JUCE_TAG "9.0.1" CACHE STRING "JUCE git tag to fetch when no local checkout is found")
option(PARH_AVX2 "Build the x86-64 core with AVX2 + FMA" ON)
option(PARH_STATIC_RUNTIME "Link the MSVC runtime statically (for distribution)" OFF)
# The distribution is what links the runtime statically: such a build knows no path of this machine's source tree.
option(PARH_SHIP "A build for other machines: no path into this source tree inside the binaries" ${PARH_STATIC_RUNTIME})

if(MSVC)
    add_compile_options(/MP)
endif()
if(PARH_STATIC_RUNTIME AND MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# No fast-math and no floating-point contraction: the offline render is the determinism oracle and the lane paths
# (Vec.h) are tested bit for bit against the scalar path. Clang contracts a*b+c by default; Intel's icx does even
# under /fp:precise (measured in Phosphene, 23.09.2026).
if(NOT MSVC)
    add_compile_options(-ffp-contract=off)
endif()
if(CMAKE_CXX_COMPILER_ID STREQUAL "IntelLLVM")
    add_compile_options(/fp:precise /Qfma- /clang:-Wno-overriding-option)
endif()
if(ANDROID)
    set(PARH_AVX2 OFF CACHE BOOL "" FORCE)
endif()

add_subdirectory(Core)
if(PARH_BUILD_TOOLS)
    enable_testing()
    family_doccheck()   # every entity documented (cmake/Family.cmake, 01.10.2026)
    # What the generators share (25.12.2026): the files Tools/family/sync_shared.py copies from their one home. A second.
    find_package(Python3 COMPONENTS Interpreter QUIET)
    if(Python3_Interpreter_FOUND)
        add_test(NAME shared_in_sync COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/Tools/family/sync_shared.py"
                 --check)
    endif()
    add_subdirectory(Tools/render)
    family_soundcheck(parh_render)   # the sound regression check (Tools/soundcheck.py, 02.10.2026)
    family_harmonycheck(parh_render)   # how much of the scores grates (Tools/harmonycheck.py, 23.12.2026)
    family_melodycheck(parh_render)
    family_varietycheck(parh_render)
    family_formcheck(parh_render)   # what comes back and what is new (Tools/formcheck.py, 25.12.2026)
    add_subdirectory(Tools/pianoprobe)
    add_subdirectory(Tools/orchprobe)
    # Every preset against the pitch of its note (Tools/tuning_audit.py).
    add_subdirectory(Tools/tunebench)
    add_subdirectory(Tests)
endif()

# The plugin (Phase 6). JUCE from ThirdParty/JUCE, else from the sibling Phosphene's checkout, else fetched. Nothing
# under Core/ includes JUCE.
if(PARH_BUILD_PLUGIN)
    family_juce(${PARH_JUCE_TAG})   # ThirdParty/JUCE, the sibling Phosphene's, or fetched (cmake/Family.cmake)
    add_subdirectory(Plugin)
    # Parhelion Sets: tracks and DJ sets rendered into WAV, FLAC, Ogg Vorbis or MP3, faster than real time
    # (16.10.2026), on the family's render app (Tools/renderapp/RenderKit.h).
    add_subdirectory(Tools/renderapp)
    # The built VST3 loaded the way a DAW loads it (Tests/vst3test.cpp). Here and not in Tests/, because the plugin
    # target has to exist first.
    if(PARH_BUILD_TOOLS)
        add_executable(parh_vst3test Tests/vst3test.cpp)
        target_link_libraries(parh_vst3test PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
        target_compile_definitions(parh_vst3test PRIVATE JUCE_STANDALONE_APPLICATION=1 JUCE_PLUGINHOST_VST3=1
                                   JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
                                   JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0)
        add_dependencies(parh_vst3test Parhelion_VST3)
        if(MSVC)
            target_compile_options(parh_vst3test PRIVATE /W4 /permissive- /utf-8)
            target_link_options(parh_vst3test PRIVATE "LINKER:/STACK:16777216")
        elseif(APPLE)
            target_link_options(parh_vst3test PRIVATE "LINKER:-stack_size,0x1000000")
        endif()
        add_test(NAME vst3test COMMAND parh_vst3test "$<TARGET_FILE:Parhelion_VST3>")
        set_tests_properties(vst3test PROPERTIES LABELS "audio;slow" PROCESSORS 3 ENVIRONMENT_MODIFICATION "PARH_MUTE=unset:")
        # Tracktion's pluginval (v1.0.4, unpacked into ThirdParty/pluginval or the sibling Ephemeris's, not in the
        # repository) at its highest strictness, where it is there. Muted: it plays the plugin through its own tests only.
        set(PARH_PLUGINVAL "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/pluginval/pluginval.exe")
        if(NOT EXISTS "${PARH_PLUGINVAL}")
            set(PARH_PLUGINVAL "${CMAKE_CURRENT_SOURCE_DIR}/../BerlinSchoolGenerator/ThirdParty/pluginval/pluginval.exe")
        endif()
        if(EXISTS "${PARH_PLUGINVAL}")
            add_test(NAME pluginval COMMAND "${PARH_PLUGINVAL}" --strictness-level 10 --timeout-ms 900000
                     --validate "$<TARGET_FILE_DIR:Parhelion_VST3>/../..")
            set_tests_properties(pluginval PROPERTIES LABELS "audio;slow" PROCESSORS 3 ENVIRONMENT "PARH_MUTE=1")
        endif()
    endif()
endif()
