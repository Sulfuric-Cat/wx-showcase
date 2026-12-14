# Gettext.cmake -- the GNU gettext tools dependency, and nothing else.
#
# gettext is optional and only used at build time: msgfmt compiles the
# translation sources in data/locale/<lang>/*.po into the binary .mo
# catalogs that wxTranslations loads at run time.
#
# Variables
#   WXSHOWCASE_HAVE_GETTEXT  TRUE when msgfmt is available
#
# Functions
#   wxshowcase_compile_catalog(<out-var> PO <file.po> MO <file.mo>)
#       Adds the rule producing <file.mo>; <out-var> receives the output path
#       (or nothing when gettext is missing).

include_guard(GLOBAL)

find_package(Gettext QUIET)

if(GETTEXT_MSGFMT_EXECUTABLE)
    set(WXSHOWCASE_HAVE_GETTEXT TRUE)
    message(STATUS "gettext: msgfmt ${GETTEXT_VERSION_STRING}")
else()
    set(WXSHOWCASE_HAVE_GETTEXT FALSE)
    message(STATUS "gettext: msgfmt not found, translations will not be compiled")
endif()

function(wxshowcase_compile_catalog out_var)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "PO;MO" "")
    if(NOT arg_PO OR NOT arg_MO)
        message(FATAL_ERROR "wxshowcase_compile_catalog: PO and MO are required")
    endif()

    if(NOT WXSHOWCASE_HAVE_GETTEXT)
        set(${out_var} "" PARENT_SCOPE)
        return()
    endif()

    get_filename_component(_mo_dir "${arg_MO}" DIRECTORY)
    add_custom_command(
        OUTPUT "${arg_MO}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${_mo_dir}"
        COMMAND "${GETTEXT_MSGFMT_EXECUTABLE}" --check-format -o "${arg_MO}" "${arg_PO}"
        DEPENDS "${arg_PO}"
        COMMENT "Compiling translation ${arg_PO}"
        VERBATIM)
    set(${out_var} "${arg_MO}" PARENT_SCOPE)
endfunction()
