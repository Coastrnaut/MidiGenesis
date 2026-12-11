# AI-first workspace reorganization: Studio task pages (MG-596) and the Panels tab (MG-597). Included from
# tests/CMakeLists.txt. Qt-free checks link only mg_core and run in every preset including core-only.

# MG-596/597: pages, top-level tabs, panel anchors and the embedded IA catalogue.
mg_test_program(mg_core_tests shell_pages_check core_standalone/shell_pages_check.cpp)
target_link_libraries(shell_pages_check PRIVATE mg_core)
mg_apply_flags(shell_pages_check)
add_test(NAME core.shell_pages COMMAND mg_core_tests shell_pages_check)
set_tests_properties(core.shell_pages PROPERTIES PASS_REGULAR_EXPRESSION "shell_pages_check: OK" TIMEOUT 300)

if(MIDIGENESIS_BUILD_QT)
    # Studio windows (single transport): RESOURCE_LOCK qt-offscreen like the other shell suites (MG-1197).
    foreach(_mg_r4_test IN ITEMS test_studio_pages test_panels_tab)
        if(TEST ${_mg_r4_test})
            set_tests_properties(${_mg_r4_test} PROPERTIES RESOURCE_LOCK qt-offscreen TIMEOUT 300)
        endif()
    endforeach()
    # test_panels_tab failed under parallel load and passed on the rerun (chore 2026-12-05): under the qt-offscreen lock (MG-1197), with a wider
    # bound for the window start-up under machine-wide load (other slots and gates).
    if(TEST test_panels_tab)
        set_tests_properties(test_panels_tab PROPERTIES TIMEOUT 600)
    endif()
endif()

# AI-first workspace reorganization: Review hub (MG-600), Settings consolidation (MG-601), Simple and Professional levels
# (MG-602). Included from tests/CMakeLists.txt. Qt-free checks link only mg_core and run in every preset.

# MG-600: Review hub table and the route of every catalogue item homed on Review (at most 2 steps).
mg_test_program(mg_core_tests shell_review_hub_check core_standalone/shell_review_hub_check.cpp)
target_link_libraries(shell_review_hub_check PRIVATE mg_core)
mg_apply_flags(shell_review_hub_check)
add_test(NAME core.shell_review_hub COMMAND mg_core_tests shell_review_hub_check "${PROJECT_SOURCE_DIR}/resources/ux/ia-catalogue.json")
set_tests_properties(core.shell_review_hub PROPERTIES PASS_REGULAR_EXPRESSION "shell_review_hub_check: OK" TIMEOUT 300)

# MG-601: Settings window table, search and the catalogue's 28 Settings homes (one entry each, in its section).
mg_test_program(mg_core_tests shell_settings_check core_standalone/shell_settings_check.cpp)
target_link_libraries(shell_settings_check PRIVATE mg_core)
mg_apply_flags(shell_settings_check)
add_test(NAME core.shell_settings COMMAND mg_core_tests shell_settings_check "${PROJECT_SOURCE_DIR}/resources/ux/ia-catalogue.json")
set_tests_properties(core.shell_settings PROPERTIES PASS_REGULAR_EXPRESSION "shell_settings_check: OK" TIMEOUT 300)

# MG-601: the Settings window in a Studio 2.0 window (offscreen; scripted local detection, no provider contact).
if(TEST test_settings_window)
    target_compile_definitions(test_settings_window PRIVATE MG_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    set_tests_properties(test_settings_window PROPERTIES RESOURCE_LOCK qt-offscreen TIMEOUT 300)
endif()

# MG-602: Simple and Professional level rule; the run-time tables equal the rule over the catalogue; no hidden data.
mg_test_program(mg_core_tests shell_levels_check core_standalone/shell_levels_check.cpp)
target_link_libraries(shell_levels_check PRIVATE mg_core)
mg_apply_flags(shell_levels_check)
add_test(NAME core.shell_levels COMMAND mg_core_tests shell_levels_check "${PROJECT_SOURCE_DIR}/resources/ux/ia-catalogue.json")
set_tests_properties(core.shell_levels PROPERTIES PASS_REGULAR_EXPRESSION "shell_levels_check: OK" TIMEOUT 300)

# MG-602: levels in a Studio 2.0 window per level against the catalogue (offscreen).
if(TEST test_levels)
    target_compile_definitions(test_levels PRIVATE MG_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    set_tests_properties(test_levels PROPERTIES RESOURCE_LOCK qt-offscreen TIMEOUT 300)
endif()

# MG-600: the Review hub in a Studio 2.0 window (offscreen). RUN_SERIAL since MG-1197 (reachabilityByKeyboard failed
# once beside the parallel suite; that focus bug is fixed by 37ce968cf, G-R8-1). MG-1200 (FR-020) proof under the
# qt-offscreen lock with the fix, 2026-12-10: 3 clean runs, then shellSectionSurvivesRestart failed (currentSection
# "history" after a restart): the stored section is shared state outside the qt-offscreen lock. Kept RUN_SERIAL for
# that observed reason (specs/1200-.../evidence/repeat-20-serial.md); no retry or longer timeout used.
if(TEST test_review_hub)
    target_compile_definitions(test_review_hub PRIVATE MG_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    set_tests_properties(test_review_hub PROPERTIES RUN_SERIAL TRUE TIMEOUT 300)
endif()
