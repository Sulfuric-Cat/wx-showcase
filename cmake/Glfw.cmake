# Glfw.cmake -- the GLFW dependency, and nothing else.
#
# GLFW is optional. wxGLCanvas does not need it; it is used by the page that
# shows a GLFW window living next to the wxWidgets event loop.
#
# Cache variables
#   WXSHOWCASE_USE_GLFW      build the GLFW page (default: ON, except on macOS
#                            where GLFW and wxWidgets both want to own the
#                            NSApplication)
#   WXSHOWCASE_GLFW_VERSION  version to find or download
#
# Targets
#   deps::glfw  always defined; links GLFW when it is enabled
#
# Variables
#   WXSHOWCASE_HAVE_GLFW  TRUE when GLFW is available

include_guard(GLOBAL)

if(APPLE)
    set(_glfw_default OFF)
else()
    set(_glfw_default ON)
endif()
option(WXSHOWCASE_USE_GLFW "Build the page that opens a GLFW window" ${_glfw_default})
set(WXSHOWCASE_GLFW_VERSION "3.5.1" CACHE STRING "GLFW version to find or download")
set(WXSHOWCASE_GLFW_SHA256
    "ea79bc5feffc254c87291980c2d0bce9acebb68c4983b79f961dcd2cb8a611a0" CACHE STRING
    "SHA-256 of glfw-<version>.zip (empty to skip the check)")
mark_as_advanced(WXSHOWCASE_GLFW_SHA256)
unset(_glfw_default)

add_library(wxshowcase_dep_glfw INTERFACE)
add_library(deps::glfw ALIAS wxshowcase_dep_glfw)
set(WXSHOWCASE_HAVE_GLFW FALSE)

if(NOT WXSHOWCASE_USE_GLFW)
    message(STATUS "GLFW: disabled")
    return()
endif()

find_package(glfw3 ${WXSHOWCASE_GLFW_VERSION} CONFIG QUIET)

if(glfw3_FOUND)
    message(STATUS "GLFW: using installed ${glfw3_VERSION}")
else()
    message(STATUS "GLFW: building ${WXSHOWCASE_GLFW_VERSION} from source")

    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "Build the GLFW example programs")
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "Build the GLFW test programs")
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "Build the GLFW documentation")
    set(GLFW_INSTALL OFF CACHE BOOL "Generate installation target")
    if(UNIX AND NOT APPLE)
        # GLFW's Wayland backend needs wayland-scanner at build time; build
        # X11 only (which also runs under XWayland) when it is not installed.
        find_program(WXSHOWCASE_WAYLAND_SCANNER wayland-scanner)
        mark_as_advanced(WXSHOWCASE_WAYLAND_SCANNER)
        if(NOT WXSHOWCASE_WAYLAND_SCANNER)
            set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "Build support for Wayland")
        endif()
    endif()

    set(_glfw_hash)
    if(WXSHOWCASE_GLFW_SHA256)
        set(_glfw_hash URL_HASH "SHA256=${WXSHOWCASE_GLFW_SHA256}")
    endif()

    include(FetchContent)
    FetchContent_Declare(glfw3
        URL "https://github.com/glfw/glfw/releases/download/${WXSHOWCASE_GLFW_VERSION}/glfw-${WXSHOWCASE_GLFW_VERSION}.zip"
        ${_glfw_hash}
        DOWNLOAD_EXTRACT_TIMESTAMP ON
        EXCLUDE_FROM_ALL
        SYSTEM)
    FetchContent_MakeAvailable(glfw3)
    unset(_glfw_hash)
endif()

set(WXSHOWCASE_HAVE_GLFW TRUE)
target_link_libraries(wxshowcase_dep_glfw INTERFACE glfw)
