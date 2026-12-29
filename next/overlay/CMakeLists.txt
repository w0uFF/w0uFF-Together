cmake_minimum_required(VERSION 3.24)

# Offline, platform-independent unit tests (no Unreal SDK/MSVC required).
option(WOUFF_TESTS_ONLY "Configure only the pure C++ unit tests" OFF)
if(WOUFF_TESTS_ONLY)
    project(wouff_tests LANGUAGES CXX)
    enable_testing()
    foreach(test_name stream_overlay_frame_test menu_shortcut_policy_test native_manual_tp_return_test race_control_layout_test main_timer_display_test discord_presence_order_test dashboard_tile_summary_test dashboard_fixed_layout_test session_section_policy_test session_master_policy_test wiki_link_policy_test studio_interface_test startup_intro_preference_test full_reset_policy_test feature_registry_test practice_checkpoints_test teleport_mailbox_test character_telemetry_test pak_asset_probe_test race_rules_test ghost_archive_test ghost_import_job_test ghost_rig_test ghost_session_test practice_splits_test hud_placement_test chain_probe_test input_overlay_sample_test hud_snapshot_mailbox_test performance_audit_test mailbox_audit_test)
        add_executable(${test_name} tests/${test_name}.cpp)
        target_include_directories(${test_name} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
        target_compile_features(${test_name} PRIVATE cxx_std_20)
        add_test(NAME ${test_name} COMMAND ${test_name})
    endforeach()
    find_package(Threads REQUIRED)
    target_link_libraries(input_overlay_sample_test PRIVATE Threads::Threads)
    target_link_libraries(hud_snapshot_mailbox_test PRIVATE Threads::Threads)
    target_link_libraries(ghost_import_job_test PRIVATE Threads::Threads)
    set(WOUFF_PROFILE_JSON_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/json/single_include" CACHE PATH "Pinned nlohmann JSON header directory")
    if(EXISTS "${WOUFF_PROFILE_JSON_INCLUDE_DIR}/nlohmann/json.hpp")
        add_executable(settings_profiles_json_test tests/settings_profiles_json_test.cpp)
        target_include_directories(settings_profiles_json_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src" "${WOUFF_PROFILE_JSON_INCLUDE_DIR}")
        target_compile_features(settings_profiles_json_test PRIVATE cxx_std_20)
        add_test(NAME settings_profiles_json_test COMMAND settings_profiles_json_test)
        add_executable(speedrun_leaderboard_test tests/speedrun_leaderboard_test.cpp)
        target_include_directories(speedrun_leaderboard_test PRIVATE "${WOUFF_PROFILE_JSON_INCLUDE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/src")
        target_compile_features(speedrun_leaderboard_test PRIVATE cxx_std_20)
        target_link_libraries(speedrun_leaderboard_test PRIVATE Threads::Threads)
        if(WIN32)
            target_link_libraries(speedrun_leaderboard_test PRIVATE winhttp)
        endif()
        add_test(NAME speedrun_leaderboard_test COMMAND speedrun_leaderboard_test)
    endif()
    # Real ImGui production-control fixture, using the repository-pinned
    # renderer core and original Storopia font, never a substitute UI mock.
    set(WOUFF_STUDIO_IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui" CACHE PATH "Pinned ImGui source directory")
    set(WOUFF_STUDIO_ROM_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/rom/src" CACHE PATH "Pinned ROM font source directory")
    if(EXISTS "${WOUFF_STUDIO_IMGUI_DIR}/imgui.cpp" AND EXISTS "${WOUFF_STUDIO_ROM_DIR}/fonts/storopia.cpp")
        add_executable(studio_menu_shortcuts_imgui_test tests/studio_menu_shortcuts_imgui_test.cpp
            "${WOUFF_STUDIO_IMGUI_DIR}/imgui.cpp" "${WOUFF_STUDIO_IMGUI_DIR}/imgui_draw.cpp"
            "${WOUFF_STUDIO_IMGUI_DIR}/imgui_tables.cpp" "${WOUFF_STUDIO_IMGUI_DIR}/imgui_widgets.cpp"
            "${WOUFF_STUDIO_ROM_DIR}/fonts/storopia.cpp")
        target_include_directories(studio_menu_shortcuts_imgui_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src" "${WOUFF_STUDIO_IMGUI_DIR}" "${WOUFF_STUDIO_ROM_DIR}")
        target_compile_features(studio_menu_shortcuts_imgui_test PRIVATE cxx_std_20)
        add_test(NAME studio_menu_shortcuts_imgui_test COMMAND studio_menu_shortcuts_imgui_test)
    endif()
    return()
endif()

# Optional platform-independent dependency check (no Windows SDK needed).
option(WOUFF_VALIDATE_DEPS_ONLY "Validate local dependency tree without compiling the Windows DLL" OFF)
if(WOUFF_VALIDATE_DEPS_ONLY)
    project(wouff_dependency_check LANGUAGES NONE)
    include(cmake_scripts/offline_deps.cmake)
    return()
endif()

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(w0uFFTogether CXX C ASM_MASM)

set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

set(SRC_DIR "${PROJECT_SOURCE_DIR}/src")

# Offline source overrides must be set before FetchContent is invoked by ROM.
include(cmake_scripts/offline_deps.cmake)

# Fetch modules
message("\nFetching modules")
include(cmake_scripts/git.cmake)
include(cmake_scripts/rom.cmake)
include(cmake_scripts/utfcpp.cmake)

message(STATUS "w0uFFTogether")
file(GLOB_RECURSE SRC_MAIN
    "${SRC_DIR}/**.hpp"
    "${SRC_DIR}/**.h"
    "${SRC_DIR}/**.cpp"
    "${SRC_DIR}/**.cc"
    "${SRC_DIR}/**.cxx"
    "${SRC_DIR}/**.asm"
    "${SRC_DIR}/**.def"
    "${SRC_DIR}/**.rc"
)

add_compile_options(/bigobj)
add_compile_options(/EHsc)
add_compile_options("$<$<C_COMPILER_ID:MSVC>:/utf-8>")
add_compile_options("$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")

if (FINAL)
    add_compile_definitions(FINAL)
endif()

add_library(w0uFFTogether MODULE "${SRC_MAIN}")

set_property(GLOBAL PROPERTY USE_FOLDERS ON)
set_property(TARGET w0uFFTogether PROPERTY CXX_STANDARD 23)

source_group(TREE ${SRC_DIR} PREFIX "src" FILES ${SRC_MAIN})

target_include_directories(w0uFFTogether PRIVATE
    "${SRC_DIR}"
    "${utfcpp_SOURCE_DIR}/source"
)

target_precompile_headers(w0uFFTogether PRIVATE "${SRC_DIR}/common.hpp")

target_link_libraries(w0uFFTogether PRIVATE ReturnOfModdingBase comctl32)

# Warnings as errors
#set_property(TARGET w0uFFTogether PROPERTY COMPILE_WARNING_AS_ERROR ON)

add_compile_definitions(w0uFFTogether
    "_CRT_SECURE_NO_WARNINGS"
    "NOMINMAX"
    "WIN32_LEAN_AND_MEAN"
)

if (MSVC)
    if (FINAL)
        # Aggresive inlining (Release)
        string(REPLACE "Ob2" "Ob3" CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE}")
        # Aggresive inlining (RelWithDebInfo)
        string(REPLACE "Ob1" "Ob3" CMAKE_CXX_FLAGS_RELWITHDEBINFO "${CMAKE_CXX_FLAGS_RELWITHDEBINFO}")
        # Enable intrinsics
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /Oi")
        # Favor fast code
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /Ot")
        # -ffast-math (fused multiply-add if the arch allows)
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /fp:fast")
        # Whole program optimization
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /GL")
        # Function-level linking
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /Gy")
        # Disable Buffer Security Check
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /GS-")
        # Package global data in COMDAT sections for optimization.
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /Gw")

        # For all objects:
        # - strip unused functions
        # - fold identical functions
        # - link-time code generation
        string(REPLACE "INCREMENTAL" "INCREMENTAL:NO" CMAKE_EXE_LINKER_FLAGS_RELWITHDEBINFO "${CMAKE_EXE_LINKER_FLAGS_RELWITHDEBINFO}")
        string(REPLACE "INCREMENTAL" "INCREMENTAL:NO" CMAKE_SHARED_LINKER_FLAGS_RELWITHDEBINFO "${CMAKE_SHARED_LINKER_FLAGS_RELWITHDEBINFO}")
        string(REPLACE "INCREMENTAL" "INCREMENTAL:NO" CMAKE_MODULE_LINKER_FLAGS_RELWITHDEBINFO "${CMAKE_MODULE_LINKER_FLAGS_RELWITHDEBINFO}")
        set(CMAKE_EXE_LINKER_FLAGS_RELWITHDEBINFO "${CMAKE_EXE_LINKER_FLAGS_RELWITHDEBINFO} /OPT:ICF,REF /LTCG")
        set(CMAKE_SHARED_LINKER_FLAGS_RELWITHDEBINFO "${CMAKE_SHARED_LINKER_FLAGS_RELWITHDEBINFO} /OPT:ICF,REF /LTCG")
        set(CMAKE_MODULE_LINKER_FLAGS_RELWITHDEBINFO "${CMAKE_MODULE_LINKER_FLAGS_RELWITHDEBINFO} /OPT:ICF,REF /LTCG")

        set(CMAKE_EXE_LINKER_FLAGS_RELWITHDEBINFO "${CMAKE_EXE_LINKER_FLAGS_RELWITHDEBINFO} /PDBALTPATH:d3d12.pdb")
        set(CMAKE_SHARED_LINKER_FLAGS_RELWITHDEBINFO "${CMAKE_SHARED_LINKER_FLAGS_RELWITHDEBINFO} /PDBALTPATH:d3d12.pdb")
        set(CMAKE_MODULE_LINKER_FLAGS_RELWITHDEBINFO "${CMAKE_MODULE_LINKER_FLAGS_RELWITHDEBINFO} /PDBALTPATH:d3d12.pdb")
    endif()
endif()

# Run a standalone, actual HWND/ImGui fixture on the existing Windows CI.
# The workflow builds w0uFFTogether explicitly, so the fixture is a CI-only
# dependency rather than a new workflow requiring elevated GitHub scope.
if(WIN32 AND "$ENV{GITHUB_ACTIONS}" STREQUAL "true")
    set(STREAM_FIXTURE_IMGUI "${PROJECT_SOURCE_DIR}/third_party/imgui")
    if(NOT EXISTS "${STREAM_FIXTURE_IMGUI}/imgui.h")
        message(FATAL_ERROR "Pinned ImGui source missing for stream window fixture")
    endif()
    add_executable(stream_overlay_window_fixture
        tests/stream_overlay_window_fixture.cpp
        src/gui/stream_overlay_windows.cpp
        "${STREAM_FIXTURE_IMGUI}/imgui.cpp"
        "${STREAM_FIXTURE_IMGUI}/imgui_draw.cpp"
        "${STREAM_FIXTURE_IMGUI}/imgui_tables.cpp"
        "${STREAM_FIXTURE_IMGUI}/imgui_widgets.cpp")
    target_include_directories(stream_overlay_window_fixture PRIVATE "${SRC_DIR}" "${STREAM_FIXTURE_IMGUI}")
    target_compile_features(stream_overlay_window_fixture PRIVATE cxx_std_20)
    target_link_libraries(stream_overlay_window_fixture PRIVATE user32 gdi32)
    add_custom_target(verify_stream_overlay_window
        COMMAND "$<TARGET_FILE:stream_overlay_window_fixture>"
        DEPENDS stream_overlay_window_fixture
        COMMENT "Verify independent non-activating desktop HUD windows with real ImGui capture"
        VERBATIM)
    add_dependencies(w0uFFTogether verify_stream_overlay_window)
endif()

set_target_properties(w0uFFTogether PROPERTIES OUTPUT_NAME "d3d12_")
