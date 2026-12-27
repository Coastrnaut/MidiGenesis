# MG-1088 (Round 8 F22-1): REAPER report schema 2 and the exact comparator (mg_repo_check daw-reaper-reports) on
# committed fixtures; no DAW and no Lua interpreter needed. Included from tests/CMakeLists.txt (CMAKE_CURRENT_SOURCE_DIR
# is tests/). Both tests are judged by the driver's exit code (FATAL_ERROR on any mismatch).
set(MG_DAW_TESTS "${CMAKE_CURRENT_SOURCE_DIR}/daw")
add_test(NAME daw.reaper_schema2_exact COMMAND "${CMAKE_COMMAND}"
    "-DRC=$<TARGET_FILE:mg_repo_check>" "-DFIXTURES=${MG_DAW_TESTS}/fixtures" "-DPLANTED=${MG_DAW_TESTS}/planted.txt"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/daw_reaper_schema2_exact" -DMODE=schema2
    "-DCLI=$<TARGET_FILE:midigenesis>" "-DPREPARE=${CMAKE_CURRENT_SOURCE_DIR}/../cmake/owner/reaper_import.cmake"
    -P "${MG_DAW_TESTS}/ReaperSchema2Exact.cmake")
add_test(NAME daw.reaper_schema1_unchanged COMMAND "${CMAKE_COMMAND}"
    "-DRC=$<TARGET_FILE:mg_repo_check>" "-DFIXTURES=${MG_DAW_TESTS}/fixtures"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/daw_reaper_schema1_unchanged" -DMODE=schema1
    -P "${MG_DAW_TESTS}/ReaperSchema2Exact.cmake")
set_tests_properties(daw.reaper_schema2_exact daw.reaper_schema1_unchanged PROPERTIES TIMEOUT 120 LABELS daw)

# MG-1391: the record paragraph of the DAW import checklist agrees with the committed record summary and the guide.
mg_test_program(mg_core_tests daw_checklist_record_check core_standalone/daw_checklist_record_check.cpp)
target_link_libraries(daw_checklist_record_check PRIVATE mg_core)
mg_apply_flags(daw_checklist_record_check)
add_test(NAME governance.daw_checklist_record COMMAND mg_core_tests daw_checklist_record_check
    "${MG_DAW_TESTS}/records/reaper-import-2026-12-01.json"
    "${CMAKE_CURRENT_SOURCE_DIR}/../docs/guides/professional.md")
set_tests_properties(governance.daw_checklist_record PROPERTIES TIMEOUT 120
    PASS_REGULAR_EXPRESSION "daw_checklist_record_check: OK")

# MG-1089 (Round 8 F22-2): pack and clip placement check. mg_oracle_daw_pack is an oracle-family program (oracle SMF and
# JSON readers only), so governance.oracle_independence lists it. MidiGenesisOracles has an include guard.
include(MidiGenesisOracles)
mg_add_oracle_target(mg_oracle_daw_pack SOURCES
    "${MG_DAW_TESTS}/pack_check.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/fileformat/smf.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/metric_family/json.cpp")
add_test(NAME daw.pack_placement COMMAND "${CMAKE_COMMAND}"
    "-DPROG=$<TARGET_FILE:mg_oracle_daw_pack>" "-DPACK=${MG_DAW_TESTS}/fixtures/pack"
    "-DPLANTED=${MG_DAW_TESTS}/pack_planted.txt" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/daw_pack_placement"
    -P "${MG_DAW_TESTS}/PackPlacement.cmake")
set_tests_properties(daw.pack_placement PROPERTIES TIMEOUT 120 LABELS daw)

# MG-1090 (Round 8 F22-3) Part A: host-free edit delta check (oracle family, oracle JSON reader only). The host roundtrip
# (Part B) is an owner step and has no test here.
mg_add_oracle_target(mg_oracle_daw_delta SOURCES
    "${MG_DAW_TESTS}/delta_check.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/metric_family/json.cpp")
