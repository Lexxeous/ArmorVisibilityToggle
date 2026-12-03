cmake_minimum_required(VERSION 3.21)

project(
    ArmorVisibilityToggle
    VERSION 0.7.0
    LANGUAGES CXX
)

option(AVT_BUILD_PLUGIN "Build the Windows SKSE plugin" ON)
option(AVT_BUILD_TESTS "Build portable visibility policy tests" ON)

if(AVT_BUILD_TESTS)
    enable_testing()
    add_executable(avt_policy_tests tests/visibility_policy.cpp)
    target_compile_features(avt_policy_tests PRIVATE cxx_std_20)
    target_include_directories(avt_policy_tests PRIVATE src)
    add_test(NAME visibility_policy COMMAND avt_policy_tests)
    add_executable(avt_category_tests tests/category_policy.cpp)
    target_compile_features(avt_category_tests PRIVATE cxx_std_23)
    target_include_directories(avt_category_tests PRIVATE src)
    add_test(NAME category_policy COMMAND avt_category_tests)
    add_executable(avt_appearance_tests tests/appearance_policy.cpp)
    target_compile_features(avt_appearance_tests PRIVATE cxx_std_23)
    target_include_directories(avt_appearance_tests PRIVATE src)
    add_test(NAME appearance_policy COMMAND avt_appearance_tests)
    add_executable(avt_licentia_tests tests/licentia_edges.cpp)
    target_compile_features(avt_licentia_tests PRIVATE cxx_std_23)
    target_include_directories(avt_licentia_tests PRIVATE src)
    add_test(NAME licentia_edges COMMAND avt_licentia_tests)
    if(WIN32)
        find_program(AVT_POWERSHELL NAMES powershell REQUIRED)
        add_test(NAME windows_build_preflight COMMAND "${AVT_POWERSHELL}" -NoProfile -ExecutionPolicy Bypass -File "${CMAKE_CURRENT_SOURCE_DIR}/tests/build_preflight.ps1")
    endif()
endif()

if(NOT AVT_BUILD_PLUGIN)
    return()
endif()

if(NOT WIN32 OR NOT MSVC)
    message(FATAL_ERROR "The SKSE DLL requires Windows/MSVC. Use -DAVT_BUILD_PLUGIN=OFF for portable tests.")
endif()

# The pinned CommonLib export refers to Microsoft::DirectXTK but its config
# only calls find_dependency(spdlog). Load DirectXTK before importing CommonLib.
find_package(nlohmann_json CONFIG REQUIRED)
find_package(directxtk CONFIG REQUIRED)
find_package(CommonLibSSE CONFIG REQUIRED)

add_commonlibsse_plugin(
    ${PROJECT_NAME}
    SOURCES
        src/plugin.cpp
        src/SceneVisibility.cpp
        src/Appearance.cpp
        src/ORefit.cpp
)

target_link_libraries(${PROJECT_NAME} PRIVATE nlohmann_json::nlohmann_json)
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_23)
target_precompile_headers(${PROJECT_NAME} PRIVATE src/PCH.h)
target_compile_definitions(${PROJECT_NAME} PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Put the raw DLL in build/mod/ so the packaging script has a predictable source.
add_custom_command(
    TARGET ${PROJECT_NAME}
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_BINARY_DIR}/mod/SKSE/Plugins"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:${PROJECT_NAME}>"
        "${CMAKE_BINARY_DIR}/mod/SKSE/Plugins/$<TARGET_FILE_NAME:${PROJECT_NAME}>"
    VERBATIM
)
