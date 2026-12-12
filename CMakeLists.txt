cmake_minimum_required(VERSION 3.25)
project(DeskBud VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

option(DESKBUD_BUILD_TESTS "Build the automated test suite" ON)
option(DESKBUD_DEPLOY_QT "Copy the Qt runtime next to the Windows executables" ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Widgets Quick QuickControls2 Network Sql Svg Test)
qt_standard_project_setup()

add_library(deskbud_warnings INTERFACE)
if(MSVC)
    target_compile_options(deskbud_warnings INTERFACE /W4 /permissive- /utf-8 /Zc:__cplusplus)
    target_compile_definitions(deskbud_warnings INTERFACE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
else()
    target_compile_options(deskbud_warnings INTERFACE -Wall -Wextra -Wpedantic -Wno-missing-field-initializers)
endif()
target_compile_definitions(deskbud_warnings INTERFACE
    QT_NO_KEYWORDS QT_NO_CAST_TO_ASCII DESKBUD_VERSION="${PROJECT_VERSION}")

add_subdirectory(engine)
add_subdirectory(platform)
add_subdirectory(ui)
add_subdirectory(apps/runtime)
add_subdirectory(apps/studio)
add_subdirectory(tools/budsheet)
add_subdirectory(tools/makeicon)

if(DESKBUD_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# Characters and animation packs ship as plain files, in exactly the format users author.
add_custom_target(deskbud_resources ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
            ${CMAKE_SOURCE_DIR}/resources/characters
            ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/resources/characters
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
            ${CMAKE_SOURCE_DIR}/resources/animations
            ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/resources/animations
    COMMENT "Copying characters and animations")
add_dependencies(deskbud-runtime deskbud_resources)
add_dependencies(deskbud-studio deskbud_resources)
add_dependencies(budsheet deskbud_resources)
