# MG-1148: independent NE5' endpoint mg_oracle_ne5 and its tests. Included by tests/oracles/CMakeLists.txt;
# CMAKE_CURRENT_SOURCE_DIR is tests/. Standard library sources plus the MG-1037 independent SMF reader, reporting
# pairing and SHA-256 (tests/oracles/fileformat) and the oracle JSON reader; no product link, include directory or
# header (PROTOCOL.md, FR-001).
set(MG_NE5_DIR "${CMAKE_CURRENT_LIST_DIR}")
set(MG_NE5_SOURCES
    "${MG_NE5_DIR}/main.cpp"
    "${MG_NE5_DIR}/ne5.cpp"
    "${MG_NE5_DIR}/q10_records.cpp"
    "${MG_NE5_DIR}/q10_answer_reader.cpp"
    "${MG_NE5_DIR}/q10_role_result.cpp"
    "${MG_NE5_DIR}/q10_rebuild.cpp"
    "${MG_NE5_DIR}/q10_sidecar.cpp"
    "${MG_NE5_DIR}/q10_classify.cpp"
    "${MG_NE5_DIR}/q10_set.cpp"
    "${MG_NE5_DIR}/q10_version.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/fileformat/smf.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/fileformat/tuples.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/fileformat/sha256.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/metric_family/json.cpp")
mg_add_oracle_target(mg_oracle_ne5 SOURCES ${MG_NE5_SOURCES})

# Source manifest beside the binary (FR-003): sorted "<sha256>  <relative path>" lines over the sources and headers,
# written after every build so the identity never goes stale (CMAKE_SUPPRESS_REGENERATION is ON in the presets).
set(MG_NE5_HASHED ${MG_NE5_SOURCES}
    "${MG_NE5_DIR}/ne5.h"
    "${MG_NE5_DIR}/q10.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/fileformat/smf.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/fileformat/tuples.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/fileformat/sha256.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/metric_family/json.h")
string(REPLACE ";" "\n" MG_NE5_HASHED_LINES "${MG_NE5_HASHED}")
file(WRITE "${CMAKE_BINARY_DIR}/oracles/mg_oracle_ne5.sourcelist" "${MG_NE5_HASHED_LINES}\n")
add_custom_command(TARGET mg_oracle_ne5 POST_BUILD
    COMMAND "${CMAKE_COMMAND}" "-DLIST=${CMAKE_BINARY_DIR}/oracles/mg_oracle_ne5.sourcelist"
        "-DROOT=${PROJECT_SOURCE_DIR}" "-DOUT=$<TARGET_FILE_DIR:mg_oracle_ne5>/mg_oracle_ne5.sources"
        -P "${MG_NE5_DIR}/HashSources.cmake"
    VERBATIM)

# Configure-time independence check (FR-002), deferred so links added later are seen.
include("${MG_NE5_DIR}/IndependenceCheck.cmake")
cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL mg_ne5_assert_independent mg_oracle_ne5
    ROOT "${PROJECT_SOURCE_DIR}")

# ne5.link_check: planted projects (stand-in mg_core link, product include folder) must fail naming the item and the
# clean project must configure. Judged by exit code (FATAL_ERROR on any miss).
add_test(NAME ne5.link_check COMMAND ${CMAKE_COMMAND}
    "-DCHECK=${MG_NE5_DIR}/IndependenceCheck.cmake" "-DROOT=${PROJECT_SOURCE_DIR}"
    "-DPLANTED=${MG_NE5_DIR}/link_planted" "-DWORK=${CMAKE_BINARY_DIR}/oracles/ne5_link"
    -P "${MG_NE5_DIR}/LinkCheck.cmake")
set_tests_properties(ne5.link_check PROPERTIES TIMEOUT 120)

# ne5.independent_multiset: hand-typed fixtures against hand-written expected multisets and verdicts, planted failure
# songs, two-run byte equality and the overwrite and protected-path refusals. Judged by exit code (FATAL_ERROR on any
# failure, no pass pattern, so governance.r6_test_honesty needs no entry).
add_test(NAME ne5.independent_multiset COMMAND ${CMAKE_COMMAND}
    "-DNE5=$<TARGET_FILE:mg_oracle_ne5>" "-DSMF=$<TARGET_FILE:mg_oracle_smf>" "-DDIR=${MG_NE5_DIR}/contract"
    "-DROOT=${CMAKE_CURRENT_SOURCE_DIR}/oracles" "-DWORK=${CMAKE_BINARY_DIR}/oracles/ne5"
    -P "${MG_NE5_DIR}/Ne5Multiset.cmake")
set_tests_properties(ne5.independent_multiset PROPERTIES TIMEOUT 300)

# MG-1149: ne5.lineage_receipts: the 45 song rows, 5 pilot and 4 sensitivity dry runs of q10-cases-v2.md against the
# hand-written expectation file (54/54), the planted swap file Q10-X02 (2 mismatches), the changed-binary, rule and case
# refusals (3/3) and the path refusals. Judged by exit code (FATAL_ERROR on any failure, no pass pattern).
add_test(NAME ne5.lineage_receipts COMMAND ${CMAKE_COMMAND}
    "-DNE5=$<TARGET_FILE:mg_oracle_ne5>" "-DSMF=$<TARGET_FILE:mg_oracle_smf>" "-DQ=${MG_NE5_DIR}/q10"
    "-DWORK=${CMAKE_BINARY_DIR}/oracles/ne5_q10" -P "${MG_NE5_DIR}/Q10LineageReceipts.cmake")
set_tests_properties(ne5.lineage_receipts PROPERTIES TIMEOUT 900)

# MG-5365: ne5.role_results: synthetic folders in MG-1134's form (role-result answers, check-built answers, overlaps moved
# by the export) against a hand-written expectation file. Judged by exit code (FATAL_ERROR on any failure, no pass pattern).
add_test(NAME ne5.role_results COMMAND ${CMAKE_COMMAND}
    "-DNE5=$<TARGET_FILE:mg_oracle_ne5>" "-DSMF=$<TARGET_FILE:mg_oracle_smf>" "-DQ=${MG_NE5_DIR}/q10" "-DR=${MG_NE5_DIR}/q10_role"
    "-DWORK=${CMAKE_BINARY_DIR}/oracles/ne5_role" -P "${MG_NE5_DIR}/Q10RoleResults.cmake")
set_tests_properties(ne5.role_results PROPERTIES TIMEOUT 300)
