cmake_minimum_required(VERSION 3.28)

project(wxshowcase
    VERSION 1.0.0
    DESCRIPTION "A tour of the wxWidgets cross-platform GUI library"
    LANGUAGES C CXX)  # C is for the generated glad loader

# --- Project-wide settings ---------------------------------------------------
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS Debug Release RelWithDebInfo MinSizeRel)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

option(WXSHOWCASE_BUILD_TESTS "Build the unit tests" ${PROJECT_IS_TOP_LEVEL})
option(WXSHOWCASE_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

# Everything runnable ends up in <build>/bin, next to a copy of data/.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/bin")

include(GNUInstallDirs)

# Warning flags for the project's own targets. MSVC is also true for clang-cl,
# which understands the same options.
function(wxshowcase_set_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8)
        target_compile_definitions(${target} PRIVATE NOMINMAX _CRT_SECURE_NO_WARNINGS)
        if(WXSHOWCASE_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
        if(WXSHOWCASE_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
    endif()
endfunction()

# --- Dependencies: one module in cmake/ per dependency -----------------------
list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")

include(WxWidgets)
include(Glad)
include(Glfw)
include(Gettext)

# --- The project itself (Pitchfork layout) -----------------------------------
add_subdirectory(src)
add_subdirectory(data)

if(WXSHOWCASE_BUILD_TESTS)
    include(CTest)
    include(Catch2)
    add_subdirectory(tests)
endif()
