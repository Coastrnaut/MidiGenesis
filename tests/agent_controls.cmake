# Round 3 agent visualization controls (MG-477..MG-481). Included from tests/CMakeLists.txt. Qt-free checks link only
# mg_core and run in every preset including core-only; the Qt panel tests live in tests/gui.

# MG-477: agent filters - records from every session, OR within / AND across facets, brute-force oracle for visible
# records and every facet count, provider labels (unconfigured profiles named), nothing written, 512-record timing.
add_executable(agent_filters_check core_standalone/agent_filters_check.cpp)
target_link_libraries(agent_filters_check PRIVATE mg_core)
mg_apply_flags(agent_filters_check)
add_test(NAME core.agent_filters COMMAND agent_filters_check)
set_tests_properties(core.agent_filters PROPERTIES PASS_REGULAR_EXPRESSION "agent_filters_check: OK" TIMEOUT 300)