add_test(NAME daw.edit_delta COMMAND "${CMAKE_COMMAND}"
    "-DPROG=$<TARGET_FILE:mg_oracle_daw_delta>"
    "-DODD=${MG_DAW_TESTS}/fixtures/odd_meter_schema2/reports/odd_meter.json"
    "-DAFTER=${MG_DAW_TESTS}/fixtures/delta/after.json" "-DPLANTED=${MG_DAW_TESTS}/delta_planted.txt"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/daw_edit_delta" -P "${MG_DAW_TESTS}/EditDelta.cmake")
set_tests_properties(daw.edit_delta PROPERTIES TIMEOUT 120 LABELS daw)

# MG-1156 (FR-007): the RP-218 host-comparison fixtures F01-F12, each checked with the independent SMF reader (oracle
# family: oracle sources only, listed by governance.oracle_independence like the other daw oracles).
mg_add_oracle_target(mg_oracle_rp218_fixtures SOURCES
    "${MG_DAW_TESTS}/rp218_fixtures.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/fileformat/smf.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/oracles/fileformat/sha256.cpp")
add_test(NAME daw.rp218_fixtures COMMAND mg_oracle_rp218_fixtures "${CMAKE_CURRENT_BINARY_DIR}/daw_rp218_fixtures")
set_tests_properties(daw.rp218_fixtures PROPERTIES TIMEOUT 120 LABELS daw PASS_REGULAR_EXPRESSION "rp218_fixtures: OK \\(12 of 12 written\\)")

# MG-1156: a REAPER run config copied from an operator template never points at a project (no REAPER needed).
add_test(NAME daw.reaper_template_config COMMAND "${CMAKE_COMMAND}"
    "-DOWNER_DIR=${CMAKE_CURRENT_SOURCE_DIR}/../cmake/owner" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/daw_reaper_template_config"
    -P "${MG_DAW_TESTS}/ReaperTemplateConfig.cmake")
set_tests_properties(daw.reaper_template_config PROPERTIES TIMEOUT 120 LABELS daw PASS_REGULAR_EXPRESSION "reaper_template_config: OK")

# MG-1156: the sandbox runner and its receipt with a stand-in program: settings template, user profile, instance, song status.
add_executable(mg_fake_reaper "${MG_DAW_TESTS}/fake_reaper.cpp")
mg_apply_flags(mg_fake_reaper)
add_test(NAME daw.sandbox_runner_planted COMMAND "${CMAKE_COMMAND}"
    "-DOWNER_DIR=${CMAKE_CURRENT_SOURCE_DIR}/../cmake/owner" "-DFAKE=$<TARGET_FILE:mg_fake_reaper>" "-DRC=$<TARGET_FILE:mg_repo_check>"
    "-DFIXTURE=${MG_DAW_TESTS}/fixtures/fresh_export" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/daw_sandbox_runner"
    -P "${MG_DAW_TESTS}/SandboxRunner.cmake")
set_tests_properties(daw.sandbox_runner_planted PROPERTIES TIMEOUT 120 LABELS daw PASS_REGULAR_EXPRESSION "sandbox_runner: OK")

# MG-1156: the REAPER import script never waits on REAPER inside one step (static check with planted busy waits).
add_test(NAME daw.reaper_script_loops COMMAND "${CMAKE_COMMAND}"
    "-DSCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/../tools/daw/reaper_import_check.lua" -P "${MG_DAW_TESTS}/ReaperScriptLoops.cmake")
set_tests_properties(daw.reaper_script_loops PROPERTIES TIMEOUT 120 LABELS daw PASS_REGULAR_EXPRESSION "reaper_script_loops: OK")

# MG-1871: `studio metrics --smf-roundtrip` lists every metric of the song beside its re-read MIDI file; both columns
# are checked against independent `studio export` and `studio metrics` runs, and a planted self-comparison is caught.
if(TARGET midigenesis_studio_core)
    add_test(NAME daw.smf_roundtrip_metrics_table COMMAND "${CMAKE_COMMAND}"
        "-DSTUDIO=$<TARGET_FILE:midigenesis_studio_core>" "-DPLAN=${PROJECT_SOURCE_DIR}/examples/morning_canon.mgl"
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/daw_smf_roundtrip_metrics" -P "${MG_DAW_TESTS}/SmfRoundtripMetrics.cmake")
    set_tests_properties(daw.smf_roundtrip_metrics_table PROPERTIES TIMEOUT 300 LABELS daw
        PASS_REGULAR_EXPRESSION "smf_roundtrip_metrics: OK \\([0-9]+ metrics, [1-9][0-9]* changed, planted self-comparison caught\\)")
endif()
