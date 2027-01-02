# Per-area test list: catalog (MG-652, RP-167 P4). Included by tests/CMakeLists.txt with include(), so
# CMAKE_CURRENT_SOURCE_DIR is tests/ and CMAKE_CURRENT_BINARY_DIR is the tests build directory. Moved verbatim
# from tests/CMakeLists.txt; register new tests of this area here.

# Catalog fixture/doc generator (explicit developer tool, not a test).
# MG-141: frozen round-1 musical benchmark baseline (Qt-free; built in every preset)
mg_test_program(mg_core_tests baseline_tool tools/baseline_tool.cpp)
target_link_libraries(baseline_tool PRIVATE mg_core)
mg_apply_flags(baseline_tool)
add_test(NAME benchmark.round1_baseline COMMAND mg_core_tests baseline_tool check "${PROJECT_SOURCE_DIR}")
# MG-967 (Round 7 HA): converted from test_baseline_tool.py to cmake -P (no Python needed; the Python3_FOUND guard
# is gone, Python is found in every preset that registered it before).
mg_r7_converted_test(
    NAME benchmark.round1_tool_mutation
    SCRIPT tests/scripts/test_baseline_tool.cmake
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/scripts/test_baseline_tool.py)
add_test(NAME benchmark.round1_tool_mutation
         COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" -P "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_baseline_tool.cmake")
set_tests_properties(benchmark.round1_tool_mutation PROPERTIES ENVIRONMENT "MG_BASELINE_TOOL=$<TARGET_FILE:mg_core_tests>;MG_BASELINE_TOOL_PROGRAM=baseline_tool")
if(Python3_FOUND)
    # MG-867 (R6-291): the round-1 benchmark audit is retired; last verdicts in docs/lab/engineering/rounds/round6/retired-checks.md.
endif()
mg_test_program(mg_core_tests catalog_tool tools/catalog_tool.cpp)
target_link_libraries(catalog_tool PRIVATE mg_core)
mg_apply_flags(catalog_tool)
# MG-252: catalog integration (metadata, vocabulary, >= 250 target, fixture runs, MGL reachability, genre-profile
# references, tests/resources/generated/catalog/integration.md freshness) and its negative self-test; Qt-free, every preset.
add_test(NAME catalog.integration COMMAND mg_core_tests catalog_tool integration-check "${PROJECT_SOURCE_DIR}")
set_tests_properties(catalog.integration PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "\\(target 250\\), 0 gaps, report fresh")
add_test(NAME catalog.integration_negative COMMAND mg_core_tests catalog_tool integration-selftest)
set_tests_properties(catalog.integration_negative PROPERTIES PASS_REGULAR_EXPRESSION "integration selftest: all [0-9]+ defects detected")
# MG-253: multi-seed semantic diversity, near-duplicates, coverage matrix (5 contexts x 8 seeds), alias audit and
# instability; tests/resources/generated/catalog/semantic-diversity.md freshness; negative self-test. Qt-free, every preset.
add_test(NAME catalog.semantic_diversity COMMAND mg_core_tests catalog_tool diversity-check "${PROJECT_SOURCE_DIR}")
set_tests_properties(catalog.semantic_diversity PROPERTIES TIMEOUT 900 PASS_REGULAR_EXPRESSION "strategies, 0 violations, report fresh")
add_test(NAME catalog.semantic_diversity_negative COMMAND mg_core_tests catalog_tool diversity-selftest)
set_tests_properties(catalog.semantic_diversity_negative PROPERTIES PASS_REGULAR_EXPRESSION "diversity selftest: all [0-9]+ defects detected")
# MG-2400 (extends MG-253): the within-voice interval token (ac01) and disabled strategies listed with their reason, never
# run and in no violation (ac02). Qt-free, every preset.
foreach(_mg_case ac01 ac02)
    add_test(NAME backlog.r8_127.${_mg_case} COMMAND mg_core_tests catalog_tool r8-127-check ${_mg_case})
    set_tests_properties(backlog.r8_127.${_mg_case} PROPERTIES PASS_REGULAR_EXPRESSION "r8-127 ${_mg_case}: OK" TIMEOUT 300)
endforeach()
# MG-2142: pairs of strategies closer than 0.40 are listed for review (planted distances, no strategy is run).
add_test(NAME backlog.cap_0514.ac03_close_pairs_listed_for_review COMMAND mg_core_tests catalog_tool review-selftest)
set_tests_properties(backlog.cap_0514.ac03_close_pairs_listed_for_review PROPERTIES TIMEOUT 60 PASS_REGULAR_EXPRESSION "review selftest: OK")
# MG-255: generator discovery lab. Every committed research cycle in tests/fixtures/lab/cycles is rerun from its brief and must
# reproduce report.json/report.md exactly, promotions must match tests/fixtures/lab/promoted.json and reproduce, >= 5 cycles
# successful; negative self-test with an independent objective/Pareto oracle. Qt-free, every preset.
mg_test_program(mg_core_tests lab_tool tools/lab_tool.cpp)
target_link_libraries(lab_tool PRIVATE mg_core)
mg_apply_flags(lab_tool)
add_test(NAME catalog.discovery_lab COMMAND mg_core_tests lab_tool check "${PROJECT_SOURCE_DIR}")
set_tests_properties(catalog.discovery_lab PROPERTIES TIMEOUT 1200
    PASS_REGULAR_EXPRESSION "lab check: [0-9]+ cycles reproduced, ([5-9]|[1-9][0-9]+) successful, [0-9]+ promoted presets reproduced, 0 problems")
add_test(NAME catalog.discovery_lab_negative COMMAND mg_core_tests lab_tool selftest)
set_tests_properties(catalog.discovery_lab_negative PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "lab selftest: all [0-9]+ defects detected")
# Every id reachable from the CLI: `midigenesis catalog <id>` fingerprint equals the committed fixture.
# MG-636: measured engine limits page (min section bars, min register span) must match a fresh measurement.
add_test(NAME catalog.engine_limits COMMAND mg_core_tests catalog_tool limits-check "${PROJECT_SOURCE_DIR}")
set_tests_properties(catalog.engine_limits PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "engine_limits: [0-9]+ engines, report fresh")
add_test(NAME catalog.cli_reachability COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:midigenesis>"
    "-DFIXTURES=${PROJECT_SOURCE_DIR}/tests/catalog/fixtures.json" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/catalog_reachability.cmake")
set_tests_properties(catalog.cli_reachability PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "catalog_reachability: [0-9]+ ids ok")

# MG-257 metric registry tool + Qt-free frozen-baseline regression (runs in every preset, incl. core-only).
mg_test_program(mg_core_tests metric_tool tools/metric_tool.cpp)
target_link_libraries(metric_tool PRIVATE mg_core)
mg_apply_flags(metric_tool)
add_test(NAME core.metric_baseline COMMAND mg_core_tests metric_tool check "${PROJECT_SOURCE_DIR}")
# MG-3527: exit 77 (skipped, not passed) on a runtime whose pin set has no metrics/baseline_v2.txt recorded yet.
set_tests_properties(core.metric_baseline PROPERTIES TIMEOUT 300 SKIP_RETURN_CODE 77)
# The frozen baseline may never be silently regenerated: freeze must refuse to overwrite it.
add_test(NAME core.metric_freeze_refuses COMMAND mg_core_tests metric_tool freeze "${PROJECT_SOURCE_DIR}/tests/fixtures/metrics/baseline_v1.txt")
set_tests_properties(core.metric_freeze_refuses PROPERTIES WILL_FAIL TRUE)
# MG-275: round-2 catalog target (>= 100 distinct metrics after dedup, complete fields, every id named in tests/).
add_test(NAME core.metric_catalog_target COMMAND mg_core_tests metric_tool catalog-check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.metric_catalog_target PROPERTIES PASS_REGULAR_EXPRESSION "distinct after dedup \\(target 100\\), 0 field gaps, 0 ids not named")

if(MIDIGENESIS_BUILD_QT)
    mg_test_program(mg_qt_tests bench_tool tools/bench_tool.cpp)
    target_link_libraries(bench_tool PRIVATE mg_qtsupport Qt6::Core)
    mg_apply_flags(bench_tool)
endif()

# Independent oracle over the reference bundle written by test_export (fixture ordering); C++ oracles since MG-861.
if(MIDIGENESIS_BUILD_QT)
    set_tests_properties(test_export PROPERTIES FIXTURES_SETUP export_bundle)
    add_test(NAME oracle.export_bundle COMMAND mg_oracle_bundle "${CMAKE_BINARY_DIR}/artifacts/Composition_ref")
    set_tests_properties(oracle.export_bundle PROPERTIES FIXTURES_REQUIRED export_bundle)
    # MG-295: exact keyswitch / clamp / mixed-chord / lane re-derivation on the articulation fixture.
    set_tests_properties(test_production_midi PROPERTIES FIXTURES_SETUP production_ref)
    add_test(NAME oracle.production_midi_fixture COMMAND mg_oracle_smf
             "${CMAKE_BINARY_DIR}/artifacts/production_ref/fixture" --project "${CMAKE_BINARY_DIR}/artifacts/production_ref/fixture.mgproj"
             --lanes "${MG_FIXTURE_DIR}/production/lanes_expression.json")
    set_tests_properties(oracle.production_midi_fixture PROPERTIES FIXTURES_REQUIRED production_ref
        PASS_REGULAR_EXPRESSION "production ok: files=[0-9]+ notes=[0-9]+ keyswitches=[1-9][0-9]* lane_events=[1-9][0-9]* mismatches=0")
endif()
# MG-1232: per-class keep and drop rates of the lab shortlist near-duplicate filter on a planted set (anchor melody,
# transposed near-copies, inversion and retrograde). The planted run uses a threshold that drops everything and passes
# only when the inversion-pair failure is reported (the exit code alone would also pass a crash).
add_test(NAME catalog.lab_shortlist_classes COMMAND mg_core_tests lab_tool shortlist-classes)
set_tests_properties(catalog.lab_shortlist_classes PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "class near-copy kept=[0-9]+ dropped=[0-9]+ keep_rate=[0-9.]+ drop_rate=[0-9.]+.*class distinct kept=2 dropped=0 keep_rate=1.000 drop_rate=0.000.*inversion pair kept: yes.*shortlist classes: ok")
add_test(NAME catalog.lab_shortlist_classes_planted COMMAND mg_core_tests lab_tool shortlist-classes --threshold 1.01)
set_tests_properties(catalog.lab_shortlist_classes_planted PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "inversion pair kept: no \\(FAIL\\).*shortlist classes: FAIL \\(inversion pair not kept\\)")
add_test(NAME catalog.lab_shortlist_exits COMMAND ${CMAKE_COMMAND} "-DTESTS_EXE=$<TARGET_FILE:mg_core_tests>"
    -P "${PROJECT_SOURCE_DIR}/tests/catalog/lab_shortlist_exits.cmake")
set_tests_properties(catalog.lab_shortlist_exits PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "lab_shortlist_exits: OK")
# MG-1261, MG-1262, MG-1265, MG-1272: lab report fields checked on replayed committed cycles, each with a planted defect
# that the check must refuse (flag-free report, always-true seed measurement, raw-free report, bass-only and
# warn-on-every-run scope rules).
add_test(NAME catalog.lab_no_effect COMMAND mg_core_tests lab_tool no-effect "${PROJECT_SOURCE_DIR}")
set_tests_properties(catalog.lab_no_effect PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "lab no-effect: c03 flags ok, planted flag-free report refused")
add_test(NAME catalog.lab_seed_sensitive COMMAND mg_core_tests lab_tool seed-sensitive "${PROJECT_SOURCE_DIR}")
set_tests_properties(catalog.lab_seed_sensitive PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "lab seed-sensitive: ok")
add_test(NAME catalog.lab_raw_semitones COMMAND mg_core_tests lab_tool raw-semitones "${PROJECT_SOURCE_DIR}")
set_tests_properties(catalog.lab_raw_semitones PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "lab raw-semitones: c04 band and -002 \\(18 semitones beside 0.3000\\) ok, planted raw-free report refused")
add_test(NAME catalog.lab_band_scope COMMAND mg_core_tests lab_tool band-scope "${PROJECT_SOURCE_DIR}")
set_tests_properties(catalog.lab_band_scope PROPERTIES TIMEOUT 900 PASS_REGULAR_EXPRESSION "lab band-scope: c01 lead, c02 bass, c03 drums warned; c04 and whole song silent; 2 planted defects detected")
# MG-1820: a promoted lab preset is in the product only with the owner's recorded review; no product code loads the lab's file.
add_test(NAME backlog.cap_0319.ac01_ship_promoted_lab_preset_after_owner COMMAND mg_core_tests lab_tool ship-guard "${PROJECT_SOURCE_DIR}")
set_tests_properties(backlog.cap_0319.ac01_ship_promoted_lab_preset_after_owner PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "lab ship-guard: no lab preset in the product without the owner's review, 3 planted cases refused")
# MG-2132 (CAP-0510 AC-2): drum fills ranked only against fills, a parameter dead zone reported, at most one shortlist
# entry per strategy unless their values differ; three planted reports refused.
add_test(NAME backlog.cap_0510b.ac01_role_guarded_diverse_shortlist COMMAND mg_core_tests lab_tool role-guard "${PROJECT_SOURCE_DIR}")
set_tests_properties(backlog.cap_0510b.ac01_role_guarded_diverse_shortlist PROPERTIES TIMEOUT 900
    PASS_REGULAR_EXPRESSION "lab role-guard: [0-9]+ cycles checked, 3/3 planted reports refused, 0 problems")
# MG-2138 (CAP-0512 AC-2 to AC-4): seed duplicates listed once; warnings for a band that does not separate the candidates
# and for a factor of the hypothesis that was not varied.
add_test(NAME backlog.cap_0512.ac02_skip_duplicate_fingerprint_lab_candi COMMAND mg_core_tests lab_tool seed-duplicates "${PROJECT_SOURCE_DIR}")
set_tests_properties(backlog.cap_0512.ac02_skip_duplicate_fingerprint_lab_candi PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "lab seed-duplicates: [0-9]+ recorded cycles without a duplicate per seed, planted duplicate refused")
add_test(NAME backlog.cap_0512.ac03_warn_when_band_do_not_separate_candi COMMAND mg_core_tests lab_tool band-warning)
set_tests_properties(backlog.cap_0512.ac03_warn_when_band_do_not_separate_candi PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "lab band-warning: shown for the band that holds all")
add_test(NAME backlog.cap_0512.ac04_warn_when_hypothesis_factor_not_vari COMMAND mg_core_tests lab_tool factor-warning)
set_tests_properties(backlog.cap_0512.ac04_warn_when_hypothesis_factor_not_vari PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "lab factor-warning: shown for an unvaried and an unknown factor")
# MG-3611 (F04 registration census), MG-3617 (F10 versioned capability metadata) and MG-3616 (F09 matrix): one native
# metadata authority (src/generators/catalog_metadata.cpp) and its committed snapshot tests/catalog/metadata.json.
mg_test_program(mg_core_tests catalog_metadata_tool tools/catalog_metadata_tool.cpp)
target_link_libraries(catalog_metadata_tool PRIVATE mg_core)
mg_apply_flags(catalog_metadata_tool)
add_test(NAME catalog.f04_census COMMAND mg_core_tests catalog_metadata_tool census-check "${PROJECT_SOURCE_DIR}")
set_tests_properties(catalog.f04_census PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "ids reconciled one-to-one, 0 duplicates")
add_test(NAME catalog.f07_overlap_table COMMAND mg_core_tests catalog_metadata_tool overlap-check "${PROJECT_SOURCE_DIR}")  # MG-3614
set_tests_properties(catalog.f07_overlap_table PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "overlap: 292 rows, 0 problems")
add_test(NAME catalog.f10_metadata COMMAND mg_core_tests catalog_metadata_tool metadata-check "${PROJECT_SOURCE_DIR}")
set_tests_properties(catalog.f10_metadata PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "0 problems, snapshot fresh and compatible")
add_test(NAME catalog.f10_metadata_negative COMMAND mg_core_tests catalog_metadata_tool metadata-selftest)
set_tests_properties(catalog.f10_metadata_negative PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "metadata selftest: all [0-9]+ checks passed")
# MG-3613 (F06), MG-3615 (F08) and MG-3616 (F09): synthetic-fixture profile revalidation, parameter and policy contract
# agreement across interfaces, and the per-id verification matrix with its declared exceptions.
mg_test_program(mg_core_tests catalog_verify_tool tools/catalog_verify_tool.cpp)
target_link_libraries(catalog_verify_tool PRIVATE mg_core)
mg_apply_flags(catalog_verify_tool)
add_test(NAME catalog.f06_profiles COMMAND mg_core_tests catalog_verify_tool profiles)
set_tests_properties(catalog.f06_profiles PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "profiles: 0 contract violations, 0 nondeterministic")
add_test(NAME catalog.f08_params COMMAND mg_core_tests catalog_verify_tool params - "${PROJECT_SOURCE_DIR}")
set_tests_properties(catalog.f08_params PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "params: contracts agree across interfaces")
add_test(NAME catalog.f09_matrix COMMAND mg_core_tests catalog_verify_tool matrix "${PROJECT_SOURCE_DIR}")
set_tests_properties(catalog.f09_matrix PROPERTIES TIMEOUT 900 PASS_REGULAR_EXPRESSION "0 failures, matrix fresh")
add_test(NAME catalog.f05_defect_regressions COMMAND mg_core_tests catalog_verify_tool defects)
set_tests_properties(catalog.f05_defect_regressions PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "defect regressions: [0-9]+ checks, 0 failures")
# MG-3643: recurrence by transposed sequence (engine seq_recurrence): AC-1 in key, AC-3 deterministic replay and AC-2 on
# the dev fixtures in tests/catalog/seq_recurrence (research's fixtures go to its research/ slot, used as given).
mg_test_program(mg_core_tests seq_recurrence_check core_standalone/seq_recurrence_check.cpp)
target_link_libraries(seq_recurrence_check PRIVATE mg_core)
mg_apply_flags(seq_recurrence_check)
add_test(NAME catalog.mg3643_seq_recurrence_in_key COMMAND mg_core_tests seq_recurrence_check in_key)
set_tests_properties(catalog.mg3643_seq_recurrence_in_key PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "seq_recurrence_check in_key: OK")
add_test(NAME catalog.mg3643_seq_recurrence_replay COMMAND mg_core_tests seq_recurrence_check replay)
set_tests_properties(catalog.mg3643_seq_recurrence_replay PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "seq_recurrence_check replay: OK")
add_test(NAME catalog.mg3643_seq_recurrence_fixtures COMMAND mg_core_tests seq_recurrence_check fixtures "${PROJECT_SOURCE_DIR}")
set_tests_properties(catalog.mg3643_seq_recurrence_fixtures PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "seq_recurrence_check fixtures: OK")

# MG-3645: in-place re-pitch mode for chart-morph (specs/3645-mg-3645-chart-morph-inplace-repitch).
mg_test_program(mg_core_tests inplace_repitch_check core_standalone/inplace_repitch_check.cpp)
target_link_libraries(inplace_repitch_check PRIVATE mg_core)
mg_apply_flags(inplace_repitch_check)
add_test(NAME catalog.mg3645_repitch_fields COMMAND mg_core_tests inplace_repitch_check fields)
add_test(NAME catalog.mg3645_repitch_replay COMMAND mg_core_tests inplace_repitch_check replay)
add_test(NAME catalog.mg3645_chart_morph COMMAND mg_core_tests inplace_repitch_check chart_morph "${MG_FIXTURE_DIR}/chart")
add_test(NAME catalog.mg3645_params COMMAND mg_core_tests inplace_repitch_check params "${MG_FIXTURE_DIR}/chart")
set_tests_properties(catalog.mg3645_params PROPERTIES PASS_REGULAR_EXPRESSION "inplace_repitch_check params: OK" TIMEOUT 900)
add_test(NAME catalog.mg3645_policy_noop COMMAND mg_core_tests inplace_repitch_check policy_noop "${MG_FIXTURE_DIR}/chart")
set_tests_properties(catalog.mg3645_policy_noop PROPERTIES PASS_REGULAR_EXPRESSION "inplace_repitch_check policy_noop: OK" TIMEOUT 300)
# Music P9: catalog --control shares the op-parameter validator with chart-morph --params; a fraction of rg_hemiola's
# whole-number variant is refused by name and nothing runs (no "control:" line).
add_test(NAME catalog.mg3645_control_fraction COMMAND midigenesis catalog rg_hemiola --control variant --values 0.5)
set_tests_properties(catalog.mg3645_control_fraction PROPERTIES
    PASS_REGULAR_EXPRESSION "\\[params\\.integer\\] parameter 'variant' = 0\\.5 must be a whole number; use 0 or 1"
    FAIL_REGULAR_EXPRESSION "control: " TIMEOUT 120)
# Music P9: with no --declares the contract's declared control effects are used; rg_hemiola.variant declares what the
# generated figure really changes, so nothing is reported undeclared.
add_test(NAME catalog.mg3645_control_declared COMMAND midigenesis catalog rg_hemiola --control variant)
set_tests_properties(catalog.mg3645_control_declared PROPERTIES
    PASS_REGULAR_EXPRESSION "rg_hemiola variant changes: duration,onset,pitch,velocity\n" FAIL_REGULAR_EXPRESSION "undeclared" TIMEOUT 120)
add_test(NAME catalog.mg3645_clavinet_noops COMMAND mg_core_tests inplace_repitch_check clavinet_noops)
set_tests_properties(catalog.mg3645_repitch_fields PROPERTIES PASS_REGULAR_EXPRESSION "inplace_repitch_check fields: OK" TIMEOUT 300)
set_tests_properties(catalog.mg3645_repitch_replay PROPERTIES PASS_REGULAR_EXPRESSION "inplace_repitch_check replay: OK" TIMEOUT 300)
set_tests_properties(catalog.mg3645_chart_morph PROPERTIES PASS_REGULAR_EXPRESSION "inplace_repitch_check chart_morph: OK" TIMEOUT 300)
set_tests_properties(catalog.mg3645_clavinet_noops PROPERTIES PASS_REGULAR_EXPRESSION "inplace_repitch_check clavinet_noops: OK" TIMEOUT 300)

# MG-3649: mg.edit.trace/1 on planted edits (specs/3649-mg-3649-edit-trace).
mg_test_program(mg_core_tests edit_trace_check core_standalone/edit_trace_check.cpp)
target_link_libraries(edit_trace_check PRIVATE mg_core)
mg_apply_flags(edit_trace_check)
add_test(NAME core.edit_trace COMMAND mg_core_tests edit_trace_check "${MG_FIXTURE_DIR}/chart")
set_tests_properties(core.edit_trace PROPERTIES PASS_REGULAR_EXPRESSION "edit_trace_check: OK" TIMEOUT 300)
# MG-3692: catalogue generator ids in the edit trace (specs/3692-mg-3692-chart-trace-generator-id).
mg_test_program(mg_core_tests trace_generator_check core_standalone/trace_generator_check.cpp)
target_link_libraries(trace_generator_check PRIVATE mg_core)
mg_apply_flags(trace_generator_check)
add_test(NAME core.trace_generator COMMAND mg_core_tests trace_generator_check "${MG_FIXTURE_DIR}/chart")
set_tests_properties(core.trace_generator PROPERTIES PASS_REGULAR_EXPRESSION "trace_generator_check: OK" TIMEOUT 300)
# MG-3677: the export occurrence sidecar, lineage and join on the committed synthetic chart.
mg_test_program(mg_core_tests occurrences_check core_standalone/occurrences_check.cpp)
target_link_libraries(occurrences_check PRIVATE mg_core)
mg_apply_flags(occurrences_check)
add_test(NAME core.occurrence_sidecar COMMAND mg_core_tests occurrences_check "${MG_FIXTURE_DIR}/chart")
set_tests_properties(core.occurrence_sidecar PROPERTIES PASS_REGULAR_EXPRESSION "occurrences_check: OK" TIMEOUT 300)
# MG-3687: the hook and lead occurrence lock and its check against a join chain.
mg_test_program(mg_core_tests occurrence_lock_check core_standalone/occurrence_lock_check.cpp)
target_link_libraries(occurrence_lock_check PRIVATE mg_core)
mg_apply_flags(occurrence_lock_check)
add_test(NAME core.occurrence_lock COMMAND mg_core_tests occurrence_lock_check)
set_tests_properties(core.occurrence_lock PROPERTIES PASS_REGULAR_EXPRESSION "occurrence_lock_check: OK" TIMEOUT 300)
