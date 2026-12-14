# Batch plan item 284 (MG-859): goldens (scripts/update_goldens.py), re-pin cause (scripts/repin_cause_check.py) and the lab
# binary drop (scripts/lab_bin_drop.py) in C++ plus CMake front ends (cmake/goldens_update.cmake, cmake/repin_cause.cmake,
# cmake/lab_bin_drop.cmake); parity record tests/repo_check/parity/r6-284.json. The former R6-249 (MG-651) Python
# tests under tests/r6/goldens/ and tests/scripts/test_lab_bin_drop.py are cmake -P drivers under
# tests/repo_check/r6-284/ (local git and built programs only; offline). Same test names, labels and timeouts.
# A literal "(" is written [(]: a backslash escape does not survive the mg_add_repo_check argument list.
set(_mg859_dir "${CMAKE_CURRENT_SOURCE_DIR}/repo_check/r6-284")
# name -> driver file and the subcommand recorded in registrations.txt
set(_mg859_cases
    "governance.r6_mcp_interop_structural|mcp_structural_driver|goldens"
    "governance.r6_update_goldens_report|update_goldens_driver|goldens"
    "governance.r6_pin_manifest|pin_manifest_driver|goldens"
    "governance.r6_repin_cause|repin_cause_driver|repin-cause")
foreach(_mg859_case IN LISTS _mg859_cases)
    string(REPLACE "|" ";" _mg859_parts "${_mg859_case}")
    list(GET _mg859_parts 0 _mg859_name)
    list(GET _mg859_parts 1 _mg859_driver)
    list(GET _mg859_parts 2 _mg859_check)
    add_test(NAME ${_mg859_name}
        COMMAND ${CMAKE_COMMAND}
            "-DSRC=${PROJECT_SOURCE_DIR}"
            "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>"
            "-DWORK=${CMAKE_BINARY_DIR}"
            -P "${_mg859_dir}/${_mg859_driver}.cmake"
        WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
    set_tests_properties(${_mg859_name} PROPERTIES
        PASS_REGULAR_EXPRESSION "${_mg859_name}: OK" TIMEOUT 600 LABELS "governance;r6")
    set_property(GLOBAL APPEND PROPERTY MG_REPO_CHECK_REGISTRATIONS "${_mg859_name}\t${_mg859_check}")
endforeach()
# governance.r6_pin_manifest scans every pin of the repository: about 460 s on the lead machine, over 600 s on a CI
# runner (windows-ci, 2026-12-08), so it gets the 1500 s macos-ci already gives it.
set_tests_properties(governance.r6_pin_manifest PROPERTIES TIMEOUT 1500)
# MG-651 User Story 2: the model reference and schema hashes live only in their headers; planted copies are named.
mg_add_repo_check(NAME governance.r6_model_ref_single_source CHECK model-ref-single-source ARGS --with-planted
    PASS_REGULAR_EXPRESSION "governance.r6_model_ref_single_source: OK")
set_tests_properties(governance.r6_model_ref_single_source PROPERTIES TIMEOUT 600 LABELS "governance;r6")
# Build proposal B5: the research binary drop on fake executables in temporary git repositories (never the real build
# tree or out/).
add_test(NAME governance.lab_bin_drop
    COMMAND ${CMAKE_COMMAND}
        "-DSRC=${PROJECT_SOURCE_DIR}"
        "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>"
        "-DWORK=${CMAKE_BINARY_DIR}"
        -P "${_mg859_dir}/lab_bin_driver.cmake")
set_tests_properties(governance.lab_bin_drop PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "governance.lab_bin_drop: OK")
set_property(GLOBAL APPEND PROPERTY MG_REPO_CHECK_REGISTRATIONS "governance.lab_bin_drop\tlab-bin")
