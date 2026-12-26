# MG-4935: the frozen main fixture set of Round 6 (briefs, sidecars, songs, seed list, sidecar schema) equals its manifest in
# every gate; changed copies are refused. Reads neither the seal nor the recorded results.
add_test(NAME backlog.mg_4935.ac01_frozen_fixtures_checked
    COMMAND ${CMAKE_COMMAND}
        "-DEXE=$<TARGET_FILE:mg_repo_check>"
        "-DROOT=${PROJECT_SOURCE_DIR}"
        "-DWORK=${CMAKE_BINARY_DIR}/repo_check/mg_4935"
        -P "${PROJECT_SOURCE_DIR}/tests/repo_check/mg_4935/frozen_fixtures.cmake")
set_tests_properties(backlog.mg_4935.ac01_frozen_fixtures_checked PROPERTIES TIMEOUT 120)
