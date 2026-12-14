# Run-time data: copied next to the executable after every build and installed
# to <prefix>/share/wxshowcase. See wxshowcase::ui::DataDir() for how the
# program finds it.

set(_data_dirs help html images xrc)
set(_languages ar de es fr ja ru)

# Translations: data/locale/<lang>/wxshowcase.po -> .../wxshowcase.mo
set(_catalogs)
foreach(_lang IN LISTS _languages)
    wxshowcase_compile_catalog(_mo
        PO "${CMAKE_CURRENT_SOURCE_DIR}/locale/${_lang}/wxshowcase.po"
        MO "${CMAKE_CURRENT_BINARY_DIR}/locale/${_lang}/wxshowcase.mo")
    if(_mo)
        list(APPEND _catalogs "${_mo}")
        install(FILES "${_mo}" DESTINATION "${CMAKE_INSTALL_DATADIR}/wxshowcase/locale/${_lang}")
    endif()
endforeach()

set(_copy_commands)
foreach(_dir IN LISTS _data_dirs)
    list(APPEND _copy_commands
        COMMAND "${CMAKE_COMMAND}" -E copy_directory_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/${_dir}" "$<TARGET_FILE_DIR:wxshowcase>/data/${_dir}")
    install(DIRECTORY "${_dir}" DESTINATION "${CMAKE_INSTALL_DATADIR}/wxshowcase")
endforeach()
if(_catalogs)
    list(APPEND _copy_commands
        COMMAND "${CMAKE_COMMAND}" -E copy_directory_if_different
            "${CMAKE_CURRENT_BINARY_DIR}/locale" "$<TARGET_FILE_DIR:wxshowcase>/data/locale")
endif()

add_custom_target(wxshowcase_data ALL
    ${_copy_commands}
    DEPENDS ${_catalogs}
    COMMENT "Copying data files next to the executable"
    VERBATIM)
add_dependencies(wxshowcase_data wxshowcase)
