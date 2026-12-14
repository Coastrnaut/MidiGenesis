# Studio 2.0 arrangement timeline (MG-432..MG-436). Included from tests/CMakeLists.txt. Qt-free checks link only mg_core
# and run in every preset including core-only; the Qt timeline widget test lives in tests/gui.

# MG-432: section/track/clip hierarchy derived from the song (per-tick oracle, read-only, staleness, plan status).
mg_test_program(mg_core_tests timeline_hierarchy_check core_standalone/timeline_hierarchy_check.cpp)
target_link_libraries(timeline_hierarchy_check PRIVATE mg_core)
mg_apply_flags(timeline_hierarchy_check)
add_test(NAME core.timeline_hierarchy COMMAND mg_core_tests timeline_hierarchy_check)
set_tests_properties(core.timeline_hierarchy PROPERTIES PASS_REGULAR_EXPRESSION "timeline_hierarchy_check: OK" TIMEOUT 300)

# MG-432: the timeline module is a read model: no persistence, workspace writer, Qt or network in its sources.
# MG-967 (the platform plan HA): converted from timeline_readonly_check.py to cmake -P (evidence in
# specs/967-mg-967-convert-workspace-oracles/evidence/; the Python3 guard is gone, recorded in the assertion map).
mg_r7_converted_test(
    NAME core.timeline_readonly
    SCRIPT tests/scripts/timeline_readonly_check.cmake
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/scripts/timeline_readonly_check.py)
add_test(NAME core.timeline_readonly
         COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}" -P "${CMAKE_CURRENT_SOURCE_DIR}/scripts/timeline_readonly_check.cmake")
set_tests_properties(core.timeline_readonly PROPERTIES PASS_REGULAR_EXPRESSION "timeline readonly: OK" TIMEOUT 60)

# MG-433: section markers - exact microsecond times (tick-by-tick oracle), kind table, every-pixel click oracle,
# draw list geometry shared with hit testing. The Qt view test (tests/gui/test_timeline_view.cpp) uses the same model.
mg_test_program(mg_core_tests timeline_markers_check core_standalone/timeline_markers_check.cpp)
target_link_libraries(timeline_markers_check PRIVATE mg_core)
mg_apply_flags(timeline_markers_check)
add_test(NAME core.timeline_markers COMMAND mg_core_tests timeline_markers_check)
set_tests_properties(core.timeline_markers PROPERTIES PASS_REGULAR_EXPRESSION "timeline_markers_check: OK" TIMEOUT 300)

# MG-434: track lanes - colours/patterns equal the piano roll's for every ID x theme x custom case, exact density
# oracle, mute/solo/lock cue truth table, shared selection + layer-model synchronizer property test, lane draw list.
mg_test_program(mg_core_tests timeline_lanes_check core_standalone/timeline_lanes_check.cpp)
target_link_libraries(timeline_lanes_check PRIVATE mg_core)
mg_apply_flags(timeline_lanes_check)
add_test(NAME core.timeline_lanes COMMAND mg_core_tests timeline_lanes_check)
set_tests_properties(core.timeline_lanes PROPERTIES PASS_REGULAR_EXPRESSION "timeline_lanes_check: OK" TIMEOUT 300)

# MG-435: range scopes - exact ticks and IDs vs a brute-force oracle, refusals, stale/remap, scope document,
# shared-selection range notifications and the visible scope band.
mg_test_program(mg_core_tests timeline_range_check core_standalone/timeline_range_check.cpp)
target_link_libraries(timeline_range_check PRIVATE mg_core)
mg_apply_flags(timeline_range_check)
add_test(NAME core.timeline_range COMMAND mg_core_tests timeline_range_check)
set_tests_properties(core.timeline_range PROPERTIES PASS_REGULAR_EXPRESSION "timeline_range_check: OK" TIMEOUT 300)

# MG-436: navigation - fit/zoom/scroll on a 160-bar song and a 100,000-note large fixture, overview strip, shared
# playhead and follow; timings printed as measurements only.
mg_test_program(mg_core_tests timeline_navigation_check core_standalone/timeline_navigation_check.cpp)
target_link_libraries(timeline_navigation_check PRIVATE mg_core)
mg_apply_flags(timeline_navigation_check)
add_test(NAME core.timeline_navigation COMMAND mg_core_tests timeline_navigation_check)
set_tests_properties(core.timeline_navigation PROPERTIES PASS_REGULAR_EXPRESSION "timeline_navigation_check: OK" TIMEOUT 300)

# MG-532: noncolour cues - catalogue of lock, proposal and layer states per surface with 0 colour-only pairs in all
# themes, planted duplicate detected, timeline clip/marker outlines from the catalogue, cue board geometry.
mg_test_program(mg_core_tests noncolor_cues_check core_standalone/noncolor_cues_check.cpp)
target_link_libraries(noncolor_cues_check PRIVATE mg_core)
mg_apply_flags(noncolor_cues_check)
add_test(NAME core.noncolor_cues COMMAND mg_core_tests noncolor_cues_check)
set_tests_properties(core.noncolor_cues PROPERTIES PASS_REGULAR_EXPRESSION "noncolor_cues_check: OK" TIMEOUT 120)
