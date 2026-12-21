# Per-area test list: oracles (MG-652, RP-167 P4). Included by tests/CMakeLists.txt with include(), so
# CMAKE_CURRENT_SOURCE_DIR is tests/ and CMAKE_CURRENT_BINARY_DIR is the tests build directory. Moved verbatim
# from tests/CMakeLists.txt; register new tests of this area here.

# MG-623: oracle.song_fit moved to tests/oracles/stats/Register.cmake (C++ oracle, MG-863).

# MG-843 (R6-267): independent C++ oracles. Oracle targets use only the C++ standard library and never link, include or
# copy product code; cmake/MidiGenesisOracles.cmake writes the build-generated target lists that
# governance.oracle_independence checks (the `planted` list holds two never-built targets that break the rule on purpose).
include(MidiGenesisOracles)
mg_add_oracle_target(mg_oracle_metric_family SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/metric_family/main.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/metric_family/checks.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/metric_family/families.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/metric_family/json.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/metric_family/wav.cpp")
# MG-861 (R6-286): independent file-format oracles in C++ (SMF reader and production export, tempo map, visual adapter
# and feed, production bundle). Shared independent sources live beside them; the minimal JSON reader is the oracle
# family's own (metric_family/json.cpp), never product code.
set(MG_FF "${CMAKE_CURRENT_SOURCE_DIR}/oracles/fileformat")
set(MG_FF_JSON "${CMAKE_CURRENT_SOURCE_DIR}/oracles/metric_family/json.cpp")
mg_add_oracle_target(mg_oracle_smf SOURCES "${MG_FF}/smf_main.cpp" "${MG_FF}/production.cpp" "${MG_FF}/smf.cpp"
    "${MG_FF}/tuples.cpp" "${MG_FF}/sha256.cpp" "${MG_FF}/pyval.cpp" "${MG_FF_JSON}")
mg_add_oracle_target(mg_oracle_tempo_map SOURCES "${MG_FF}/tempo_map_main.cpp" "${MG_FF_JSON}")
# MG-1068: independent check of MIDI files composed from first-sketch recipes (hand-written expectations).
mg_add_oracle_target(mg_oracle_recipe SOURCES "${MG_FF}/recipe_main.cpp" "${MG_FF}/smf.cpp" "${MG_FF_JSON}")
mg_add_oracle_target(mg_oracle_visual SOURCES "${MG_FF}/visual_main.cpp" "${MG_FF}/smf.cpp" "${MG_FF}/wav.cpp"
    "${MG_FF}/sha256.cpp" "${MG_FF}/pyval.cpp" "${MG_FF_JSON}")
mg_add_oracle_target(mg_oracle_bundle SOURCES "${MG_FF}/bundle_main.cpp" "${MG_FF}/smf.cpp" "${MG_FF}/wav.cpp"
    "${MG_FF}/sha256.cpp" "${MG_FF}/pyval.cpp" "${MG_FF_JSON}")

# MG-2134 (CAP-0511): the frozen checks Q1-Q8 of design v6.9 with two implementations of Q3-Q8, and planted songs for every
# rule. Judged by exit code.
set(MG_Q1Q8 "${CMAKE_CURRENT_SOURCE_DIR}/oracles/q1q8")
mg_add_oracle_target(mg_oracle_q1q8 SOURCES "${MG_Q1Q8}/main.cpp" "${MG_Q1Q8}/planted.cpp" "${MG_Q1Q8}/first.cpp"
    "${MG_Q1Q8}/second.cpp" "${MG_FF}/smf.cpp" "${MG_FF}/sha256.cpp")
add_test(NAME backlog.cap_0511.ac01_q1_q8_planted_songs COMMAND mg_oracle_q1q8 planted "${CMAKE_CURRENT_BINARY_DIR}/q1q8")
add_test(NAME backlog.cap_0511.ac01_q1_q8_frozen_text COMMAND mg_oracle_q1q8 frozen "${MG_Q1Q8}")
set_tests_properties(backlog.cap_0511.ac01_q1_q8_planted_songs backlog.cap_0511.ac01_q1_q8_frozen_text PROPERTIES TIMEOUT 300)
# Judged by its exit code: the script stops with FATAL_ERROR on any failure.
add_test(NAME backlog.cap_0511.ac01_q1_q8_product_export COMMAND ${CMAKE_COMMAND} "-DCORE=$<TARGET_FILE:midigenesis_studio_core>"
    "-DORACLE=$<TARGET_FILE:mg_oracle_q1q8>" "-DSONG=${MG_Q1Q8}/product/song.mgl" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/q1q8_product"
    -P "${MG_Q1Q8}/product/ProductExport.cmake")
set_tests_properties(backlog.cap_0511.ac01_q1_q8_product_export PROPERTIES TIMEOUT 400)

mg_add_oracle_target(mg_oracle_planted_link LIST planted EXCLUDE_FROM_ALL SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/planted/planted_oracle.cpp")
target_link_libraries(mg_oracle_planted_link PRIVATE mg_core)
mg_add_oracle_target(mg_oracle_planted_include LIST planted EXCLUDE_FROM_ALL SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/planted/include_case/planted_include.cpp")
target_include_directories(mg_oracle_planted_include PRIVATE "${PROJECT_SOURCE_DIR}/include")
# MG-1047 (R8F33): planted cases of the strict-folder rules (forbidden header name, shared constant, no PROTOCOL.md).
mg_add_oracle_target(mg_oracle_planted_header_name LIST planted EXCLUDE_FROM_ALL SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/planted/strict_header/planted_header.cpp")
mg_add_oracle_target(mg_oracle_planted_constant LIST planted EXCLUDE_FROM_ALL SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/planted/strict_constant/planted_constant.cpp")
mg_add_oracle_target(mg_oracle_planted_no_protocol LIST planted EXCLUDE_FROM_ALL SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/planted/strict_noprotocol/planted_noprotocol.cpp")
# MG-1049 (R8F34): planted case of the theory header-name rule (a strict folder includes a key_estimate.h stub).
mg_add_oracle_target(mg_oracle_planted_theory_header LIST planted EXCLUDE_FROM_ALL SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/planted/strict_theory_header/planted_theory_header.cpp")
# MG-1148: planted NE5' endpoint variant (links mg_core and includes a product header).
mg_add_oracle_target(mg_oracle_planted_ne5 LIST planted EXCLUDE_FROM_ALL SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/planted/ne5_link/planted_ne5.cpp")
target_link_libraries(mg_oracle_planted_ne5 PRIVATE mg_core)
target_include_directories(mg_oracle_planted_ne5 PRIVATE "${PROJECT_SOURCE_DIR}/include")

add_test(NAME governance.oracle_independence COMMAND ${CMAKE_COMMAND}
    "-DCHECK=${PROJECT_SOURCE_DIR}/cmake/OracleIndependence.cmake"
    "-DREAL=${CMAKE_BINARY_DIR}/oracles/oracles.targets"
    "-DPLANTED=${CMAKE_BINARY_DIR}/oracles/planted.targets"
    "-DROOT=${PROJECT_SOURCE_DIR}"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/oracle_independence"
    "-DMETRIC_ORACLE=$<TARGET_FILE:mg_oracle_metric_family>"
    "-DHAND=${CMAKE_CURRENT_SOURCE_DIR}/oracles/metric_family/hand/planted_song.json"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/oracles/OracleIndependenceTest.cmake")
# MG-1926: the pass line also names the hand-checked planted value (2/2 values worked out by hand).
set_tests_properties(governance.oracle_independence PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "oracle independence test: real list clean, 8/8 planted cases detected, hand-checked planted value: 2/2")

add_test(NAME governance.r6_oracle_metric_family_parity COMMAND ${CMAKE_COMMAND}
    "-DORACLE=$<TARGET_FILE:mg_oracle_metric_family>" "-DTOOL=$<TARGET_FILE:mg_core_tests>" -DPROGRAM=metric_tool
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/metric_family_oracle_parity" -DMODE=parity
    "-DBASELINE=${CMAKE_CURRENT_SOURCE_DIR}/oracles/metric_family/parity-baseline.json"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/oracles/metric_family/MetricFamilyOracle.cmake")
set_tests_properties(governance.r6_oracle_metric_family_parity PROPERTIES TIMEOUT 900
    PASS_REGULAR_EXPRESSION "oracle metric family parity: 5/5 cases")

# MG-258+ (C++ since MG-843): independent recomputation of the round-2 metric families from the product's dumped
# fixture data. No Python: the driver runs metric_tool with execute_process and the C++ oracle compares.
add_test(NAME oracle.metric_families COMMAND ${CMAKE_COMMAND}
    "-DORACLE=$<TARGET_FILE:mg_oracle_metric_family>" "-DTOOL=$<TARGET_FILE:mg_core_tests>" -DPROGRAM=metric_tool
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/metric_family_oracle" -DMODE=run
    -P "${CMAKE_CURRENT_SOURCE_DIR}/oracles/metric_family/MetricFamilyOracle.cmake")
set_tests_properties(oracle.metric_families PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "fixtures, 0 mismatches")

# MG-861 (R6-286): standing parity of the C++ file-format oracles with the verdicts recorded from the Python oracles
# (planted inputs under oracles/fileformat/planted, product exports through the existing fixtures).
add_test(NAME governance.r6_oracle_smf_parity COMMAND ${CMAKE_COMMAND}
    "-DSMF=$<TARGET_FILE:mg_oracle_smf>" "-DTEMPO=$<TARGET_FILE:mg_oracle_tempo_map>"
    "-DVISUAL=$<TARGET_FILE:mg_oracle_visual>" "-DBUNDLE=$<TARGET_FILE:mg_oracle_bundle>"
    "-DBASELINE=${MG_FF}/parity-baseline.json" "-DPLANTED=${MG_FF}/planted"
    "-DTEMPO_FIXTURE=${MG_FIXTURE_DIR}/tempo_map/reference_v1.json" "-DVISUAL_FIXTURE=${MG_FIXTURE_DIR}/visual_events_v1.json"
    "-DPROD_EXPORT=${MG_PROD_WORK}/ref/piece" "-DPROD_PROJECT=${MG_PROD_WORK}/piece.mgproj"
    "-DLANES=${MG_FIXTURE_DIR}/production/lanes_expression.json" "-DFEED_PKG=${MG_FEED_WORK}/pkg"
    "-DCLI_BUNDLE=${MG_CLI_OUT}/Composition_cli" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/oracle_smf_parity"
    -P "${MG_FF}/OracleSmfParity.cmake")
set_tests_properties(governance.r6_oracle_smf_parity PROPERTIES TIMEOUT 600
    FIXTURES_REQUIRED "production_midi_pkg;visual_feed_pkg;cli_bundle"
    PASS_REGULAR_EXPRESSION "oracle smf parity: 23/23 cases")

# MG-1037 (Round 8 F11-1): SMF oracle contract. Hand-typed byte fixtures (contract/hex, pinned contract/mid and
# manifest.sha256), hand-written expected outputs, planted wrong expectations and a fixed-seed mutation run; refusals
# name offset, track and status; S-1 note tuples at 480 PPQ with flags. No product code involved.
add_test(NAME oracle.smf_contract COMMAND ${CMAKE_COMMAND}
    "-DSMF=$<TARGET_FILE:mg_oracle_smf>" "-DFF=${MG_FF}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/oracle_smf_contract"
    -P "${MG_FF}/SmfContract.cmake")
# Judged by its exit code (the driver stops with FATAL_ERROR on any failure), so no test-honesty reason is needed.
set_tests_properties(oracle.smf_contract PROPERTIES TIMEOUT 300)

# MG-863 (R6-287): statistics, ranking and small oracles in C++ (target mg_oracle_stats and its tests).
include("${CMAKE_CURRENT_SOURCE_DIR}/oracles/stats/Register.cmake")
# MG-1047 (R8F33): independent statistics methods oracle (mg_oracle_stats_methods) and oracle.stats_methods_contract.
include("${CMAKE_CURRENT_SOURCE_DIR}/oracles/stats_methods/Register.cmake")
# MG-1049 (R8F34): independent theory oracle (mg_oracle_theory) and oracle.theory_contract.
include("${CMAKE_CURRENT_SOURCE_DIR}/oracles/theory/Register.cmake")
# MG-1102: independent locked-material and edit-cost oracle (O2/O3, S-6 cases G01-G22) and its contract test.
include("${CMAKE_CURRENT_SOURCE_DIR}/oracles/lock/Register.cmake")
# MG-1148: independent NE5' endpoint (mg_oracle_ne5), ne5.link_check and ne5.independent_multiset.
include("${CMAKE_CURRENT_SOURCE_DIR}/oracles/ne5/Register.cmake")
# MG-1141: independent study qualification Q11 (mg_oracle_q11) and oracle.q11_planted.
include("${CMAKE_CURRENT_SOURCE_DIR}/oracles/q11/Register.cmake")
