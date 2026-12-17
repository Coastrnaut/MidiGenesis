# MG-1201: the gate's narrowed core test step and its committed dropped list
# (tests/governance/gate_core_step/core-step-dropped-tests.tsv) stay in agreement. Included by tests/CMakeLists.txt.
# The script's exit code decides (FATAL_ERROR on any problem); no output pattern.
set(_mg1201_args "-DGATE=${PROJECT_SOURCE_DIR}/cmake/gate.cmake"
    "-DLIST=${PROJECT_SOURCE_DIR}/tests/governance/gate_core_step/core-step-dropped-tests.tsv"
    "-DCTEST=${CMAKE_CTEST_COMMAND}" "-DBUILD_DIR=${CMAKE_BINARY_DIR}" "-DCONFIG=$<CONFIG>"
    "-DWINDOWS_ONLY=${CMAKE_BINARY_DIR}/windows_only/registry.tsv")
set(_mg1201_script "${CMAKE_CURRENT_LIST_DIR}/dropped_list.cmake")
if(MIDIGENESIS_BUILD_QT)
    # Full build: the list's format, no name matches the core filter, every name is in the Release suite.
    add_test(NAME governance.gate_core_step_dropped_list
             COMMAND ${CMAKE_COMMAND} -DMODE=release ${_mg1201_args} -P "${_mg1201_script}")
    set_tests_properties(governance.gate_core_step_dropped_list PROPERTIES LABELS "governance" TIMEOUT 120)
    add_test(NAME governance.gate_core_step_dropped_list_selftest
             COMMAND ${CMAKE_COMMAND} -DMODE=selftest "-DGATE=${PROJECT_SOURCE_DIR}/cmake/gate.cmake"
                     "-DPLANTED=${CMAKE_CURRENT_LIST_DIR}/planted" -P "${_mg1201_script}")
    set_tests_properties(governance.gate_core_step_dropped_list_selftest PROPERTIES LABELS "governance" TIMEOUT 120)
else()
    # Qt-free build only, so it runs inside the narrowed core step: this build's dropped tests equal the list.
    add_test(NAME core.gate_core_step_dropped_list
             COMMAND ${CMAKE_COMMAND} -DMODE=core ${_mg1201_args} -P "${_mg1201_script}")
    set_tests_properties(core.gate_core_step_dropped_list PROPERTIES TIMEOUT 120)
endif()
unset(_mg1201_args)
unset(_mg1201_script)
