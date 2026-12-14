# Unit tests of the GUI-independent part of the program (wxshowcase::core).
# They only need wxBase and therefore run without a display.

add_executable(wxshowcase_tests
    page_registry_test.cpp)
target_link_libraries(wxshowcase_tests PRIVATE wxshowcase::core deps::catch2)
wxshowcase_set_warnings(wxshowcase_tests)

include(Catch)
catch_discover_tests(wxshowcase_tests)
