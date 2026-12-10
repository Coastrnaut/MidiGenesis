# MG-1088 (Round 8 F22-1): REAPER report schema 2 and the exact comparator (mg_repo_check daw-reaper-reports) on
# committed fixtures; no DAW and no Lua interpreter needed. Included from tests/CMakeLists.txt (CMAKE_CURRENT_SOURCE_DIR
# is tests/). Both tests are judged by the driver's exit code (FATAL_ERROR on any mismatch).
set(MG_DAW_TESTS "${CMAKE_CURRENT_SOURCE_DIR}/daw")
add_test(NAME daw.reaper_schema2_exact COMMAND "${CMAKE_COMMAND}"
    "-DRC=$<TARGET_FILE:mg_repo_check>" "-DFIXTURES=${MG_DAW_TESTS}/fixtures" "-DPLANTED=${MG_DAW_TESTS}/planted.txt"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/daw_reaper_schema2_exact" -DMODE=schema2
    -P "${MG_DAW_TESTS}/ReaperSchema2Exact.cmake")
add_test(NAME daw.reaper_schema1_unchanged COMMAND "${CMAKE_COMMAND}"
    "-DRC=$<TARGET_FILE:mg_repo_check>" "-DFIXTURES=${MG_DAW_TESTS}/fixtures"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/daw_reaper_schema1_unchanged" -DMODE=schema1
    -P "${MG_DAW_TESTS}/ReaperSchema2Exact.cmake")
set_tests_properties(daw.reaper_schema2_exact daw.reaper_schema1_unchanged PROPERTIES TIMEOUT 120 LABELS daw)
