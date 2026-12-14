# Catch2.cmake -- the Catch2 test framework dependency, and nothing else.
#
# Only included when the tests are enabled. Uses an installed Catch2 v3 when
# there is one and otherwise builds the pinned release.
#
# Targets
#   deps::catch2  Catch2 with its default main()
#
# Also puts the directory with Catch2's CMake helpers on CMAKE_MODULE_PATH so
# that include(Catch) / catch_discover_tests() work.

include_guard(GLOBAL)

set(WXSHOWCASE_CATCH2_VERSION "3.16.1" CACHE STRING "Catch2 version to find or download")

find_package(Catch2 3 CONFIG QUIET)

if(Catch2_FOUND)
    message(STATUS "Catch2: using installed ${Catch2_VERSION}")
    list(APPEND CMAKE_MODULE_PATH "${Catch2_DIR}")
else()
    message(STATUS "Catch2: building ${WXSHOWCASE_CATCH2_VERSION} from source")
    include(FetchContent)
    FetchContent_Declare(Catch2
        GIT_REPOSITORY "https://github.com/catchorg/Catch2.git"
        GIT_TAG "v${WXSHOWCASE_CATCH2_VERSION}"
        GIT_SHALLOW ON
        EXCLUDE_FROM_ALL
        SYSTEM)
    FetchContent_MakeAvailable(Catch2)
    list(APPEND CMAKE_MODULE_PATH "${catch2_SOURCE_DIR}/extras")
endif()

add_library(wxshowcase_dep_catch2 INTERFACE)
add_library(deps::catch2 ALIAS wxshowcase_dep_catch2)
target_link_libraries(wxshowcase_dep_catch2 INTERFACE Catch2::Catch2WithMain)
