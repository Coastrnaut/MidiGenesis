# MG-1141: independent study qualification Q11 (mg_oracle_q11) and oracle.q11_planted. Included by
# tests/oracles/CMakeLists.txt; CMAKE_CURRENT_SOURCE_DIR is tests/. Standard library plus the oracle family's own JSON
# reader; no product link, include directory or header (PROTOCOL.md).
set(MG_Q11_DIR "${CMAKE_CURRENT_LIST_DIR}")
mg_add_oracle_target(mg_oracle_q11 SOURCES "${MG_Q11_DIR}/main.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/oracles/metric_family/json.cpp")
# Judged by exit code (FATAL_ERROR on any difference, no pass pattern).
add_test(NAME oracle.q11_planted COMMAND ${CMAKE_COMMAND}
    "-DORACLE=$<TARGET_FILE:mg_oracle_q11>" "-DDIR=${MG_Q11_DIR}/cases" -P "${MG_Q11_DIR}/Q11Planted.cmake")
set_tests_properties(oracle.q11_planted PROPERTIES TIMEOUT 120)
