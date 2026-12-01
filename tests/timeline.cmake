# Round 3 arrangement timeline (MG-432..MG-436). Included from tests/CMakeLists.txt. Qt-free checks link only mg_core
# and run in every preset including core-only; the Qt timeline widget test lives in tests/gui.

# MG-432: section/track/clip hierarchy derived from the song (per-tick oracle, read-only, staleness, plan status).
add_executable(timeline_hierarchy_check core_standalone/timeline_hierarchy_check.cpp)
target_link_libraries(timeline_hierarchy_check PRIVATE mg_core)
mg_apply_flags(timeline_hierarchy_check)
add_test(NAME core.timeline_hierarchy COMMAND timeline_hierarchy_check)
set_tests_properties(core.timeline_hierarchy PROPERTIES PASS_REGULAR_EXPRESSION "timeline_hierarchy_check: OK" TIMEOUT 300)

# MG-432: the timeline module is a read model: no persistence, workspace writer, Qt or network in its sources.
find_package(Python3 3.10 COMPONENTS Interpreter)
if(Python3_EXECUTABLE)
    add_test(NAME core.timeline_readonly
             COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/timeline_readonly_check.py" "${PROJECT_SOURCE_DIR}")
    set_tests_properties(core.timeline_readonly PROPERTIES PASS_REGULAR_EXPRESSION "timeline readonly: OK" TIMEOUT 60)
endif()
