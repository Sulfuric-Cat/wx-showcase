# --- wxshowcase::core --------------------------------------------------------
# The part of the program without any GUI dependency. It is a library of its
# own so that tests/ can link it without needing a display.
add_library(wxshowcase_core STATIC
    wxshowcase/core/page_registry.cpp
    wxshowcase/core/page_registry.hpp)
add_library(wxshowcase::core ALIAS wxshowcase_core)

target_include_directories(wxshowcase_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(wxshowcase_core PUBLIC deps::wxbase)
wxshowcase_set_warnings(wxshowcase_core)

# --- wxshowcase: the application ---------------------------------------------
# The pages register themselves from static initialisers (see
# wxshowcase/ui/register_page.hpp), so their sources must be part of the
# executable itself: a linker would drop them from a static library.
add_executable(wxshowcase WIN32 MACOSX_BUNDLE
    # app
    wxshowcase/app/app.cpp
    wxshowcase/app/app.hpp
    wxshowcase/app/main.cpp
    wxshowcase/app/main_frame.cpp
    wxshowcase/app/main_frame.hpp
    # ui
    wxshowcase/ui/demo_page.cpp
    wxshowcase/ui/demo_page.hpp
    wxshowcase/ui/register_page.hpp
    # pages/base
    wxshowcase/pages/base/date_time.cpp
    wxshowcase/pages/base/files_paths.cpp
    wxshowcase/pages/base/i18n.cpp
    wxshowcase/pages/base/logging.cpp
    wxshowcase/pages/base/processes.cpp
    wxshowcase/pages/base/streams.cpp
    wxshowcase/pages/base/strings.cpp
    wxshowcase/pages/base/system_info.cpp
    wxshowcase/pages/base/variants_rtti.cpp
    wxshowcase/pages/base/xml.cpp
    # pages/concurrency
    wxshowcase/pages/concurrency/sockets.cpp
    wxshowcase/pages/concurrency/threads.cpp
    wxshowcase/pages/concurrency/web_requests.cpp
    # pages/controls
    wxshowcase/pages/controls/buttons.cpp
    wxshowcase/pages/controls/choices.cpp
    wxshowcase/pages/controls/file_controls.cpp
    wxshowcase/pages/controls/pickers.cpp
    wxshowcase/pages/controls/ranges.cpp
    wxshowcase/pages/controls/static_info.cpp
    wxshowcase/pages/controls/text.cpp
    # pages/data
    wxshowcase/pages/data/data_view.cpp
    wxshowcase/pages/data/grid.cpp
    wxshowcase/pages/data/list_ctrl.cpp
    wxshowcase/pages/data/property_grid.cpp
    wxshowcase/pages/data/tree_ctrl.cpp
    wxshowcase/pages/data/virtual_lists.cpp
    # pages/desktop
    wxshowcase/pages/desktop/appearance.cpp
    wxshowcase/pages/desktop/config_persistence.cpp
    wxshowcase/pages/desktop/desktop_integration.cpp
    wxshowcase/pages/desktop/displays.cpp
    wxshowcase/pages/desktop/popups_tooltips.cpp
    wxshowcase/pages/desktop/top_level_windows.cpp
    # pages/dialogs
    wxshowcase/pages/dialogs/common_dialogs.cpp
    wxshowcase/pages/dialogs/custom_dialogs.cpp
    wxshowcase/pages/dialogs/entry_dialogs.cpp
    wxshowcase/pages/dialogs/message_dialogs.cpp
    wxshowcase/pages/dialogs/printing.cpp
    # pages/events
    wxshowcase/pages/events/clipboard_dnd.cpp
    wxshowcase/pages/events/event_handling.cpp
    wxshowcase/pages/events/keyboard.cpp
    wxshowcase/pages/events/menus_toolbars.cpp
    wxshowcase/pages/events/mouse.cpp
    wxshowcase/pages/events/timers.cpp
    # pages/frameworks
    wxshowcase/pages/frameworks/aui.cpp
    wxshowcase/pages/frameworks/doc_view.cpp
    wxshowcase/pages/frameworks/html.cpp
    wxshowcase/pages/frameworks/media.cpp
    wxshowcase/pages/frameworks/ribbon.cpp
    wxshowcase/pages/frameworks/rich_text.cpp
    wxshowcase/pages/frameworks/styled_text.cpp
    wxshowcase/pages/frameworks/web_view.cpp
    wxshowcase/pages/frameworks/xrc.cpp
    # pages/graphics
    wxshowcase/pages/graphics/art_provider.cpp
    wxshowcase/pages/graphics/canvas.cpp
    wxshowcase/pages/graphics/dc_basics.cpp
    wxshowcase/pages/graphics/fonts_colours.cpp
    wxshowcase/pages/graphics/gl_scene.cpp
    wxshowcase/pages/graphics/gl_scene.hpp
    wxshowcase/pages/graphics/glfw_window.cpp
    wxshowcase/pages/graphics/graphics_context.cpp
    wxshowcase/pages/graphics/images.cpp
    wxshowcase/pages/graphics/opengl.cpp
    wxshowcase/pages/graphics/renderer_native.cpp
    # pages/layout
    wxshowcase/pages/layout/books.cpp
    wxshowcase/pages/layout/sizers.cpp
    wxshowcase/pages/layout/splitters.cpp)

if(WIN32)
    # The resources wxWidgets needs, and the application manifest (themed
    # controls, per-monitor DPI awareness). MSVC and clang-cl merge a manifest
    # given as a source file; MinGW gets it through the resource script.
    target_sources(wxshowcase PRIVATE wxshowcase/app/wxshowcase.rc)
    if(MSVC)
        target_sources(wxshowcase PRIVATE wxshowcase/app/wxshowcase.manifest)
    else()
        set_property(SOURCE wxshowcase/app/wxshowcase.rc APPEND PROPERTY
            OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/wxshowcase/app/wxshowcase.manifest")
        target_include_directories(wxshowcase PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/wxshowcase/app")
    endif()
endif()

target_compile_definitions(wxshowcase PRIVATE
    WXSHOWCASE_VERSION="${PROJECT_VERSION}"
    WXSHOWCASE_SOURCE_DATA_DIR="${PROJECT_SOURCE_DIR}/data")
target_link_libraries(wxshowcase PRIVATE wxshowcase::core deps::wxwidgets)
wxshowcase_set_warnings(wxshowcase)

# The OpenGL pages need wxGLCanvas, glad for the GL API and, for one of them,
# GLFW. Without wxGLCanvas they turn into placeholders.
if("gl" IN_LIST WXSHOWCASE_WX_OPTIONAL_LIBS)
    target_compile_definitions(wxshowcase PRIVATE WXSHOWCASE_HAVE_OPENGL=1)
    target_link_libraries(wxshowcase PRIVATE deps::glad)
    if(WXSHOWCASE_HAVE_GLFW)
        target_compile_definitions(wxshowcase PRIVATE WXSHOWCASE_HAVE_GLFW=1)
        target_link_libraries(wxshowcase PRIVATE deps::glfw)
    endif()
endif()

set_target_properties(wxshowcase PROPERTIES
    MACOSX_BUNDLE_BUNDLE_NAME "wxWidgets Showcase"
    MACOSX_BUNDLE_GUI_IDENTIFIER "org.example.wxshowcase"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}")

install(TARGETS wxshowcase
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
    BUNDLE DESTINATION .)
