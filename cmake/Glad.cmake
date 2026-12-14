# Glad.cmake -- the glad2 OpenGL loader dependency, and nothing else.
#
# glad2 is a generator, not a library: its output for "OpenGL 3.3 core, with
# the built-in loader and multi-context (MX) support" is checked in under
# external/glad, so building needs neither Python nor network access. Run
# tools/generate-glad.sh to regenerate it (for another GL version, say).
#
# glad's loader opens the system OpenGL library itself at run time, which is
# why there is no find_package(OpenGL) anywhere in this project.
#
# Targets
#   deps::glad  static library with the generated loader

include_guard(GLOBAL)

set(_glad_dir "${PROJECT_SOURCE_DIR}/external/glad")
if(NOT EXISTS "${_glad_dir}/src/gl.c")
    message(FATAL_ERROR
        "The generated glad2 sources are missing from ${_glad_dir}; "
        "run tools/generate-glad.sh to create them.")
endif()

add_library(wxshowcase_dep_glad STATIC
    "${_glad_dir}/src/gl.c"
    "${_glad_dir}/include/glad/gl.h"
    "${_glad_dir}/include/KHR/khrplatform.h")
add_library(deps::glad ALIAS wxshowcase_dep_glad)

target_include_directories(wxshowcase_dep_glad SYSTEM PUBLIC "${_glad_dir}/include")
# The loader uses dlopen() on Unix; CMAKE_DL_LIBS is empty where it isn't needed.
target_link_libraries(wxshowcase_dep_glad PRIVATE ${CMAKE_DL_LIBS})
set_target_properties(wxshowcase_dep_glad PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    FOLDER "external")

message(STATUS "glad2: using the generated loader in external/glad")
unset(_glad_dir)
