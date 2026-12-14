# WxWidgets.cmake -- the wxWidgets dependency, and nothing else.
#
# Makes wxWidgets available either from an installed copy (CMake config
# package) or, when none is found, by downloading and building the official
# release tarball as part of this build.
#
# Cache variables
#   WXSHOWCASE_WXWIDGETS_VERSION   version to look for / download
#   WXSHOWCASE_WXWIDGETS_PROVIDER  AUTO   use an installed copy, else download
#                                  SYSTEM require an installed copy
#                                  FETCH  always download and build
#
# Targets
#   deps::wxbase     non-GUI part of wxWidgets (wx::base)
#   deps::wxwidgets  every wxWidgets library the showcase uses
#
# Variables
#   WXSHOWCASE_WX_OPTIONAL_LIBS  the optional libraries (gl, media, webview)
#                                that are actually available

include_guard(GLOBAL)

set(WXSHOWCASE_WXWIDGETS_VERSION "3.4.0" CACHE STRING
    "wxWidgets version to find or download")
set(WXSHOWCASE_WXWIDGETS_SHA256
    "e23668b201f7be4379db70006e307414657a1739300c3720f5915947533031f9" CACHE STRING
    "SHA-256 of wxWidgets-<version>.tar.bz2 (empty to skip the check)")
set(WXSHOWCASE_WXWIDGETS_PROVIDER "AUTO" CACHE STRING
    "Where wxWidgets comes from: AUTO, SYSTEM or FETCH")
set_property(CACHE WXSHOWCASE_WXWIDGETS_PROVIDER PROPERTY STRINGS AUTO SYSTEM FETCH)
mark_as_advanced(WXSHOWCASE_WXWIDGETS_SHA256)

if(NOT WXSHOWCASE_WXWIDGETS_PROVIDER MATCHES "^(AUTO|SYSTEM|FETCH)$")
    message(FATAL_ERROR
        "WXSHOWCASE_WXWIDGETS_PROVIDER must be AUTO, SYSTEM or FETCH, "
        "not '${WXSHOWCASE_WXWIDGETS_PROVIDER}'")
endif()

# Libraries the showcase cannot be built without ...
set(_wx_required base core net xml html aui ribbon propgrid richtext stc xrc qa)
# ... and those whose demo pages are compiled out when they are missing.
set(_wx_optional gl media webview)

# --- 1. An installed wxWidgets ----------------------------------------------
if(NOT WXSHOWCASE_WXWIDGETS_PROVIDER STREQUAL "FETCH")
    find_package(wxWidgets ${WXSHOWCASE_WXWIDGETS_VERSION} CONFIG QUIET
        COMPONENTS ${_wx_required}
        OPTIONAL_COMPONENTS ${_wx_optional})
endif()

if(wxWidgets_FOUND)
    message(STATUS "wxWidgets: using installed ${wxWidgets_VERSION} (${wxWidgets_DIR})")
elseif(WXSHOWCASE_WXWIDGETS_PROVIDER STREQUAL "SYSTEM")
    message(FATAL_ERROR
        "wxWidgets ${WXSHOWCASE_WXWIDGETS_VERSION} was not found. Point "
        "CMAKE_PREFIX_PATH (or wxWidgets_DIR) at an installation built with "
        "CMake, or set WXSHOWCASE_WXWIDGETS_PROVIDER to AUTO or FETCH.")
else()
    # --- 2. Download and build ----------------------------------------------
    message(STATUS
        "wxWidgets: building ${WXSHOWCASE_WXWIDGETS_VERSION} from source "
        "(the first build takes a while)")

    # Defaults for the nested build; -D<name>=... on the command line wins.
    set(wxBUILD_SHARED OFF CACHE BOOL "Build wx libraries as shared libs")
    set(wxBUILD_INSTALL OFF CACHE BOOL "Create install/uninstall target for wxWidgets")
    set(wxBUILD_SAMPLES OFF CACHE STRING "Build only important samples (SOME) or ALL")
    set(wxBUILD_TESTS OFF CACHE STRING "Build console tests (CONSOLE_ONLY) or ALL")
    set(wxBUILD_DEMOS OFF CACHE BOOL "Build demos")

    set(_wx_hash)
    if(WXSHOWCASE_WXWIDGETS_SHA256)
        set(_wx_hash URL_HASH "SHA256=${WXSHOWCASE_WXWIDGETS_SHA256}")
    endif()

    include(FetchContent)
    # The release tarball, unlike a git archive, contains the bundled
    # third-party libraries (zlib, libpng, expat, Scintilla, ...).
    FetchContent_Declare(wxWidgets
        URL "https://github.com/wxWidgets/wxWidgets/releases/download/v${WXSHOWCASE_WXWIDGETS_VERSION}/wxWidgets-${WXSHOWCASE_WXWIDGETS_VERSION}.tar.bz2"
        ${_wx_hash}
        DOWNLOAD_EXTRACT_TIMESTAMP ON
        EXCLUDE_FROM_ALL
        SYSTEM)
    FetchContent_MakeAvailable(wxWidgets)
    unset(_wx_hash)
endif()

# --- Targets the rest of the project links to --------------------------------
foreach(_lib IN LISTS _wx_required)
    if(NOT TARGET wx::${_lib})
        message(FATAL_ERROR
            "This wxWidgets build has no '${_lib}' library, which the showcase needs.")
    endif()
endforeach()

add_library(wxshowcase_dep_wxbase INTERFACE)
add_library(deps::wxbase ALIAS wxshowcase_dep_wxbase)
target_link_libraries(wxshowcase_dep_wxbase INTERFACE wx::base)

add_library(wxshowcase_dep_wxwidgets INTERFACE)
add_library(deps::wxwidgets ALIAS wxshowcase_dep_wxwidgets)

set(WXSHOWCASE_WX_OPTIONAL_LIBS)
foreach(_lib IN LISTS _wx_optional)
    if(TARGET wx::${_lib})
        list(APPEND WXSHOWCASE_WX_OPTIONAL_LIBS ${_lib})
    endif()
endforeach()

# Listed from the most to the least dependent library, which is the order a
# static link needs.
foreach(_lib IN ITEMS webview media gl qa xrc stc richtext propgrid ribbon aui html xml net core base)
    if(TARGET wx::${_lib})
        target_link_libraries(wxshowcase_dep_wxwidgets INTERFACE wx::${_lib})
    endif()
endforeach()

message(STATUS "wxWidgets: optional libraries available: ${WXSHOWCASE_WX_OPTIONAL_LIBS}")

unset(_lib)
unset(_wx_required)
unset(_wx_optional)
