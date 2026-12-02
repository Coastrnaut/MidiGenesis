# Round 4 workspace reorganization: Studio task pages (MG-596) and the Panels tab (MG-597). Included from
# tests/CMakeLists.txt. Qt-free checks link only mg_core and run in every preset including core-only.

# MG-596/597: pages, top-level tabs, panel anchors and the embedded IA catalogue.
add_executable(shell_pages_check core_standalone/shell_pages_check.cpp)
target_link_libraries(shell_pages_check PRIVATE mg_core)
mg_apply_flags(shell_pages_check)
add_test(NAME core.shell_pages COMMAND shell_pages_check)
set_tests_properties(core.shell_pages PROPERTIES PASS_REGULAR_EXPRESSION "shell_pages_check: OK" TIMEOUT 300)

if(MIDIGENESIS_BUILD_QT)
    # Studio windows (single transport): serial like the other shell suites.
    foreach(_mg_r4_test IN ITEMS test_studio_pages test_panels_tab)
        if(TEST ${_mg_r4_test})
            set_tests_properties(${_mg_r4_test} PROPERTIES RUN_SERIAL TRUE TIMEOUT 300)
        endif()
    endforeach()
endif()
