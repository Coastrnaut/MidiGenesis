# MG-1092 (Round 8 F40-A): reliability cases and the fault map. Included from tests/CMakeLists.txt. One Qt-free program
# (mg_core + the test harness); every case is one CTest of the `reliability` family with its own TEMP folder under
# <build>/test-temp (MG-1034), where it works and which it empties on success. Child modes (crash_child, spawn_tree,
# hold_lock, exit_with) are started by the cases themselves and are never registered.
# Contract: specs/1092-mg-1092-fault-map-reliability-tests/contracts/reliability-tests.md.
mg_test_program(mg_core_tests reliability_check
    "${CMAKE_CURRENT_LIST_DIR}/reliability_check.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/rel_crash.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/rel_race.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/rel_write.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/rel_malformed.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/rel_process.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/rel_fault_map.cpp")
target_link_libraries(reliability_check PRIVATE mg_core mg_test_harness)
target_include_directories(reliability_check PRIVATE "${CMAKE_CURRENT_LIST_DIR}")
mg_apply_flags(reliability_check)

set(MG_RELIABILITY_CASES crash_loop crash_paused race_service race_queue write_faults write_real malformed_smf
    malformed_mgl malformed_json process_tree process_temp)
mg_param_tests(FAMILY reliability NAME core.r8_reliability_@CASE@ CASES ${MG_RELIABILITY_CASES}
    COMMAND mg_core_tests reliability_check @CASE@
    PASS_REGULAR_EXPRESSION "reliability_check @CASE@: OK" TIMEOUT 600)
# Kill-timing cases run alone so machine load cannot stretch a child's start past its bounds.
set_tests_properties(core.r8_reliability_crash_loop core.r8_reliability_crash_paused core.r8_reliability_process_tree
    PROPERTIES RUN_SERIAL TRUE)

# The map check reads the CTest list of this build tree, which also holds the Qt fault tests the map names; it is a
# governance check (excluded from the Qt-free core presets, where those tests are not registered).
mg_param_tests(FAMILY reliability_map NAME governance.r8_@CASE@ CASES fault_map fault_map_planted
    COMMAND mg_core_tests reliability_check @CASE@ "${CMAKE_CURRENT_LIST_DIR}/$<IF:$<STREQUAL:@CASE@,fault_map>,fault-map.tsv,planted>"
            "${CMAKE_CTEST_COMMAND}" "${CMAKE_BINARY_DIR}"
    PASS_REGULAR_EXPRESSION "reliability_check @CASE@: OK" TIMEOUT 300)
