# Per-area test list: core (MG-652, RP-167 P4). Included by tests/CMakeLists.txt with include(), so
# CMAKE_CURRENT_SOURCE_DIR is tests/ and CMAKE_CURRENT_BINARY_DIR is the tests build directory. Moved verbatim
# from tests/CMakeLists.txt; register new tests of this area here.

mg_test_program(mg_core_tests core_standalone_check core_standalone/main.cpp)
target_link_libraries(core_standalone_check PRIVATE mg_core)
mg_apply_flags(core_standalone_check)
add_test(NAME core.standalone COMMAND mg_core_tests core_standalone_check)
# RP-179 (C20): portable sin/cos/log against committed correctly rounded references within the documented bounds,
# bit-exact goldens of the functions and RandomStream::gaussian, and the five affected strategies' fingerprints.
mg_test_program(mg_core_tests portable_math_check core_standalone/portable_math_check.cpp)
target_link_libraries(portable_math_check PRIVATE mg_core)
mg_apply_flags(portable_math_check)
add_test(NAME core.portable_math COMMAND mg_core_tests portable_math_check "${MG_FIXTURE_DIR}")
set_tests_properties(core.portable_math PROPERTIES PASS_REGULAR_EXPRESSION "portable_math_check: OK")
# MG-4922: what is written of a very big song can be read again, or it is refused before anything is written.
mg_test_program(mg_core_tests project_limits_check core_standalone/project_limits_check.cpp)
target_link_libraries(project_limits_check PRIVATE mg_core)
mg_apply_flags(project_limits_check)
add_test(NAME core.project_limits COMMAND mg_core_tests project_limits_check)
set_tests_properties(core.project_limits PROPERTIES PASS_REGULAR_EXPRESSION "project_limits_check: OK" TIMEOUT 600 RUN_SERIAL TRUE)
# MG-3786: the notes of every generator, editor and three songs equal one table on every system.
mg_test_program(mg_core_tests note_table_check core_standalone/note_table_check.cpp)
target_link_libraries(note_table_check PRIVATE mg_core)
mg_apply_flags(note_table_check)
add_test(NAME backlog.cap_0504.ac02_generator_output_identical_across_libm COMMAND mg_core_tests note_table_check
         "${MG_FIXTURE_DIR}/portable_math/note_table_v1.tsv")
set_tests_properties(backlog.cap_0504.ac02_generator_output_identical_across_libm PROPERTIES
    PASS_REGULAR_EXPRESSION "note_table_check: OK" TIMEOUT 300)

# MG-147+: Qt-free MGL check, built and run in every preset including the core-only one.
mg_test_program(mg_core_tests mgl_core_check core_standalone/mgl_check.cpp)
target_link_libraries(mgl_core_check PRIVATE mg_core)
mg_apply_flags(mgl_core_check)
add_test(NAME core.mgl_standalone COMMAND mg_core_tests mgl_core_check)
set_tests_properties(core.mgl_standalone PROPERTIES PASS_REGULAR_EXPRESSION "mgl_check: OK")
# MG-3049: a plan's harmonic map and choir chord role are kept through the plan-to-MGL migration (planted losses rejected).
mg_test_program(mg_core_tests plan_roles_migration_check core_standalone/plan_roles_migration_check.cpp)
target_link_libraries(plan_roles_migration_check PRIVATE mg_core)
mg_apply_flags(plan_roles_migration_check)
add_test(NAME mgl.plan_roles_migration COMMAND mg_core_tests plan_roles_migration_check)
set_tests_properties(mgl.plan_roles_migration PROPERTIES PASS_REGULAR_EXPRESSION "plan_roles_migration_check: OK" TIMEOUT 300)
# MG-3055: each role checks its declared cross-track dependencies (role commitment record; oracle plus three planted checks).
mg_test_program(mg_core_tests role_commitments_check core_standalone/role_commitments_check.cpp)
target_link_libraries(role_commitments_check PRIVATE mg_core)
mg_apply_flags(role_commitments_check)
add_test(NAME orchestration.role_commitments COMMAND mg_core_tests role_commitments_check)
set_tests_properties(orchestration.role_commitments PROPERTIES PASS_REGULAR_EXPRESSION "role_commitments_check: OK" TIMEOUT 120)
# MG-2980: per-role output budget: planned and granted per role, skip reasons, no send above a grant (counting mock only).
mg_test_program(mg_core_tests role_output_budget_check core_standalone/role_output_budget_check.cpp)
target_link_libraries(role_output_budget_check PRIVATE mg_core)
mg_apply_flags(role_output_budget_check)
add_test(NAME orchestration.role_output_budget COMMAND mg_core_tests role_output_budget_check)
set_tests_properties(orchestration.role_output_budget PROPERTIES PASS_REGULAR_EXPRESSION "role_output_budget_check: OK" TIMEOUT 120)
# MG-3018: each role lists changed bars, author and accept state (role change report; oracle plus three planted reports).
mg_test_program(mg_core_tests role_change_report_check core_standalone/role_change_report_check.cpp)
target_link_libraries(role_change_report_check PRIVATE mg_core)
mg_apply_flags(role_change_report_check)
add_test(NAME orchestration.role_change_report COMMAND mg_core_tests role_change_report_check)
set_tests_properties(orchestration.role_change_report PROPERTIES PASS_REGULAR_EXPRESSION "role_change_report_check: OK" TIMEOUT 120)
# MG-2396: intentional same-register blend in the register diagnosis (extends MG-246; oracle plus three planted diagnoses).
mg_test_program(mg_core_tests register_blend_check core_standalone/register_blend_check.cpp)
target_link_libraries(register_blend_check PRIVATE mg_core)
mg_apply_flags(register_blend_check)
add_test(NAME orchestration.register_blend COMMAND mg_core_tests register_blend_check)
set_tests_properties(orchestration.register_blend PROPERTIES PASS_REGULAR_EXPRESSION "register_blend_check: OK" TIMEOUT 120)
# MG-2374: the orchestrator chooses a voiced-pair texture; candidate ranking by separation and centrality asserted.
mg_test_program(mg_core_tests orchestrator_texture_check core_standalone/orchestrator_texture_check.cpp)
target_link_libraries(orchestrator_texture_check PRIVATE mg_core)
mg_apply_flags(orchestrator_texture_check)
add_test(NAME orchestration.orchestrator_texture COMMAND mg_core_tests orchestrator_texture_check)
set_tests_properties(orchestration.orchestrator_texture PROPERTIES PASS_REGULAR_EXPRESSION "orchestrator_texture_check: OK" TIMEOUT 300)
# MG-2601: owner preference loop, takes bound to order positions and a learned taste model (synthetic-test only).
mg_test_program(mg_core_tests taste_loop_check core_standalone/taste_loop_check.cpp)
target_link_libraries(taste_loop_check PRIVATE mg_core)
mg_apply_flags(taste_loop_check)
add_test(NAME orchestration.taste_loop COMMAND mg_core_tests taste_loop_check)
set_tests_properties(orchestration.taste_loop PROPERTIES PASS_REGULAR_EXPRESSION "taste_loop_check: OK" TIMEOUT 120)
# MG-619: Qt-free MGL plan lint (rule fixtures, pilot P0/P1a classes, clean lab plans, corpus baseline; every preset).
mg_test_program(mg_core_tests mgl_lint_check core_standalone/mgl_lint_check.cpp)
target_link_libraries(mgl_lint_check PRIVATE mg_core)
mg_apply_flags(mgl_lint_check)
add_test(NAME core.mgl_lint COMMAND mg_core_tests mgl_lint_check "${MG_FIXTURE_DIR}/mgl")
set_tests_properties(core.mgl_lint PROPERTIES PASS_REGULAR_EXPRESSION "mgl_lint_check: OK")
# MG-620: Qt-free harmony-aware themes (theme/loop warning, FOLLOW HARMONY snap/transpose, lint alignment; every preset).
mg_test_program(mg_core_tests mgl_theme_follow_check core_standalone/mgl_theme_follow_check.cpp)
target_link_libraries(mgl_theme_follow_check PRIVATE mg_core)
mg_apply_flags(mgl_theme_follow_check)
add_test(NAME core.mgl_theme_follow COMMAND mg_core_tests mgl_theme_follow_check "${MG_FIXTURE_DIR}")
set_tests_properties(core.mgl_theme_follow PROPERTIES PASS_REGULAR_EXPRESSION "mgl_theme_follow_check: OK")
# MG-2370 AC-1: IN CHORUS { THEME MAIN TRANSPOSE 5 } varies the theme in that section only; text and JSON round trips.
mg_test_program(mg_core_tests mg2370_override_transform_check core_standalone/mg2370_override_transform_check.cpp)
target_link_libraries(mg2370_override_transform_check PRIVATE mg_core)
mg_apply_flags(mg2370_override_transform_check)
add_test(NAME backlog.r8_097.ac01 COMMAND mg_core_tests mg2370_override_transform_check)
set_tests_properties(backlog.r8_097.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2370_override_transform_check: OK")
# MG-2592: chord-beat fit and section-key scale rows (ac01, ac03), FOLLOW HARMONY ... RELATIVE (ac02, ac04).
mg_test_program(mg_core_tests mg2592_harmony_relative_check core_standalone/mg2592_harmony_relative_check.cpp)
target_link_libraries(mg2592_harmony_relative_check PRIVATE mg_core)
mg_apply_flags(mg2592_harmony_relative_check)
foreach(_mg2592 IN ITEMS ac01 ac02 ac03 ac04)
    add_test(NAME backlog.r8_319.${_mg2592} COMMAND mg_core_tests mg2592_harmony_relative_check ${_mg2592} "${MG_FIXTURE_DIR}")
    set_tests_properties(backlog.r8_319.${_mg2592} PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "mg2592_harmony_relative_check: OK")
endforeach()

# MG-637: Qt-free plan directive realization (ENERGY TO, VARIATION, DEVELOPMENT realized; VOICING/CADENCE and no-effect
# cases warn in compile, preview and lint; locks; byte identity); every preset including the core-only one.
mg_test_program(mg_core_tests mgl_directives_check core_standalone/mgl_directives_check.cpp)
target_link_libraries(mgl_directives_check PRIVATE mg_core)
mg_apply_flags(mgl_directives_check)
add_test(NAME core.mgl_directives COMMAND mg_core_tests mgl_directives_check "${MG_FIXTURE_DIR}")
set_tests_properties(core.mgl_directives PROPERTIES PASS_REGULAR_EXPRESSION "mgl_directives_check: OK")
# MG-637 follow-up (research mismatch item 14): section TENSION and harmony CADENCE realized in ENGINE notes (exact
# oracle, measured tonal tension proxy over fixed seeds, cadence arrival/approach/bass root, remaining no-effect cases).
mg_test_program(mg_core_tests mgl_tension_cadence_check core_standalone/mgl_tension_cadence_check.cpp)
target_link_libraries(mgl_tension_cadence_check PRIVATE mg_core)
mg_apply_flags(mgl_tension_cadence_check)
add_test(NAME core.mgl_tension_cadence COMMAND mg_core_tests mgl_tension_cadence_check)
set_tests_properties(core.mgl_tension_cadence PROPERTIES PASS_REGULAR_EXPRESSION "mgl_tension_cadence_check: OK")

# MG-637 follow-up (research mismatch item 14, song-engine path): declared section tension carried by gen::FormSection from
# MGL sections and plans and realized by composeSong (neutral byte identity, measured tonal tension proxy, bass on chord changes).
mg_test_program(mg_core_tests song_tension_check core_standalone/song_tension_check.cpp)
target_link_libraries(song_tension_check PRIVATE mg_core)
mg_apply_flags(song_tension_check)
add_test(NAME core.song_tension COMMAND mg_core_tests song_tension_check)
set_tests_properties(core.song_tension PROPERTIES PASS_REGULAR_EXPRESSION "song_tension_check: OK")

# MG-621: chord-aware melody engines (chord_snap, contour span, 3/4 cadence fold, DENSITY sustain mode and strong-beat
# warning, fractional integer parameter refusal); Qt-free, every preset including the core-only one.
mg_test_program(mg_core_tests chord_aware_engines_check core_standalone/chord_aware_engines_check.cpp)
target_link_libraries(chord_aware_engines_check PRIVATE mg_core)
mg_apply_flags(chord_aware_engines_check)
add_test(NAME core.chord_aware_engines COMMAND mg_core_tests chord_aware_engines_check)
set_tests_properties(core.chord_aware_engines PROPERTIES PASS_REGULAR_EXPRESSION "chord_aware_engines_check: OK")

# MG-2161 (CAP-0529 AC-2): same-pitch overlaps of every engine against the engine list; export and plan keep every note.
mg_test_program(mg_core_tests engine_overlap_check core_standalone/engine_overlap_check.cpp)
target_link_libraries(engine_overlap_check PRIVATE mg_core)
mg_apply_flags(engine_overlap_check)
add_test(NAME backlog.cap_0529.ac02_no_same_pitch_overlaps_from_engines
    COMMAND mg_core_tests engine_overlap_check "${MG_FIXTURE_DIR}/pianoroll/engine_same_pitch_overlaps.txt")
set_tests_properties(backlog.cap_0529.ac02_no_same_pitch_overlaps_from_engines PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "engine_overlap_check: OK")

# MG-636: Qt-free engine robustness (measured limits, fallback chain, announced per-section fallback; every preset).
mg_test_program(mg_core_tests engine_robustness_check core_standalone/engine_robustness_check.cpp)
target_link_libraries(engine_robustness_check PRIVATE mg_core)
mg_apply_flags(engine_robustness_check)
add_test(NAME core.engine_robustness COMMAND mg_core_tests engine_robustness_check "${MG_FIXTURE_DIR}/mgl")
set_tests_properties(core.engine_robustness PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "engine_robustness_check: OK")
# MG-3789: limits measured alone and inside a song, and the proof that a section below a limit is filled and announced.
mg_test_program(mg_core_tests engine_limits_contexts_check core_standalone/engine_limits_contexts_check.cpp)
target_link_libraries(engine_limits_contexts_check PRIVATE mg_core)
mg_apply_flags(engine_limits_contexts_check)
add_test(NAME core.engine_limits_contexts COMMAND mg_core_tests engine_limits_contexts_check contexts)
add_test(NAME core.engine_substitution_filled COMMAND mg_core_tests engine_limits_contexts_check filled)
set_tests_properties(core.engine_limits_contexts PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "engine_limits_contexts_check contexts: OK")
set_tests_properties(core.engine_substitution_filled PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "engine_limits_contexts_check filled: OK")
# MG-2605: fallback records keep the refusal code and stage, separate from the compiler's announcement code.
mg_test_program(mg_core_tests fallback_stage_check core_standalone/fallback_stage_check.cpp)
target_link_libraries(fallback_stage_check PRIVATE mg_core)
mg_apply_flags(fallback_stage_check)
add_test(NAME backlog.r8_332.ac01_validation_and_compiler_codes_separate COMMAND mg_core_tests fallback_stage_check)
set_tests_properties(backlog.r8_332.ac01_validation_and_compiler_codes_separate PROPERTIES PASS_REGULAR_EXPRESSION "fallback_stage_check: OK" TIMEOUT 300)

# MG-629: Qt-free album layer (schema, readings, arc template with margin, sequencing, persistence, export; every preset).
mg_test_program(mg_core_tests album_check core_standalone/album_check.cpp)
target_link_libraries(album_check PRIVATE mg_core)
mg_apply_flags(album_check)
add_test(NAME core.album COMMAND mg_core_tests album_check "${MG_FIXTURE_DIR}/album")
set_tests_properties(core.album PROPERTIES PASS_REGULAR_EXPRESSION "album_check: OK")
# MG-630: cross-track album metrics (motif recurrence in four forms, energy/tempo/density curves; every preset).
# MG-2599: every song states an album motif (ac04); the album arc is rechecked on the compiled songs (ac03).
mg_test_program(mg_core_tests album_motif_rule_check core_standalone/album_motif_rule_check.cpp)
target_link_libraries(album_motif_rule_check PRIVATE mg_core)
mg_apply_flags(album_motif_rule_check)
add_test(NAME backlog.r8_326.ac03 COMMAND mg_core_tests album_motif_rule_check arc "${MG_FIXTURE_DIR}/album")
add_test(NAME backlog.r8_326.ac04 COMMAND mg_core_tests album_motif_rule_check motifs "${MG_FIXTURE_DIR}/album")
add_test(NAME backlog.mg_2599.ac05_energy_inputs COMMAND mg_core_tests album_motif_rule_check energy "${MG_FIXTURE_DIR}/album")
set_tests_properties(backlog.r8_326.ac03 backlog.r8_326.ac04 backlog.mg_2599.ac05_energy_inputs PROPERTIES PASS_REGULAR_EXPRESSION "album_motif_rule_check: OK")

mg_test_program(mg_core_tests album_metrics_check core_standalone/album_metrics_check.cpp)
target_link_libraries(album_metrics_check PRIVATE mg_core)
mg_apply_flags(album_metrics_check)
add_test(NAME core.album_metrics COMMAND mg_core_tests album_metrics_check "${MG_FIXTURE_DIR}/album")
set_tests_properties(core.album_metrics PROPERTIES PASS_REGULAR_EXPRESSION "album_metrics_check: OK")
# MG-1161: the album stage record (round trip, one bible, per-song receipts, planted bad records).
mg_test_program(mg_core_tests album_stage_check core_standalone/album_stage_check.cpp)
target_link_libraries(album_stage_check PRIVATE mg_core)
mg_apply_flags(album_stage_check)
add_test(NAME album.stage_contract COMMAND mg_core_tests album_stage_check "${MG_FIXTURE_DIR}/album" "${MG_FIXTURE_DIR}/album_stage/lantern-hours.json")
set_tests_properties(album.stage_contract PROPERTIES PASS_REGULAR_EXPRESSION "album_stage_check: OK")
# MG-3824: 14 planted albums with known labels for the measures A1-A6 and H1, judged from the record alone.
mg_test_program(mg_core_tests album_stage_cases_check core_standalone/album_stage_cases_check.cpp)
target_link_libraries(album_stage_cases_check PRIVATE mg_core)
mg_apply_flags(album_stage_cases_check)
add_test(NAME backlog.mg_3824.ac01_album_stage_planted_cases COMMAND mg_core_tests album_stage_cases_check "${MG_FIXTURE_DIR}/album_stage/planted")
set_tests_properties(backlog.mg_3824.ac01_album_stage_planted_cases PROPERTIES PASS_REGULAR_EXPRESSION "album_stage_cases_check: OK")
# MG-623: Qt-free song-level metrics (known-answer fixtures for fit, contrast, hook, energy; registry kinds; every preset).
mg_test_program(mg_core_tests song_metrics_check core_standalone/song_metrics_check.cpp)
target_link_libraries(song_metrics_check PRIVATE mg_core)
mg_apply_flags(song_metrics_check)
add_test(NAME core.song_metrics COMMAND mg_core_tests song_metrics_check)
set_tests_properties(core.song_metrics PROPERTIES PASS_REGULAR_EXPRESSION "song_metrics_check: OK")
# MG-2997: metric details (contributing tracks, repeated blocks and the cap, signed pairs with track and span, sampled
# coverage), raw and value equal to computeAllMetrics, planted results rejected, SC-003 timing.
mg_test_program(mg_core_tests metric_details_check core_standalone/metric_details_check.cpp)
target_link_libraries(metric_details_check PRIVATE mg_core)
mg_apply_flags(metric_details_check)
foreach(_mg2997 "ac01_contributing_tracks|harmony" "ac02_repeated_blocks_cap|form" "ac03_signed_track_span|alignment" "ac04_sampled_coverage|grid")
    string(REPLACE "|" ";" _mg2997 "${_mg2997}")
    list(GET _mg2997 0 _mg2997_name)
    list(GET _mg2997 1 _mg2997_mode)
    add_test(NAME backlog.mg_2997.${_mg2997_name} COMMAND mg_core_tests metric_details_check ${_mg2997_mode})
    set_tests_properties(backlog.mg_2997.${_mg2997_name} PROPERTIES PASS_REGULAR_EXPRESSION "metric_details_check: OK [(]${_mg2997_mode}[)]" TIMEOUT 300)
endforeach()
add_test(NAME backlog.mg_2997.ac01_planted COMMAND mg_core_tests metric_details_check planted)
# RUN_SERIAL: its SC-003 timing budget (each detail of a 200-bar, 16-track song under 1 s, best of three) must not share
# the CPU with the parallel ctest run (MG-2997 T019). It writes no files.
set_tests_properties(backlog.mg_2997.ac01_planted PROPERTIES PASS_REGULAR_EXPRESSION "metric_details_check: OK planted [(]6 rejected[)]" TIMEOUT 300 RUN_SERIAL TRUE)
# MG-3527: missing inputs read as unknown (mg.metrics.v2), composites leave them out, the v1 -> v2 migration table.
mg_test_program(mg_core_tests metric_unknown_inputs_check core_standalone/metric_unknown_inputs_check.cpp)
target_link_libraries(metric_unknown_inputs_check PRIVATE mg_core)
mg_apply_flags(metric_unknown_inputs_check)
add_test(NAME core.metric_unknown_inputs COMMAND mg_core_tests metric_unknown_inputs_check)
set_tests_properties(core.metric_unknown_inputs PROPERTIES PASS_REGULAR_EXPRESSION "metric_unknown_inputs_check: OK")
# MG-3527: diversity search descriptor rule v1 (default, unchanged) and v2, side by side on a planted search.
mg_test_program(mg_core_tests diversity_descriptor_rule_check core_standalone/diversity_descriptor_rule_check.cpp)
target_link_libraries(diversity_descriptor_rule_check PRIVATE mg_core)
mg_apply_flags(diversity_descriptor_rule_check)
add_test(NAME core.diversity_descriptor_rule COMMAND mg_core_tests diversity_descriptor_rule_check)
set_tests_properties(core.diversity_descriptor_rule PROPERTIES PASS_REGULAR_EXPRESSION "diversity_descriptor_rule_check: OK")
# MG-2415 (backlog.r8_142, extends MG-270): the batch diversity figures beside the same figures over the references.
mg_test_program(mg_core_tests diversity_reference_check core_standalone/diversity_reference_check.cpp)
target_link_libraries(diversity_reference_check PRIVATE mg_core)
mg_apply_flags(diversity_reference_check)
foreach(_mg2415 "ac01;ac01;diversity_reference_check ac01: OK" "ac01_planted;planted;diversity_reference_check planted: OK [(]1 rejected[)]"
                "unchanged;unchanged;diversity_reference_check unchanged: OK")
    list(GET _mg2415 0 _mg2415_name)
    list(GET _mg2415 1 _mg2415_mode)
    list(GET _mg2415 2 _mg2415_pass)
    add_test(NAME backlog.r8_142.${_mg2415_name} COMMAND mg_core_tests diversity_reference_check ${_mg2415_mode})
    set_tests_properties(backlog.r8_142.${_mg2415_name} PROPERTIES PASS_REGULAR_EXPRESSION "${_mg2415_pass}" TIMEOUT 300)
endforeach()

# MG-1248..MG-1253: literature metric family, planted known answers and planted failures per metric (Qt-free).
mg_test_program(mg_core_tests literature_metrics_check core_standalone/literature_metrics_check.cpp)
target_link_libraries(literature_metrics_check PRIVATE mg_core)
mg_apply_flags(literature_metrics_check)
foreach(_mg_lit IN ITEMS onset_chord_tones anchoring_index structureness beat_sync swing_ratio section_repeat)
    add_test(NAME core.literature_${_mg_lit} COMMAND mg_core_tests literature_metrics_check ${_mg_lit})
    set_tests_properties(core.literature_${_mg_lit} PROPERTIES PASS_REGULAR_EXPRESSION "literature_metrics_check: OK [(]${_mg_lit}[)]")
endforeach()

# MG-1264, MG-1270, MG-1233, MG-1234: bar repetition of leads, theme check, groove baselines and album links, planted known
# answers and planted failures (Qt-free).
foreach(_mg_analysis IN ITEMS lead_repetition theme_check groove_baseline album_links)
    mg_test_program(mg_core_tests ${_mg_analysis}_check core_standalone/${_mg_analysis}_check.cpp)
    target_link_libraries(${_mg_analysis}_check PRIVATE mg_core)
    mg_apply_flags(${_mg_analysis}_check)
    add_test(NAME core.${_mg_analysis} COMMAND mg_core_tests ${_mg_analysis}_check)
    set_tests_properties(core.${_mg_analysis} PROPERTIES PASS_REGULAR_EXPRESSION "${_mg_analysis}_check: OK" TIMEOUT 300)
endforeach()
# MG-2996: lead repetition with the written event of every note; three planted reports are rejected.
mg_test_program(mg_core_tests lead_repetition_trace_check core_standalone/lead_repetition_trace_check.cpp)
target_link_libraries(lead_repetition_trace_check PRIVATE mg_core)
mg_apply_flags(lead_repetition_trace_check)
add_test(NAME backlog.mg_2996.ac01_planted COMMAND mg_core_tests lead_repetition_trace_check planted)
set_tests_properties(backlog.mg_2996.ac01_planted PROPERTIES PASS_REGULAR_EXPRESSION "lead_repetition_trace_check: OK planted [(]4 rejected[)]" TIMEOUT 300)
# MG-2996 SC-005: --trace adds under 50 ms on a 200-bar song.
add_test(NAME backlog.mg_2996.sc005_trace_time COMMAND mg_core_tests lead_repetition_trace_check timing)
set_tests_properties(backlog.mg_2996.sc005_trace_time PROPERTIES PASS_REGULAR_EXPRESSION "lead_repetition_trace_check: OK timing" TIMEOUT 300 RUN_SERIAL TRUE)

# MG-2589 (backlog.r8_316.ac01): the theme check separates within-section repeats from cross-section returns (Qt-free).
mg_test_program(mg_core_tests mg2589_theme_recurrence_split_check core_standalone/mg2589_theme_recurrence_split_check.cpp)
target_link_libraries(mg2589_theme_recurrence_split_check PRIVATE mg_core)
mg_apply_flags(mg2589_theme_recurrence_split_check)
add_test(NAME backlog.r8_316.ac01 COMMAND mg_core_tests mg2589_theme_recurrence_split_check)
set_tests_properties(backlog.r8_316.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2589_theme_recurrence_split_check: OK" TIMEOUT 300)

# MG-2287 (backlog.r8_014.ac01..ac03, extends MG-036): constrained melody conflict set, tied repeat pattern and refusal
# text naming the set (Qt-free).
mg_test_program(mg_core_tests mg2287_melody_conflict_check core_standalone/mg2287_melody_conflict_check.cpp)
target_link_libraries(mg2287_melody_conflict_check PRIVATE mg_core)
mg_apply_flags(mg2287_melody_conflict_check)
foreach(_mg2287_ac ac01 ac02 ac03)
    add_test(NAME backlog.r8_014.${_mg2287_ac} COMMAND mg_core_tests mg2287_melody_conflict_check ${_mg2287_ac})
    set_tests_properties(backlog.r8_014.${_mg2287_ac} PROPERTIES PASS_REGULAR_EXPRESSION "mg2287_melody_conflict_check ${_mg2287_ac}: OK" TIMEOUT 600)
endforeach()

# MG-2383 (backlog.r8_110.ac01, extends MG-222): bounded oracle space covering the MG-222 solvers and the Markov
# corpus/walk/expectation distinctness report (Qt-free).
mg_test_program(mg_core_tests mg2383_search_oracle_check core_standalone/mg2383_search_oracle_check.cpp)
target_link_libraries(mg2383_search_oracle_check PRIVATE mg_core)
mg_apply_flags(mg2383_search_oracle_check)
add_test(NAME backlog.r8_110.ac01 COMMAND mg_core_tests mg2383_search_oracle_check ac01)
set_tests_properties(backlog.r8_110.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2383_search_oracle_check ac01: OK" TIMEOUT 600)

# MG-2502: every theme of a song is listed as checked or skipped (evaluate.diagnose with motif_check).
mg_test_program(mg_core_tests mg2502_theme_check_check core_standalone/mg2502_theme_check_check.cpp)
target_link_libraries(mg2502_theme_check_check PRIVATE mg_mcp)
mg_apply_flags(mg2502_theme_check_check)
add_test(NAME backlog.r8_229.ac01 COMMAND mg_core_tests mg2502_theme_check_check)
set_tests_properties(backlog.r8_229.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2502_theme_check_check: OK" TIMEOUT 300)

# MG-2363 (backlog.r8_090.ac01/ac02, extends MG-192): evaluate.diagnose one-region exemption and one honesty check per
# evaluation route over the real MCP server (Qt-free; links mg_mcp).
mg_test_program(mg_core_tests mg2363_evaluation_routes_check core_standalone/mg2363_evaluation_routes_check.cpp)
target_link_libraries(mg2363_evaluation_routes_check PRIVATE mg_mcp)
mg_apply_flags(mg2363_evaluation_routes_check)
add_test(NAME backlog.r8_090.ac01 COMMAND mg_core_tests mg2363_evaluation_routes_check ac01)
set_tests_properties(backlog.r8_090.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2363_evaluation_routes_check ac01: OK" TIMEOUT 600)
add_test(NAME backlog.r8_090.ac02 COMMAND mg_core_tests mg2363_evaluation_routes_check ac02)
set_tests_properties(backlog.r8_090.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "mg2363_evaluation_routes_check ac02: OK" TIMEOUT 600)

# MG-2707 (backlog.r8_434.ac01, extends MG-749/MG-374): critique round records list bars reclassified without a change of
# their own measurement, with the song reference before and after (Qt-free, offline roles).
mg_test_program(mg_core_tests mg2707_reclassified_check core_standalone/mg2707_reclassified_check.cpp)
target_link_libraries(mg2707_reclassified_check PRIVATE mg_core)
mg_apply_flags(mg2707_reclassified_check)
add_test(NAME backlog.r8_434.ac01 COMMAND mg_core_tests mg2707_reclassified_check ac01)
set_tests_properties(backlog.r8_434.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2707_reclassified_check ac01: OK" TIMEOUT 600)

# MG-2651 (backlog.r8_378.ac01..ac05, extends MG-680): development checks report (label check, album trace with false hits
# within and across albums, detection error beside a seeded chance baseline, static claim, inversion class; Qt-free).
mg_test_program(mg_core_tests mg2651_development_checks_check core_standalone/mg2651_development_checks_check.cpp)
target_link_libraries(mg2651_development_checks_check PRIVATE mg_core)
mg_apply_flags(mg2651_development_checks_check)
foreach(_mg2651_ac ac01 ac02 ac03 ac04 ac05)
    add_test(NAME backlog.r8_378.${_mg2651_ac} COMMAND mg_core_tests mg2651_development_checks_check ${_mg2651_ac})
    set_tests_properties(backlog.r8_378.${_mg2651_ac} PROPERTIES PASS_REGULAR_EXPRESSION "mg2651_development_checks_check ${_mg2651_ac}: OK" TIMEOUT 600)
endforeach()

# MG-2413 (backlog.r8_140.ac01..ac03, extends MG-267): development views (seed sensitivity of takes, melodic and rhythmic
# novelty apart, refine shuffle check); each _planted test runs the ask's oracle on the MG-267 state and passes only when
# the oracle rejects it. Qt-free.
# MG-2420 (backlog.r8_147.ac01..ac03, extends MG-287): the validity extension block (directions, stratified ranking,
# per-track rhythm readings), made only on request. Qt-free.
mg_test_program(mg_core_tests mg2420_validity_extension_check core_standalone/mg2420_validity_extension_check.cpp)
target_link_libraries(mg2420_validity_extension_check PRIVATE mg_core)
mg_apply_flags(mg2420_validity_extension_check)
foreach(_mg2420_ac ac01 ac02 ac03)
    add_test(NAME backlog.r8_147.${_mg2420_ac} COMMAND mg_core_tests mg2420_validity_extension_check ${_mg2420_ac})
    set_tests_properties(backlog.r8_147.${_mg2420_ac} PROPERTIES PASS_REGULAR_EXPRESSION "mg2420_validity_extension_check ${_mg2420_ac}: OK" TIMEOUT 300)
endforeach()

mg_test_program(mg_core_tests mg2413_development_views_check core_standalone/mg2413_development_views_check.cpp)
target_link_libraries(mg2413_development_views_check PRIVATE mg_core)
mg_apply_flags(mg2413_development_views_check)
foreach(_mg2413_ac ac01 ac02 ac03)
    add_test(NAME backlog.r8_140.${_mg2413_ac} COMMAND mg_core_tests mg2413_development_views_check ${_mg2413_ac})
    set_tests_properties(backlog.r8_140.${_mg2413_ac} PROPERTIES PASS_REGULAR_EXPRESSION "mg2413_development_views_check ${_mg2413_ac}: OK" TIMEOUT 300)
    add_test(NAME backlog.r8_140.${_mg2413_ac}_planted COMMAND mg_core_tests mg2413_development_views_check ${_mg2413_ac}-planted)
    set_tests_properties(backlog.r8_140.${_mg2413_ac}_planted PROPERTIES
        PASS_REGULAR_EXPRESSION "mg2413_development_views_check ${_mg2413_ac}-planted: OK \\(reverted MG-267 state caught\\)" TIMEOUT 300)
endforeach()

# MG-2472 (backlog.r8_199.ac01/ac02/ac07/ac10/ac11, extends MG-374): read-only critique loop review (missing context,
# superseded constraints, rejected history and reopen, kept/unheard statuses, false edits on intentional chromatic notes).
mg_test_program(mg_core_tests mg2472_critique_review_check core_standalone/mg2472_critique_review_check.cpp)
target_link_libraries(mg2472_critique_review_check PRIVATE mg_core)
mg_apply_flags(mg2472_critique_review_check)
foreach(_mg2472_ac ac01 ac02 ac07 ac10 ac11)
    add_test(NAME backlog.r8_199.${_mg2472_ac} COMMAND mg_core_tests mg2472_critique_review_check ${_mg2472_ac})
    set_tests_properties(backlog.r8_199.${_mg2472_ac} PROPERTIES PASS_REGULAR_EXPRESSION "mg2472_critique_review_check ${_mg2472_ac}: OK" TIMEOUT 600)
endforeach()

# MG-2379 (backlog.r8_106.ac01/ac02/ac03/ac05, extends MG-219): opt-in critique iteration policies (collateral bound and
# minimal candidate, new-finding severity, prior obligations and model-text independence, Pareto record; Qt-free).
mg_test_program(mg_core_tests mg2379_iteration_policies_check core_standalone/mg2379_iteration_policies_check.cpp)
target_link_libraries(mg2379_iteration_policies_check PRIVATE mg_core)
mg_apply_flags(mg2379_iteration_policies_check)
foreach(_mg2379_ac ac01 ac02 ac03 ac05)
    add_test(NAME backlog.r8_106.${_mg2379_ac} COMMAND mg_core_tests mg2379_iteration_policies_check ${_mg2379_ac})
    set_tests_properties(backlog.r8_106.${_mg2379_ac} PROPERTIES PASS_REGULAR_EXPRESSION "mg2379_iteration_policies_check ${_mg2379_ac}: OK" TIMEOUT 600)
endforeach()

# MG-2706 (backlog.r8_433.ac01..ac04, extends MG-748): the counterfactual checks report: magnitude, overlaps and control
# (ac01), single-property checker mutations (ac02), metric validation and preservation (ac03), melody audibility (ac04).
mg_test_program(mg_core_tests mg2706_counterfactual_checks_check core_standalone/mg2706_counterfactual_checks_check.cpp)
target_link_libraries(mg2706_counterfactual_checks_check PRIVATE mg_core)
mg_apply_flags(mg2706_counterfactual_checks_check)
foreach(_mg2706_ac ac01 ac02 ac03 ac04)
    add_test(NAME backlog.r8_433.${_mg2706_ac} COMMAND mg_core_tests mg2706_counterfactual_checks_check ${_mg2706_ac} ${CMAKE_SOURCE_DIR})
    set_tests_properties(backlog.r8_433.${_mg2706_ac} PROPERTIES PASS_REGULAR_EXPRESSION "mg2706_counterfactual_checks_check ${_mg2706_ac}: OK" TIMEOUT 600)
endforeach()

# MG-2310 (backlog.r8_037.ac01, extends MG-086): lab rank with a genre weight profile warns for each candidate whose song
# records another GENRE (summary lines only; ranking unchanged; synthetic songs; Qt-free).
mg_test_program(mg_core_tests mg2310_rank_genre_check core_standalone/mg2310_rank_genre_check.cpp)
target_link_libraries(mg2310_rank_genre_check PRIVATE mg_core)
mg_apply_flags(mg2310_rank_genre_check)
add_test(NAME backlog.r8_037.ac01 COMMAND mg_core_tests mg2310_rank_genre_check ac01)
set_tests_properties(backlog.r8_037.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2310_rank_genre_check ac01: OK" TIMEOUT 300)

# MG-2313 (backlog.r8_040.ac01, ac02, extends MG-092): the per-track render report names silent and clipped tracks, and a
# labelled loudness-matched A/B lowers the louder render (synthetic fixtures, no listening claim; Qt-free).
mg_test_program(mg_core_tests mg2313_audio_eval_check core_standalone/mg2313_audio_eval_check.cpp)
target_link_libraries(mg2313_audio_eval_check PRIVATE mg_core)
mg_apply_flags(mg2313_audio_eval_check)
foreach(_mg_case IN ITEMS ac01 ac02)
    add_test(NAME backlog.r8_040.${_mg_case} COMMAND mg_core_tests mg2313_audio_eval_check ${_mg_case})
    set_tests_properties(backlog.r8_040.${_mg_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg2313_audio_eval_check ${_mg_case}: OK" TIMEOUT 300)
endforeach()

# MG-2719 (backlog.r8_446.ac01 to ac03, extends MG-766): a regenerated span gets its place in the form and a span
# ending on a named section boundary is shaped by the MG-766 step (Qt-free); the held-out guard covers the new step.
mg_test_program(mg_core_tests mg2719_regen_form_check core_standalone/mg2719_regen_form_check.cpp)
target_link_libraries(mg2719_regen_form_check PRIVATE mg_core)
mg_apply_flags(mg2719_regen_form_check)
foreach(_mg_case IN ITEMS ac01 ac02)
    add_test(NAME backlog.r8_446.${_mg_case} COMMAND mg_core_tests mg2719_regen_form_check ${_mg_case})
    set_tests_properties(backlog.r8_446.${_mg_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg2719_regen_form_check ${_mg_case}: OK" TIMEOUT 300)
endforeach()
add_test(NAME backlog.r8_446.ac03
         COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/r8_446_ac03"
                 -P "${PROJECT_SOURCE_DIR}/tests/r6/boundary_transitions/mg2719_heldout_adjacent.cmake")
set_tests_properties(backlog.r8_446.ac03 PROPERTIES TIMEOUT 120)  # cmake -P: the exit code decides

# MG-2469 (backlog.r8_196.ac01 to ac03, extends MG-371): a stale palette list is refused, a late result after a cancel
# changes no branch head and keeps committed notes, and it is kept as a candidate and listed as late (Qt-free).
mg_test_program(mg_core_tests mg2469_cancel_late_check core_standalone/mg2469_cancel_late_check.cpp)
target_link_libraries(mg2469_cancel_late_check PRIVATE mg_core)
mg_apply_flags(mg2469_cancel_late_check)
foreach(_mg_case IN ITEMS ac01 ac02 ac03)
    add_test(NAME backlog.r8_196.${_mg_case} COMMAND mg_core_tests mg2469_cancel_late_check ${_mg_case})
    set_tests_properties(backlog.r8_196.${_mg_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg2469_cancel_late_check ${_mg_case}: OK" TIMEOUT 300)
endforeach()

# MG-3831 (backlog.r8_316.ac02 to ac06): theme and hook recurrence read from the notes, the hook marked by hand and the
# outcome for an untagged import (Qt-free). One case per acceptance point.
mg_test_program(mg_core_tests hook_recurrence_check core_standalone/hook_recurrence_check.cpp)
target_link_libraries(hook_recurrence_check PRIVATE mg_core)
mg_apply_flags(hook_recurrence_check)
foreach(_mg_case IN ITEMS ac02 ac03 ac04 ac05 ac06)
    add_test(NAME backlog.r8_316.${_mg_case} COMMAND mg_core_tests hook_recurrence_check ${_mg_case})
    set_tests_properties(backlog.r8_316.${_mg_case} PROPERTIES PASS_REGULAR_EXPRESSION "hook_recurrence_check ${_mg_case}: OK" TIMEOUT 300)
endforeach()
# MG-3047: exact recurrences and transformed recalls labelled apart (opt-in), and four planted wrong labels rejected.
add_test(NAME backlog.mg_3047.ac01_exact_and_transformed_apart COMMAND mg_core_tests hook_recurrence_check recall)
set_tests_properties(backlog.mg_3047.ac01_exact_and_transformed_apart PROPERTIES PASS_REGULAR_EXPRESSION "hook_recurrence_check recall: OK" TIMEOUT 300)
add_test(NAME backlog.mg_3047.ac01_planted COMMAND mg_core_tests hook_recurrence_check recall_planted)
set_tests_properties(backlog.mg_3047.ac01_planted PROPERTIES PASS_REGULAR_EXPRESSION "hook_recurrence_check recall_planted: OK [(]4 rejected[)]" TIMEOUT 300)

# MG-3323 (DRAFT-03d): return entries (found with the later bars, or not found with the section types searched), read
# from the notes; a tag alone never counts (Qt-free, read-only).
mg_test_program(mg_core_tests hook_return_check core_standalone/hook_return_check.cpp)
target_link_libraries(hook_return_check PRIVATE mg_core)
mg_apply_flags(hook_return_check)
foreach(_mg_pair IN ITEMS "ac01;hook_return_located" "ac02;not_found_sections_searched" "ac03;label_only_not_found")
    list(GET _mg_pair 0 _mg_case)
    list(GET _mg_pair 1 _mg_name)
    add_test(NAME backlog.mg3323.${_mg_case}_${_mg_name} COMMAND mg_core_tests hook_return_check ${_mg_case})
    set_tests_properties(backlog.mg3323.${_mg_case}_${_mg_name} PROPERTIES PASS_REGULAR_EXPRESSION "hook_return_check ${_mg_case}: OK" TIMEOUT 300)
endforeach()

# MG-483 (extended by MG-484): Qt-free provider profile and role routing check (every preset incl. core-only).
mg_test_program(mg_core_tests provider_routing_check core_standalone/provider_routing_check.cpp)
target_link_libraries(provider_routing_check PRIVATE mg_core)
mg_apply_flags(provider_routing_check)
add_test(NAME core.provider_routing COMMAND mg_core_tests provider_routing_check)
set_tests_properties(core.provider_routing PROPERTIES PASS_REGULAR_EXPRESSION "provider_routing_check: OK")
# MG-2528 (R8-255): what a routed remote job sends, the remote suggestion, low local reasoning and the kept request.
mg_test_program(mg_core_tests routing_privacy_check core_standalone/routing_privacy_check.cpp)
target_link_libraries(routing_privacy_check PRIVATE mg_core)
mg_apply_flags(routing_privacy_check)
foreach(_mg_ac ac01 ac02 ac03 ac04)
  add_test(NAME backlog.r8_255.${_mg_ac} COMMAND mg_core_tests routing_privacy_check ${_mg_ac})
  set_tests_properties(backlog.r8_255.${_mg_ac} PROPERTIES PASS_REGULAR_EXPRESSION "routing_privacy_check: OK")
endforeach()
# MG-587: Qt-free one-step Claude connect decisions (scripted mock models port; every preset incl. core-only).
mg_test_program(mg_core_tests claude_connect_check core_standalone/claude_connect_check.cpp)
target_link_libraries(claude_connect_check PRIVATE mg_core)
mg_apply_flags(claude_connect_check)
add_test(NAME core.claude_connect COMMAND mg_core_tests claude_connect_check)
set_tests_properties(core.claude_connect PROPERTIES PASS_REGULAR_EXPRESSION "claude_connect_check: OK")
# MG-657 (R6-044): Qt-free pinned model id in audit and run records (mock models port over tests/r6/pin_model fixtures,
# audited scripted mock provider; pinned id on every call, wrong-model refusal, unpinned announcement, run-record fragment).
mg_test_program(mg_core_tests r6_pin_model_check core_standalone/r6_pin_model_check.cpp)
target_link_libraries(r6_pin_model_check PRIVATE mg_core)
mg_apply_flags(r6_pin_model_check)
add_test(NAME core.r6_pin_model COMMAND mg_core_tests r6_pin_model_check "${CMAKE_CURRENT_SOURCE_DIR}/r6/pin_model")
set_tests_properties(core.r6_pin_model PROPERTIES PASS_REGULAR_EXPRESSION "r6_pin_model_check: OK")
# MG-1331 (CAP-0045 AC-1): a call record says "held" only when the answer named exactly the pinned model.
add_test(NAME backlog.cap_0045.ac01_pin_certified_only_by_matching_reply
         COMMAND mg_core_tests r6_pin_model_check "${CMAKE_CURRENT_SOURCE_DIR}/r6/pin_model" cap0045_ac01)
set_tests_properties(backlog.cap_0045.ac01_pin_certified_only_by_matching_reply PROPERTIES PASS_REGULAR_EXPRESSION "r6_pin_model_check: OK cap0045_ac01")
# MG-677 (R6-043): Qt-free check core.r6_audit_fields: local-model telemetry fields on every audit record written from
# mock calls (provider_class, runtime, weight_format, quantisation beside the format 2 fields), redaction, older audits,
# and the content-free, deterministic exportAudit (every preset incl. core-only; mock only, 0 USD).
mg_test_program(mg_core_tests r6_audit_fields_check ${PROJECT_SOURCE_DIR}/tests/ai/audit/r6_audit_fields_check.cpp)
target_link_libraries(r6_audit_fields_check PRIVATE mg_core)
mg_apply_flags(r6_audit_fields_check)
add_test(NAME core.r6_audit_fields COMMAND mg_core_tests r6_audit_fields_check)
set_tests_properties(core.r6_audit_fields PROPERTIES PASS_REGULAR_EXPRESSION "r6_audit_fields_check: OK")
# MG-725 (R6-176): Qt-free check core.r6_theory_fixtures_load: every committed development passage of the constructed
# theory fixtures reads the same through the SMF reader, the MGL compiler and the JSON parser (tests/r6/theory/).
mg_test_program(mg_core_tests r6_theory_fixtures_load_check ${PROJECT_SOURCE_DIR}/tests/r6/theory/theory_fixtures_load_check.cpp)
target_link_libraries(r6_theory_fixtures_load_check PRIVATE mg_core)
mg_apply_flags(r6_theory_fixtures_load_check)
add_test(NAME core.r6_theory_fixtures_load COMMAND mg_core_tests r6_theory_fixtures_load_check "${PROJECT_SOURCE_DIR}/tests/r6/theory/fixtures/dev")
set_tests_properties(core.r6_theory_fixtures_load PROPERTIES PASS_REGULAR_EXPRESSION "r6_theory_fixtures_load_check: OK")
# MG-874: Qt-free check core.r6_theory_fixtures_v2_load: every version 2 fixture (tests/r6/theory/fixtures-v2/) loads as
# checker input and every version 2 label holds the label invariants of theory-definitions-v2.md V2.
mg_test_program(mg_core_tests r6_theory_fixtures_v2_load_check ${PROJECT_SOURCE_DIR}/tests/r6/theory/fixtures_v2_load_check.cpp)
target_link_libraries(r6_theory_fixtures_v2_load_check PRIVATE mg_core)
mg_apply_flags(r6_theory_fixtures_v2_load_check)
add_test(NAME core.r6_theory_fixtures_v2_load COMMAND mg_core_tests r6_theory_fixtures_v2_load_check "${PROJECT_SOURCE_DIR}/tests/r6/theory/fixtures-v2")
set_tests_properties(core.r6_theory_fixtures_v2_load PROPERTIES PASS_REGULAR_EXPRESSION "r6_theory_fixtures_v2_load_check: OK")
# the platform plan G5a (MG-924..MG-926): the C++ theory fixture generator checks.
include("${PROJECT_SOURCE_DIR}/tests/theory/fixtures/core_tests.cmake")
# MG-736 (R6-177): single key-estimate module. core.r6_key_shipped_equivalence: legacy fields bit-identical to the golden
# record of the estimator before MG-736 (24 songs, 415 dev .mid, 360 dev .mgl, 7 baseline compositions x 2 modes).
mg_test_program(mg_core_tests r6_key_shipped_equivalence_check ${PROJECT_SOURCE_DIR}/tests/r6/theory/key/key_shipped_equivalence_check.cpp)
target_link_libraries(r6_key_shipped_equivalence_check PRIVATE mg_core)
mg_apply_flags(r6_key_shipped_equivalence_check)
add_test(NAME core.r6_key_shipped_equivalence COMMAND mg_core_tests r6_key_shipped_equivalence_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_key_shipped_equivalence PROPERTIES PASS_REGULAR_EXPRESSION "r6_key_shipped_equivalence_check: OK" TIMEOUT 300)
# core.r6_key_notes_only_ignores_chords: notes_only results byte-identical across chord-map variants (shipped differs).
mg_test_program(mg_core_tests r6_key_notes_only_ignores_chords_check ${PROJECT_SOURCE_DIR}/tests/r6/theory/key/key_notes_only_ignores_chords_check.cpp)
target_link_libraries(r6_key_notes_only_ignores_chords_check PRIVATE mg_core)
mg_apply_flags(r6_key_notes_only_ignores_chords_check)
add_test(NAME core.r6_key_notes_only_ignores_chords COMMAND mg_core_tests r6_key_notes_only_ignores_chords_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_key_notes_only_ignores_chords PROPERTIES PASS_REGULAR_EXPRESSION "r6_key_notes_only_ignores_chords_check: OK" TIMEOUT 300)
# core.r6_key_modes: profiles, worked examples 12a-12d, D7 key, options/refusals, undefined input, adherence guard, scan.
mg_test_program(mg_core_tests r6_key_modes_check ${PROJECT_SOURCE_DIR}/tests/r6/theory/key/key_modes_check.cpp)
target_link_libraries(r6_key_modes_check PRIVATE mg_core)
mg_apply_flags(r6_key_modes_check)
add_test(NAME core.r6_key_modes COMMAND mg_core_tests r6_key_modes_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_key_modes PROPERTIES PASS_REGULAR_EXPRESSION "r6_key_modes_check: OK" TIMEOUT 300)
# MG-742 (R6-216): located voice-leading checkers. core.r6_theory_voice_consistency: the metric reading of the four voice.*
# rate metrics equals each metric on the 24 plan item 004 songs (counts, witnesses, coverage, baseline, perturbations).
mg_test_program(mg_core_tests r6_theory_voice_consistency_check ${PROJECT_SOURCE_DIR}/tests/r6/theory/voice/voice_consistency_check.cpp)
target_link_libraries(r6_theory_voice_consistency_check PRIVATE mg_core)
mg_apply_flags(r6_theory_voice_consistency_check)
add_test(NAME core.r6_theory_voice_consistency COMMAND mg_core_tests r6_theory_voice_consistency_check
         "${PROJECT_SOURCE_DIR}/tests/fixtures/r6/main/songs" "${PROJECT_SOURCE_DIR}/tests/r6/theory/voice/voice_metrics_baseline.json")
set_tests_properties(core.r6_theory_voice_consistency PROPERTIES PASS_REGULAR_EXPRESSION "r6_theory_voice_consistency_check: OK" TIMEOUT 300)
# MG-4190: crossed parts and repeated leading tones are counted by the version-1 voice formulas but not reported.
mg_test_program(mg_core_tests mg4190_findings_check ${PROJECT_SOURCE_DIR}/tests/r6/theory/voice/mg4190_findings_check.cpp)
target_link_libraries(mg4190_findings_check PRIVATE mg_core)
mg_apply_flags(mg4190_findings_check)
foreach(_vf "ac01_crossed_parts;ac01" "ac02_repeated_leading_tone;ac02" "ac03_true_parallels;ac03" "ac04_values_kept;ac04")
    list(GET _vf 0 _vf_name)
    list(GET _vf 1 _vf_arg)
    add_test(NAME backlog.mg_4190.${_vf_name} COMMAND mg_core_tests mg4190_findings_check ${_vf_arg})
    set_tests_properties(backlog.mg_4190.${_vf_name} PROPERTIES PASS_REGULAR_EXPRESSION "mg4190_findings_check: OK ${_vf_arg}" TIMEOUT 120)
endforeach()
# MG-5031: a true parallel is found when a third part crosses the two parts.
add_test(NAME backlog.mg_5031.third_part_crosses COMMAND mg_core_tests mg4190_findings_check third)
set_tests_properties(backlog.mg_5031.third_part_crosses PROPERTIES PASS_REGULAR_EXPRESSION "mg4190_findings_check: OK third" TIMEOUT 120)
# MG-4191: the chord checker names vi7, I7, IV7 and i7 in every key, keeps today's names and ties and judges no cadence on them.
mg_test_program(mg_core_tests mg4191_seventh_names_check ${PROJECT_SOURCE_DIR}/tests/r6/theory/cadence/mg4191_seventh_names_check.cpp)
target_link_libraries(mg4191_seventh_names_check PRIVATE mg_core)
mg_apply_flags(mg4191_seventh_names_check)
foreach(_sn "ac01_named;ac01" "ac02_names_kept;ac02" "ac03_cadences_kept;ac03")
    list(GET _sn 0 _sn_name)
    list(GET _sn 1 _sn_arg)
    add_test(NAME backlog.mg_4191.${_sn_name} COMMAND mg_core_tests mg4191_seventh_names_check ${_sn_arg})
    set_tests_properties(backlog.mg_4191.${_sn_name} PROPERTIES PASS_REGULAR_EXPRESSION "mg4191_seventh_names_check: OK ${_sn_arg}" TIMEOUT 120)
endforeach()
# MG-2696: the key of a phrase, ties on the song card, every option combination and what may change an estimate.
mg_test_program(mg_core_tests key_phrase_check ${PROJECT_SOURCE_DIR}/tests/r6/theory/key/key_phrase_check.cpp)
target_link_libraries(key_phrase_check PRIVATE mg_core)
mg_apply_flags(key_phrase_check)
add_test(NAME core.key_phrase COMMAND mg_core_tests key_phrase_check phrase)
add_test(NAME core.song_card_key_tie COMMAND mg_core_tests key_phrase_check card)
add_test(NAME core.key_all_modes COMMAND mg_core_tests key_phrase_check allmodes "${PROJECT_SOURCE_DIR}/tests/r6/theory/key/key_all_modes.txt")
add_test(NAME core.key_invariance COMMAND mg_core_tests key_phrase_check invariance)
set_tests_properties(core.key_phrase core.song_card_key_tie core.key_all_modes core.key_invariance PROPERTIES TIMEOUT 120)
# MG-2700: the voice-leading details, the joined no-change check on the 24 songs and the chord names.
mg_test_program(mg_core_tests voice_details_check ${PROJECT_SOURCE_DIR}/tests/r6/theory/voice/voice_details_check.cpp)
target_link_libraries(voice_details_check PRIVATE mg_core)
mg_apply_flags(voice_details_check)
add_test(NAME core.voice_details COMMAND mg_core_tests voice_details_check details)
add_test(NAME core.voice_no_change COMMAND mg_core_tests voice_details_check nochange
         "${PROJECT_SOURCE_DIR}/tests/fixtures/r6/main/songs" "${PROJECT_SOURCE_DIR}/tests/r6/theory/voice/voice_metrics_baseline.json")
add_test(NAME core.voice_chord_labels COMMAND mg_core_tests voice_details_check chords)
set_tests_properties(core.voice_details core.voice_no_change core.voice_chord_labels PROPERTIES TIMEOUT 300)
# core.r6_theory_voice_checkers: definitions reading on the worked examples, the development-split rule and cadence
# passages, micro-cases, song adapter, refusals and scope; the MG-728 reference `check` command is the black-box oracle
# (required: without Python the test prints oracle=skipped and fails).
find_package(Python3 3.10 COMPONENTS Interpreter)
mg_test_program(mg_core_tests r6_theory_voice_checkers_check ${PROJECT_SOURCE_DIR}/tests/r6/theory/voice/voice_checkers_check.cpp)
target_link_libraries(r6_theory_voice_checkers_check PRIVATE mg_core)
mg_apply_flags(r6_theory_voice_checkers_check)
# MG-1050: the native theory oracle (mg_oracle_theory, tests/oracles/theory) is the black box when its target exists;
# the Python reference stays the fallback. The oracle target is defined later (tests/oracles, included after this
# file), so the registration is deferred to the end of the tests directory, where `if(TARGET ...)` can see it.
function(_mg1050_register_voice_checkers)
    set(_args)
    if(TARGET mg_oracle_theory)
        set(_args --oracle "$<TARGET_FILE:mg_oracle_theory>")
    elseif(Python3_EXECUTABLE)
        set(_args --python "${Python3_EXECUTABLE}" --reference "${PROJECT_SOURCE_DIR}/scripts/experiments/theory_reference/theory_reference.py")
    endif()
    # MG-1199: run through the temp_leak stamp runner (tests/cmake/MidiGenesisParamTests.cmake)
    mg_test_stamp_command(core.r6_theory_voice_checkers _mg_stamped_cmd mg_core_tests r6_theory_voice_checkers_check
             "${PROJECT_SOURCE_DIR}/tests/r6/theory/fixtures/dev" "${PROJECT_SOURCE_DIR}" ${_args})
    add_test(NAME core.r6_theory_voice_checkers COMMAND ${_mg_stamped_cmd})
    set_tests_properties(core.r6_theory_voice_checkers PROPERTIES PASS_REGULAR_EXPRESSION "r6_theory_voice_checkers_check: OK .* oracle=ran" TIMEOUT 300)
endfunction()
cmake_language(DEFER CALL _mg1050_register_voice_checkers)
# MG-753: located cadence checker (realised_notes and chord_map modes) and the notes-to-chord labeller.
# MG-890 (seam deviation 3): core.r6_theory_cadence_sep1, the realised_notes outer-voice separation sep/1 (V7).
foreach(_mg753 r6_theory_cadence_checker r6_theory_cadence_modes r6_theory_chord_labeller r6_theory_cadence_sep1)
    string(REPLACE "r6_theory_" "" _mg753_src "${_mg753}")
    mg_test_program(mg_core_tests ${_mg753}_check ${PROJECT_SOURCE_DIR}/tests/r6/theory/cadence/${_mg753_src}_check.cpp)
    target_link_libraries(${_mg753}_check PRIVATE mg_core)
    mg_apply_flags(${_mg753}_check)
    add_test(NAME core.${_mg753} COMMAND mg_core_tests ${_mg753}_check "${PROJECT_SOURCE_DIR}/tests/r6/theory/fixtures/dev"
             "${PROJECT_SOURCE_DIR}/tests/fixtures/r6/main/songs" "${PROJECT_SOURCE_DIR}/tests/r6/theory/cadence")
    set_tests_properties(core.${_mg753} PROPERTIES PASS_REGULAR_EXPRESSION "${_mg753}_check: OK" TIMEOUT 300)
endforeach()
# MG-2710: the two cadence readings side by side, closure, the key in effect, and off-grid note starts after pre/1; the program also
# writes the performed copies of main-06 that the CLI test backlog.r8_437.ac01 reads.
mg_test_program(mg_core_tests mg2710_audition_check ${PROJECT_SOURCE_DIR}/tests/r6/theory/cadence/mg2710_audition_check.cpp)
target_link_libraries(mg2710_audition_check PRIVATE mg_core)
mg_apply_flags(mg2710_audition_check)
foreach(_mg_case ac01_starts ac01_subtypes ac02 ac02_order ac03)
    add_test(NAME backlog.r8_437.${_mg_case} COMMAND mg_core_tests mg2710_audition_check ${_mg_case})
    set_tests_properties(backlog.r8_437.${_mg_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg2710_audition_check: OK ${_mg_case}" TIMEOUT 300)
endforeach()
# MG-877: core.r6_theory_v2_checkers: the located voice-leading checkers and the cadence entry point on theory definitions
# version 2 (V5-V8, V11, V13): the twelve acceptance fixtures, every version 2 dev passage against the MG-728 reference
# `check --definitions 2` as a black box (required: without Python the test prints oracle=skipped and fails), performed
# passages with pre/1, version 1 identity, micro-cases.
mg_test_program(mg_core_tests r6_theory_v2_checkers_check ${PROJECT_SOURCE_DIR}/tests/r6/theory/v2/v2_checkers_check.cpp)
target_link_libraries(r6_theory_v2_checkers_check PRIVATE mg_core)
mg_apply_flags(r6_theory_v2_checkers_check)
# MG-1050 follow-up: _mg742_oracle_args no longer exists (MG-1050 replaced it with the deferred voice-checker
# registration above). The v2 checker reads only --python/--reference, so it keeps the Python reference as its black box,
# registered the same deferred way.
function(_mg1050_register_v2_checkers)
    set(_args)
    if(Python3_EXECUTABLE)
        set(_args --python "${Python3_EXECUTABLE}" --reference "${PROJECT_SOURCE_DIR}/scripts/experiments/theory_reference/theory_reference.py")
    endif()
    add_test(NAME core.r6_theory_v2_checkers COMMAND mg_core_tests r6_theory_v2_checkers_check
             "${PROJECT_SOURCE_DIR}/tests/r6/theory/fixtures-v2" "${PROJECT_SOURCE_DIR}/tests/r6/theory/fixtures/dev" "${PROJECT_SOURCE_DIR}"
             "${PROJECT_SOURCE_DIR}/tests/r6/theory/cadence" ${_args})
    set_tests_properties(core.r6_theory_v2_checkers PROPERTIES PASS_REGULAR_EXPRESSION "r6_theory_v2_checkers_check: OK .* oracle=ran" TIMEOUT 600)
endfunction()
cmake_language(DEFER CALL _mg1050_register_v2_checkers)
# MG-756: seam metrics of the frozen contract (worked example, unknown cases, the 24 plan item 004 songs, registry).
mg_test_program(mg_core_tests r6_seam_metrics_check ${PROJECT_SOURCE_DIR}/tests/r6/seams/seam_metrics_check.cpp)
target_link_libraries(r6_seam_metrics_check PRIVATE mg_core)
mg_apply_flags(r6_seam_metrics_check)
add_test(NAME core.r6_seam_metrics COMMAND mg_core_tests r6_seam_metrics_check "${PROJECT_SOURCE_DIR}/tests/fixtures/r6/main/songs"
         "${PROJECT_SOURCE_DIR}/docs/lab/engineering/rounds/round6/contracts/seam-metrics.frozen.json")
set_tests_properties(core.r6_seam_metrics PROPERTIES PASS_REGULAR_EXPRESSION "r6_seam_metrics_check: OK" TIMEOUT 300)
# MG-760: boundary-aware melody mode (closing tones on planted songs, default identity on the plan item 004 songs).
mg_test_program(mg_core_tests r6_boundary_melody_check ${PROJECT_SOURCE_DIR}/tests/r6/boundary_melody/boundary_melody_check.cpp)
target_link_libraries(r6_boundary_melody_check PRIVATE mg_core)
mg_apply_flags(r6_boundary_melody_check)
add_test(NAME core.r6_boundary_melody COMMAND mg_core_tests r6_boundary_melody_check "${PROJECT_SOURCE_DIR}/tests/r6/boundary_melody/songs"
         "${PROJECT_SOURCE_DIR}/tests/fixtures/r6/main/songs")
set_tests_properties(core.r6_boundary_melody PROPERTIES PASS_REGULAR_EXPRESSION "r6_boundary_melody_check: OK" TIMEOUT 600)
# MG-766: boundary-aware transition step (pickups, fill ramps, default identity, rule set vs the E29 guard set).
mg_test_program(mg_core_tests r6_boundary_transitions_check ${PROJECT_SOURCE_DIR}/tests/r6/boundary_transitions/boundary_transitions_check.cpp)
target_link_libraries(r6_boundary_transitions_check PRIVATE mg_core)
mg_apply_flags(r6_boundary_transitions_check)
add_test(NAME core.r6_boundary_transitions COMMAND mg_core_tests r6_boundary_transitions_check "${PROJECT_SOURCE_DIR}/tests/r6/boundary_transitions/songs"
         "${PROJECT_SOURCE_DIR}/tests/fixtures/r6/main/songs")
set_tests_properties(core.r6_boundary_transitions PROPERTIES PASS_REGULAR_EXPRESSION "r6_boundary_transitions_check: OK" TIMEOUT 600)
# MG-897 (E44 engine-family factor): the four engine families' derived table, declared = no option, distinct and
# repeatable realisations, cell counts and untouched authored material, on development songs only (tests/fixtures/album).
mg_test_program(mg_core_tests r6_engine_family_check ${PROJECT_SOURCE_DIR}/tests/r6/engine_family/engine_family_check.cpp)
target_link_libraries(r6_engine_family_check PRIVATE mg_core)
mg_apply_flags(r6_engine_family_check)
add_test(NAME core.r6_engine_family COMMAND mg_core_tests r6_engine_family_check "${PROJECT_SOURCE_DIR}/tests/fixtures/album")
set_tests_properties(core.r6_engine_family PROPERTIES PASS_REGULAR_EXPRESSION "r6_engine_family_check: OK" TIMEOUT 600)
# MG-745: semantic merge check (planted clashes flagged, clean merges pass) and the scripted approval.
mg_test_program(mg_core_tests r6_semantic_merge_check ${PROJECT_SOURCE_DIR}/tests/workspace/semantic_merge/semantic_merge_check.cpp)
target_link_libraries(r6_semantic_merge_check PRIVATE mg_core)
mg_apply_flags(r6_semantic_merge_check)
add_test(NAME core.r6_semantic_merge COMMAND mg_core_tests r6_semantic_merge_check)
set_tests_properties(core.r6_semantic_merge PROPERTIES PASS_REGULAR_EXPRESSION "r6_semantic_merge_check: OK" TIMEOUT 300)
mg_test_program(mg_core_tests r6_semantic_merge_approval_check ${PROJECT_SOURCE_DIR}/tests/workspace/semantic_merge/semantic_merge_approval_check.cpp)
target_link_libraries(r6_semantic_merge_approval_check PRIVATE mg_core)
mg_apply_flags(r6_semantic_merge_approval_check)
add_test(NAME core.r6_semantic_merge_scripted_approval COMMAND mg_core_tests r6_semantic_merge_approval_check)
set_tests_properties(core.r6_semantic_merge_scripted_approval PROPERTIES PASS_REGULAR_EXPRESSION "r6_semantic_merge_approval_check: OK" TIMEOUT 300)
# MG-1621 (CAP-0225 AC-3): a merge with a theory finding lists it, waits for approval and records it in whole keys.
mg_test_program(mg_core_tests merge_finding_approval_check ${PROJECT_SOURCE_DIR}/tests/workspace/semantic_merge/merge_finding_approval_check.cpp)
target_link_libraries(merge_finding_approval_check PRIVATE mg_core)
mg_apply_flags(merge_finding_approval_check)
add_test(NAME backlog.cap_0225.ac03_merge_waits_for_finding_approval COMMAND mg_core_tests merge_finding_approval_check)
set_tests_properties(backlog.cap_0225.ac03_merge_waits_for_finding_approval PROPERTIES
    PASS_REGULAR_EXPRESSION "merge_finding_approval_check: OK" TIMEOUT 300)
# MG-757 (R6-218): the mg_core oracle of the studio theory CLI tests (cli.r6_theory_*); no test of its own.
mg_test_program(mg_core_tests r6_theory_cli_oracle ${PROJECT_SOURCE_DIR}/tests/r6/theory/cli/theory_cli_oracle.cpp)
target_link_libraries(r6_theory_cli_oracle PRIVATE mg_core)
mg_apply_flags(r6_theory_cli_oracle)
# MG-588: Qt-free automatic provider parameters (derivation, family table, overrides; every preset incl. core-only).
mg_test_program(mg_core_tests model_parameters_check core_standalone/model_parameters_check.cpp)
target_link_libraries(model_parameters_check PRIVATE mg_core)
mg_apply_flags(model_parameters_check)
add_test(NAME core.model_parameters COMMAND mg_core_tests model_parameters_check)
set_tests_properties(core.model_parameters PROPERTIES PASS_REGULAR_EXPRESSION "model_parameters_check: OK")
# MG-618: Qt-free hard gate reasons (every reason, PROGRAM-resolved and named ranges, REGISTER, per-track cap).
mg_test_program(mg_core_tests gate_reasons_check core_standalone/gate_reasons_check.cpp)
target_link_libraries(gate_reasons_check PRIVATE mg_core)
mg_apply_flags(gate_reasons_check)
add_test(NAME core.gate_reasons COMMAND mg_core_tests gate_reasons_check)
set_tests_properties(core.gate_reasons PROPERTIES PASS_REGULAR_EXPRESSION "gate_reasons_check: OK")
# MG-3712: every GM guitar and bass program has its own range (planted notes at both ends and one beyond; gate text).
mg_test_program(mg_core_tests catalogue_ranges_check core_standalone/catalogue_ranges_check.cpp)
target_link_libraries(catalogue_ranges_check PRIVATE mg_core)
mg_apply_flags(catalogue_ranges_check)
add_test(NAME core.mg_3712_catalogue_ranges COMMAND mg_core_tests catalogue_ranges_check)
set_tests_properties(core.mg_3712_catalogue_ranges PROPERTIES PASS_REGULAR_EXPRESSION "catalogue_ranges_check: OK")
# MG-2166 proposal guard (CAP-0532): dependency conflicts, instrument range, duplicate notes in preview and apply.
mg_test_program(mg_core_tests proposal_guard_check core_standalone/proposal_guard_check.cpp)
target_link_libraries(proposal_guard_check PRIVATE mg_core)
mg_apply_flags(proposal_guard_check)
function(mg_2166_test name mode)
    add_test(NAME backlog.cap_0532.${name} COMMAND mg_core_tests proposal_guard_check ${mode})
    set_tests_properties(backlog.cap_0532.${name} PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "proposal_guard_check ${mode}: OK")
endfunction()
mg_2166_test(ac01_check_semantic_conflict_dependency dependency)
mg_2166_test(ac02_refuse_pitch_outside_instrument_rang range)
mg_2166_test(ac03_refuse_proposal_duplicate_note_field duplicate)
# MG-2171 performance curve proposals (CAP-0535b): ritardando tempo curve, sustain pedal and expression controller curve.
mg_test_program(mg_core_tests performance_curves_check core_standalone/performance_curves_check.cpp)
target_link_libraries(performance_curves_check PRIVATE mg_core)
mg_apply_flags(performance_curves_check)
add_test(NAME backlog.cap_0535b.ac01_propose_tempo_pedal_cc_curves COMMAND mg_core_tests performance_curves_check)
set_tests_properties(backlog.cap_0535b.ac01_propose_tempo_pedal_cc_curves PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "performance_curves_check: OK")
# MG-1585 arrangement templates keep the tempo map of placed sections (CAP-0211 part 2).
mg_test_program(mg_core_tests template_tempo_check core_standalone/template_tempo_check.cpp)
target_link_libraries(template_tempo_check PRIVATE mg_core)
mg_apply_flags(template_tempo_check)
add_test(NAME backlog.cap_0211.ac02_template_keeps_tempo_ramp COMMAND mg_core_tests template_tempo_check)
set_tests_properties(backlog.cap_0211.ac02_template_keeps_tempo_ramp PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "template_tempo_check: OK")
# MG-3919 (CAP-0501 AC-5): a bridge moved by a template keeps its tempo changes at the same offset from its start.
add_test(NAME backlog.cap_0501.ac05_keep_relative_tempo_change_when_appl COMMAND mg_core_tests template_tempo_check bridge)
set_tests_properties(backlog.cap_0501.ac05_keep_relative_tempo_change_when_appl PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "template_tempo_check bridge: OK")
# MG-1584 a selected bar range reaches the change request as the same musical range (CAP-0211).
mg_test_program(mg_core_tests context_range_check core_standalone/context_range_check.cpp)
target_link_libraries(context_range_check PRIVATE mg_core)
mg_apply_flags(context_range_check)
add_test(NAME backlog.cap_0211.ac01_selected_range_carried_into_request COMMAND mg_core_tests context_range_check)
set_tests_properties(backlog.cap_0211.ac01_selected_range_carried_into_request PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "context_range_check: OK")
# MG-4079: the part of the selection that the person chose last decides what an AI action works on.
mg_test_program(mg_core_tests mg4079_newest_part_check core_standalone/mg4079_newest_part_check.cpp)
target_link_libraries(mg4079_newest_part_check PRIVATE mg_core)
mg_apply_flags(mg4079_newest_part_check)
foreach(_np "ac01_newest_part;part" "ac01_bars_bring_their_tracks;target" "ac01_inspector_follows;inspect")
    list(GET _np 0 _np_name)
    list(GET _np 1 _np_mode)
    add_test(NAME backlog.mg4079.${_np_name} COMMAND mg_core_tests mg4079_newest_part_check ${_np_mode})
    set_tests_properties(backlog.mg4079.${_np_name} PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "mg4079_newest_part_check ${_np_mode}: OK")
endforeach()
# MG-1581 proposal review guard (CAP-0208): partial accept, menu/toolbar scope, brief/plan choice recorded, one cell conflict.
mg_test_program(mg_core_tests proposal_review_check core_standalone/proposal_review_check.cpp)
target_link_libraries(proposal_review_check PRIVATE mg_core)
mg_apply_flags(proposal_review_check)
function(mg_1581_test name mode)
    add_test(NAME backlog.cap_0208.${name} COMMAND mg_core_tests proposal_review_check ${mode})
    set_tests_properties(backlog.cap_0208.${name} PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "proposal_review_check ${mode}: OK")
endfunction()
mg_1581_test(ac01_partial_accept_of_clashing_proposal partial)
mg_1581_test(ac03_regenerate_scope_same_from_menu_and_toolbar scope)
mg_1581_test(ac04_brief_plan_conflict_choice_recorded brief)
mg_1581_test(ac05_role_edit_conflict_one_cell cell)
# MG-828: Qt-free online-offer withdraw (a cancelled connection journey restores the recorded mode, choice and
# provider without an announcement; refused after connect/fallback and for an inconsistent snapshot; every preset).
mg_test_program(mg_core_tests r6_online_offer_withdraw_check core_standalone/r6_online_offer_withdraw_check.cpp)
target_link_libraries(r6_online_offer_withdraw_check PRIVATE mg_core)
mg_apply_flags(r6_online_offer_withdraw_check)
add_test(NAME core.r6_online_offer_withdraw COMMAND mg_core_tests r6_online_offer_withdraw_check)
set_tests_properties(core.r6_online_offer_withdraw PROPERTIES PASS_REGULAR_EXPRESSION "r6_online_offer_withdraw_check: OK")
# MG-648: Qt-free export drop report (planted tempo/key/chord-length/duplicate/overlap items, MIDI overlap fix,
# sidecar, manifest hash, structure check, repeat identity, missing-item detection).
mg_test_program(mg_core_tests r6_export_drop_report_check core_standalone/r6_export_drop_report_check.cpp)
target_link_libraries(r6_export_drop_report_check PRIVATE mg_core)
mg_apply_flags(r6_export_drop_report_check)
add_test(NAME core.r6_export_drop_report COMMAND mg_core_tests r6_export_drop_report_check)
set_tests_properties(core.r6_export_drop_report PROPERTIES PASS_REGULAR_EXPRESSION "r6_export_drop_report_check: OK")
# MG-1267/MG-1268: MusicXML keeps each chord member's own length and doubled pitches as further voices (Qt-free).
mg_test_program(mg_core_tests musicxml_voices_check core_standalone/musicxml_voices_check.cpp)
target_link_libraries(musicxml_voices_check PRIVATE mg_core)
mg_apply_flags(musicxml_voices_check)
add_test(NAME core.musicxml_voices COMMAND mg_core_tests musicxml_voices_check)
set_tests_properties(core.musicxml_voices PROPERTIES PASS_REGULAR_EXPRESSION "musicxml_voices_check: OK")
# MG-3335: two MIDI files compared in layers (metadata and notation seen; notes, timing, programs, controllers heard),
# one case per source ask; AC-6 (file times) is in cli.r7_smf.
mg_test_program(mg_core_tests smf_layers_check core_standalone/smf_layers_check.cpp)
target_link_libraries(smf_layers_check PRIVATE mg_core)
mg_apply_flags(smf_layers_check)
foreach(_mg_case ac01_rename ac02_key_metre ac02_pitch ac03_markers_lost ac03_program ac04_heard_seen ac05_reencoded ac07_metadata_hash ac08_pedal ac08_transpose ac09_reencoded_program ac10_separate
        note_length_velocity edge_ppq edge_marks_sysex order_in_tick note_off_order sysex_order order_unknown order_no_conflict order_rules hanging_note edge_ppq_fraction)
    add_test(NAME backlog.mg3335.${_mg_case} COMMAND mg_core_tests smf_layers_check ${_mg_case})
    set_tests_properties(backlog.mg3335.${_mg_case} PROPERTIES PASS_REGULAR_EXPRESSION "smf_layers_check: OK ${_mg_case}" TIMEOUT 120)
endforeach()
# MG-4868: instruments, banks and ports of a MIDI file through import and export; the tracked files keep their bytes.
mg_test_program(mg_core_tests file_sounds_check core_standalone/file_sounds_check.cpp)
target_link_libraries(file_sounds_check PRIVATE mg_core)
mg_apply_flags(file_sounds_check)
foreach(_mg_case setup off late order)
    add_test(NAME core.file_sounds_${_mg_case} COMMAND mg_core_tests file_sounds_check ${_mg_case})
endforeach()
add_test(NAME core.file_sounds_tracked COMMAND mg_core_tests file_sounds_check tracked "${PROJECT_SOURCE_DIR}/tests/r6/theory/fixtures/dev"
    "${PROJECT_SOURCE_DIR}/tests/oracles/fileformat/contract/mid" "${PROJECT_SOURCE_DIR}/tests/oracles/fileformat/planted"
    "${PROJECT_SOURCE_DIR}/tests/oracles/lock/contract/mid" "${PROJECT_SOURCE_DIR}/tests/fixtures/r7/smf")
foreach(_mg_case setup off late order tracked)
    set_tests_properties(core.file_sounds_${_mg_case} PROPERTIES PASS_REGULAR_EXPRESSION "file_sounds_check ${_mg_case}: OK" TIMEOUT 300)
endforeach()
# MG-4869: what an import, a chart and a restore could not keep is kept or named.
mg_test_program(mg_core_tests small_losses_check core_standalone/small_losses_check.cpp)
target_link_libraries(small_losses_check PRIVATE mg_core)
mg_apply_flags(small_losses_check)
foreach(_mg_case text import quiet chart_names xml folder gap numbers)
    add_test(NAME core.small_losses_${_mg_case} COMMAND mg_core_tests small_losses_check ${_mg_case})
    set_tests_properties(core.small_losses_${_mg_case} PROPERTIES PASS_REGULAR_EXPRESSION "small_losses_check ${_mg_case}: OK" TIMEOUT 120)
endforeach()
# MG-1269: MusicXML percussion part for drum tracks (unpitched notes, drum staff places, instruments; Qt-free).
mg_test_program(mg_core_tests musicxml_chord_symbols_check core_standalone/musicxml_chord_symbols_check.cpp)
target_link_libraries(musicxml_chord_symbols_check PRIVATE mg_core)
mg_apply_flags(musicxml_chord_symbols_check)
add_test(NAME core.musicxml_chord_symbols COMMAND mg_core_tests musicxml_chord_symbols_check)
set_tests_properties(core.musicxml_chord_symbols PROPERTIES PASS_REGULAR_EXPRESSION "musicxml_chord_symbols_check: OK")
# MG-1526, MG-1527, MG-1529, MG-1532, MG-1603, MG-2117: what a song keeps through an export and an import (Qt-free).
foreach(_mg_program IN ITEMS midi_round_trip_check musicxml_import_check export_guard_check notation_text_check)
    mg_test_program(mg_core_tests ${_mg_program} core_standalone/${_mg_program}.cpp)
    target_link_libraries(${_mg_program} PRIVATE mg_core)
    mg_apply_flags(${_mg_program})
endforeach()
function(mg_round_trip_test name program mode)
    add_test(NAME ${name} COMMAND mg_core_tests ${program} ${mode} ${ARGN})
    set_tests_properties(${name} PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "${program} ${mode}: OK")
endfunction()
mg_round_trip_test(backlog.cap_0173.ac05_export_import_reexport_identical midi_round_trip_check reexport)
mg_round_trip_test(core.midi_round_trip_examples midi_round_trip_check examples
    "${PROJECT_SOURCE_DIR}/tests/fixtures/r7/smf")
mg_round_trip_test(backlog.cap_0173.ac06_chord_symbols_round_trip midi_round_trip_check chords)
mg_round_trip_test(backlog.cap_0177.ac01_chord_map_and_roles_round_trip midi_round_trip_check roles)
mg_round_trip_test(backlog.cap_0178.ac02_ai_marks_round_trip midi_round_trip_check ai_mark)
mg_round_trip_test(backlog.cap_0172.ac05_chord_notes_keep_own_durations midi_round_trip_check chord_lengths)  # MG-1521
mg_round_trip_test(backlog.cap_0220.ac04_musicxml_import_round_trip musicxml_import_check round_trip)
mg_round_trip_test(core.musicxml_import_foreign musicxml_import_check foreign)
mg_round_trip_test(core.musicxml_import_bad_files musicxml_import_check bad_files)
mg_round_trip_test(core.musicxml_import_limits musicxml_import_check limits)
mg_round_trip_test(backlog.cap_0174.ac02_musicxml_lint_reports_three_kinds musicxml_import_check lint)
mg_round_trip_test(backlog.cap_0500b.ac01_musicxml_round_trip_losses musicxml_import_check losses)
mg_round_trip_test(backlog.cap_0174.ac01_full_song_export_excludes_muted export_guard_check exclude_muted)
mg_round_trip_test(backlog.cap_0174.ac03_export_target_rechecked_before_write export_guard_check target)
mg_round_trip_test(backlog.cap_0177.ac02_bank_select_kept_after_reorder export_guard_check bank)
mg_round_trip_test(backlog.cap_0177.ac03_solo_does_not_change_export export_guard_check solo)
mg_round_trip_test(backlog.cap_0177.ac07_file_list_follows_track_choice export_guard_check file_list)
mg_test_program(mg_core_tests musicxml_percussion_check core_standalone/musicxml_percussion_check.cpp)
target_link_libraries(musicxml_percussion_check PRIVATE mg_core)
mg_apply_flags(musicxml_percussion_check)
add_test(NAME core.musicxml_percussion COMMAND mg_core_tests musicxml_percussion_check)
set_tests_properties(core.musicxml_percussion PROPERTIES PASS_REGULAR_EXPRESSION "musicxml_percussion_check: OK")
# MG-1266: MusicXML dynamics marks from note velocities (levels, first mark, changes only; Qt-free).
mg_test_program(mg_core_tests musicxml_dynamics_check core_standalone/musicxml_dynamics_check.cpp)
target_link_libraries(musicxml_dynamics_check PRIVATE mg_core)
mg_apply_flags(musicxml_dynamics_check)
add_test(NAME core.musicxml_dynamics COMMAND mg_core_tests musicxml_dynamics_check)
set_tests_properties(core.musicxml_dynamics PROPERTIES PASS_REGULAR_EXPRESSION "musicxml_dynamics_check: OK")
# MG-1225: opt-in AI provenance mark in MIDI and MusicXML exports (model-written history only; Qt-free).
mg_test_program(mg_core_tests ai_provenance_mark_check core_standalone/ai_provenance_mark_check.cpp)
target_link_libraries(ai_provenance_mark_check PRIVATE mg_core)
mg_apply_flags(ai_provenance_mark_check)
add_test(NAME core.ai_provenance_mark COMMAND mg_core_tests ai_provenance_mark_check)
set_tests_properties(core.ai_provenance_mark PROPERTIES PASS_REGULAR_EXPRESSION "ai_provenance_mark_check: OK")
# MG-830 (plan item 254, RP-178 F3-01/F3-02): MIDI import keeps markers as sections and keys of any track as key changes, or
# reports what it cannot use (Qt-free).
mg_test_program(mg_core_tests r6_smf_import_markers_check r6/midi_fidelity/smf_import_markers_check.cpp)
target_link_libraries(r6_smf_import_markers_check PRIVATE mg_core)
mg_apply_flags(r6_smf_import_markers_check)
add_test(NAME core.r6_smf_import_markers COMMAND mg_core_tests r6_smf_import_markers_check)
set_tests_properties(core.r6_smf_import_markers PROPERTIES PASS_REGULAR_EXPRESSION "r6_smf_import_markers_check: OK")
mg_test_program(mg_core_tests r6_smf_import_key_changes_check r6/midi_fidelity/smf_import_key_changes_check.cpp)
target_link_libraries(r6_smf_import_key_changes_check PRIVATE mg_core)
mg_apply_flags(r6_smf_import_key_changes_check)
add_test(NAME core.r6_smf_import_key_changes COMMAND mg_core_tests r6_smf_import_key_changes_check)
set_tests_properties(core.r6_smf_import_key_changes PROPERTIES PASS_REGULAR_EXPRESSION "r6_smf_import_key_changes_check: OK")
# MG-357..MG-361: Qt-free durable orchestration task model check (every preset incl. core-only).
mg_test_program(mg_core_tests orchestration_tasks_check core_standalone/orchestration_tasks_check.cpp)
target_link_libraries(orchestration_tasks_check PRIVATE mg_core)
mg_apply_flags(orchestration_tasks_check)
add_test(NAME core.orchestration_tasks COMMAND mg_core_tests orchestration_tasks_check)
set_tests_properties(core.orchestration_tasks PROPERTIES PASS_REGULAR_EXPRESSION "orchestration_tasks_check: OK")
# MG-361: per-role MCP tool sets and role context (links mg_mcp; every preset incl. core-only).
mg_test_program(mg_core_tests role_tools_check core_standalone/role_tools_check.cpp)
target_link_libraries(role_tools_check PRIVATE mg_mcp)
mg_apply_flags(role_tools_check)
add_test(NAME core.role_tools COMMAND mg_core_tests role_tools_check)
set_tests_properties(core.role_tools PROPERTIES PASS_REGULAR_EXPRESSION "role_tools_check: OK")
# MG-1956: bounded-domain screen of the role tools (q9-rule-v2 section 9 domains; planted collision checks, no provider).
mg_test_program(mg_core_tests role_tools_domain_screen_check core_standalone/role_tools_domain_screen_check.cpp)
target_link_libraries(role_tools_domain_screen_check PRIVATE mg_mcp)
mg_apply_flags(role_tools_domain_screen_check)
add_test(NAME mcp.role_tools_domain_screen COMMAND mg_core_tests role_tools_domain_screen_check)
set_tests_properties(mcp.role_tools_domain_screen PROPERTIES PASS_REGULAR_EXPRESSION "role_tools_domain_screen_check: OK" TIMEOUT 300)
# MG-1955: role tools bound to a draft read that draft on both routes and name the revision read (planted workspace).
mg_test_program(mg_core_tests role_tools_draft_snapshot_check core_standalone/role_tools_draft_snapshot_check.cpp)
target_link_libraries(role_tools_draft_snapshot_check PRIVATE mg_mcp)
mg_apply_flags(role_tools_draft_snapshot_check)
add_test(NAME mcp.role_tools_draft_snapshot COMMAND mg_core_tests role_tools_draft_snapshot_check)
set_tests_properties(mcp.role_tools_draft_snapshot PROPERTIES PASS_REGULAR_EXPRESSION "role_tools_draft_snapshot_check: OK" TIMEOUT 120)
# MG-611: role tool sets v2, song tools, tool-use prompts and the tool path of role tasks (mock providers only).
mg_test_program(mg_core_tests role_tool_use_check core_standalone/role_tool_use_check.cpp)
target_link_libraries(role_tool_use_check PRIVATE mg_mcp)
mg_apply_flags(role_tool_use_check)
add_test(NAME core.role_tool_use COMMAND mg_core_tests role_tool_use_check)
set_tests_properties(core.role_tool_use PROPERTIES PASS_REGULAR_EXPRESSION "role_tool_use_check: OK")
# MG-2172: the critic's critique-check and grammar tools; every role profile dispatched or listed as never run
mg_test_program(mg_core_tests critic_tools_dispatch_check core_standalone/critic_tools_dispatch_check.cpp)
target_link_libraries(critic_tools_dispatch_check PRIVATE mg_mcp)
mg_apply_flags(critic_tools_dispatch_check)
add_test(NAME backlog.cap_0536.ac01_critique_subset_within_20_tools COMMAND mg_core_tests critic_tools_dispatch_check critic_tools)
set_tests_properties(backlog.cap_0536.ac01_critique_subset_within_20_tools PROPERTIES TIMEOUT 120
    PASS_REGULAR_EXPRESSION "critic_tools_dispatch_check critic_tools: OK")
add_test(NAME backlog.cap_0536.ac02_every_role_dispatched_or_listed COMMAND mg_core_tests critic_tools_dispatch_check dispatch)
set_tests_properties(backlog.cap_0536.ac02_every_role_dispatched_or_listed PROPERTIES TIMEOUT 120
    PASS_REGULAR_EXPRESSION "critic_tools_dispatch_check dispatch: OK")
# MG-2120: the licence mark and the export notices (used by backlog.cap_0503.*, tests/cli/studio/export/export_marks.cmake).
mg_test_program(mg_core_tests export_marks_check core_standalone/export_marks_check.cpp)
target_link_libraries(export_marks_check PRIVATE mg_core)
mg_apply_flags(export_marks_check)
# MG-3531 (RP-759 AC-3) core.propose_change_fuzz: seed 3531, 512 generated inputs to the in-app song_propose_change tool
# of a composer-session role on a song with a locked track; the song never changes without the person. The planted run
# approves one staged change and must catch it.
mg_test_program(mg_core_tests propose_change_fuzz_check core_standalone/propose_change_fuzz_check.cpp)
target_link_libraries(propose_change_fuzz_check PRIVATE mg_mcp)
mg_apply_flags(propose_change_fuzz_check)
add_test(NAME core.propose_change_fuzz COMMAND mg_core_tests propose_change_fuzz_check)
set_tests_properties(core.propose_change_fuzz PROPERTIES PASS_REGULAR_EXPRESSION "propose_change_fuzz_check: OK")
add_test(NAME core.propose_change_fuzz_planted COMMAND mg_core_tests propose_change_fuzz_check planted)
set_tests_properties(core.propose_change_fuzz_planted PROPERTIES PASS_REGULAR_EXPRESSION "propose_change_fuzz_check: planted fault caught")
# MG-614: generation specialists in the AI song session (per-track windows, guard facts, fair budget; mock only).
mg_test_program(mg_core_tests specialist_roles_check core_standalone/specialist_roles_check.cpp)
target_link_libraries(specialist_roles_check PRIVATE mg_mcp)
mg_apply_flags(specialist_roles_check)
add_test(NAME core.specialist_roles COMMAND mg_core_tests specialist_roles_check)
set_tests_properties(core.specialist_roles PROPERTIES PASS_REGULAR_EXPRESSION "specialist_roles_check: OK")
# MG-611 follow-up: resumable role tool loops (stable loop ids, replay, unknown-outcome decision, budget carry-over).
mg_test_program(mg_core_tests role_loop_resume_check core_standalone/role_loop_resume_check.cpp)
target_link_libraries(role_loop_resume_check PRIVATE mg_core)
mg_apply_flags(role_loop_resume_check)
add_test(NAME core.role_tool_loop_resume COMMAND mg_core_tests role_loop_resume_check)
set_tests_properties(core.role_tool_loop_resume PROPERTIES PASS_REGULAR_EXPRESSION "role_loop_resume_check: OK")
# Orchestration headers in one translation unit: coordinator (MG-218) and durable sessions (MG-359) coexist.
mg_test_program(mg_core_tests orchestration_headers_check core_standalone/orchestration_headers_check.cpp)
target_link_libraries(orchestration_headers_check PRIVATE mg_core)
mg_apply_flags(orchestration_headers_check)
add_test(NAME core.orchestration_headers COMMAND mg_core_tests orchestration_headers_check)
set_tests_properties(core.orchestration_headers PROPERTIES PASS_REGULAR_EXPRESSION "orchestration_headers_check: OK")

# MG-182+: Qt-free MCP tool-service check (protocol, registry, server, workspace), every preset incl. core-only.
mg_test_program(mg_core_tests mcp_core_check core_standalone/mcp_check.cpp)
target_link_libraries(mcp_core_check PRIVATE mg_mcp)
target_compile_definitions(mcp_core_check PRIVATE MG_FIXTURE_DIR="${MG_FIXTURE_DIR}" MG_DOCS_DIR="${PROJECT_SOURCE_DIR}/docs")
mg_apply_flags(mcp_core_check)
# MG-1199: run through the temp_leak stamp runner (tests/cmake/MidiGenesisParamTests.cmake)
mg_test_stamp_command(core.mcp_standalone _mg_stamped_cmd mg_core_tests mcp_core_check)
add_test(NAME core.mcp_standalone COMMAND ${_mg_stamped_cmd})
set_tests_properties(core.mcp_standalone PROPERTIES PASS_REGULAR_EXPRESSION "mcp_check: OK")

# MG-3852: the chosen context section reaches the library from part alternatives, the variant engine and generator.apply.
mg_test_program(mg_core_tests context_section_routes_check core_standalone/context_section_routes_check.cpp)
target_link_libraries(context_section_routes_check PRIVATE mg_core mg_mcp)
mg_apply_flags(context_section_routes_check)
add_test(NAME core.context_section_routes COMMAND mg_core_tests context_section_routes_check)
set_tests_properties(core.context_section_routes PROPERTIES PASS_REGULAR_EXPRESSION "context_section_routes_check: OK" TIMEOUT 300)

# MG-3026: generator.preview lists the settings and the changes per note family of the reroll that generator.apply then makes.
mg_test_program(mg_core_tests reroll_preview_check core_standalone/reroll_preview_check.cpp)
target_link_libraries(reroll_preview_check PRIVATE mg_core mg_mcp)
mg_apply_flags(reroll_preview_check)
add_test(NAME backlog.cap_3026.ac01_preview_lists_parameters_and_families COMMAND mg_core_tests reroll_preview_check)
set_tests_properties(backlog.cap_3026.ac01_preview_lists_parameters_and_families PROPERTIES PASS_REGULAR_EXPRESSION "reroll_preview_check: OK" TIMEOUT 300)

# MG-622: Qt-free anti-gaming melody guards (core table, measures, guarded ranking, evolve tools; every preset incl. core-only).
mg_test_program(mg_core_tests melody_guards_check core_standalone/melody_guards_check.cpp)
target_link_libraries(melody_guards_check PRIVATE mg_mcp)
target_compile_definitions(melody_guards_check PRIVATE MG_FIXTURE_DIR="${MG_FIXTURE_DIR}" MG_DOCS_DIR="${PROJECT_SOURCE_DIR}/docs")
mg_apply_flags(melody_guards_check)
# MG-1199: run through the temp_leak stamp runner (tests/cmake/MidiGenesisParamTests.cmake)
mg_test_stamp_command(core.melody_guards _mg_stamped_cmd mg_core_tests melody_guards_check)
add_test(NAME core.melody_guards COMMAND ${_mg_stamped_cmd})
set_tests_properties(core.melody_guards PROPERTIES PASS_REGULAR_EXPRESSION "melody_guards_check: OK")
add_test(NAME core.melody_guards_genres COMMAND mg_core_tests melody_guards_check genres)  # MG-622 SC-001, every cookbook genre
set_tests_properties(core.melody_guards_genres PROPERTIES PASS_REGULAR_EXPRESSION "melody_guards_check genres: OK" TIMEOUT 300)
# MG-2122: Qt-free bass guard on the evolve search (core cases, guarded search winners, planted skipped step).
mg_test_program(mg_core_tests bass_guard_check core_standalone/bass_guard_check.cpp)
target_link_libraries(bass_guard_check PRIVATE mg_mcp)
mg_apply_flags(bass_guard_check)
add_test(NAME backlog.cap_0505.ac01_guard_evolve_search_against_degenera COMMAND mg_core_tests bass_guard_check)
set_tests_properties(backlog.cap_0505.ac01_guard_evolve_search_against_degenera PROPERTIES PASS_REGULAR_EXPRESSION "bass_guard_check: OK" TIMEOUT 600)
# MG-635: Qt-free genre presets check (pop, rock, lofi_hiphop, rnb, trap: sources, calibrated bands, weight profiles,
# gate-passing compose and MGL fixtures; every preset incl. core-only).
mg_test_program(mg_core_tests genre_presets_check core_standalone/genre_presets_check.cpp)
target_link_libraries(genre_presets_check PRIVATE mg_core)
target_include_directories(genre_presets_check PRIVATE "${PROJECT_SOURCE_DIR}/tools/repo_check")
target_compile_definitions(genre_presets_check PRIVATE MG_FIXTURE_DIR="${MG_FIXTURE_DIR}" MG_DOCS_DIR="${PROJECT_SOURCE_DIR}/docs")
mg_apply_flags(genre_presets_check)
add_test(NAME core.genre_presets COMMAND mg_core_tests genre_presets_check)
set_tests_properties(core.genre_presets PROPERTIES PASS_REGULAR_EXPRESSION "genre_presets_check: OK")
# MG-2964: the genre catalogue is exactly four named blocks (10 + 42 + 5 + 2) and every role with a minimum energy rests
# below it and enters at or above it in its profile's default song; planted lists and notes are rejected.
mg_test_program(mg_core_tests genre_blocks_energy_check core_standalone/genre_blocks_energy_check.cpp)
target_link_libraries(genre_blocks_energy_check PRIVATE mg_core)
mg_apply_flags(genre_blocks_energy_check)
add_test(NAME core.genre_profiles.blocks_and_energy_entry COMMAND mg_core_tests genre_blocks_energy_check)
set_tests_properties(core.genre_profiles.blocks_and_energy_entry PROPERTIES PASS_REGULAR_EXPRESSION "genre_blocks_energy_check: OK" TIMEOUT 600)
# MG-3844: the theme recurrence respects the theme track's entry energy (both routes compared, every change listed).
mg_test_program(mg_core_tests theme_entry_energy_check core_standalone/theme_entry_energy_check.cpp)
target_link_libraries(theme_entry_energy_check PRIVATE mg_core)
mg_apply_flags(theme_entry_energy_check)
add_test(NAME core.mg3844_theme_entry_energy COMMAND mg_core_tests theme_entry_energy_check)
set_tests_properties(core.mg3844_theme_entry_energy PROPERTIES PASS_REGULAR_EXPRESSION "mg3844_theme_entry_energy_check: OK" TIMEOUT 900)
# MG-634: Qt-free prompt alias resolver and weights for every preset (acceptance words, announced fallback, negative
# cases, table invariants, reachability and weight coverage; every preset incl. core-only).
mg_test_program(mg_core_tests preset_aliases_check core_standalone/preset_aliases_check.cpp)
target_link_libraries(preset_aliases_check PRIVATE mg_core)
mg_apply_flags(preset_aliases_check)
add_test(NAME core.preset_aliases COMMAND mg_core_tests preset_aliases_check)
set_tests_properties(core.preset_aliases PROPERTIES PASS_REGULAR_EXPRESSION "preset_aliases_check: OK")
# MG-3743: industrial_metal and metal presets, derived:rock weights, honest unmatched-genre adherence (Qt-free).
mg_test_program(mg_core_tests genre_preset_industrial_check core_standalone/genre_preset_industrial_check.cpp)
target_link_libraries(genre_preset_industrial_check PRIVATE mg_core)
mg_apply_flags(genre_preset_industrial_check)
add_test(NAME core.genre_preset_industrial_mg3743 COMMAND mg_core_tests genre_preset_industrial_check)
set_tests_properties(core.genre_preset_industrial_mg3743 PROPERTIES PASS_REGULAR_EXPRESSION "genre_preset_industrial_check: OK")
# MG-3762: the kick/bass lock as an edit that never drops a note (Qt-free, planted tracks).
mg_test_program(mg_core_tests kick_lock_check core_standalone/kick_lock_check.cpp)
target_link_libraries(kick_lock_check PRIVATE mg_core)
mg_apply_flags(kick_lock_check)
add_test(NAME core.kick_lock_mg3762 COMMAND mg_core_tests kick_lock_check)
set_tests_properties(core.kick_lock_mg3762 PROPERTIES PASS_REGULAR_EXPRESSION "kick_lock_check: OK")
# MG-647: Qt-free objective-conflict diagnostic, one unknown policy for every ranker, Chebyshev and weight-sweep
# rankers (synthetic pools with known tau, fronts and missingness; every preset incl. core-only).
foreach(_r6 IN ITEMS objective_conflict chebyshev unknown_policy)
    mg_test_program(mg_core_tests r6_${_r6}_check core_standalone/r6_${_r6}_check.cpp)
    target_link_libraries(r6_${_r6}_check PRIVATE mg_core)
    mg_apply_flags(r6_${_r6}_check)
    add_test(NAME core.r6_${_r6} COMMAND mg_core_tests r6_${_r6}_check)
    set_tests_properties(core.r6_${_r6} PROPERTIES PASS_REGULAR_EXPRESSION "r6_${_r6}_check: OK")
endforeach()
# MG-1230: the Chebyshev and sweep rankers respect weak dominance among tied scores (planted pools, planted failures).
mg_test_program(mg_core_tests rank_weak_dominance_check core_standalone/rank_weak_dominance_check.cpp)
target_link_libraries(rank_weak_dominance_check PRIVATE mg_core)
mg_apply_flags(rank_weak_dominance_check)
add_test(NAME core.rank_weak_dominance COMMAND mg_core_tests rank_weak_dominance_check)
set_tests_properties(core.rank_weak_dominance PROPERTIES PASS_REGULAR_EXPRESSION "rank_weak_dominance_check: OK")
# MG-1231: the ranking diversity archive on planted near-copies (merge reasons, per-class keep/drop rates).
mg_test_program(mg_core_tests archive_near_copies_check core_standalone/archive_near_copies_check.cpp)
target_link_libraries(archive_near_copies_check PRIVATE mg_core)
mg_apply_flags(archive_near_copies_check)
add_test(NAME core.archive_near_copies COMMAND mg_core_tests archive_near_copies_check)
set_tests_properties(core.archive_near_copies PROPERTIES PASS_REGULAR_EXPRESSION "archive_near_copies_check: OK")
# MG-653: Qt-free drum energy response (no dead zone on the energy grid, default fingerprints pinned, opt-in
# velocity parameter; every preset incl. core-only).
mg_test_program(mg_core_tests r6_energy_response_check core_standalone/r6_energy_response_check.cpp)
target_link_libraries(r6_energy_response_check PRIVATE mg_core)
mg_apply_flags(r6_energy_response_check)
add_test(NAME core.r6_energy_response COMMAND mg_core_tests r6_energy_response_check)
set_tests_properties(core.r6_energy_response PROPERTIES PASS_REGULAR_EXPRESSION "r6_energy_response_check: OK")
# MG-894: a section ENERGY scales note velocities as docs/mgl/grammar.md says (grid 0.0..1.0 strictly louder, ramps,
# neutral plans keep their pinned hashes, factor values); hand-built fixtures tests/fixtures/mgl/energy only.
mg_test_program(mg_core_tests r6_energy_velocity_monotone_check core_standalone/r6_energy_velocity_monotone_check.cpp)
target_link_libraries(r6_energy_velocity_monotone_check PRIVATE mg_core)
mg_apply_flags(r6_energy_velocity_monotone_check)
add_test(NAME core.r6_energy_velocity_monotone COMMAND mg_core_tests r6_energy_velocity_monotone_check core "${MG_FIXTURE_DIR}/mgl")
set_tests_properties(core.r6_energy_velocity_monotone PROPERTIES PASS_REGULAR_EXPRESSION "r6_energy_velocity_monotone_check: OK")
# MG-661: Qt-free human-referenced style bands (frozen file equals the built-in table, planted refusals in the
# fixed order, lookups, diagnosis) and soft genre ranges (style-metric and band targets soft, JSON soft flags).
foreach(_r6 IN ITEMS style_bands genre_soft_ranges)
    mg_test_program(mg_core_tests r6_${_r6}_check core_standalone/r6_${_r6}_check.cpp)
    target_link_libraries(r6_${_r6}_check PRIVATE mg_core)
    target_compile_definitions(r6_${_r6}_check PRIVATE MG_FIXTURE_DIR="${MG_FIXTURE_DIR}" MG_DOCS_DIR="${PROJECT_SOURCE_DIR}/docs")
    mg_apply_flags(r6_${_r6}_check)
    add_test(NAME core.r6_${_r6} COMMAND mg_core_tests r6_${_r6}_check)
    set_tests_properties(core.r6_${_r6} PROPERTIES PASS_REGULAR_EXPRESSION "r6_${_r6}_check: OK")
endforeach()
# MG-064 fix (research RP-164 X8): the prompt compiler reads the stated key of all 30 MG-286 tuning prompts (spelled and
# hyphenated accidentals, bare tonic after "in" = major), refuses false positives, announces the default key, and keeps
# every key the Round 1 grammar read.
mg_test_program(mg_core_tests prompt_key_check core_standalone/prompt_key_check.cpp)
target_link_libraries(prompt_key_check PRIVATE mg_core)
mg_apply_flags(prompt_key_check)
add_test(NAME core.prompt_key COMMAND mg_core_tests prompt_key_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.prompt_key PROPERTIES PASS_REGULAR_EXPRESSION "prompt_key_check: OK")
# MG-3948: request words are read as whole words; stored briefs keep the earlier reading. The planted mode proves each
# planted fault is caught.
mg_test_program(mg_core_tests prompt_words_check core_standalone/prompt_words_check.cpp)
target_link_libraries(prompt_words_check PRIVATE mg_core)
mg_apply_flags(prompt_words_check)
add_test(NAME ai.prompt_whole_words COMMAND mg_core_tests prompt_words_check whole)
add_test(NAME ai.prompt_readback_same_words COMMAND mg_core_tests prompt_words_check readback)
add_test(NAME ai.prompt_whole_words_replay COMMAND mg_core_tests prompt_words_check replay)
add_test(NAME ai.prompt_words_planted COMMAND mg_core_tests prompt_words_check planted)
# MG-3952: a note value in a request is no metre (same program).
add_test(NAME ai.prompt_meter_note_words COMMAND mg_core_tests prompt_words_check metre)
add_test(NAME ai.prompt_meter_readers_agree COMMAND mg_core_tests prompt_words_check metre-agree)
add_test(NAME ai.prompt_meter_replay COMMAND mg_core_tests prompt_words_check metre-replay)
# MG-4134: tempo words, refusals and corrections of a request (same program).
add_test(NAME ai.prompt_spoken_tempo COMMAND mg_core_tests prompt_words_check tempo)
add_test(NAME ai.prompt_refusals COMMAND mg_core_tests prompt_words_check refusal)
add_test(NAME ai.prompt_tempo_corrections COMMAND mg_core_tests prompt_words_check correction)
add_test(NAME ai.prompt_tempo_readers_agree COMMAND mg_core_tests prompt_words_check tempo-agree)
add_test(NAME ai.prompt_tempo_replay COMMAND mg_core_tests prompt_words_check tempo-replay)
set_tests_properties(ai.prompt_whole_words ai.prompt_readback_same_words ai.prompt_whole_words_replay ai.prompt_words_planted
                     ai.prompt_meter_note_words ai.prompt_meter_readers_agree ai.prompt_meter_replay ai.prompt_spoken_tempo
                     ai.prompt_refusals ai.prompt_tempo_corrections ai.prompt_tempo_readers_agree ai.prompt_tempo_replay
                     PROPERTIES PASS_REGULAR_EXPRESSION "prompt_words_check: OK" TIMEOUT 300)
# MG-4135: the genre field of a brief accepts every style of the program's list; the planted mode proves each planted
# fault is caught.
mg_test_program(mg_core_tests brief_genre_check core_standalone/brief_genre_check.cpp)
target_link_libraries(brief_genre_check PRIVATE mg_core)
mg_apply_flags(brief_genre_check)
add_test(NAME composer.brief_genre_accepted COMMAND mg_core_tests brief_genre_check accepted)
add_test(NAME composer.brief_genre_unknown COMMAND mg_core_tests brief_genre_check unknown)
add_test(NAME composer.brief_genre_one_list COMMAND mg_core_tests brief_genre_check one-list)
add_test(NAME composer.brief_genre_planted COMMAND mg_core_tests brief_genre_check planted)
set_tests_properties(composer.brief_genre_accepted composer.brief_genre_unknown composer.brief_genre_one_list composer.brief_genre_planted
                     PROPERTIES PASS_REGULAR_EXPRESSION "brief_genre_check: OK" TIMEOUT 300)
# MG-4136: the offline way from a brief to a plan follows a length given in the text; the planted mode proves each planted
# fault is caught. The replay modes read a stored fixture brief whose text says 52 bars.
mg_test_program(mg_core_tests plan_length_check core_standalone/plan_length_check.cpp)
target_link_libraries(plan_length_check PRIVATE mg_core)
mg_apply_flags(plan_length_check)
add_test(NAME composer.plan_length_stated COMMAND mg_core_tests plan_length_check stated)
add_test(NAME composer.plan_length_default COMMAND mg_core_tests plan_length_check default)
add_test(NAME composer.plan_length_replay COMMAND mg_core_tests plan_length_check replay "${PROJECT_SOURCE_DIR}/tests/cli/studio/song/briefs/main-08.json")
add_test(NAME composer.plan_length_planted COMMAND mg_core_tests plan_length_check planted "${PROJECT_SOURCE_DIR}/tests/cli/studio/song/briefs/main-08.json")
set_tests_properties(composer.plan_length_stated composer.plan_length_default composer.plan_length_replay composer.plan_length_planted
                     PROPERTIES PASS_REGULAR_EXPRESSION "plan_length_check: OK" TIMEOUT 300)
# MG-4183: a setting that leaves a part without notes is named (compile and the shared check of validate, MCP and the
# studio); the notes stay; rest cases are not named; the planted mode proves today's silence is caught.
mg_test_program(mg_core_tests setting_silences_check core_standalone/setting_silences_check.cpp)
target_link_libraries(setting_silences_check PRIVATE mg_core)
mg_apply_flags(setting_silences_check)
foreach(_mode named same rest planted)
    add_test(NAME core.setting_silences_${_mode} COMMAND mg_core_tests setting_silences_check ${_mode})
    set_tests_properties(core.setting_silences_${_mode} PROPERTIES PASS_REGULAR_EXPRESSION "setting_silences_check: OK" TIMEOUT 300)
endforeach()
# MG-4184: the value-range command tries REGISTER and names the settings it never tries (checked against docs/mgl/grammar.md).
mg_test_program(mg_core_tests value_ranges_register_check core_standalone/value_ranges_register_check.cpp)
target_link_libraries(value_ranges_register_check PRIVATE mg_core)
mg_apply_flags(value_ranges_register_check)
foreach(_mode register nottried same planted)
    add_test(NAME core.value_ranges_register_${_mode} COMMAND mg_core_tests value_ranges_register_check ${_mode} "${PROJECT_SOURCE_DIR}")
    set_tests_properties(core.value_ranges_register_${_mode} PROPERTIES PASS_REGULAR_EXPRESSION "value_ranges_register_check: OK" TIMEOUT 600)
endforeach()
# MG-3841: hand-worked calibration examples for the derived and neutral analysis profiles, with a planted weight change.
mg_test_program(mg_core_tests profile_calibration_examples_check core_standalone/profile_calibration_examples_check.cpp)
target_link_libraries(profile_calibration_examples_check PRIVATE mg_core)
mg_apply_flags(profile_calibration_examples_check)
add_test(NAME core.profile_calibration_examples COMMAND mg_core_tests profile_calibration_examples_check)
set_tests_properties(core.profile_calibration_examples PROPERTIES PASS_REGULAR_EXPRESSION "profile_calibration_examples_check: OK" TIMEOUT 300)
# MG-2207: the prompt compiler names each unsupported word in a notice beside the plan; the run also proves the planted
# fault (words dropped with no notice) is caught.
add_test(NAME backlog.cap_0566.ac01_name_unsupported_prompt_words COMMAND mg_core_tests prompt_key_check unsupported)
set_tests_properties(backlog.cap_0566.ac01_name_unsupported_prompt_words PROPERTIES PASS_REGULAR_EXPRESSION "prompt_key_check: OK" TIMEOUT 300)
# MG-3381 (DRAFT-02c): a bare tonic states the tonic only (mode not stated, major by default); a stated mode beats
# every preset's default key.
# MG-3329 (DRAFT-02a): the brief read-back with field sources (generate --read-back). The planted runs must fail.
mg_test_program(mg_core_tests brief_readback_check core_standalone/brief_readback_check.cpp)
target_link_libraries(brief_readback_check PRIVATE mg_core)
mg_apply_flags(brief_readback_check)
add_test(NAME backlog.mg3329.ac01_word_tempo_span COMMAND mg_core_tests brief_readback_check fields)
add_test(NAME backlog.mg3329.ac02_omitted_fields_default COMMAND mg_core_tests brief_readback_check fields)
add_test(NAME backlog.mg3329.ac03_edit_one_field COMMAND mg_core_tests brief_readback_check edits)
add_test(NAME backlog.mg3329.ac04_equivalent_phrasings COMMAND mg_core_tests brief_readback_check equivalent)
add_test(NAME backlog.mg3329.ac05_no_send COMMAND mg_core_tests brief_readback_check nosend)
set_tests_properties(backlog.mg3329.ac01_word_tempo_span backlog.mg3329.ac02_omitted_fields_default backlog.mg3329.ac03_edit_one_field
                     backlog.mg3329.ac04_equivalent_phrasings backlog.mg3329.ac05_no_send
                     PROPERTIES PASS_REGULAR_EXPRESSION "brief_readback_check: OK" TIMEOUT 300)
# MG-4284: the preview's tempo and its reason for each kind of tempo word.
add_test(NAME backlog.mg4284.tempo_line COMMAND mg_core_tests brief_readback_check tempo-line)
set_tests_properties(backlog.mg4284.tempo_line PROPERTIES PASS_REGULAR_EXPRESSION "brief_readback_check: OK" TIMEOUT 300)
add_test(NAME backlog.mg3329.planted_span_caught COMMAND mg_core_tests brief_readback_check planted-span)
add_test(NAME backlog.mg3329.planted_edit_caught COMMAND mg_core_tests brief_readback_check planted-edit)
set_tests_properties(backlog.mg3329.planted_span_caught backlog.mg3329.planted_edit_caught PROPERTIES PASS_REGULAR_EXPRESSION "brief_readback_check: [0-9]+ failures" TIMEOUT 300)
add_test(NAME backlog.mg3381.ac01_bare_tonic_mode_unstated COMMAND mg_core_tests prompt_key_check modesource)
set_tests_properties(backlog.mg3381.ac01_bare_tonic_mode_unstated PROPERTIES PASS_REGULAR_EXPRESSION "prompt_key_check: OK" TIMEOUT 300)
add_test(NAME backlog.mg3381.ac02_stated_mode_beats_preset COMMAND mg_core_tests prompt_key_check modesource presets)
set_tests_properties(backlog.mg3381.ac02_stated_mode_beats_preset PROPERTIES PASS_REGULAR_EXPRESSION "prompt_key_check: OK" TIMEOUT 300)
# MG-064 tempo fix (research RP-164 X8): the prompt compiler reads stated tempi in every documented phrasing (units,
# "tempo N", ranges -> midpoint), refuses years/"808"/track numbers, announces the default tempo, and keeps every tempo
# the Round 1 grammar read from a whole number.
mg_test_program(mg_core_tests prompt_tempo_check core_standalone/prompt_tempo_check.cpp)
target_link_libraries(prompt_tempo_check PRIVATE mg_core)
mg_apply_flags(prompt_tempo_check)
add_test(NAME core.prompt_tempo COMMAND mg_core_tests prompt_tempo_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.prompt_tempo PROPERTIES PASS_REGULAR_EXPRESSION "prompt_tempo_check: OK")
# MG-1408: a tempo written with a note value, in prompts and briefs. Written and compiled, not run.
mg_test_program(mg_core_tests tempo_beat_unit_check core_standalone/tempo_beat_unit_check.cpp)
target_link_libraries(tempo_beat_unit_check PRIVATE mg_core)
mg_apply_flags(tempo_beat_unit_check)
add_test(NAME core.brief.tempo_beat_unit COMMAND mg_core_tests tempo_beat_unit_check)
set_tests_properties(core.brief.tempo_beat_unit PROPERTIES PASS_REGULAR_EXPRESSION "tempo_beat_unit_check: OK" TIMEOUT 300)
# MG-3321 (DRAFT-03e): an instrument named in a prompt is played by its part, or its fallback is named with the reason.
mg_test_program(mg_core_tests instrument_request_check core_standalone/instrument_request_check.cpp)
target_link_libraries(instrument_request_check PRIVATE mg_core)
mg_apply_flags(instrument_request_check)
add_test(NAME backlog.mg3321.ac01_requested_instrument_realised COMMAND mg_core_tests instrument_request_check)
add_test(NAME backlog.mg3321.ac02_fallback_named COMMAND mg_core_tests instrument_request_check)
set_tests_properties(backlog.mg3321.ac01_requested_instrument_realised backlog.mg3321.ac02_fallback_named PROPERTIES
                     PASS_REGULAR_EXPRESSION "instrument_request_check: OK" TIMEOUT 300)
# MG-3316 (DRAFT-03b, amends MG-1054): key, tempo and metre findings staged as parse or realisation.
mg_test_program(mg_core_tests staged_findings_check core_standalone/staged_findings_check.cpp)
target_link_libraries(staged_findings_check PRIVATE mg_core)
mg_apply_flags(staged_findings_check)
foreach(_mg_pair IN ITEMS "ac01;parse_stage" "ac02;realisation_stage" "ac03;coincidental_default")
    list(GET _mg_pair 0 _mg_case)
    list(GET _mg_pair 1 _mg_name)
    add_test(NAME backlog.mg3316.${_mg_case}_${_mg_name} COMMAND mg_core_tests staged_findings_check ${_mg_case})
    set_tests_properties(backlog.mg3316.${_mg_case}_${_mg_name} PROPERTIES PASS_REGULAR_EXPRESSION "staged_findings_check ${_mg_case}: OK" TIMEOUT 300)
endforeach()
# MG-3350 (DRAFT-03f): each edit turn judged on the property it requested; notes changed shown, never the predicate.
mg_test_program(mg_core_tests edit_turn_check core_standalone/edit_turn_check.cpp)
target_link_libraries(edit_turn_check PRIVATE mg_core)
mg_apply_flags(edit_turn_check)
foreach(_mg_pair IN ITEMS "ac01;pitch_request_met" "ac02;tempo_only_met" "ac03;other_notes_not_met")
    list(GET _mg_pair 0 _mg_case)
    list(GET _mg_pair 1 _mg_name)
    add_test(NAME backlog.mg3350.${_mg_case}_${_mg_name} COMMAND mg_core_tests edit_turn_check ${_mg_case})
    set_tests_properties(backlog.mg3350.${_mg_case}_${_mg_name} PROPERTIES PASS_REGULAR_EXPRESSION "edit_turn_check ${_mg_case}: OK" TIMEOUT 300)
endforeach()
# MG-3385 (DRAFT-02e): a stated metre or length wins over the preset default; each control names its source (Qt-free).
mg_test_program(mg_core_tests control_sources_check core_standalone/control_sources_check.cpp)
target_link_libraries(control_sources_check PRIVATE mg_core)
mg_apply_flags(control_sources_check)
foreach(_mg_pair IN ITEMS "ac01;explicit_metre" "ac02;inherited_metre" "ac03;length_from_words")
    list(GET _mg_pair 0 _mg_case)
    list(GET _mg_pair 1 _mg_name)
    add_test(NAME backlog.mg3385.${_mg_case}_${_mg_name} COMMAND mg_core_tests control_sources_check ${_mg_case})
    set_tests_properties(backlog.mg3385.${_mg_case}_${_mg_name} PROPERTIES PASS_REGULAR_EXPRESSION "control_sources_check ${_mg_case}: OK" TIMEOUT 300)
endforeach()
# MG-3384 (DRAFT-02d): the plan keeps the beat unit; song, preview and SMF export/re-import keep the elapsed time.
mg_test_program(mg_core_tests tempo_beat_elapsed_check core_standalone/tempo_beat_elapsed_check.cpp)
target_link_libraries(tempo_beat_elapsed_check PRIVATE mg_core)
mg_apply_flags(tempo_beat_elapsed_check)
add_test(NAME backlog.mg3384.ac01_dotted_quarter_elapsed COMMAND mg_core_tests tempo_beat_elapsed_check)
add_test(NAME backlog.mg3384.ac02_export_reimport_elapsed COMMAND mg_core_tests tempo_beat_elapsed_check)
set_tests_properties(backlog.mg3384.ac01_dotted_quarter_elapsed backlog.mg3384.ac02_export_reimport_elapsed PROPERTIES
                     PASS_REGULAR_EXPRESSION "tempo_beat_elapsed_check: OK" TIMEOUT 300)
# MG-1405 (AC-4): tempo words give a tempo in a fixed range for new briefs; stored and recorded work keeps MG-2603.
mg_test_program(mg_core_tests brief_tempo_words_mg1405_check core_standalone/brief_tempo_words_mg1405_check.cpp)
target_link_libraries(brief_tempo_words_mg1405_check PRIVATE mg_core)
mg_apply_flags(brief_tempo_words_mg1405_check)
add_test(NAME core.brief.tempo_words COMMAND mg_core_tests brief_tempo_words_mg1405_check)
set_tests_properties(core.brief.tempo_words PROPERTIES PASS_REGULAR_EXPRESSION "brief_tempo_words_mg1405_check: OK" TIMEOUT 300)
# MG-622 measuring tool (evidence, not a test): cookbook-style lead sweep with guards on and off.
mg_test_program(mg_core_tests melody_guard_sweep tools/melody_guard_sweep.cpp)
target_link_libraries(melody_guard_sweep PRIVATE mg_core)
mg_apply_flags(melody_guard_sweep)

# MG-673: TENSION realised as a curve in density, register and dynamics on planted plan item 004 songs (Spearman >= 0.7
# per song and seed), engines get a position-in-form cue, declared-not-realised fields are flagged; Qt-free, every preset.
mg_test_program(mg_core_tests r6_tension_realised_check core_standalone/r6_tension_realised_check.cpp)
target_link_libraries(r6_tension_realised_check PRIVATE mg_core)
mg_apply_flags(r6_tension_realised_check)
add_test(NAME core.r6_tension_realised COMMAND mg_core_tests r6_tension_realised_check "${MG_FIXTURE_DIR}")
set_tests_properties(core.r6_tension_realised PROPERTIES PASS_REGULAR_EXPRESSION "r6_tension_realised_check: OK")
# MG-673: CADENCE targets met at every declared phrase and section end (4 types, 4 keys, 3 lead engines, 5 seeds);
# unrealisable cadence points flagged; Qt-free, every preset.
mg_test_program(mg_core_tests r6_cadence_realised_check core_standalone/r6_cadence_realised_check.cpp)
target_link_libraries(r6_cadence_realised_check PRIVATE mg_core)
mg_apply_flags(r6_cadence_realised_check)
add_test(NAME core.r6_cadence_realised COMMAND mg_core_tests r6_cadence_realised_check)
set_tests_properties(core.r6_cadence_realised PROPERTIES PASS_REGULAR_EXPRESSION "r6_cadence_realised_check: OK")

# MG-2639 (extends MG-673, part 1): cadence evidence in the compile result, checked on the realised notes (Qt-free).
mg_test_program(mg_core_tests mg2639_cadence_evidence_check core_standalone/mg2639_cadence_evidence_check.cpp)
target_link_libraries(mg2639_cadence_evidence_check PRIVATE mg_core)
mg_apply_flags(mg2639_cadence_evidence_check)
add_test(NAME core.mg2639_cadence_evidence COMMAND mg_core_tests mg2639_cadence_evidence_check)
set_tests_properties(core.mg2639_cadence_evidence PROPERTIES PASS_REGULAR_EXPRESSION "mg2639_cadence_evidence_check: OK" TIMEOUT 300)

# MG-719: the published mg.bench.v1 report schema and the committed smoke report (schema plus the rules in
# tests/r6/bench/bench_rules.h); doctored copies must fail. Deterministic, no timings measured.
mg_test_program(mg_core_tests r6_bench_report_schema_check ${PROJECT_SOURCE_DIR}/tests/r6/bench/bench_report_schema_check.cpp)
target_link_libraries(r6_bench_report_schema_check PRIVATE mg_core mg_mcp)
mg_apply_flags(r6_bench_report_schema_check)
add_test(NAME governance.r6_bench_report_schema COMMAND mg_core_tests r6_bench_report_schema_check
         ${PROJECT_SOURCE_DIR}/resources/bench/bench-report.schema.json
         ${PROJECT_SOURCE_DIR}/tests/r6/bench/smoke-report.json)
set_tests_properties(governance.r6_bench_report_schema PROPERTIES PASS_REGULAR_EXPRESSION "r6_bench_report_schema_check: OK" TIMEOUT 300)

# MG-894: the four plan item 004-derived sets read by these tests are version 2 (labels-v2, faults-v2, levels-v2, versions-v2,
# each with a <set>-v2.version.json record); version 1 stays byte-identical beside it for results recorded before MG-894.
# MG-675: planted-transform suite: 7 transforms x 4 levels on the 24 frozen plan item 004 songs with frozen seeds,
# byte-identical reruns, labels that match the planted notes, the verifier, refusals, locks and the committed golden
# planted set tests/r6/transforms/labels (Qt-free; every preset incl. core-only).
mg_test_program(mg_core_tests r6_transform_suite_check core_standalone/r6_transform_suite_check.cpp)
target_link_libraries(r6_transform_suite_check PRIVATE mg_core)
mg_apply_flags(r6_transform_suite_check)
add_test(NAME core.r6_transform_suite COMMAND mg_core_tests r6_transform_suite_check "${MG_FIXTURE_DIR}"
         "${PROJECT_SOURCE_DIR}/tests/r6/transforms/labels-v2")
set_tests_properties(core.r6_transform_suite PROPERTIES PASS_REGULAR_EXPRESSION "r6_transform_suite_check: OK")
# MG-2644: recall and false-positive rates of the two motif detectors, labels against the changed events, findings judged from the
# notes, and tempo, metre and key that move with a reordered section (Qt-free, offline).
mg_test_program(mg_core_tests planted_rates_check r6/transforms/planted_rates_check.cpp)
target_link_libraries(planted_rates_check PRIVATE mg_core)
mg_apply_flags(planted_rates_check)
add_test(NAME backlog.r8_371.ac01 COMMAND mg_core_tests planted_rates_check rates "${MG_FIXTURE_DIR}" "${PROJECT_SOURCE_DIR}/tests/r6/transforms")
add_test(NAME backlog.r8_371.ac02 COMMAND mg_core_tests planted_rates_check labels "${MG_FIXTURE_DIR}" "${PROJECT_SOURCE_DIR}/tests/r6/transforms")
add_test(NAME backlog.r8_371.ac03 COMMAND mg_core_tests planted_rates_check voices)
add_test(NAME backlog.r8_371.ac04 COMMAND mg_core_tests planted_rates_check reorder)
foreach(_t rates:ac01 labels:ac02 voices:ac03 reorder:ac04)
    string(REPLACE ":" ";" _t "${_t}")
    list(GET _t 0 _mode)
    list(GET _t 1 _ac)
    set_tests_properties(backlog.r8_371.${_ac} PROPERTIES PASS_REGULAR_EXPRESSION "planted_rates_check: OK ${_mode}" TIMEOUT 900)
endforeach()
# MG-681 (R6-036): seeded-fault set: regenerates the 24 x 5 fault set (classes frozen in tests/r6/faults/README.md),
# compares answer-key.json and manifest.json byte for byte, verifies every label, round-trips every fault song as a
# Standard MIDI File and runs the tampering cases (Qt-free). It reads version 2 of the set (MG-894, faults-v2) and writes
# nothing without --write. Not registered from cf1b87619f (2026-12-15) to 2026-12-29.
mg_test_program(mg_core_tests r6_fault_set_check core_standalone/r6_fault_set_check.cpp)
target_link_libraries(r6_fault_set_check PRIVATE mg_core)
mg_apply_flags(r6_fault_set_check)
add_test(NAME governance.r6_fault_set_manifest COMMAND mg_core_tests r6_fault_set_check "${MG_FIXTURE_DIR}"
         "${PROJECT_SOURCE_DIR}/tests/r6/faults-v2")
set_tests_properties(governance.r6_fault_set_manifest PROPERTIES PASS_REGULAR_EXPRESSION "r6_fault_set_check: OK" TIMEOUT 300)
# MG-680: development detector: typed motif occurrences (exact, reharmonised, transposed, augmented, diminished,
# varied, re_rhythmed, fragmented) on hand-built songs and every top-voice planting of the MG-675 golden planted set found
# by type at its labelled place; negative control and determinism (Qt-free; every preset incl. core-only).
mg_test_program(mg_core_tests r6_development_detector_check core_standalone/r6_development_detector_check.cpp)
target_link_libraries(r6_development_detector_check PRIVATE mg_core)
mg_apply_flags(r6_development_detector_check)
add_test(NAME core.r6_development_detector COMMAND mg_core_tests r6_development_detector_check "${MG_FIXTURE_DIR}"
         "${PROJECT_SOURCE_DIR}/tests/r6/transforms/labels-v2")
set_tests_properties(core.r6_development_detector PROPERTIES PASS_REGULAR_EXPRESSION "r6_development_detector_check: OK")
# MG-687: Qt-free all-voices motif search (hand-built inner and bass voices, every inner_voice planting of the
# MG-675 golden set, negative controls, top1 equal to MG-680 on every planting) and all-voices fingerprints (top mode
# equal to the pre-feature rule on 24 songs, all mode superset, batch diversity on the same fingerprints). Every preset.
foreach(_r6 IN ITEMS inner_voice_motif all_voices_fingerprint)
    mg_test_program(mg_core_tests r6_${_r6}_check core_standalone/r6_${_r6}_check.cpp)
    target_link_libraries(r6_${_r6}_check PRIVATE mg_core)
    mg_apply_flags(r6_${_r6}_check)
    add_test(NAME core.r6_${_r6} COMMAND mg_core_tests r6_${_r6}_check "${MG_FIXTURE_DIR}" "${PROJECT_SOURCE_DIR}/tests/r6/transforms/labels-v2")
    set_tests_properties(core.r6_${_r6} PROPERTIES PASS_REGULAR_EXPRESSION "r6_${_r6}_check: OK")
endforeach()
# MG-743: near-duplicate representations of the shared detector library (interval, contour, onset; exact
# resemblance and containment): the plan item 018 invariance table on the 24 frozen songs, containment of a transplanted
# section, determinism and the unchanged MG-270 batch diversity golden (Qt-free; every preset incl. core-only).
set(_simrepr_dir "${PROJECT_SOURCE_DIR}/tests/r6/autonomy/similarity_repr")
mg_test_program(mg_core_tests simrepr_invariance_check ${_simrepr_dir}/simrepr_invariance_check.cpp)
mg_test_program(mg_core_tests simrepr_containment_check ${_simrepr_dir}/simrepr_containment_check.cpp)
mg_test_program(mg_core_tests simrepr_deterministic_check ${_simrepr_dir}/simrepr_deterministic_check.cpp)
foreach(_p IN ITEMS simrepr_invariance_check simrepr_containment_check simrepr_deterministic_check)
    target_link_libraries(${_p} PRIVATE mg_core)
    mg_apply_flags(${_p})
endforeach()
add_test(NAME core.r6_simrepr_invariance COMMAND mg_core_tests simrepr_invariance_check "${MG_FIXTURE_DIR}" "${PROJECT_SOURCE_DIR}/tests/r6/transforms/labels-v2")
add_test(NAME core.r6_simrepr_containment COMMAND mg_core_tests simrepr_containment_check)
add_test(NAME core.r6_simrepr_deterministic COMMAND mg_core_tests simrepr_deterministic_check "${MG_FIXTURE_DIR}" "${_simrepr_dir}")
set_tests_properties(core.r6_simrepr_invariance PROPERTIES PASS_REGULAR_EXPRESSION "simrepr_invariance_check: OK")
set_tests_properties(core.r6_simrepr_containment PROPERTIES PASS_REGULAR_EXPRESSION "simrepr_containment_check: OK")
set_tests_properties(core.r6_simrepr_deterministic PROPERTIES PASS_REGULAR_EXPRESSION "simrepr_deterministic_check: OK")

# MG-2701 (backlog.r8_428): identical candidates grouped, near duplicates dropped from a ranked shortlist, similar
# section pairs, the flag-rate table over altered songs (ac04) and one golden per representation (ac07_*).
mg_test_program(mg_core_tests mg2701_near_dup_check ${_simrepr_dir}/mg2701_near_dup_check.cpp)
target_link_libraries(mg2701_near_dup_check PRIVATE mg_core)
mg_apply_flags(mg2701_near_dup_check)
foreach(_mg2701_case ac01 ac02 ac03 ac04 ac05 ac06 ac07_interval ac07_contour ac07_onset)
    add_test(NAME backlog.r8_428.${_mg2701_case} COMMAND mg_core_tests mg2701_near_dup_check ${_mg2701_case} "${MG_FIXTURE_DIR}" "${_simrepr_dir}")
    set_tests_properties(backlog.r8_428.${_mg2701_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg2701 ${_mg2701_case}: OK" TIMEOUT 300)
endforeach()

# MG-2416 (backlog.r8_143): where a change between two versions lands (changed bars and notes, one metric per bar,
# ranked passages, regions, finding statuses) and the opt-in motif search limits.
mg_test_program(mg_core_tests mg2416_change_localization_check core_standalone/mg2416_change_localization_check.cpp)
target_link_libraries(mg2416_change_localization_check PRIVATE mg_core)
mg_apply_flags(mg2416_change_localization_check)
foreach(_mg2416_case ac01 ac02 ac03 ac04 ac05 ac06)
    add_test(NAME backlog.r8_143.${_mg2416_case} COMMAND mg_core_tests mg2416_change_localization_check ${_mg2416_case} "${MG_FIXTURE_DIR}/mg2416")
    set_tests_properties(backlog.r8_143.${_mg2416_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg2416_change_localization_check ${_mg2416_case}: OK" TIMEOUT 300)
endforeach()
# MG-695: album checks on the realised tracks: palette and harmonic signature, the arc baseline of a chosen
# order profile against every (or 10,000 seeded) shuffled orders, and the cross-track duplication screen on the MG-743
# interval representation. Fixtures: the frozen plan item 004 songs and hand-built readings; every preset incl. core-only.
foreach(_albumcheck album_palette_check album_arc_shuffle_check album_dup_screen_check)
  mg_test_program(mg_core_tests ${_albumcheck} "${PROJECT_SOURCE_DIR}/tests/album/checks/${_albumcheck}.cpp")
  target_link_libraries(${_albumcheck} PRIVATE mg_core)
  mg_apply_flags(${_albumcheck})
endforeach()
# MG-1034: one family declaration, each case its own test and TEMP folder (tests/cmake/MidiGenesisParamTests.cmake).
mg_param_tests(FAMILY album_checks NAME core.r6_album_@CASE@ CASES palette arc_shuffle dup_screen
    COMMAND mg_core_tests album_@CASE@_check "${MG_FIXTURE_DIR}" PASS_REGULAR_EXPRESSION "album_@CASE@_check: OK")
# MG-2667: graded timbre consistency against the palette and the false positive rate on unrelated in-palette tracks
# (planted compositions); every preset incl. core-only.
mg_test_program(mg_core_tests album_timbre_check "${PROJECT_SOURCE_DIR}/tests/album/checks/album_timbre_check.cpp")
target_link_libraries(album_timbre_check PRIVATE mg_core)
mg_apply_flags(album_timbre_check)
add_test(NAME core.album_timbre_consistency COMMAND mg_core_tests album_timbre_check)
set_tests_properties(core.album_timbre_consistency PROPERTIES PASS_REGULAR_EXPRESSION "album_timbre_check: OK")
# MG-759: song-to-song key, tempo and seam relations of an album (declared relations checked against the notes-only
# key and the realised tempo; album seams on the joined 4-bar windows equal the frozen MG-756 section-seam values).
foreach(_albumrel album_relations_check album_seams_check)
  mg_test_program(mg_core_tests ${_albumrel} "${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album_relations/${_albumrel}.cpp")
  target_link_libraries(${_albumrel} PRIVATE mg_core)
  mg_apply_flags(${_albumrel})
endforeach()
set(_albumrel_dir "${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album_relations")
add_test(NAME core.r6_album_relations COMMAND mg_core_tests album_relations_check "${_albumrel_dir}/albums" "${MG_FIXTURE_DIR}/r6/main/songs")
add_test(NAME core.r6_album_seams COMMAND mg_core_tests album_seams_check "${_albumrel_dir}/albums" "${MG_FIXTURE_DIR}/r6/main/songs" "${_albumrel_dir}/golden")
set_tests_properties(core.r6_album_relations PROPERTIES PASS_REGULAR_EXPRESSION "album_relations_check: OK" TIMEOUT 300)
set_tests_properties(core.r6_album_seams PROPERTIES PASS_REGULAR_EXPRESSION "album_seams_check: OK" TIMEOUT 300)
# MG-765: album sequencing with relation objectives (constructed albums with known best orders, ties, profiles,
# 8 tracks under 30 s) and the exact permutation baseline (720 orders for 6 frozen plan item 004 songs, 100,000 seeded orders
# for 9, identical on rerun). Every preset incl. core-only.
foreach(_albumseq album_sequence_check album_sequence_null_check)
  mg_test_program(mg_core_tests ${_albumseq} "${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album_sequence/${_albumseq}.cpp")
  target_link_libraries(${_albumseq} PRIVATE mg_core)
  mg_apply_flags(${_albumseq})
endforeach()
add_test(NAME core.r6_album_sequence COMMAND mg_core_tests album_sequence_check)
add_test(NAME core.r6_album_sequence_exact_null COMMAND mg_core_tests album_sequence_null_check "${MG_FIXTURE_DIR}")
set_tests_properties(core.r6_album_sequence PROPERTIES PASS_REGULAR_EXPRESSION "album_sequence_check: OK" TIMEOUT 600)
set_tests_properties(core.r6_album_sequence_exact_null PROPERTIES PASS_REGULAR_EXPRESSION "album_sequence_null_check: OK" TIMEOUT 600)
# MG-750: machine-applicable fixes for the most frequent MGL diagnostics (offered, never applied; seeded set
# >= 95% offered per covered code; every offered fix applied alone removes its diagnostic with no new error code).
foreach(_fixit fixits_check fixits_no_new_errors_check)
  mg_test_program(mg_core_tests ${_fixit} "${PROJECT_SOURCE_DIR}/tests/r6/mgl/fixits/${_fixit}.cpp")
  target_link_libraries(${_fixit} PRIVATE mg_core)
  mg_apply_flags(${_fixit})
endforeach()
add_test(NAME core.r6_mgl_fixits COMMAND mg_core_tests fixits_check "${PROJECT_SOURCE_DIR}/tests/r6/mgl/fixits")
add_test(NAME core.r6_mgl_fixits_no_new_errors COMMAND mg_core_tests fixits_no_new_errors_check)
set_tests_properties(core.r6_mgl_fixits PROPERTIES PASS_REGULAR_EXPRESSION "fixits_check: OK" TIMEOUT 300)
set_tests_properties(core.r6_mgl_fixits_no_new_errors PROPERTIES PASS_REGULAR_EXPRESSION "fixits_no_new_errors_check: OK" TIMEOUT 300)
# MG-674: brief-constraint re-check gate (a revision that breaks a satisfied brief field is refused naming it;
# the critique iteration re-checks each round) and the scriptable plan-brief approval (conflict reported, brief kept by
# default, acceptPlanValue takes the plan value, decisions recorded). Mock replies only; every preset incl. core-only.
foreach(_mg674 IN ITEMS recheck_gate plan_brief_conflict plan_brief_scripted_approval)
    mg_test_program(mg_core_tests r6_${_mg674}_check ${PROJECT_SOURCE_DIR}/tests/orchestration/recheck/${_mg674}_check.cpp)
    target_link_libraries(r6_${_mg674}_check PRIVATE mg_core)
    mg_apply_flags(r6_${_mg674}_check)
endforeach()
mg_param_tests(FAMILY recheck NAME core.r6_@CASE@ CASES recheck_gate plan_brief_conflict plan_brief_scripted_approval
    COMMAND mg_core_tests r6_@CASE@_check PASS_REGULAR_EXPRESSION "r6_@CASE@_check: OK")
# MG-755: the metricCatalog() comment in analysis.h states the catalogue size (one number, read by the test and
# compared with metricCatalog().size()) and names the metric registry; self-checked on doctored comments (every preset).
mg_test_program(mg_core_tests r6_metric_catalog_comment_check ${PROJECT_SOURCE_DIR}/tests/r6/claims_code/metric_catalog_comment_check.cpp)
target_link_libraries(r6_metric_catalog_comment_check PRIVATE mg_core)
mg_apply_flags(r6_metric_catalog_comment_check)
add_test(NAME core.r6_metric_catalog_comment COMMAND mg_core_tests r6_metric_catalog_comment_check
         "${PROJECT_SOURCE_DIR}/include/midigenesis/analysis/analysis.h")
set_tests_properties(core.r6_metric_catalog_comment PROPERTIES PASS_REGULAR_EXPRESSION "r6_metric_catalog_comment_check: OK")
# MG-678: cap hits per call class (plus the dde52f17 retry regression), the multi-call plan precheck against the
# role's share and the requested-form completion check. Mock providers and a fake clock; every preset incl. core-only.
foreach(_mg678 IN ITEMS cap_hits plan_budget_precheck requested_form)
    mg_test_program(mg_core_tests r6_${_mg678}_check ${PROJECT_SOURCE_DIR}/tests/ai/budget/${_mg678}_check.cpp)
    target_link_libraries(r6_${_mg678}_check PRIVATE mg_core)
    mg_apply_flags(r6_${_mg678}_check)
endforeach()
mg_param_tests(FAMILY budget NAME core.r6_@CASE@ CASES cap_hits plan_budget_precheck requested_form
    COMMAND mg_core_tests r6_@CASE@_check PASS_REGULAR_EXPRESSION "r6_@CASE@_check: OK")
# MG-726: grammar-based sentence generator and fuzz harness over the MG-724 table (coverage at k = 50, labelled
# invalid mutation classes, determinism, planted parse fault). Generated text only; every preset incl. core-only.
foreach(_mg726 IN ITEMS mgl_grammar_fuzz mgl_grammar_fuzz_coverage mgl_grammar_fuzz_planted)
    string(REPLACE "mgl_" "" _mg726_src "${_mg726}")
    mg_test_program(mg_core_tests r6_${_mg726}_check ${PROJECT_SOURCE_DIR}/tests/r6/mgl/fuzz/${_mg726_src}_check.cpp)
    target_link_libraries(r6_${_mg726}_check PRIVATE mg_core)
    mg_apply_flags(r6_${_mg726}_check)
    add_test(NAME core.r6_${_mg726} COMMAND mg_core_tests r6_${_mg726}_check)
    set_tests_properties(core.r6_${_mg726} PROPERTIES PASS_REGULAR_EXPRESSION "r6_${_mg726}_check: OK" TIMEOUT 900)
endforeach()
# MG-1407 (AC-2): grammar fuzz findings give a stable code and the offending name apart from the case number; a fault
# planted on one production gives the same (code, name) set at two seeds; a case-built code is caught.
mg_test_program(mg_core_tests diagnostic_stable_id_name_mg1407_check ${PROJECT_SOURCE_DIR}/tests/r6/mgl/fuzz/diagnostic_stable_id_name_mg1407_check.cpp)
target_link_libraries(diagnostic_stable_id_name_mg1407_check PRIVATE mg_core)
mg_apply_flags(diagnostic_stable_id_name_mg1407_check)
add_test(NAME core.diagnostic.stable_id_and_name COMMAND mg_core_tests diagnostic_stable_id_name_mg1407_check)
set_tests_properties(core.diagnostic.stable_id_and_name PROPERTIES PASS_REGULAR_EXPRESSION "diagnostic_stable_id_name_mg1407_check: OK" TIMEOUT 900)
# MG-2136 (CAP-0511 AC-4): seeded mutated and grammar-generated MGL plans through the validator over a locked base
# song; no accepted plan breaks a rule or a lock; a planted validator that skips the lock check for generated plans is caught.
mg_test_program(mg_core_tests mgl_plan_lock_fuzz_core_check ${PROJECT_SOURCE_DIR}/tests/core_standalone/plan_lock_fuzz_check.cpp)
target_link_libraries(mgl_plan_lock_fuzz_core_check PRIVATE mg_core)
mg_apply_flags(mgl_plan_lock_fuzz_core_check)
add_test(NAME backlog.cap_0511c.ac01_fuzz_plans_against_validator_locks COMMAND mg_core_tests mgl_plan_lock_fuzz_core_check)
set_tests_properties(backlog.cap_0511c.ac01_fuzz_plans_against_validator_locks PROPERTIES PASS_REGULAR_EXPRESSION "plan_lock_fuzz_check: OK" TIMEOUT 900)
# MG-735: MGL diagnostic code registry (source scan), diagnostic-quality census (Q1..Q4 with Wilson intervals) and
# the freshness of resources/mgl/diagnostics.json (MG-1019; was docs/mgl/grammar) and its manifest digest. Generated and hand-written seeds only; every preset incl. core-only.
foreach(_mg735 IN ITEMS registry:r6_mgl_diag_registry quality:r6_mgl_diag_quality fresh:r6_mgl_diag_registry_fresh)
    string(REPLACE ":" ";" _mg735 "${_mg735}")
    list(GET _mg735 0 _mg735_src)
    list(GET _mg735 1 _mg735_prog)
    mg_test_program(mg_core_tests ${_mg735_prog} ${PROJECT_SOURCE_DIR}/tests/r6/mgl/diagnostics/${_mg735_src}_check.cpp)
    target_link_libraries(${_mg735_prog} PRIVATE mg_core)
    mg_apply_flags(${_mg735_prog})
endforeach()
add_test(NAME core.r6_mgl_diag_registry COMMAND mg_core_tests r6_mgl_diag_registry "${PROJECT_SOURCE_DIR}")
add_test(NAME core.r6_mgl_diag_quality COMMAND mg_core_tests r6_mgl_diag_quality "${PROJECT_SOURCE_DIR}")
add_test(NAME governance.r6_mgl_diag_registry_fresh COMMAND mg_core_tests r6_mgl_diag_registry_fresh "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_mgl_diag_registry PROPERTIES PASS_REGULAR_EXPRESSION "r6_mgl_diag_registry: OK" TIMEOUT 300)
set_tests_properties(core.r6_mgl_diag_quality PROPERTIES PASS_REGULAR_EXPRESSION "r6_mgl_diag_quality: OK" TIMEOUT 900)
set_tests_properties(governance.r6_mgl_diag_registry_fresh PROPERTIES PASS_REGULAR_EXPRESSION "r6_mgl_diag_registry_fresh: OK" TIMEOUT 300)
# MG-881: MGL diagnostics of the harmony, time, patch, arrangement, motif and semantic stages located at the offending token
# (census targets, no regression against the pre-change baseline, JSON form unchanged).
mg_test_program(mg_core_tests r6_mgl_diag_locators ${PROJECT_SOURCE_DIR}/tests/r6/mgl/diagnostics/locators_check.cpp)
target_link_libraries(r6_mgl_diag_locators PRIVATE mg_core)
mg_apply_flags(r6_mgl_diag_locators)
add_test(NAME core.r6_mgl_diag_locators COMMAND mg_core_tests r6_mgl_diag_locators "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_mgl_diag_locators PROPERTIES PASS_REGULAR_EXPRESSION "r6_mgl_diag_locators: OK" TIMEOUT 900)
# MG-734: MGL formatter idempotence and parse-format round-trip properties P1..P5 over the plan item 004 songs, the
# model examples and 5,000 MG-726 generated sentences; delta-debugging shrinker with a planted (test-only) formatter bug.
foreach(_mg734 IN ITEMS properties shrink)
    mg_test_program(mg_core_tests r6_mgl_roundtrip_${_mg734} ${PROJECT_SOURCE_DIR}/tests/r6/mgl/roundtrip/${_mg734}_check.cpp)
    target_link_libraries(r6_mgl_roundtrip_${_mg734} PRIVATE mg_core)
    mg_apply_flags(r6_mgl_roundtrip_${_mg734})
    add_test(NAME core.r6_mgl_roundtrip_${_mg734} COMMAND mg_core_tests r6_mgl_roundtrip_${_mg734} "${PROJECT_SOURCE_DIR}")
    set_tests_properties(core.r6_mgl_roundtrip_${_mg734} PROPERTIES PASS_REGULAR_EXPRESSION "r6_mgl_roundtrip_${_mg734}: OK" TIMEOUT 900)
endforeach()
# MG-880: a keyword used as a theme name (override and track THEME) formats, re-parses equal and formats again
# byte-identically for every MGL keyword; identifier-only positions keep refusing keywords. Qt-free; every preset.
mg_test_program(mg_core_tests r6_mgl_fmt_keyword_theme ${PROJECT_SOURCE_DIR}/tests/r6/mgl/fmt_keyword_theme/fmt_keyword_theme_check.cpp)
target_link_libraries(r6_mgl_fmt_keyword_theme PRIVATE mg_core)
mg_apply_flags(r6_mgl_fmt_keyword_theme)
add_test(NAME core.r6_mgl_fmt_keyword_theme COMMAND mg_core_tests r6_mgl_fmt_keyword_theme)
set_tests_properties(core.r6_mgl_fmt_keyword_theme PROPERTIES PASS_REGULAR_EXPRESSION "r6_mgl_fmt_keyword_theme: OK" TIMEOUT 120)
# MG-682: located repair and resample revision arms at matched evaluation budget on scripted failed-constraint
# cases (plan item 004 songs and their brief sidecars), span-hash and MG-674 re-check refusals. Offline engines; every preset.
mg_test_program(mg_core_tests r6_revision_arms_check ${PROJECT_SOURCE_DIR}/tests/orchestration/revision/revision_arms_check.cpp)
target_link_libraries(r6_revision_arms_check PRIVATE mg_core)
mg_apply_flags(r6_revision_arms_check)
add_test(NAME core.r6_revision_arms COMMAND mg_core_tests r6_revision_arms_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_revision_arms PROPERTIES PASS_REGULAR_EXPRESSION "r6_revision_arms_check: OK" TIMEOUT 600)
# MG-758: the autonomy loop controller (check-repair-select on the session's draft, main never written, full
# re-check before staging, authored mock scripts under tests/r6/autonomy/scripts/). Offline; mock provider only; every preset.
mg_test_program(mg_core_tests r6_auto_loop_check ${PROJECT_SOURCE_DIR}/tests/r6/autonomy/loop/auto_loop_check.cpp)
target_link_libraries(r6_auto_loop_check PRIVATE mg_core)
mg_apply_flags(r6_auto_loop_check)
add_test(NAME core.r6_auto_loop COMMAND mg_core_tests r6_auto_loop_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_auto_loop PROPERTIES PASS_REGULAR_EXPRESSION "r6_auto_loop_check: OK" TIMEOUT 600)
mg_test_program(mg_core_tests r6_auto_loop_draft_only_check ${PROJECT_SOURCE_DIR}/tests/r6/autonomy/loop/auto_loop_draft_only_check.cpp)
target_link_libraries(r6_auto_loop_draft_only_check PRIVATE mg_core)
mg_apply_flags(r6_auto_loop_draft_only_check)
add_test(NAME core.r6_auto_loop_draft_only COMMAND mg_core_tests r6_auto_loop_draft_only_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_auto_loop_draft_only PROPERTIES PASS_REGULAR_EXPRESSION "r6_auto_loop_draft_only_check: OK" TIMEOUT 600)
mg_test_program(mg_core_tests r6_auto_loop_recheck_check ${PROJECT_SOURCE_DIR}/tests/r6/autonomy/loop/auto_loop_recheck_check.cpp)
target_link_libraries(r6_auto_loop_recheck_check PRIVATE mg_core)
mg_apply_flags(r6_auto_loop_recheck_check)
add_test(NAME core.r6_auto_loop_recheck COMMAND mg_core_tests r6_auto_loop_recheck_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_auto_loop_recheck PROPERTIES PASS_REGULAR_EXPRESSION "r6_auto_loop_recheck_check: OK" TIMEOUT 600)
mg_test_program(mg_core_tests r6_auto_loop_mock_scripts_check ${PROJECT_SOURCE_DIR}/tests/r6/autonomy/loop/auto_loop_mock_scripts_check.cpp)
target_link_libraries(r6_auto_loop_mock_scripts_check PRIVATE mg_core)
mg_apply_flags(r6_auto_loop_mock_scripts_check)
add_test(NAME core.r6_auto_loop_mock_scripts COMMAND mg_core_tests r6_auto_loop_mock_scripts_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_auto_loop_mock_scripts PROPERTIES PASS_REGULAR_EXPRESSION "r6_auto_loop_mock_scripts_check: OK" TIMEOUT 600)
# MG-761: stop rules (8 named rules at their predicted iterations) and the anytime-quality curve with the
# final state check. Offline; mock provider only; every preset.
mg_test_program(mg_core_tests r6_auto_stop_rules_check ${PROJECT_SOURCE_DIR}/tests/r6/autonomy/stop/auto_stop_rules_check.cpp)
target_link_libraries(r6_auto_stop_rules_check PRIVATE mg_core)
mg_apply_flags(r6_auto_stop_rules_check)
add_test(NAME core.r6_auto_stop_rules COMMAND mg_core_tests r6_auto_stop_rules_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_auto_stop_rules PROPERTIES PASS_REGULAR_EXPRESSION "r6_auto_stop_rules_check: OK" TIMEOUT 600)
# MG-2715 (R8-442): the opt-in fixed_point and revision_cap rules and the fresh-samples phase (ac01 fixed point, ac02 cap,
# fresh samples and the best kept, ac03 outcome alignment and unchanged defaults).
mg_test_program(mg_core_tests auto_fixed_point_check ${PROJECT_SOURCE_DIR}/tests/r6/autonomy/stop/auto_fixed_point_check.cpp)
target_link_libraries(auto_fixed_point_check PRIVATE mg_core)
mg_apply_flags(auto_fixed_point_check)
foreach(_mg2715_case ac01 ac02 ac03)
    add_test(NAME backlog.r8_442.${_mg2715_case} COMMAND mg_core_tests auto_fixed_point_check ${_mg2715_case} "${PROJECT_SOURCE_DIR}")
    set_tests_properties(backlog.r8_442.${_mg2715_case} PROPERTIES PASS_REGULAR_EXPRESSION "auto_fixed_point_check ${_mg2715_case}: OK" TIMEOUT 600)
endforeach()
# MG-1958: refused and limit-stop counts per brief and the optional repeat-fail stop (authored mock scripts, offline).
mg_test_program(mg_core_tests loop_counts_check ${PROJECT_SOURCE_DIR}/tests/r6/autonomy/stop/loop_counts_check.cpp)
target_link_libraries(loop_counts_check PRIVATE mg_core)
mg_apply_flags(loop_counts_check)
add_test(NAME ai.loop_refused_limit_counts COMMAND mg_core_tests loop_counts_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(ai.loop_refused_limit_counts PROPERTIES PASS_REGULAR_EXPRESSION "loop_counts_check: OK" TIMEOUT 600)
# MG-1257: anytime records count the re-check refusals of their iteration (breaking/regressing mock scripts).
# MG_AUTONOMY_TEST_DIR: the MG-758/MG-764 loop and selection fixtures, shared with tests/cli (MG-1256/MG-1257 checks).
set(MG_AUTONOMY_TEST_DIR "${PROJECT_SOURCE_DIR}/tests/r6/autonomy")
mg_test_program(mg_core_tests auto_regressions_refused_check ${PROJECT_SOURCE_DIR}/tests/core_standalone/auto_regressions_refused_check.cpp)
target_link_libraries(auto_regressions_refused_check PRIVATE mg_core)
target_include_directories(auto_regressions_refused_check PRIVATE "${MG_AUTONOMY_TEST_DIR}/loop")
mg_apply_flags(auto_regressions_refused_check)
add_test(NAME core.auto_regressions_refused COMMAND mg_core_tests auto_regressions_refused_check "${MG_AUTONOMY_TEST_DIR}/scripts")
set_tests_properties(core.auto_regressions_refused PROPERTIES PASS_REGULAR_EXPRESSION "auto_regressions_refused_check: OK" TIMEOUT 600)
mg_test_program(mg_core_tests r6_auto_anytime_curve_check ${PROJECT_SOURCE_DIR}/tests/r6/autonomy/stop/auto_anytime_curve_check.cpp)
target_link_libraries(r6_auto_anytime_curve_check PRIVATE mg_core)
mg_apply_flags(r6_auto_anytime_curve_check)
add_test(NAME core.r6_auto_anytime_curve COMMAND mg_core_tests r6_auto_anytime_curve_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_auto_anytime_curve PROPERTIES PASS_REGULAR_EXPRESSION "r6_auto_anytime_curve_check: OK" TIMEOUT 600)
# MG-762: decision log (one hash-chained mg.auto.decision/1 record per loop step in the workspace), replay and the
# promotion guard (the loop never promotes). Offline; mock provider only; every preset.
mg_test_program(mg_core_tests r6_auto_decision_log_check ${PROJECT_SOURCE_DIR}/tests/r6/autonomy/log/decision_log_check.cpp)
target_link_libraries(r6_auto_decision_log_check PRIVATE mg_core)
mg_apply_flags(r6_auto_decision_log_check)
add_test(NAME core.r6_auto_decision_log COMMAND mg_core_tests r6_auto_decision_log_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_auto_decision_log PROPERTIES PASS_REGULAR_EXPRESSION "r6_auto_decision_log_check: OK" TIMEOUT 600)
mg_test_program(mg_core_tests r6_auto_never_promotes_check ${PROJECT_SOURCE_DIR}/tests/r6/autonomy/log/never_promotes_check.cpp)
target_link_libraries(r6_auto_never_promotes_check PRIVATE mg_core)
mg_apply_flags(r6_auto_never_promotes_check)
add_test(NAME core.r6_auto_never_promotes COMMAND mg_core_tests r6_auto_never_promotes_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_auto_never_promotes PROPERTIES PASS_REGULAR_EXPRESSION "r6_auto_never_promotes_check: OK" TIMEOUT 600)
mg_test_program(mg_core_tests r6_auto_log_chain_check ${PROJECT_SOURCE_DIR}/tests/r6/autonomy/log/log_chain_check.cpp)
target_link_libraries(r6_auto_log_chain_check PRIVATE mg_core)
mg_apply_flags(r6_auto_log_chain_check)
add_test(NAME core.r6_auto_log_chain COMMAND mg_core_tests r6_auto_log_chain_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_auto_log_chain PROPERTIES PASS_REGULAR_EXPRESSION "r6_auto_log_chain_check: OK" TIMEOUT 600)
# MG-758, red-team M3 on MG-756: the loop objective set and the E29 held-out guard set share no seam.* id.
mg_test_program(mg_core_tests r6_auto_objective_guard_check ${PROJECT_SOURCE_DIR}/tests/r6/autonomy/loop/auto_objective_guard_check.cpp)
target_link_libraries(r6_auto_objective_guard_check PRIVATE mg_core)
mg_apply_flags(r6_auto_objective_guard_check)
add_test(NAME core.r6_auto_objective_guard COMMAND mg_core_tests r6_auto_objective_guard_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_auto_objective_guard PROPERTIES PASS_REGULAR_EXPRESSION "r6_auto_objective_guard_check: OK" TIMEOUT 600)
# MG-764: diversity-preserving candidate selection (archive of distinct, feasible-first candidates; recurrence
# guard against looping exploits). Qt-free, offline; every preset.
mg_test_program(mg_core_tests r6_auto_select_archive_check ${PROJECT_SOURCE_DIR}/tests/r6/autonomy/select/select_archive_check.cpp)
target_link_libraries(r6_auto_select_archive_check PRIVATE mg_core)
mg_apply_flags(r6_auto_select_archive_check)
add_test(NAME core.r6_auto_select_archive COMMAND mg_core_tests r6_auto_select_archive_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_auto_select_archive PROPERTIES PASS_REGULAR_EXPRESSION "r6_auto_select_archive_check: OK" TIMEOUT 600)
# MG-1256: optional novelty guard in the archive selector (planted pool, guard-off planted failure).
mg_test_program(mg_core_tests auto_novelty_guard_check ${PROJECT_SOURCE_DIR}/tests/core_standalone/auto_novelty_guard_check.cpp)
target_link_libraries(auto_novelty_guard_check PRIVATE mg_core)
target_include_directories(auto_novelty_guard_check PRIVATE "${MG_AUTONOMY_TEST_DIR}/select")
mg_apply_flags(auto_novelty_guard_check)
add_test(NAME core.auto_novelty_guard COMMAND mg_core_tests auto_novelty_guard_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.auto_novelty_guard PROPERTIES PASS_REGULAR_EXPRESSION "auto_novelty_guard_check: OK" TIMEOUT 600)
mg_test_program(mg_core_tests r6_auto_select_guard_check ${PROJECT_SOURCE_DIR}/tests/r6/autonomy/select/select_guard_check.cpp)
target_link_libraries(r6_auto_select_guard_check PRIVATE mg_core)
mg_apply_flags(r6_auto_select_guard_check)
add_test(NAME core.r6_auto_select_guard COMMAND mg_core_tests r6_auto_select_guard_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_auto_select_guard PROPERTIES PASS_REGULAR_EXPRESSION "r6_auto_select_guard_check: OK" TIMEOUT 600)
# MG-662: Qt-free checks of the studio command family core (mg_studio_cli): envelope schema, exit-code table and
# registration check, dry run, the Qt-free host contract and the one documented exit-code table. Every preset.
mg_test_program(mg_core_tests r6_studio_core_check cli/studio/core/studio_core_check.cpp)
target_link_libraries(r6_studio_core_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(r6_studio_core_check)
set(_mg_r6_song "${MG_FIXTURE_DIR}/mgl/valid/reference_plan.json")
set(_mg_r6_work "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_core")
add_test(NAME core.r6_studio_envelope COMMAND mg_core_tests r6_studio_core_check envelope
         "${PROJECT_SOURCE_DIR}/docs/cli/schema/studio-envelope.schema.json" "${_mg_r6_song}" "${_mg_r6_work}/envelope")
add_test(NAME core.r6_studio_exit_codes COMMAND mg_core_tests r6_studio_core_check exit_codes "${_mg_r6_song}" "${_mg_r6_work}/exit_codes")
add_test(NAME core.r6_studio_dry_run COMMAND mg_core_tests r6_studio_core_check dry_run "${_mg_r6_song}" "${_mg_r6_work}/dry_run")
add_test(NAME core.r6_studio_core_host COMMAND mg_core_tests r6_studio_core_check core_host "${_mg_r6_song}" "${_mg_r6_work}/core_host")
add_test(NAME core.r6_exit_table_unified COMMAND mg_core_tests r6_studio_core_check exit_table "${PROJECT_SOURCE_DIR}/docs/cli/README.md")
set_tests_properties(core.r6_studio_envelope core.r6_studio_exit_codes core.r6_studio_dry_run core.r6_studio_core_host
                     core.r6_exit_table_unified PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_core_check: OK")
# MG-2215: the standard-input request read stops at 1 MiB + 1 byte and at the 30-second limit (one case waits 30 s).
add_test(NAME core.r6_studio_request_read COMMAND mg_core_tests r6_studio_core_check request_read "${_mg_r6_song}" "${_mg_r6_work}/request_read")
set_tests_properties(core.r6_studio_request_read PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_core_check: OK request_read" TIMEOUT 300)
# MG-2137: a renamed field in a lab output fails the contract of the analysis that reads it (in process, Qt-free).
mg_test_program(mg_core_tests lab_output_contract_check ${PROJECT_SOURCE_DIR}/tests/cli/studio/lab/check/lab_output_contract_check.cpp)
target_link_libraries(lab_output_contract_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(lab_output_contract_check)
add_test(NAME backlog.cap_0511d.ac01_contract_test_refuses_renamed_field
         COMMAND mg_core_tests lab_output_contract_check "${PROJECT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/lab_output_contract")
set_tests_properties(backlog.cap_0511d.ac01_contract_test_refuses_renamed_field PROPERTIES
    PASS_REGULAR_EXPRESSION "lab_output_contract_check: OK" TIMEOUT 300)
# MG-2138 (CAP-0512 AC-1): each rank of a saved lab ranking resolves to one validated candidate; stale ranks are flagged.
mg_test_program(mg_core_tests lab_rank_resolve_check ${PROJECT_SOURCE_DIR}/tests/cli/studio/lab/check/lab_rank_resolve_check.cpp)
target_link_libraries(lab_rank_resolve_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(lab_rank_resolve_check)
add_test(NAME backlog.cap_0512.ac01_resolve_ranked_item_unique_candidate
         COMMAND mg_core_tests lab_rank_resolve_check "${PROJECT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/lab_rank_resolve")
set_tests_properties(backlog.cap_0512.ac01_resolve_ranked_item_unique_candidate PROPERTIES
    PASS_REGULAR_EXPRESSION "lab_rank_resolve_check: OK" TIMEOUT 300)
# MG-691: `studio export` (byte identity with the studio export of a revision, export manifest) and `studio
# album ...` (album store, palette and order results, album export) in process on an in-memory persistent host (Qt-free,
# every preset; sources and README in tests/cli/studio/album_export).
mg_test_program(mg_core_tests r6_studio_album_export_check cli/studio/album_export/studio_album_export_check.cpp)
target_link_libraries(r6_studio_album_export_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(r6_studio_album_export_check)
add_test(NAME core.r6_studio_export_manifest COMMAND mg_core_tests r6_studio_album_export_check export
         "${MG_FIXTURE_DIR}/r6/main/songs/main-01.mgl" "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_export_manifest")
add_test(NAME core.r6_studio_album COMMAND mg_core_tests r6_studio_album_export_check album
         "${MG_FIXTURE_DIR}/r6/main/songs" "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_album")
set_tests_properties(core.r6_studio_export_manifest core.r6_studio_album PROPERTIES
    PASS_REGULAR_EXPRESSION "r6_studio_album_export_check: OK" TIMEOUT 600)
# MG-3524: an interrupted export leaves song.mid and song.mid.export_report.json from the same take (planted cuts through
# the test-only export fault switches, planted mixed pairs by copying files; `studio export verify`). In process, Qt-free.
mg_test_program(mg_core_tests export_take_check cli/studio/export/export_take_check.cpp)
target_link_libraries(export_take_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(export_take_check)
foreach(_mg3524 ac01 ac02)
    add_test(NAME backlog.mg3524.${_mg3524} COMMAND mg_core_tests export_take_check ${_mg3524}
             "${MG_FIXTURE_DIR}/r6/main/songs/main-01.mgl" "${CMAKE_CURRENT_BINARY_DIR}/backlog_mg3524_${_mg3524}")
    set_tests_properties(backlog.mg3524.${_mg3524} PROPERTIES PASS_REGULAR_EXPRESSION "export_take_check: OK ${_mg3524}" TIMEOUT 600)
endforeach()
# MG-3922 (part c of MG-2119): an interrupted studio export of a .mid or .musicxml leaves the old file or the complete new
# one and no temporary file, at every save step (test-only fault switch through the real atomic writer). In process, Qt-free.
mg_test_program(mg_core_tests atomic_export_check cli/studio/export/atomic_export_check.cpp)
target_link_libraries(atomic_export_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(atomic_export_check)
add_test(NAME backlog.cap_0502.ac04_atomic_export COMMAND mg_core_tests atomic_export_check
         "${MG_FIXTURE_DIR}/r6/main/songs/main-01.mgl" "${CMAKE_CURRENT_BINARY_DIR}/backlog_cap_0502_ac04")
set_tests_properties(backlog.cap_0502.ac04_atomic_export PROPERTIES PASS_REGULAR_EXPRESSION "atomic_export_check: OK" TIMEOUT 600)
# MG-3923 (part d of MG-2119): `studio export --song-marks` stores the plan fields (MG-2723 plan marks) and the import
# restores chords, section energy and tension, motifs and roles; without marks the bytes are unchanged. In process, Qt-free.
mg_test_program(mg_core_tests plan_marks_roundtrip_check cli/studio/export/plan_marks_roundtrip_check.cpp)
target_link_libraries(plan_marks_roundtrip_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(plan_marks_roundtrip_check)
add_test(NAME backlog.cap_0502.ac05_plan_fields_round_trip_midi COMMAND mg_core_tests plan_marks_roundtrip_check
         "${MG_FIXTURE_DIR}/r6/main/songs/main-01.mgl" "${CMAKE_CURRENT_BINARY_DIR}/backlog_cap_0502_ac05")
set_tests_properties(backlog.cap_0502.ac05_plan_fields_round_trip_midi PROPERTIES PASS_REGULAR_EXPRESSION "plan_marks_roundtrip_check: OK" TIMEOUT 600)
# MG-1417: `studio album check` reports undeclared cross-track links (written and compiled, not run).
add_test(NAME cli.studio.album_check_undeclared_links COMMAND mg_core_tests r6_studio_album_export_check links
         "${MG_FIXTURE_DIR}/r6/main/songs" "${CMAKE_CURRENT_BINARY_DIR}/cli_studio_album_check_undeclared_links")
set_tests_properties(cli.studio.album_check_undeclared_links PROPERTIES
    PASS_REGULAR_EXPRESSION "r6_studio_album_export_check: OK links" TIMEOUT 600)
# MG-1418 AC-3: `studio album sequence --profile-file` ranks under a user order profile (written and compiled, not run).
add_test(NAME cli.studio.album_sequence_user_profile COMMAND mg_core_tests r6_studio_album_export_check profile
         "${MG_FIXTURE_DIR}/r6/main/songs" "${CMAKE_CURRENT_BINARY_DIR}/cli_studio_album_sequence_user_profile")
set_tests_properties(cli.studio.album_sequence_user_profile PROPERTIES
    PASS_REGULAR_EXPRESSION "r6_studio_album_export_check: OK profile" TIMEOUT 600)
# MG-1725: `studio export --format wav` renders the version that is asked for (in process, offline, built-in sounds).
add_test(NAME backlog.cap_0266.ac01_render_revision_audio_headless COMMAND mg_core_tests r6_studio_album_export_check render_revision
         "${MG_FIXTURE_DIR}/r6/main/songs/main-01.mgl" "${CMAKE_CURRENT_BINARY_DIR}/cli_studio_render_revision")
set_tests_properties(backlog.cap_0266.ac01_render_revision_audio_headless PROPERTIES
    PASS_REGULAR_EXPRESSION "r6_studio_album_export_check: OK render_revision" TIMEOUT 600)
# MG-676: data-only renders of portable archives (an SMF and a JSON note list per branch head, read from the
# archive file without the project database, checked by an independent SMF reader) and the committed cross-version
# fixture archive tests/fixtures/r6/archive. Full builds run the program with the SQLite project store (real exports
# with renders on and off, import, re-render of the archived snapshot); core-only builds run the Qt-free one. Sources
# and README in tests/core/r6_archive.
set(_mg_r6_archive_fixture "${MG_FIXTURE_DIR}/r6/archive")
if(TARGET mg_workspace_qt)
    mg_test_program(mg_qt_tests r6_archive_sqlite_check core/r6_archive/r6_archive_sqlite_check.cpp)
    target_link_libraries(r6_archive_sqlite_check PRIVATE mg_workspace_qt mg_core Qt6::Core)
    mg_apply_flags(r6_archive_sqlite_check)
    add_test(NAME core.r6_archive_data_only COMMAND mg_qt_tests r6_archive_sqlite_check data_only
             "${CMAKE_CURRENT_BINARY_DIR}/r6_archive_data_only")
    add_test(NAME core.r6_archive_cross_version COMMAND mg_qt_tests r6_archive_sqlite_check cross_version
             "${_mg_r6_archive_fixture}" "${CMAKE_CURRENT_BINARY_DIR}/r6_archive_cross_version")
    # MG-1282: replacing an existing archive (exportArchive) and an export manifest that was not saved (studio export).
    mg_test_program(mg_qt_tests archive_replace_check core/r6_archive/archive_replace_check.cpp)
    target_link_libraries(archive_replace_check PRIVATE mg_workspace_qt mg_studio_cli mg_core Qt6::Core)
    mg_apply_flags(archive_replace_check)
    add_test(NAME core.archive_replace_existing COMMAND mg_qt_tests archive_replace_check replace
             "${CMAKE_CURRENT_BINARY_DIR}/archive_replace_existing")
    add_test(NAME core.archive_manifest_not_saved COMMAND mg_qt_tests archive_replace_check manifest
             "${CMAKE_CURRENT_BINARY_DIR}/archive_manifest_not_saved")
    set_tests_properties(core.archive_replace_existing core.archive_manifest_not_saved PROPERTIES
        PASS_REGULAR_EXPRESSION "archive_replace_check: OK" ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-3308: a provider choice in a song's drafts survives a portable archive to another computer, byte-identical, and
    # resolves missing there (no substitution).
    mg_test_program(mg_qt_tests provider_reference_archive_check core/r6_archive/provider_reference_archive_check.cpp)
    target_link_libraries(provider_reference_archive_check PRIVATE mg_workspace_qt mg_core Qt6::Core)
    mg_apply_flags(provider_reference_archive_check)
    add_test(NAME core.provider_reference_archive_roundtrip COMMAND mg_qt_tests provider_reference_archive_check
             "${CMAKE_CURRENT_BINARY_DIR}/provider_reference_archive")
    set_tests_properties(core.provider_reference_archive_roundtrip PROPERTIES PASS_REGULAR_EXPRESSION "provider_reference_archive_check: OK"
        TIMEOUT 300 ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-2645: midigenesis_ws check-archive: the whole song, on this computer.
    mg_test_program(mg_qt_tests archive_check_check core/r6_archive/archive_check_check.cpp)
    target_link_libraries(archive_check_check PRIVATE mg_workspace_qt mg_core Qt6::Core)
    mg_apply_flags(archive_check_check)
    set(_mg2645_env "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    foreach(_row "ac02|takes" "ac03|members" "ac04|losses" "ac05|versions")
        string(REPLACE "|" ";" _row "${_row}")
        list(GET _row 0 _ac)
        list(GET _row 1 _mode)
        add_test(NAME backlog.r8_372.${_ac} COMMAND mg_qt_tests archive_check_check ${_mode} "${CMAKE_CURRENT_BINARY_DIR}/r8_372_${_ac}")
        set_tests_properties(backlog.r8_372.${_ac} PROPERTIES PASS_REGULAR_EXPRESSION "archive_check_check: OK" TIMEOUT 600 ENVIRONMENT "${_mg2645_env}")
    endforeach()
    # MG-4922: the largest song that a folder accepts is opened, exported, checked and imported (about 1 GB of memory).
    add_test(NAME backlog.mg_4922.big_song COMMAND mg_qt_tests archive_check_check big_song "${CMAKE_CURRENT_BINARY_DIR}/mg4922_big_song")
    set_tests_properties(backlog.mg_4922.big_song PROPERTIES PASS_REGULAR_EXPRESSION "archive_check_check: OK" TIMEOUT 600 RUN_SERIAL TRUE
        ENVIRONMENT "${_mg2645_env}")
    # MG-5322: a version made with sound rules 3 is made again under rules 3.
    add_test(NAME backlog.mg_5322.ac01_check_archive COMMAND mg_qt_tests archive_check_check sound_rules "${CMAKE_CURRENT_BINARY_DIR}/mg_5322")
    set_tests_properties(backlog.mg_5322.ac01_check_archive PROPERTIES PASS_REGULAR_EXPRESSION "archive_check_check: OK sound_rules" TIMEOUT 600
        ENVIRONMENT "${_mg2645_env}")
    foreach(_mode left_out limits)  # MG-4921: what an archive leaves out is named; what an import refuses is not exported
        add_test(NAME backlog.mg_4921.${_mode} COMMAND mg_qt_tests archive_check_check ${_mode} "${CMAKE_CURRENT_BINARY_DIR}/mg4921_${_mode}")
        set_tests_properties(backlog.mg_4921.${_mode} PROPERTIES PASS_REGULAR_EXPRESSION "archive_check_check: OK" TIMEOUT 600 ENVIRONMENT "${_mg2645_env}")
    endforeach()
    if(TARGET midigenesis_ws)
        add_test(NAME backlog.r8_372.ac01 COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DTESTS=$<TARGET_FILE:mg_qt_tests>"
                 "-DFIXTURES=${_mg_r6_archive_fixture}" "-DDIR=${CMAKE_BINARY_DIR}/ac372"  # short: SQLite refuses paths over 260 characters
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/core/r6_archive/check_archive_cli.cmake")
        set_tests_properties(backlog.r8_372.ac01 PROPERTIES TIMEOUT 600 ENVIRONMENT "${_mg2645_env}")
    endif()
    set_tests_properties(core.r6_archive_data_only core.r6_archive_cross_version PROPERTIES ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
else()
    mg_test_program(mg_core_tests r6_archive_check core/r6_archive/r6_archive_check.cpp)
    target_link_libraries(r6_archive_check PRIVATE mg_core)
    mg_apply_flags(r6_archive_check)
    add_test(NAME core.r6_archive_data_only COMMAND mg_core_tests r6_archive_check data_only
             "${CMAKE_CURRENT_BINARY_DIR}/r6_archive_data_only")
    add_test(NAME core.r6_archive_cross_version COMMAND mg_core_tests r6_archive_check cross_version
             "${_mg_r6_archive_fixture}" "${CMAKE_CURRENT_BINARY_DIR}/r6_archive_cross_version")
endif()
set_tests_properties(core.r6_archive_data_only core.r6_archive_cross_version PROPERTIES
    PASS_REGULAR_EXPRESSION "r6_archive_check: OK" TIMEOUT 600)
# MG-727: MGL version corpus and migration registry (Qt-free program, mg_core only; every preset). The frozen
# corpus, its recorded outcomes and the grammar revision records live in tests/r6/mgl/versions (contract
# docs/mgl/grammar/versioning.md); `r6_mgl_versions record <dir>` rewrites the recorded outcomes (never run by a test).
set(_mg_r6_mgl_versions "${CMAKE_CURRENT_SOURCE_DIR}/r6/mgl/versions-v3")  # MG-3763: version 3 (GENRE fills open tracks)
mg_test_program(mg_core_tests r6_mgl_versions r6/mgl/versions/version_corpus.cpp)
target_link_libraries(r6_mgl_versions PRIVATE mg_core)
mg_apply_flags(r6_mgl_versions)
add_test(NAME core.r6_mgl_version_corpus COMMAND mg_core_tests r6_mgl_versions corpus "${_mg_r6_mgl_versions}"
         "${PROJECT_SOURCE_DIR}/docs/mgl/grammar/versioning.md")
set_tests_properties(core.r6_mgl_version_corpus PROPERTIES PASS_REGULAR_EXPRESSION "r6_mgl_version_corpus: OK" TIMEOUT 600)
add_test(NAME core.r6_mgl_migration_registry COMMAND mg_core_tests r6_mgl_versions registry "${_mg_r6_mgl_versions}"
         "${PROJECT_SOURCE_DIR}/docs/mgl/grammar/versioning.md")
set_tests_properties(core.r6_mgl_migration_registry PROPERTIES PASS_REGULAR_EXPRESSION "r6_mgl_migration_registry: OK"
                     TIMEOUT 600)
# MG-690: studio branch, revision and history commands on in-memory workspaces: equality with the studio's own
# merge, promotion and restore paths on deterministic fixture copies, explicit promotion, base revision, conflict report,
# refusals that write nothing (Qt-free; every preset incl. core-only).
mg_test_program(mg_core_tests r6_studio_branch_check cli/studio/branch/studio_branch_core_check.cpp)
target_link_libraries(r6_studio_branch_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(r6_studio_branch_check)
add_test(NAME core.r6_studio_branch COMMAND mg_core_tests r6_studio_branch_check)
set_tests_properties(core.r6_studio_branch PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_branch_check: OK" TIMEOUT 300)
# MG-4161: studio branch diff counts renumbered notes, release velocities and song settings right, and a whole-song merge
# takes or names every change it counts (Qt-free; in-memory workspaces; specs/4161-*).
mg_test_program(mg_core_tests mg4161_branch_diff_check cli/studio/branch/mg4161_branch_diff_check.cpp)
target_link_libraries(mg4161_branch_diff_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(mg4161_branch_diff_check)
add_test(NAME core.mg4161.branch_diff COMMAND mg_core_tests mg4161_branch_diff_check)
set_tests_properties(core.mg4161.branch_diff PROPERTIES PASS_REGULAR_EXPRESSION "mg4161_branch_diff_check: OK" TIMEOUT 300)
# MG-4151: studio motif answer stores the answer of chosen bars as a waiting proposal with its relation report and refuses
# empty source bars and locked answer bars with the reason (Qt-free; in-memory workspaces; specs/4151-*).
mg_test_program(mg_core_tests mg4151_motif_answer_check cli/studio/motif/mg4151_motif_answer_check.cpp)
target_link_libraries(mg4151_motif_answer_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(mg4151_motif_answer_check)
add_test(NAME core.mg4151.motif_answer COMMAND mg_core_tests mg4151_motif_answer_check)
set_tests_properties(core.mg4151.motif_answer PROPERTIES PASS_REGULAR_EXPRESSION "mg4151_motif_answer_check: OK" TIMEOUT 300)
# MG-686: studio plan show|lint|diff|apply on in-memory fixtures: checks before any commit, located diagnostics,
# exit 4/5 refusals that write nothing, base revision, compile guard (--replace), locks, dry run (Qt-free; every preset).
mg_test_program(mg_core_tests r6_studio_plan_apply_check cli/studio/plan/studio_plan_core_check.cpp)
target_link_libraries(r6_studio_plan_apply_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(r6_studio_plan_apply_check)
# MG-1199: run through the temp_leak stamp runner (tests/cmake/MidiGenesisParamTests.cmake)
mg_test_stamp_command(core.r6_studio_plan_apply _mg_stamped_cmd mg_core_tests r6_studio_plan_apply_check "${PROJECT_SOURCE_DIR}/tests/fixtures/r6/main/songs")
add_test(NAME core.r6_studio_plan_apply COMMAND ${_mg_stamped_cmd})
set_tests_properties(core.r6_studio_plan_apply PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_plan_apply_check: OK" TIMEOUT 300)
# MG-2441: after a detach, the plan screen lists section lengths the song changed and offers the plan with them (read only).
mg_test_program(mg_core_tests studio_plan_section_lengths_mg2441_check cli/studio/plan/studio_plan_section_lengths_mg2441_check.cpp)
target_link_libraries(studio_plan_section_lengths_mg2441_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(studio_plan_section_lengths_mg2441_check)
add_test(NAME backlog.r8_168.ac01 COMMAND mg_core_tests studio_plan_section_lengths_mg2441_check)
set_tests_properties(backlog.r8_168.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "studio_plan_section_lengths_mg2441_check: OK" TIMEOUT 300)
# MG-696: studio song create / status on in-memory workspaces: the five --until steps for three briefs with
# parity to the studio page's calls, refusals that save nothing, the sidecar path and genre block (flow); offline by
# default, announced --fallback offline after each mock failure kind, consent/budget refusals, mock plan adoption and the
# uncertain-request resume rule (fallback_announced). Qt-free; every preset.
mg_test_program(mg_core_tests r6_studio_song_flow_check cli/studio/song/song_flow_check.cpp)
target_link_libraries(r6_studio_song_flow_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(r6_studio_song_flow_check)
add_test(NAME core.r6_studio_song_flow COMMAND mg_core_tests r6_studio_song_flow_check flow "${PROJECT_SOURCE_DIR}"
         "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_song")
set_tests_properties(core.r6_studio_song_flow PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_song_flow_check: OK" TIMEOUT 600 RUN_SERIAL TRUE)
add_test(NAME core.r6_studio_song_fallback_announced COMMAND mg_core_tests r6_studio_song_flow_check fallback "${PROJECT_SOURCE_DIR}"
         "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_song")
set_tests_properties(core.r6_studio_song_fallback_announced PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_song_flow_check: OK" TIMEOUT 600 RUN_SERIAL TRUE)
# MG-4205: core.mg4205.cut_reply. A reply cut at the output limit is refused as studio.provider.reply_cut and kept, in song
# create and provider send; every reply's stop reason is named; one code fence around a plan is taken off.
add_test(NAME core.mg4205.cut_reply COMMAND mg_core_tests r6_studio_song_flow_check cut "${PROJECT_SOURCE_DIR}"
         "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_song")
set_tests_properties(core.mg4205.cut_reply PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_song_flow_check: OK" TIMEOUT 600 RUN_SERIAL TRUE)
# MG-4363: core.mg4363.*. From the moment a provider answer has arrived, no way song create or provider send ends loses it:
# shown (received / marker lines) or kept as the song's plan, booked once, the exit code tells, nothing resent. Modes
# throw, sweep (every store write N fails or throws), out (--out), prose (a reply that is not JSON), stdout (a failed
# standard output).
mg_test_program(mg_core_tests mg4363_paid_answer_check cli/studio/song/paid_answer_check.cpp)
target_link_libraries(mg4363_paid_answer_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(mg4363_paid_answer_check)
foreach(_mg4363 IN ITEMS throw:answer_after_exception sweep:answer_after_write_failure out:answer_after_out_failure
                         prose:prose_answer_shown stdout:answer_stdout_fails)
    string(REPLACE ":" ";" _mg4363 "${_mg4363}")
    list(GET _mg4363 0 _mode)
    list(GET _mg4363 1 _name)
    add_test(NAME core.mg4363.${_name} COMMAND mg_core_tests mg4363_paid_answer_check ${_mode} "${PROJECT_SOURCE_DIR}"
             "${CMAKE_CURRENT_BINARY_DIR}/mg4363_paid_answer")
    set_tests_properties(core.mg4363.${_name} PROPERTIES PASS_REGULAR_EXPRESSION "mg4363_paid_answer_check: OK" TIMEOUT 900)
endforeach()
# MG-4416: a plan that was paid for and stored, but never taken up by its flow, is used and not bought again; the ledger names beside.
foreach(_mg4416 IN ITEMS takenup:taken_up:ac01 second:second_payment:ac02 damaged:damaged_plan:ac03)
    string(REPLACE ":" ";" _mg4416 "${_mg4416}")
    list(GET _mg4416 0 _mode)
    list(GET _mg4416 1 _name)
    list(GET _mg4416 2 _ac)
    foreach(_test IN ITEMS core.mg4416.${_name} backlog.mg_4416.${_ac})
        add_test(NAME ${_test} COMMAND mg_core_tests mg4363_paid_answer_check ${_mode} "${PROJECT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/${_test}")
        set_tests_properties(${_test} PROPERTIES PASS_REGULAR_EXPRESSION "mg4363_paid_answer_check: OK" TIMEOUT 900)
    endforeach()
endforeach()
# MG-1279: core.studio_song_accept_plan_value. `studio song create --accept-plan-value FIELD` takes the plan value for the
# named conflict field only, records the decisions (adoption record, flow record, song status) and refuses an unknown
# field (exit 2) before anything is saved or sent. Scripted mock provider; Qt-free, every preset.
mg_test_program(mg_core_tests studio_song_accept_plan_value_check cli/studio/song/accept_plan_value_check.cpp)
target_link_libraries(studio_song_accept_plan_value_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(studio_song_accept_plan_value_check)
add_test(NAME core.studio_song_accept_plan_value COMMAND mg_core_tests studio_song_accept_plan_value_check "${CMAKE_CURRENT_BINARY_DIR}/studio_song_accept_plan_value")
set_tests_properties(core.studio_song_accept_plan_value PROPERTIES PASS_REGULAR_EXPRESSION "studio_song_accept_plan_value_check: OK" TIMEOUT 600)
# MG-1965: ai.prompt_defaults_marked. A tempo or metre nobody chose is sent as a marked, changeable default; stated values
# are plain and kept; new `studio song create` flows are marked, a flow record from before keeps its request. Scripted mock
# provider; Qt-free, every preset (specs/1965-mg-1965-mgl-plan-and-diagnostics-system-create-part-2-of-part-4).
mg_test_program(mg_core_tests prompt_defaults_check cli/studio/song/prompt_defaults_check.cpp)
target_link_libraries(prompt_defaults_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(prompt_defaults_check)
add_test(NAME ai.prompt_defaults_marked COMMAND mg_core_tests prompt_defaults_check "${CMAKE_CURRENT_BINARY_DIR}/prompt_defaults_marked")
set_tests_properties(ai.prompt_defaults_marked PROPERTIES PASS_REGULAR_EXPRESSION "prompt_defaults_check: OK" TIMEOUT 600)
# MG-3793: core.studio_song_plan_prompt. `studio song create --plan-prompt 4` sends the plan request of prompt version 4 (role
# ranges, engine minimums, lint-clean examples), proven by the recorded request digest; without the flag the default request is
# unchanged; a bad value, the offline planner or a flow that has a plan is refused. Scripted mock provider; Qt-free, every preset.
mg_test_program(mg_core_tests studio_song_plan_prompt_check cli/studio/song/plan_prompt_check.cpp)
target_link_libraries(studio_song_plan_prompt_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(studio_song_plan_prompt_check)
add_test(NAME core.studio_song_plan_prompt COMMAND mg_core_tests studio_song_plan_prompt_check "${CMAKE_CURRENT_BINARY_DIR}/studio_song_plan_prompt")
set_tests_properties(core.studio_song_plan_prompt PROPERTIES PASS_REGULAR_EXPRESSION "studio_song_plan_prompt_check: OK" TIMEOUT 600)
# MG-1406: cli.studio_song.best_of_n_plan. `studio song create --attempts N` keeps the attempt with the best composite
# (exact ties: lowest seed), lists every attempt (failed ones with a reason) and stores the list with the flow. Planted
# selection cases plus an in-memory run; Qt-free, every preset.
mg_test_program(mg_core_tests studio_song_best_of_n_check cli/studio/song/best_of_n_check.cpp)
target_link_libraries(studio_song_best_of_n_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(studio_song_best_of_n_check)
add_test(NAME cli.studio_song.best_of_n_plan COMMAND mg_core_tests studio_song_best_of_n_check "${CMAKE_CURRENT_BINARY_DIR}/studio_song_best_of_n")
set_tests_properties(cli.studio_song.best_of_n_plan PROPERTIES PASS_REGULAR_EXPRESSION "studio_song_best_of_n_check: OK" TIMEOUT 600)
# MG-1715: backlog.cap_0259.ac03_offline_lane_song. `studio song create --lane offline --out-dir DIR` runs the offline
# stages only, lists the skipped provider stages with reasons, writes song.mid and song.mgl (same notes at the seed) and
# refuses a provider or a bad option before anything is saved. In-memory songs; Qt-free, every preset.
mg_test_program(mg_core_tests studio_song_offline_lane_check cli/studio/song/offline_lane_check.cpp)
target_link_libraries(studio_song_offline_lane_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(studio_song_offline_lane_check)
add_test(NAME backlog.cap_0259.ac03_offline_lane_song COMMAND mg_core_tests studio_song_offline_lane_check "${CMAKE_CURRENT_BINARY_DIR}/studio_song_offline_lane")
set_tests_properties(backlog.cap_0259.ac03_offline_lane_song PROPERTIES PASS_REGULAR_EXPRESSION "studio_song_offline_lane_check: OK" TIMEOUT 600)
# MG-5012: `studio listen unblind` puts both result files in place as one set; a failing put-in-place leaves nothing of
# the run and an earlier pair byte for byte (made-up key and sheets).
mg_test_program(mg_core_tests unblind_write_check cli/studio/listen/unblind_write_check.cpp)
target_link_libraries(unblind_write_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(unblind_write_check)
add_test(NAME listen.unblind_write_together COMMAND mg_core_tests unblind_write_check "${CMAKE_CURRENT_BINARY_DIR}/unblind_write")
set_tests_properties(listen.unblind_write_together PROPERTIES PASS_REGULAR_EXPRESSION "unblind_write_check: OK" TIMEOUT 300 LABELS listen)
# MG-4834: a file of a finished song that can't be written.
mg_test_program(mg_core_tests studio_song_failed_output_check cli/studio/song/failed_output_check.cpp)
target_link_libraries(studio_song_failed_output_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(studio_song_failed_output_check)
add_test(NAME backlog.mg_4834.failed_output COMMAND mg_core_tests studio_song_failed_output_check "${CMAKE_CURRENT_BINARY_DIR}/studio_song_failed_output"
         "${PROJECT_SOURCE_DIR}/tests/fixtures/r6/main/songs/main-01.mgl")
set_tests_properties(backlog.mg_4834.failed_output PROPERTIES PASS_REGULAR_EXPRESSION "studio_song_failed_output_check: OK" TIMEOUT 600)
# MG-3986: the key of a brief file is used in full or refused by name before anything is asked or saved. In-memory songs; Qt-free.
mg_test_program(mg_core_tests studio_song_brief_key_check cli/studio/song/brief_key_check.cpp)
target_link_libraries(studio_song_brief_key_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(studio_song_brief_key_check)
add_test(NAME ai.brief_key_text COMMAND mg_core_tests studio_song_brief_key_check "${CMAKE_CURRENT_BINARY_DIR}/studio_song_brief_key")
set_tests_properties(ai.brief_key_text PROPERTIES PASS_REGULAR_EXPRESSION "studio_song_brief_key_check: OK" TIMEOUT 600)
# MG-697: studio run / replay on in-memory workspaces: atomic all-or-nothing, planted failing lines, per-line
# baseline, stale target, pre-checks, transcript records, replay identity, and $ref resolution (Qt-free; every preset).
mg_test_program(mg_core_tests r6_studio_script_check cli/studio/script/studio_script_core_check.cpp)
target_link_libraries(r6_studio_script_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(r6_studio_script_check)
foreach(_mg_script_mode atomic refs)
    add_test(NAME core.r6_studio_script_${_mg_script_mode} COMMAND mg_core_tests r6_studio_script_check ${_mg_script_mode}
             "${PROJECT_SOURCE_DIR}/tests/fixtures/r6/main/songs/main-01.mgl" "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_script_${_mg_script_mode}")
    set_tests_properties(core.r6_studio_script_${_mg_script_mode} PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_script_check: OK" TIMEOUT 300)
endforeach()
# MG-2669 backlog.mg2669.ac01_pinned_build_replay: the AC-1 transaction rule and studio replay --require-build.
add_test(NAME backlog.mg2669.ac01_pinned_build_replay COMMAND mg_core_tests r6_studio_script_check pinned
         "${PROJECT_SOURCE_DIR}/tests/fixtures/r6/main/songs/main-01.mgl" "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_script_pinned")
set_tests_properties(backlog.mg2669.ac01_pinned_build_replay PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_script_check: OK" TIMEOUT 300)
# MG-4811: studio run says what stays in the song, and tries the transcript's place before the first line.
foreach(_mg_run "names_what_stays;stays" "place_tried_first;place")
    list(GET _mg_run 0 _mg_run_name)
    list(GET _mg_run 1 _mg_run_mode)
    add_test(NAME backlog.mg_4811.${_mg_run_name} COMMAND mg_core_tests r6_studio_script_check ${_mg_run_mode}
             "${PROJECT_SOURCE_DIR}/tests/fixtures/r6/main/songs/main-01.mgl" "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_script_${_mg_run_mode}")
    set_tests_properties(backlog.mg_4811.${_mg_run_name} PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_script_check: OK" TIMEOUT 300)
endforeach()
# MG-2663 core.r6_studio_branch_stock_<mode>: the MG-690 branch verbs on the stock song examples/morning_canon.mgl
# (semantic sentences, pinned head hashes with studio-path parity, stale refusals, a named run replayed line by line).
mg_test_program(mg_core_tests r6_studio_branch_stock_check cli/studio/branch/studio_branch_stock_check.cpp)
target_link_libraries(r6_studio_branch_stock_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(r6_studio_branch_stock_check)
foreach(_mg_stock_mode semantic hashes stale replay)
    add_test(NAME core.r6_studio_branch_stock_${_mg_stock_mode} COMMAND mg_core_tests r6_studio_branch_stock_check ${_mg_stock_mode}
             "${PROJECT_SOURCE_DIR}/examples/morning_canon.mgl" "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_branch_stock_${_mg_stock_mode}")
    set_tests_properties(core.r6_studio_branch_stock_${_mg_stock_mode} PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_branch_stock_check: OK" TIMEOUT 300)
endforeach()
# MG-689 (R6-067) core.r6_studio_edit_ops / core.r6_studio_locks: `studio edit apply` (piano-roll edit rules, one version,
# lock and stale refusals, equality with the studio edit path) and `studio lock add|remove|list` on MemoryWorkspaceStore.
mg_test_program(mg_core_tests r6_studio_edit_check cli/studio/edit/studio_edit_core_check.cpp)
target_link_libraries(r6_studio_edit_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(r6_studio_edit_check)
add_test(NAME core.r6_studio_edit_ops COMMAND mg_core_tests r6_studio_edit_check ops "${PROJECT_SOURCE_DIR}/docs/cli/schema/edit-ops.schema.json")
add_test(NAME core.r6_studio_locks COMMAND mg_core_tests r6_studio_edit_check locks "${PROJECT_SOURCE_DIR}/docs/cli/schema/edit-ops.schema.json")
set_tests_properties(core.r6_studio_edit_ops core.r6_studio_locks PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_edit_check: OK" TIMEOUT 300)
# MG-4123 core.mg4123.cli: `studio lyric fit` on MemoryWorkspaceStore (report texts, one version, notes unchanged, dry run,
# refusals, stale base, locked part, replacement; the --lyrics note replacement planted and caught).
mg_test_program(mg_core_tests mg4123_lyric_fit_cli_check cli/studio/lyric/mg4123_lyric_fit_cli_check.cpp)
target_link_libraries(mg4123_lyric_fit_cli_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(mg4123_lyric_fit_cli_check)
add_test(NAME core.mg4123.cli COMMAND mg_core_tests mg4123_lyric_fit_cli_check)
set_tests_properties(core.mg4123.cli PROPERTIES PASS_REGULAR_EXPRESSION "mg4123_lyric_fit_cli_check: OK" TIMEOUT 300)
# MG-2662 (extends MG-689): both routes (CLI and the studio piano-roll edit path) refuse the same invalid examples with no
# change; look-alike sibling notes keep their identity and a stale base is refused. AC-3/AC-4 are proven by the two above
# and cli.r6_studio_edit.
add_test(NAME core.mg2662_edit_routes_refuse_alike COMMAND mg_core_tests r6_studio_edit_check mg2662 "${PROJECT_SOURCE_DIR}/docs/cli/schema/edit-ops.schema.json" routes)
add_test(NAME core.mg2662_edit_sibling_intact COMMAND mg_core_tests r6_studio_edit_check mg2662 "${PROJECT_SOURCE_DIR}/docs/cli/schema/edit-ops.schema.json" sibling)
set_tests_properties(core.mg2662_edit_routes_refuse_alike core.mg2662_edit_sibling_intact PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_edit_check: OK" TIMEOUT 300)
# MG-666: statistics parity program (links mg_core only, every preset): paired_stats.h against published worked
# examples here; governance.r6_stats_parity compares the Python module scripts/experiments/stats.py with its `write` output.
mg_test_program(mg_core_tests r6_stats_parity r6/runner/stats_parity.cpp)
target_link_libraries(r6_stats_parity PRIVATE mg_core)
mg_apply_flags(r6_stats_parity)
add_test(NAME core.r6_stats_parity_reference COMMAND mg_core_tests r6_stats_parity reference
         "${CMAKE_CURRENT_SOURCE_DIR}/r6/runner/fixtures/published_examples.json")
set_tests_properties(core.r6_stats_parity_reference PROPERTIES PASS_REGULAR_EXPRESSION "r6_stats_parity_reference: OK")
# MG-898..MG-902 (the platform plan G7a): the stats.py C++ port (include/midigenesis/analysis/experiment_stats.h) against oracle
# pins written by tests/r6/stats/r7/make_pins.py from stats.py and against the MG-721 reference files (Qt-free).
mg_test_program(mg_core_tests r7_stats_check r6/stats/r7/r7_stats_check.cpp)
target_link_libraries(r7_stats_check PRIVATE mg_core)
mg_apply_flags(r7_stats_check)
# Chore C42: the pins hold the math runtime they were made with (pins/crt.json). core.r7_stats_python_math (was
# core.r7_stats_portable_math: the values come from the C runtime's erfc/exp/log, so they are not portable) is bit-exact
# on the pinned runtime and within 4 ULP on another (docs/lab/paper/v2/reproduction-rules.md section 2a).
foreach(_r7 IN ITEMS python_math python_rng draw_order)
    add_test(NAME core.r7_stats_${_r7} COMMAND mg_core_tests r7_stats_check ${_r7} "${CMAKE_CURRENT_SOURCE_DIR}/r6/stats/r7/pins")
    set_tests_properties(core.r7_stats_${_r7} PROPERTIES PASS_REGULAR_EXPRESSION "r7_stats_${_r7}: OK" TIMEOUT 300)
endforeach()
# Planted: a forged runtime takes the 4 ULP path and says so (against the pins of the runtime that computes the values,
# a runtime pin set where one exists, chore C48-2); a large-x erfc pin 5 ULP off fails on any runtime.
add_test(NAME core.r7_stats_python_math_forged_crt COMMAND mg_core_tests r7_stats_check python_math
         "${CMAKE_CURRENT_SOURCE_DIR}/r6/stats/r7/pins" --crt "ucrtbase 0.0.0.0")
set_tests_properties(core.r7_stats_python_math_forged_crt PROPERTIES
    PASS_REGULAR_EXPRESSION "CRT differs from pins: ucrtbase 0\\.0\\.0\\.0 vs [a-z]"
    FAIL_REGULAR_EXPRESSION "MISMATCH;checks failed" TIMEOUT 300)
add_test(NAME core.r7_stats_python_math_planted_5ulp COMMAND mg_core_tests r7_stats_check python_math
         "${CMAKE_CURRENT_SOURCE_DIR}/r6/stats/r7/pins" --crt "ucrtbase 0.0.0.0" --plant erfc5)
set_tests_properties(core.r7_stats_python_math_planted_5ulp PROPERTIES
    PASS_REGULAR_EXPRESSION "MISMATCH erfc\\(17.33\\) = .* \\(5 ULP\\)" TIMEOUT 300)
# MG-899: the paired methods against the MG-721 reference files
add_test(NAME core.r7_stats_paired COMMAND mg_core_tests r7_stats_check paired "${CMAKE_CURRENT_SOURCE_DIR}/r6/stats/reference")
set_tests_properties(core.r7_stats_paired PROPERTIES PASS_REGULAR_EXPRESSION "r7_stats_paired: OK" TIMEOUT 300)
# MG-900: the proportion functions against the reference files exact_mcnemar, exact_binomial, fisher_exact, rule_of_three
# and wilson_ci, plus the Python-integer conversions (round half to even, subnormal division, OverflowError).
add_test(NAME core.r7_stats_proportion COMMAND mg_core_tests r7_stats_check proportion "${CMAKE_CURRENT_SOURCE_DIR}/r6/stats/reference")
set_tests_properties(core.r7_stats_proportion PROPERTIES PASS_REGULAR_EXPRESSION "r7_stats_proportion: OK" TIMEOUT 300)
add_test(NAME core.r7_stats_association COMMAND mg_core_tests r7_stats_check association "${CMAKE_CURRENT_SOURCE_DIR}/r6/stats/reference")
set_tests_properties(core.r7_stats_association PROPERTIES PASS_REGULAR_EXPRESSION "r7_stats_association: OK" TIMEOUT 300)
add_test(NAME core.r7_stats_adjust COMMAND mg_core_tests r7_stats_check adjust "${CMAKE_CURRENT_SOURCE_DIR}/r6/stats/reference")
set_tests_properties(core.r7_stats_adjust PROPERTIES PASS_REGULAR_EXPRESSION "r7_stats_adjust: OK" TIMEOUT 300)
add_test(NAME core.r7_stats_bootstrap COMMAND mg_core_tests r7_stats_check bootstrap "${CMAKE_CURRENT_SOURCE_DIR}/r6/stats/reference")
set_tests_properties(core.r7_stats_bootstrap PROPERTIES PASS_REGULAR_EXPRESSION "r7_stats_bootstrap: OK" TIMEOUT 300)
# MG-903: power, MDE, design analysis and entry sizing against stats.py pins (tests/r6/stats/r7/pins/power.json) and the
# power_reference.json cases under the test_power.py tolerances
add_test(NAME core.r7_stats_power COMMAND mg_core_tests r7_stats_check power "${CMAKE_CURRENT_SOURCE_DIR}/r6/stats/r7/pins"
         "${CMAKE_CURRENT_SOURCE_DIR}/r6/stats/power_reference.json")
set_tests_properties(core.r7_stats_power PROPERTIES PASS_REGULAR_EXPRESSION "r7_stats_power: OK" TIMEOUT 600)
# MG-904: specification curves and SVGs against stats.py pins (pins/multiverse.json), planted labels and the hand-built
# baseline tables (tests/r6/stats/r7/data/multiverse-baseline-*.json)
add_test(NAME core.r7_stats_multiverse COMMAND mg_core_tests r7_stats_check multiverse "${CMAKE_CURRENT_SOURCE_DIR}/r6/stats/r7/pins"
         "${CMAKE_CURRENT_SOURCE_DIR}/r6/stats/multiverse_reference.json" "${CMAKE_CURRENT_SOURCE_DIR}/r6/stats/r7/data")
set_tests_properties(core.r7_stats_multiverse PROPERTIES PASS_REGULAR_EXPRESSION "r7_stats_multiverse: OK" TIMEOUT 600)
# MG-905: the 20 method ids against their reference files with the C++ functions, planted failures in a copy of the
# reference folder, and the full coverage simulation equal to tests/r6/stats/cluster_bootstrap_coverage.json
add_test(NAME core.r7_stats_validate COMMAND mg_core_tests r7_stats_check validate "${CMAKE_CURRENT_SOURCE_DIR}/r6/stats/reference"
         "${CMAKE_CURRENT_SOURCE_DIR}/r6/stats/cluster_bootstrap_coverage.json" "${CMAKE_CURRENT_BINARY_DIR}")
set_tests_properties(core.r7_stats_validate PROPERTIES PASS_REGULAR_EXPRESSION "r7_stats_validate: OK" TIMEOUT 900)
# Chore C48-2 (per-runtime pins, lead decision 2026-12-07): every runtime pin set under tests/fixtures/runtime-pins has
# every decision identical to the Windows pins and expected files (floating values within 4 ULP or 1e-12 relative,
# reported), with planted decision changes reported. Committed files only, so it runs on every platform.
add_test(NAME core.r7_stats_runtime_pins COMMAND mg_core_tests r7_stats_check runtime_pins "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r7_stats_runtime_pins PROPERTIES PASS_REGULAR_EXPRESSION "r7_stats_runtime_pins: OK" TIMEOUT 300)

# Chore C42 (g): the OK line alone never passes an r7 stats test; a MISMATCH or failed-checks line fails it.
foreach(_r7 IN ITEMS python_math python_rng draw_order paired proportion association adjust bootstrap power multiverse validate runtime_pins)
    set_tests_properties(core.r7_stats_${_r7} PROPERTIES FAIL_REGULAR_EXPRESSION "MISMATCH;checks failed")
endforeach()
# Chore C48-2: on a runtime whose pin set was recorded without the pins' CPython (no stats.py oracle pins), the oracle
# comparisons print "<test>: Not Run (runtime pin set ...)" and are skipped, never passed or compared with the Windows pins.
foreach(_r7 IN ITEMS python_math python_rng power multiverse python_math_forged_crt python_math_planted_5ulp)
    set_tests_properties(core.r7_stats_${_r7} PROPERTIES SKIP_REGULAR_EXPRESSION "r7_stats_[a-z_]+: Not Run \\(runtime pin set")
endforeach()

# MG-660 (R6-047): Qt-free privacy checks. core.r6_tool_result_redaction: planted secrets in tool answers and earlier
# tool-call inputs never reach the recorded payload (JSON credential fields, third-party keys, cap, musical text kept).
# core.r6_loopback_bind_check: non-loopback resolution or listening address warns and requires consent; relay hosts are
# flagged (fixed observations, no network; every preset incl. core-only).
foreach(_r6 IN ITEMS tool_result_redaction loopback_bind)
    mg_test_program(mg_core_tests r6_${_r6}_check core_standalone/r6_${_r6}_check.cpp)
    target_link_libraries(r6_${_r6}_check PRIVATE mg_core)
    mg_apply_flags(r6_${_r6}_check)
endforeach()
add_test(NAME core.r6_tool_result_redaction COMMAND mg_core_tests r6_tool_result_redaction_check)
set_tests_properties(core.r6_tool_result_redaction PROPERTIES PASS_REGULAR_EXPRESSION "r6_tool_result_redaction_check: OK")
# MG-1364 (CAP-0078): AC-3 is MG-660's check under the ledger's name; AC-4 the tempo and mood words kept by brief redaction.
add_test(NAME backlog.cap_0078.ac03_redact_cap_tool_result_sent_provider COMMAND mg_core_tests r6_tool_result_redaction_check)
set_tests_properties(backlog.cap_0078.ac03_redact_cap_tool_result_sent_provider PROPERTIES PASS_REGULAR_EXPRESSION "r6_tool_result_redaction_check: OK")
mg_test_program(mg_core_tests payload_guard_check ai/privacy/payload_guard_check.cpp)
target_link_libraries(payload_guard_check PRIVATE mg_core)
mg_apply_flags(payload_guard_check)
add_test(NAME backlog.cap_0078.ac04_redact_personal_term_brief_keeping_i COMMAND mg_core_tests payload_guard_check brief)
set_tests_properties(backlog.cap_0078.ac04_redact_personal_term_brief_keeping_i PROPERTIES
                     PASS_REGULAR_EXPRESSION "payload_guard_check: OK \\(brief\\)" TIMEOUT 300)
# MG-4717 (FR-011): with track names shared, a cut sent name is cut only after the person's policy; no fragment is sent.
mg_test_program(mg_core_tests mg4717_shared_name_cut_check ai/privacy/mg4717_shared_name_cut_check.cpp)
target_link_libraries(mg4717_shared_name_cut_check PRIVATE mg_core)
mg_apply_flags(mg4717_shared_name_cut_check)
add_test(NAME core.mg4717_shared_name_cut COMMAND mg_core_tests mg4717_shared_name_cut_check)
# MG-4717 (FR-012, ruling 505): the program's own field, tool and schema names are never replaced by a personal word.
mg_test_program(mg_core_tests mg4717_own_names_check ai/privacy/mg4717_own_names_check.cpp)
target_link_libraries(mg4717_own_names_check PRIVATE mg_mcp)
mg_apply_flags(mg4717_own_names_check)
add_test(NAME core.mg4717_own_names COMMAND mg_core_tests mg4717_own_names_check)
set_tests_properties(core.mg4717_own_names PROPERTIES PASS_REGULAR_EXPRESSION "mg4717_own_names_check: OK" TIMEOUT 300)
# MG-4315: the answers of song_check_draft and song_propose_change name a track by its sent name.
mg_test_program(mg_core_tests tool_answer_track_names_check ai/privacy/tool_answer_track_names_check.cpp)
target_link_libraries(tool_answer_track_names_check PRIVATE mg_mcp)
mg_apply_flags(tool_answer_track_names_check)
add_test(NAME core.tool_answer_track_names COMMAND mg_core_tests tool_answer_track_names_check)
set_tests_properties(core.tool_answer_track_names PROPERTIES PASS_REGULAR_EXPRESSION "tool_answer_track_names_check: OK" TIMEOUT 300)
# MG-4315: roles, critique rounds and marked regions send no track name when names are withheld.
mg_test_program(mg_core_tests withheld_names_routes_check ai/privacy/withheld_names_routes_check.cpp)
target_link_libraries(withheld_names_routes_check PRIVATE mg_core)
mg_apply_flags(withheld_names_routes_check)
add_test(NAME core.withheld_names_routes COMMAND mg_core_tests withheld_names_routes_check)
set_tests_properties(core.withheld_names_routes PROPERTIES PASS_REGULAR_EXPRESSION "withheld_names_routes_check: OK" TIMEOUT 300)
set_tests_properties(core.mg4717_shared_name_cut PROPERTIES PASS_REGULAR_EXPRESSION "mg4717_shared_name_cut_check: OK" TIMEOUT 120)
# MG-5320: private values inside JSON text, at the edges of an escape.
mg_test_program(mg_core_tests mg5320_json_text_check ai/privacy/mg5320_json_text_check.cpp)
target_link_libraries(mg5320_json_text_check PRIVATE mg_core)
mg_apply_flags(mg5320_json_text_check)
add_test(NAME core.mg5320_json_text COMMAND mg_core_tests mg5320_json_text_check)
set_tests_properties(core.mg5320_json_text PROPERTIES PASS_REGULAR_EXPRESSION "mg5320_json_text_check: OK" TIMEOUT 120)
add_test(NAME core.r6_loopback_bind_check COMMAND mg_core_tests r6_loopback_bind_check)
set_tests_properties(core.r6_loopback_bind_check PROPERTIES PASS_REGULAR_EXPRESSION "r6_loopback_bind_check: OK")

# MG-658: direct tests for the album plan requirements that RP-173 found without one (Qt-free, every preset; sources
# and fixtures under tests/r6/hardening and tests/fixtures/r6/hardening). Each test was shown to fail on a planted
# defect (.autonomy/evidence/MG-658/planted-defects.md).
set(_mg658 "${CMAKE_CURRENT_SOURCE_DIR}/r6/hardening")
set(_mg658_fx "${MG_FIXTURE_DIR}/r6/hardening")
mg_test_program(mg_core_tests r6_lead_rule_idempotent_check r6/hardening/lead_rule_idempotent_check.cpp)
target_link_libraries(r6_lead_rule_idempotent_check PRIVATE mg_core)
mg_apply_flags(r6_lead_rule_idempotent_check)
add_test(NAME core.lead_rule_idempotent COMMAND mg_core_tests r6_lead_rule_idempotent_check "${_mg658_fx}/lead_rule.mgl")
set_tests_properties(core.lead_rule_idempotent PROPERTIES PASS_REGULAR_EXPRESSION "r6_lead_rule_idempotent_check: OK" TIMEOUT 120)
mg_test_program(mg_core_tests r6_judge_mock_label_check r6/hardening/judge_mock_label_check.cpp)
target_link_libraries(r6_judge_mock_label_check PRIVATE mg_core)
mg_apply_flags(r6_judge_mock_label_check)
add_test(NAME core.judge_mock_label_everywhere COMMAND mg_core_tests r6_judge_mock_label_check "${MG_FIXTURE_DIR}/judge")
set_tests_properties(core.judge_mock_label_everywhere PROPERTIES PASS_REGULAR_EXPRESSION "r6_judge_mock_label_check: OK" TIMEOUT 120)
mg_test_program(mg_core_tests r6_theme_recurrence_ka_check r6/hardening/theme_recurrence_ka_check.cpp)
target_link_libraries(r6_theme_recurrence_ka_check PRIVATE mg_core)
mg_apply_flags(r6_theme_recurrence_ka_check)
add_test(NAME core.theme_recurrence_known_answers COMMAND mg_core_tests r6_theme_recurrence_ka_check "${_mg658_fx}/theme_recurrence.json")
set_tests_properties(core.theme_recurrence_known_answers PROPERTIES PASS_REGULAR_EXPRESSION "r6_theme_recurrence_ka_check: OK" TIMEOUT 120)
mg_test_program(mg_core_tests r6_metric_expressive_ka_check r6/hardening/metric_expressive_ka_check.cpp)
target_link_libraries(r6_metric_expressive_ka_check PRIVATE mg_core)
mg_apply_flags(r6_metric_expressive_ka_check)
add_test(NAME core.r6_metric_expressive_known_answers COMMAND mg_core_tests r6_metric_expressive_ka_check "${_mg658_fx}/expressive_known_answers.json")
set_tests_properties(core.r6_metric_expressive_known_answers PROPERTIES PASS_REGULAR_EXPRESSION "r6_metric_expressive_ka_check: OK" TIMEOUT 120)
mg_test_program(mg_core_tests r6_metric_groove_ka_check r6/hardening/metric_groove_ka_check.cpp)
target_link_libraries(r6_metric_groove_ka_check PRIVATE mg_core)
mg_apply_flags(r6_metric_groove_ka_check)
add_test(NAME core.r6_metric_groove_known_answers COMMAND mg_core_tests r6_metric_groove_ka_check "${_mg658_fx}/groove_known_answers.json")
set_tests_properties(core.r6_metric_groove_known_answers PROPERTIES PASS_REGULAR_EXPRESSION "r6_metric_groove_ka_check: OK" TIMEOUT 120)

# Chore (research finding arXiv 2609.18526, LM Studio prompt log): Qt-free check core.lmstudio_prompt_log. The local
# server notice says LM Studio may keep its own prompt log that MidiGenesis's settings do not cover; the read-only probe
# of fixture http-server-config.json files reports logSensitiveData on/off, missing/unreadable/unparsable -> unknown, and
# leaves bytes, mtime and the folder unchanged (every preset incl. core-only).
mg_test_program(mg_core_tests lmstudio_prompt_log_check core_standalone/lmstudio_prompt_log_check.cpp)
target_link_libraries(lmstudio_prompt_log_check PRIVATE mg_core)
mg_apply_flags(lmstudio_prompt_log_check)
add_test(NAME core.lmstudio_prompt_log COMMAND mg_core_tests lmstudio_prompt_log_check "${MG_FIXTURE_DIR}")
set_tests_properties(core.lmstudio_prompt_log PROPERTIES PASS_REGULAR_EXPRESSION "lmstudio_prompt_log_check: OK")

# Chore RP-178 (bug audit F3-03, F3-05, opportunity OPP-14): Qt-free SMF export fidelity (SMF export version 3).
# core.smf_modal_key_signature: a mode is written with its parent scale's signature plus an mg:key text event and
# re-imports as the same mode; core.smf_bank_select_order: bank select precedes the program change, no spurious program
# 0, imported program kept; core.smf_declared_meta: no invented key signature or 120 qpm tempo for songs that declare
# none, declared key and tempo round-trip exactly (every preset incl. core-only).
mg_test_program(mg_core_tests smf_export_fidelity_check core_standalone/smf_export_fidelity_check.cpp)
target_link_libraries(smf_export_fidelity_check PRIVATE mg_core)
mg_apply_flags(smf_export_fidelity_check)
add_test(NAME core.smf_modal_key_signature COMMAND mg_core_tests smf_export_fidelity_check modal_key)
add_test(NAME core.smf_bank_select_order COMMAND mg_core_tests smf_export_fidelity_check bank_select)
add_test(NAME core.smf_declared_meta COMMAND mg_core_tests smf_export_fidelity_check declared_meta)
set_tests_properties(core.smf_modal_key_signature core.smf_bank_select_order core.smf_declared_meta
                     PROPERTIES PASS_REGULAR_EXPRESSION "smf_export_fidelity_check: [a-z_]+ OK")

# MG-832 (plan item 256, RP-178 F5-01/F5-03): provider cancel is per request; a late ok role answer is kept with its tokens and
# cost. Scripted providers only (tests/r6/provider_cancel), Qt-free, every preset, no network, 0 USD.
foreach(_r6 IN ITEMS cancel_is_per_request role_late_answer_kept)
    mg_test_program(mg_core_tests r6_${_r6}_check r6/provider_cancel/${_r6}_check.cpp)
    target_link_libraries(r6_${_r6}_check PRIVATE mg_core)
    mg_apply_flags(r6_${_r6}_check)
    add_test(NAME core.r6_${_r6} COMMAND mg_core_tests r6_${_r6}_check)
    set_tests_properties(core.r6_${_r6} PROPERTIES PASS_REGULAR_EXPRESSION "r6_${_r6}_check: OK" TIMEOUT 120)
endforeach()

# MG-4649: a role's tool loop keeps its time budget (budget.time before a turn at or over the loop's budget; replayed turns count no
# time; one late answer alone never stops a loop, MG-832). Scripted providers and an injected clock only, Qt-free, no network, 0 USD.
mg_test_program(mg_core_tests role_loop_time_check r6/provider_cancel/role_loop_time_check.cpp)
target_link_libraries(role_loop_time_check PRIVATE mg_mcp)
mg_apply_flags(role_loop_time_check)
foreach(_lt IN ITEMS over_budget_refused at_budget_refused under_budget_sent late_single_answer_kept default_budget no_time_set
                     staged_kept words replayed_no_time replay_only_never_refused clock_back saturating)
    add_test(NAME backlog.mg_4649.core_${_lt} COMMAND mg_core_tests role_loop_time_check ${_lt})
    set_tests_properties(backlog.mg_4649.core_${_lt} PROPERTIES PASS_REGULAR_EXPRESSION "role_loop_time_check: OK \\(${_lt}\\)" TIMEOUT 120)
endforeach()

# MG-833 (plan item 257, RP-178 F5-06): every role request is recorded in the song's provider ledger before it is sent (with the
# calling role); a save failure before sending sends nothing; an unrecorded answer is uncertain after recovery. Scripted
# providers only (tests/r6/spend_safety), Qt-free, every preset, no network, 0 USD.
mg_test_program(mg_core_tests r6_role_request_journalled_check r6/spend_safety/role_request_journalled_check.cpp)
target_link_libraries(r6_role_request_journalled_check PRIVATE mg_core)
mg_apply_flags(r6_role_request_journalled_check)
add_test(NAME core.r6_role_request_journalled COMMAND mg_core_tests r6_role_request_journalled_check)
set_tests_properties(core.r6_role_request_journalled PROPERTIES PASS_REGULAR_EXPRESSION "r6_role_request_journalled_check: OK" TIMEOUT 120)

# RP-179 C12-R1 (chore): the spend preflight is an estimate. core.budget_estimate_vs_recorded compares the preflight
# input estimate with the provider-reported input tokens of the MG-286 real Claude run (copies in tests/fixtures/r6/spend_safety/mg286) (documented tolerance
# +/-25 %, deviations reported) and rebuilds first requests with the bench code; core.budget_price_missing_admission:
# a billable request without a price is refused with budget.price_missing unless the person's recorded approval admits
# it. Committed files and scripted providers only: Qt-free, no network, 0 USD.
mg_test_program(mg_core_tests budget_estimate_vs_recorded_check r6/spend_safety/budget_estimate_vs_recorded_check.cpp)
target_link_libraries(budget_estimate_vs_recorded_check PRIVATE mg_core)
mg_apply_flags(budget_estimate_vs_recorded_check)
add_test(NAME core.budget_estimate_vs_recorded COMMAND mg_core_tests budget_estimate_vs_recorded_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.budget_estimate_vs_recorded PROPERTIES PASS_REGULAR_EXPRESSION "budget_estimate_vs_recorded_check: OK" TIMEOUT 120)
mg_test_program(mg_core_tests price_missing_admission_check r6/spend_safety/price_missing_admission_check.cpp)
target_link_libraries(price_missing_admission_check PRIVATE mg_core)
mg_apply_flags(price_missing_admission_check)
add_test(NAME core.budget_price_missing_admission COMMAND mg_core_tests price_missing_admission_check)
set_tests_properties(core.budget_price_missing_admission PROPERTIES PASS_REGULAR_EXPRESSION "price_missing_admission_check: OK" TIMEOUT 120)

# MG-834 (plan item 258, RP-178 F5-08): each composer-session proposal names its author (provider only when the proposal's
# content came from the provider's answer; offline engine; person) and the approval records it. Scripted mock provider,
# in-memory workspace, Qt-free, every preset, no network, 0 USD.
mg_test_program(mg_core_tests r6_approval_provenance_check r6/drafts_provenance/approval_provenance_check.cpp)
target_link_libraries(r6_approval_provenance_check PRIVATE mg_core)
mg_apply_flags(r6_approval_provenance_check)
add_test(NAME core.r6_approval_provenance COMMAND mg_core_tests r6_approval_provenance_check)
set_tests_properties(core.r6_approval_provenance PROPERTIES PASS_REGULAR_EXPRESSION "r6_approval_provenance_check: OK" TIMEOUT 300)
# MG-707: Qt-free metamorphic relation library (catalogue, declared-change check, channel 10 fixed, planted
# faults; full inverse round trip to byte-identical SMF over the plan item 004 songs and the constructed fixtures).
mg_test_program(mg_core_tests r6_metamorphic_transforms_check r6/metamorphic/transforms_check.cpp)
target_link_libraries(r6_metamorphic_transforms_check PRIVATE mg_core)
mg_apply_flags(r6_metamorphic_transforms_check)
add_test(NAME core.r6_metamorphic_transforms COMMAND mg_core_tests r6_metamorphic_transforms_check "${MG_FIXTURE_DIR}/r6/main/songs" "${CMAKE_CURRENT_SOURCE_DIR}/r6/metamorphic/fixtures")
set_tests_properties(core.r6_metamorphic_transforms PROPERTIES PASS_REGULAR_EXPRESSION "r6_metamorphic_transforms_check: OK")
mg_test_program(mg_core_tests r6_metamorphic_inverse_check r6/metamorphic/inverse_check.cpp)
target_link_libraries(r6_metamorphic_inverse_check PRIVATE mg_core)
mg_apply_flags(r6_metamorphic_inverse_check)
add_test(NAME core.r6_metamorphic_inverse COMMAND mg_core_tests r6_metamorphic_inverse_check "${MG_FIXTURE_DIR}/r6/main/songs" "${CMAKE_CURRENT_SOURCE_DIR}/r6/metamorphic/fixtures")
set_tests_properties(core.r6_metamorphic_inverse PROPERTIES PASS_REGULAR_EXPRESSION "r6_metamorphic_inverse_check: OK")
# MG-712: Qt-free relation declarations for every registered metric (registry size x 9 rows, planted defects,
# MG-287 tempo/velocity rows, card field, committed generated table tests/resources/generated/engineering/rounds/round6/metric-relations.md).
mg_test_program(mg_core_tests r6_metric_relation_declarations_check r6/metamorphic/relation_declarations_check.cpp)
target_link_libraries(r6_metric_relation_declarations_check PRIVATE mg_core)
mg_apply_flags(r6_metric_relation_declarations_check)
add_test(NAME core.r6_metric_relation_declarations COMMAND mg_core_tests r6_metric_relation_declarations_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_metric_relation_declarations PROPERTIES PASS_REGULAR_EXPRESSION "r6_metric_relation_declarations_check: OK")
# MG-733: Qt-free metric documentation cards (one complete card per registered metric, untested without a cited
# result, no quality reading, byte-identical renderings, result-file citations and refusals, committed pages under
# tests/resources/generated/engineering/rounds/round6/metric-cards/ current).
mg_test_program(mg_core_tests r6_metric_cards_check r6/metric_cards/metric_cards_check.cpp)
target_link_libraries(r6_metric_cards_check PRIVATE mg_core)
mg_apply_flags(r6_metric_cards_check)
add_test(NAME core.r6_metric_cards COMMAND mg_core_tests r6_metric_cards_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_metric_cards PROPERTIES PASS_REGULAR_EXPRESSION "r6_metric_cards_check: OK")
# MG-711: Qt-free property-based harness (seeded generator with size control, relation runner judged against
# the MG-712 declarations, greedy shrinker to a replayable MGL/SMF/JSON counterexample; committed planted-bug sample).
mg_test_program(mg_core_tests r6_property_harness_check r6/metamorphic/harness/harness_check.cpp)
target_link_libraries(r6_property_harness_check PRIVATE mg_core)
mg_apply_flags(r6_property_harness_check)
add_test(NAME core.r6_property_harness COMMAND mg_core_tests r6_property_harness_check)
set_tests_properties(core.r6_property_harness PROPERTIES PASS_REGULAR_EXPRESSION "r6_property_harness_check: OK" TIMEOUT 600)
mg_test_program(mg_core_tests r6_property_shrink_check r6/metamorphic/harness/shrink_check.cpp)
target_link_libraries(r6_property_shrink_check PRIVATE mg_core)
mg_apply_flags(r6_property_shrink_check)
add_test(NAME core.r6_property_shrink COMMAND mg_core_tests r6_property_shrink_check)
set_tests_properties(core.r6_property_shrink PROPERTIES PASS_REGULAR_EXPRESSION "r6_property_shrink_check: OK" TIMEOUT 600)
mg_test_program(mg_core_tests r6_property_planted_bug_check r6/metamorphic/harness/planted_bug_check.cpp)
target_link_libraries(r6_property_planted_bug_check PRIVATE mg_core)
mg_apply_flags(r6_property_planted_bug_check)
add_test(NAME core.r6_property_planted_bug COMMAND mg_core_tests r6_property_planted_bug_check "${CMAKE_CURRENT_SOURCE_DIR}/r6/metamorphic/harness/counterexamples")
set_tests_properties(core.r6_property_planted_bug PROPERTIES PASS_REGULAR_EXPRESSION "r6_property_planted_bug_check: OK" TIMEOUT 600)
# MG-715: component metamorphic suites; each compares its verdict table (holds / fails with counterexample /
# not_declared / not_checkable) with the recorded verdicts.json next to its check (`--write` regenerates it).
mg_test_program(mg_core_tests r6_mt_engines_check r6/metamorphic/engines/engines_check.cpp)
target_link_libraries(r6_mt_engines_check PRIVATE mg_core)
mg_apply_flags(r6_mt_engines_check)
add_test(NAME core.r6_mt_engines COMMAND mg_core_tests r6_mt_engines_check "${CMAKE_CURRENT_SOURCE_DIR}/r6/metamorphic/engines/verdicts.json")
set_tests_properties(core.r6_mt_engines PROPERTIES PASS_REGULAR_EXPRESSION "r6_mt_engines_check: OK" TIMEOUT 600)
mg_test_program(mg_core_tests r6_mt_analyzers_check r6/metamorphic/analyzers/analyzers_check.cpp)
target_link_libraries(r6_mt_analyzers_check PRIVATE mg_core)
mg_apply_flags(r6_mt_analyzers_check)
add_test(NAME core.r6_mt_analyzers COMMAND mg_core_tests r6_mt_analyzers_check "${MG_FIXTURE_DIR}/r6/main/songs" "${CMAKE_CURRENT_SOURCE_DIR}/r6/metamorphic/analyzers/verdicts.json")
set_tests_properties(core.r6_mt_analyzers PROPERTIES PASS_REGULAR_EXPRESSION "r6_mt_analyzers_check: OK" TIMEOUT 600)
mg_test_program(mg_core_tests r6_mt_export_check r6/metamorphic/export/export_check.cpp)
target_link_libraries(r6_mt_export_check PRIVATE mg_core)
mg_apply_flags(r6_mt_export_check)
add_test(NAME core.r6_mt_export COMMAND mg_core_tests r6_mt_export_check "${MG_FIXTURE_DIR}/r6/main/songs" "${CMAKE_CURRENT_SOURCE_DIR}/r6/metamorphic/export/verdicts.json")
set_tests_properties(core.r6_mt_export PROPERTIES PASS_REGULAR_EXPRESSION "r6_mt_export_check: OK" TIMEOUT 600)
# MG-2683: a whole composed song in two keys (paired fixtures, guitar range in both keys, whole verdict matrix).
mg_test_program(mg_core_tests r6_mt_song_check r6/metamorphic/song/song_check.cpp)
target_link_libraries(r6_mt_song_check PRIVATE mg_core)
mg_apply_flags(r6_mt_song_check)
add_test(NAME core.r6_mt_song COMMAND mg_core_tests r6_mt_song_check "${CMAKE_CURRENT_SOURCE_DIR}/r6/metamorphic/song/pairs.json" "${CMAKE_CURRENT_SOURCE_DIR}/r6/metamorphic/song/verdicts.json")
set_tests_properties(core.r6_mt_song PROPERTIES PASS_REGULAR_EXPRESSION "r6_mt_song_check: OK" TIMEOUT 600)
# MG-2939: minor mode on unseen minor plans through the A2 plan-to-MGL realisation (raised degrees only under the chords
# that ask for them, drones may read tonic-only, a reproducible seed-ranked pool, planted runs rejected).
mg_test_program(mg_core_tests r6_minor_mode_unseen_check r6/minor_mode/minor_mode_check.cpp)
target_link_libraries(r6_minor_mode_unseen_check PRIVATE mg_core)
mg_apply_flags(r6_minor_mode_unseen_check)
add_test(NAME core.r6_minor_mode_unseen COMMAND mg_core_tests r6_minor_mode_unseen_check "${CMAKE_CURRENT_SOURCE_DIR}/r6/minor_mode/plans.json")
set_tests_properties(core.r6_minor_mode_unseen PROPERTIES PASS_REGULAR_EXPRESSION "r6_minor_mode_unseen_check: OK" TIMEOUT 600)
# MG-717: graded construct planting classes of the one planting library (level set reproducible, level 0
# byte-identical, regenerated manifest equals tests/r6/metamorphic/levels/manifest.json; labels equal an independent
# recount; MG-287 degradation is the pitch_order level-5 preset).
mg_test_program(mg_core_tests r6_construct_levels_check r6/metamorphic/levels/construct_levels_check.cpp)
target_link_libraries(r6_construct_levels_check PRIVATE mg_core)
mg_apply_flags(r6_construct_levels_check)
add_test(NAME core.r6_construct_levels COMMAND mg_core_tests r6_construct_levels_check "${MG_FIXTURE_DIR}/r6/main/songs" "${CMAKE_CURRENT_SOURCE_DIR}/r6/metamorphic/levels-v2")
set_tests_properties(core.r6_construct_levels PROPERTIES PASS_REGULAR_EXPRESSION "r6_construct_levels_check: OK" TIMEOUT 600)
# MG-1875 core.r6_varied_repeat_levels: the varied-repeat plant at fixture fractions 0, 0.25, 0.5, 1; an independent
# recount equals the label (repeat_notes, varied_notes, achieved_fraction); a planted label defect is reported.
mg_test_program(mg_core_tests r6_varied_repeat_check r6/metamorphic/levels/varied_repeat_check.cpp)
target_link_libraries(r6_varied_repeat_check PRIVATE mg_core)
mg_apply_flags(r6_varied_repeat_check)
add_test(NAME core.r6_varied_repeat_levels COMMAND mg_core_tests r6_varied_repeat_check)
set_tests_properties(core.r6_varied_repeat_levels PROPERTIES PASS_REGULAR_EXPRESSION "r6_varied_repeat_check: OK" TIMEOUT 300)
mg_test_program(mg_core_tests r6_construct_labels_check r6/metamorphic/levels/construct_labels_check.cpp)
target_link_libraries(r6_construct_labels_check PRIVATE mg_core)
mg_apply_flags(r6_construct_labels_check)
add_test(NAME core.r6_construct_levels_labels COMMAND mg_core_tests r6_construct_labels_check "${MG_FIXTURE_DIR}/r6/main/songs")
set_tests_properties(core.r6_construct_levels_labels PROPERTIES PASS_REGULAR_EXPRESSION "r6_construct_labels_check: OK" TIMEOUT 600)
# MG-763: fault locator and failure taxonomy: the locator scored on the MG-681 seeded-fault answer key (exact
# code and location; unfaulted songs clean) and on the process-fault mock scripts (one code each, counts sum, unknown ->
# unclassified); the frozen taxonomy table vs the published contract table and its pinned hash. Offline, every preset.
mg_test_program(mg_core_tests r6_auto_fault_locator_check ${PROJECT_SOURCE_DIR}/tests/r6/autonomy/faults/fault_locator_check.cpp)
target_link_libraries(r6_auto_fault_locator_check PRIVATE mg_core)
mg_apply_flags(r6_auto_fault_locator_check)
add_test(NAME core.r6_auto_fault_locator COMMAND mg_core_tests r6_auto_fault_locator_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_auto_fault_locator PROPERTIES PASS_REGULAR_EXPRESSION "r6_auto_fault_locator_check: OK" TIMEOUT 600)
mg_test_program(mg_core_tests r6_auto_failure_taxonomy_check ${PROJECT_SOURCE_DIR}/tests/r6/autonomy/faults/failure_taxonomy_check.cpp)
target_link_libraries(r6_auto_failure_taxonomy_check PRIVATE mg_core)
mg_apply_flags(r6_auto_failure_taxonomy_check)
add_test(NAME core.r6_auto_failure_taxonomy COMMAND mg_core_tests r6_auto_failure_taxonomy_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_auto_failure_taxonomy PROPERTIES PASS_REGULAR_EXPRESSION "r6_auto_failure_taxonomy: OK" TIMEOUT 120)
# MG-768: the autonomous album loop (flow, stop rules, determinism; repair locality, held checks, locks).
mg_test_program(mg_core_tests r6_auto_album_loop_check ${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album/auto_album_loop_check.cpp)
target_link_libraries(r6_auto_album_loop_check PRIVATE mg_core)
mg_apply_flags(r6_auto_album_loop_check)
add_test(NAME core.r6_auto_album_loop COMMAND mg_core_tests r6_auto_album_loop_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_auto_album_loop PROPERTIES PASS_REGULAR_EXPRESSION "r6_auto_album_loop: OK" TIMEOUT 300)
# MG-4262: a track without a song is never named as one, on the app's way and in a run; warnings follow the repairs.
mg_test_program(mg_core_tests r6_album_missing_track_check ${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album/album_missing_track_check.cpp)
target_link_libraries(r6_album_missing_track_check PRIVATE mg_core)
mg_apply_flags(r6_album_missing_track_check)
add_test(NAME core.r6_album_missing_track COMMAND mg_core_tests r6_album_missing_track_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_album_missing_track PROPERTIES PASS_REGULAR_EXPRESSION "r6_album_missing_track: OK" TIMEOUT 300)
mg_test_program(mg_core_tests r6_auto_album_locality_check ${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album/auto_album_locality_check.cpp)
target_link_libraries(r6_auto_album_locality_check PRIVATE mg_core)
mg_apply_flags(r6_auto_album_locality_check)
add_test(NAME core.r6_auto_album_locality COMMAND mg_core_tests r6_auto_album_locality_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_auto_album_locality PROPERTIES PASS_REGULAR_EXPRESSION "r6_auto_album_locality: OK" TIMEOUT 300)
# MG-3016: each album repair names its fault and the album score before and after (entries against the decision log;
# three planted wrong entries rejected).
mg_test_program(mg_core_tests album_repair_report_check ${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album/album_repair_report_check.cpp)
target_link_libraries(album_repair_report_check PRIVATE mg_core)
mg_apply_flags(album_repair_report_check)
foreach(_case entries planted)
  add_test(NAME core.album_repair_report_${_case} COMMAND mg_core_tests album_repair_report_check "${PROJECT_SOURCE_DIR}" ${_case})
  set_tests_properties(core.album_repair_report_${_case} PROPERTIES PASS_REGULAR_EXPRESSION "album_repair_report ${_case}: OK" TIMEOUT 300)
endforeach()
# MG-3032: the album run's decision log names the run and the song ids in album order, its chain verifies; planted logs fail.
mg_test_program(mg_core_tests album_order_log_check ${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album/album_order_log_check.cpp)
target_link_libraries(album_order_log_check PRIVATE mg_core)
mg_apply_flags(album_order_log_check)
add_test(NAME core.album_order_log COMMAND mg_core_tests album_order_log_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.album_order_log PROPERTIES PASS_REGULAR_EXPRESSION "album_order_log_check: OK" TIMEOUT 300)
# MG-767: the studio CLI depends on mg_core, never the reverse (include scan over every MG_CORE_MODULES folder,
# planted include detected).
get_directory_property(_mg767_core_modules DIRECTORY "${PROJECT_SOURCE_DIR}/src" DEFINITION MG_CORE_MODULES)
mg_test_program(mg_core_tests r6_auto_dependency_direction_check ${PROJECT_SOURCE_DIR}/tests/r6/autonomy/cli/dependency_direction_check.cpp)
mg_apply_flags(r6_auto_dependency_direction_check)
add_test(NAME governance.r6_auto_dependency_direction COMMAND mg_core_tests r6_auto_dependency_direction_check "${PROJECT_SOURCE_DIR}"
         "${CMAKE_CURRENT_BINARY_DIR}/r6_auto_dependency_direction" ${_mg767_core_modules})
set_tests_properties(governance.r6_auto_dependency_direction PROPERTIES PASS_REGULAR_EXPRESSION "r6_auto_dependency_direction: OK" TIMEOUT 120)
# MG-723: rule-based critique statement splitter on the frozen MG-701 set (read through its manifest) and its
# recall on the real stored MG-672 critiques (named skip when the recorded sources are absent; report in the build tree).
mg_test_program(mg_core_tests r6_critique_splitter_check r6/critique/splitter/splitter_check.cpp)
target_link_libraries(r6_critique_splitter_check PRIVATE mg_core)
mg_apply_flags(r6_critique_splitter_check)
add_test(NAME core.r6_critique_splitter COMMAND mg_core_tests r6_critique_splitter_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_critique_splitter PROPERTIES PASS_REGULAR_EXPRESSION "r6_critique_splitter_check: OK")
mg_test_program(mg_core_tests r6_critique_splitter_real_recall_check r6/critique/splitter/real_recall_check.cpp)
target_link_libraries(r6_critique_splitter_real_recall_check PRIVATE mg_core)
mg_apply_flags(r6_critique_splitter_real_recall_check)
add_test(NAME core.r6_critique_splitter_real_recall COMMAND mg_core_tests r6_critique_splitter_real_recall_check
         "${PROJECT_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/r6_critique_splitter")
set_tests_properties(core.r6_critique_splitter_real_recall PROPERTIES
                     PASS_REGULAR_EXPRESSION "r6_critique_splitter_real_recall_check: OK")
# MG-741: critique fact matcher and support labeller: planted cases of every label, the frozen MG-701 set
# through its manifest (no constructed contradicted/unsupported statement labelled supported), byte identity and the
# committed first-run report tests/r6/critique/matcher/validation-report.json (report of each run in the build tree).
mg_test_program(mg_core_tests r6_critique_match_check r6/critique/matcher/matcher_check.cpp)
target_link_libraries(r6_critique_match_check PRIVATE mg_core)
mg_apply_flags(r6_critique_match_check)
add_test(NAME core.r6_critique_match COMMAND mg_core_tests r6_critique_match_check "${PROJECT_SOURCE_DIR}"
         "${CMAKE_BINARY_DIR}/r6_critique_match")
# RUN_SERIAL kept: its SC-005 timing budget (600 statements in 1 s) missed under parallel load on windows-ci (1.19 s at
# -j 4). Its files are only under its own folder r6_critique_match.
set_tests_properties(core.r6_critique_match PROPERTIES PASS_REGULAR_EXPRESSION "r6_critique_match_check: OK" RUN_SERIAL TRUE)
# MG-747: critique check and commentary guard: planted contradicted/unsupported statements marked and counted,
# supported text byte-identical, nothing removed; the critic's mock commentary and diff claims through the guard.
mg_test_program(mg_core_tests r6_commentary_guard_check r6/critique/check/guard_check.cpp)
target_link_libraries(r6_commentary_guard_check PRIVATE mg_core)
mg_apply_flags(r6_commentary_guard_check)
add_test(NAME core.r6_commentary_guard COMMAND mg_core_tests r6_commentary_guard_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_commentary_guard PROPERTIES PASS_REGULAR_EXPRESSION "r6_commentary_guard_check: OK")
# MG-748: counterfactual planted-fault critique harness: hand-built answer key scored exactly, frozen mapping
# table by sha256 (a changed table refused), every class and size planted twice byte-identically, skip reasons, arms
# offline or mock at 0 USD.
mg_test_program(mg_core_tests r6_critique_counterfactual_check r6/critique/counterfactual/counterfactual_check.cpp)
target_link_libraries(r6_critique_counterfactual_check PRIVATE mg_core)
mg_apply_flags(r6_critique_counterfactual_check)
add_test(NAME core.r6_critique_counterfactual COMMAND mg_core_tests r6_critique_counterfactual_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_critique_counterfactual PROPERTIES PASS_REGULAR_EXPRESSION "r6_critique_counterfactual_check: OK" TIMEOUT 900)
# MG-749: explanation consistency: constructed slice pairs scored exactly, repeat identity, no flips on identical
# scores, a constructed median shift flips its unchanged slice, mock statement maps stable over mock seeds.
mg_test_program(mg_core_tests r6_critique_consistency_check r6/critique/consistency/consistency_check.cpp)
target_link_libraries(r6_critique_consistency_check PRIVATE mg_core)
mg_apply_flags(r6_critique_consistency_check)
add_test(NAME core.r6_critique_consistency COMMAND mg_core_tests r6_critique_consistency_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_critique_consistency PROPERTIES PASS_REGULAR_EXPRESSION "r6_critique_consistency_check: OK" TIMEOUT 900)
# MG-883: per-run identifiers for pinned studio runs (pinned run ordinal and seed derivation, Qt-free).
mg_test_program(mg_core_tests ws_event_ids_per_run_check core_standalone/ws_event_ids_per_run_check.cpp)
target_link_libraries(ws_event_ids_per_run_check PRIVATE mg_core)
mg_apply_flags(ws_event_ids_per_run_check)
add_test(NAME core.ws_event_ids_per_run COMMAND mg_core_tests ws_event_ids_per_run_check)
set_tests_properties(core.ws_event_ids_per_run PROPERTIES PASS_REGULAR_EXPRESSION "ws_event_ids_per_run_check: OK" TIMEOUT 300)
# MG-879 (RP-178 F3-09): named warnings for implausible SMF values on import (limits, planted files, repository MIDI).
mg_test_program(mg_core_tests r6_smf_plausibility_check core_standalone/r6_smf_plausibility_check.cpp)
target_link_libraries(r6_smf_plausibility_check PRIVATE mg_core)
mg_apply_flags(r6_smf_plausibility_check)
add_test(NAME core.r6_smf_plausibility COMMAND mg_core_tests r6_smf_plausibility_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_smf_plausibility PROPERTIES PASS_REGULAR_EXPRESSION "r6_smf_plausibility_check: OK" TIMEOUT 600)
# MG-886 (MG-716 finding): the brief prose tempo reader reads "beats per minute", "tempo N" and the other common forms
# and names unusable tempo phrases (Qt-free).
mg_test_program(mg_core_tests r6_prose_tempo_units_check core_standalone/r6_prose_tempo_units_check.cpp)
target_link_libraries(r6_prose_tempo_units_check PRIVATE mg_core)
mg_apply_flags(r6_prose_tempo_units_check)
add_test(NAME core.r6_prose_tempo_units COMMAND mg_core_tests r6_prose_tempo_units_check)
set_tests_properties(core.r6_prose_tempo_units PROPERTIES PASS_REGULAR_EXPRESSION "r6_prose_tempo_units_check: OK" TIMEOUT 300)
# MG-703: album motif map with chance baseline (planted uses located by form, type, track, voice and bar;
# unrelated songs within the Poisson-binomial chance band, planted songs above it; golden map). Frozen plan item 004 songs;
# every preset incl. core-only.
foreach(_motifmap album_motif_map_check album_motif_chance_check)
  mg_test_program(mg_core_tests ${_motifmap} "${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album_motif/${_motifmap}.cpp")
  target_link_libraries(${_motifmap} PRIVATE mg_core)
  mg_apply_flags(${_motifmap})
endforeach()
add_test(NAME core.r6_album_motif_map COMMAND mg_core_tests album_motif_map_check "${MG_FIXTURE_DIR}" "${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album_motif")
add_test(NAME core.r6_album_motif_chance COMMAND mg_core_tests album_motif_chance_check "${MG_FIXTURE_DIR}")
set_tests_properties(core.r6_album_motif_map PROPERTIES PASS_REGULAR_EXPRESSION "album_motif_map_check: OK" TIMEOUT 600)
set_tests_properties(core.r6_album_motif_chance PROPERTIES PASS_REGULAR_EXPRESSION "album_motif_chance_check: OK" TIMEOUT 600)
# MG-2674 (extends MG-703): exact planted sites, exact/transposed/no recurrence, expected count and band from the per-song
# rates, whole artifact identical on repeat. Synthetic songs; every preset incl. core-only.
mg_test_program(mg_core_tests album_motif_exact_check "${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album_motif/album_motif_exact_check.cpp")
target_link_libraries(album_motif_exact_check PRIVATE mg_core)
mg_apply_flags(album_motif_exact_check)
add_test(NAME core.album_motif_map_exact_sites COMMAND mg_core_tests album_motif_exact_check)
set_tests_properties(core.album_motif_map_exact_sites PROPERTIES PASS_REGULAR_EXPRESSION "album_motif_exact_check: OK" TIMEOUT 600)
# MG-746: album near-duplicate guard with intended-reuse exemption (planted transposed, re-rhythmed,
# re-voiced and transplanted copies flagged on the right pair and span; unplanted frozen songs clear; declared bible
# motif uses masked). Frozen plan item 004 songs; every preset incl. core-only.
foreach(_dupguard album_dup_guard_check album_dup_mask_check album_dup_controls_check)
  mg_test_program(mg_core_tests ${_dupguard} "${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album_duplicates/${_dupguard}.cpp")
  target_link_libraries(${_dupguard} PRIVATE mg_core)
  mg_apply_flags(${_dupguard})
endforeach()
add_test(NAME core.r6_album_dup_guard COMMAND mg_core_tests album_dup_guard_check "${MG_FIXTURE_DIR}")
add_test(NAME core.r6_album_dup_mask COMMAND mg_core_tests album_dup_mask_check "${MG_FIXTURE_DIR}")
set_tests_properties(core.r6_album_dup_guard PROPERTIES PASS_REGULAR_EXPRESSION "album_dup_guard_check: OK" TIMEOUT 600)
set_tests_properties(core.r6_album_dup_mask PROPERTIES PASS_REGULAR_EXPRESSION "album_dup_mask_check: OK" TIMEOUT 600)
# MG-2704: the guard controls (palettes, baseline, planted-copy probes with miss rates, mask specificity; planted faults).
add_test(NAME core.album_dup_controls COMMAND mg_core_tests album_dup_controls_check "${MG_FIXTURE_DIR}")
set_tests_properties(core.album_dup_controls PROPERTIES PASS_REGULAR_EXPRESSION "album_dup_controls_check: OK" TIMEOUT 900)

# MG-4196: the guard's hints (contour-only pairs keep verdict flagged and get level worth_a_look; bent prime-form motif
# reprises are masked; other reports keep their bytes; `studio album duplicates` in process). Planted faults per case.
mg_test_program(mg_core_tests album_dup_hints_check "${PROJECT_SOURCE_DIR}/tests/r6/autonomy/album_duplicates/album_dup_hints_check.cpp")
target_link_libraries(album_dup_hints_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(album_dup_hints_check)
foreach(_hints_mode contour mode bent same studio)
    add_test(NAME core.album_dup_hints_${_hints_mode} COMMAND mg_core_tests album_dup_hints_check ${_hints_mode} "${MG_FIXTURE_DIR}"
             "${CMAKE_CURRENT_BINARY_DIR}/core_album_dup_hints_${_hints_mode}")
    set_tests_properties(core.album_dup_hints_${_hints_mode} PROPERTIES PASS_REGULAR_EXPRESSION "album_dup_hints_check: OK ${_hints_mode}" TIMEOUT 300)
endforeach()

# MG-917 (the platform plan G3): the studio smf event model against values pinned from the Python it replaces (synthetic and
# planted inputs only).
mg_test_program(mg_core_tests r7_smf_check ${PROJECT_SOURCE_DIR}/tests/cli/studio/smf/smf_check.cpp)
target_link_libraries(r7_smf_check PRIVATE mg_core)
mg_apply_flags(r7_smf_check)
# MG-3703: the all-metrics batch table (list/map parsing and table text; the cell-by-cell comparison with analyze --all
# runs from cli.metrics_batch).
mg_test_program(mg_core_tests metrics_batch_check ${PROJECT_SOURCE_DIR}/tests/cli/studio/metrics_batch/metrics_batch_check.cpp)
target_link_libraries(metrics_batch_check PRIVATE mg_core)
mg_apply_flags(metrics_batch_check)
add_test(NAME core.metrics_batch_units COMMAND mg_core_tests metrics_batch_check units)
set_tests_properties(core.metrics_batch_units PROPERTIES PASS_REGULAR_EXPRESSION "metrics_batch_check: OK" TIMEOUT 300)
# MG-3044: the lead-lookup state of every listed song (mapped, missing, no_match, invalid, not_looked_up) and two planted
# wrong reports (PF-1 no match shown as invalid, PF-2 missing counted as mapped).
add_test(NAME core.metrics_batch_lead_states
         COMMAND mg_core_tests metrics_batch_check lead_states "${CMAKE_CURRENT_BINARY_DIR}/mg3044_lead_states")
set_tests_properties(core.metrics_batch_lead_states PROPERTIES PASS_REGULAR_EXPRESSION "metrics_batch_check lead_states: OK" TIMEOUT 300)
add_test(NAME core.metrics_batch_lead_states_planted
         COMMAND mg_core_tests metrics_batch_check lead_states_planted "${CMAKE_CURRENT_BINARY_DIR}/mg3044_lead_states_planted")
set_tests_properties(core.metrics_batch_lead_states_planted PROPERTIES PASS_REGULAR_EXPRESSION "metrics_batch_check lead_states_planted: OK" TIMEOUT 300)
# MG-2998: the per-metric coverage report of a batch (counts, failure condition, top reason; four planted reports).
add_test(NAME backlog.mg_2998.ac01_eligible_missing_condition
         COMMAND mg_core_tests metrics_batch_check coverage-units "${CMAKE_CURRENT_BINARY_DIR}/mg2998_coverage_units")
set_tests_properties(backlog.mg_2998.ac01_eligible_missing_condition PROPERTIES PASS_REGULAR_EXPRESSION "metrics_batch_check: OK coverage-units" TIMEOUT 300)
add_test(NAME backlog.mg_2998.ac01_planted
         COMMAND mg_core_tests metrics_batch_check coverage-planted "${CMAKE_CURRENT_BINARY_DIR}/mg2998_coverage_planted")
set_tests_properties(backlog.mg_2998.ac01_planted PROPERTIES PASS_REGULAR_EXPRESSION "metrics_batch_check: OK coverage-planted [(]4 rejected[)]" TIMEOUT 300)
add_test(NAME backlog.mg_2998.sc03_time
         COMMAND mg_core_tests metrics_batch_check coverage-time "${CMAKE_CURRENT_BINARY_DIR}/mg2998_coverage_time")
set_tests_properties(backlog.mg_2998.sc03_time PROPERTIES PASS_REGULAR_EXPRESSION "metrics_batch_check: OK coverage-time" TIMEOUT 600)
# Full case names, written out for the property-check lookup of tests/fixtures/pins-manifest.json:
#   core.r7_smf_dump core.r7_smf_write
mg_param_tests(FAMILY smf NAME core.r7_smf_@CASE@ CASES dump write
    COMMAND mg_core_tests r7_smf_check @CASE@ "${PROJECT_SOURCE_DIR}/tests/fixtures/r7/smf/expected/core_oracle.json"
    PASS_REGULAR_EXPRESSION "r7_smf_check: OK" TIMEOUT 300)
# MG-913 (the platform plan G6): the corpus module against corpus.py outputs pinned on planted roots and a synthetic seal stand-in.
mg_test_program(mg_core_tests r7_corpus_check ${PROJECT_SOURCE_DIR}/tests/cli/studio/corpus/corpus_check.cpp)
target_link_libraries(r7_corpus_check PRIVATE mg_core)
mg_apply_flags(r7_corpus_check)
add_test(NAME core.r7_corpus COMMAND mg_core_tests r7_corpus_check corpus "${PROJECT_SOURCE_DIR}/tests/fixtures/r7/corpus" "${PROJECT_SOURCE_DIR}"
         "${CMAKE_CURRENT_BINARY_DIR}/r7_corpus_work")
add_test(NAME core.r7_corpus_taxonomy COMMAND mg_core_tests r7_corpus_check taxonomy "${PROJECT_SOURCE_DIR}/tests/fixtures/r7/corpus")
set_tests_properties(core.r7_corpus core.r7_corpus_taxonomy PROPERTIES PASS_REGULAR_EXPRESSION "r7_corpus_check: OK" TIMEOUT 300)

# MG-918 (the platform plan G3): the plan-text rewrites of studio mgl ablate and plan set against texts pinned from E02/E03
# (development, synthetic and planted plans only).
mg_test_program(mg_core_tests r7_plan_check ${PROJECT_SOURCE_DIR}/tests/cli/studio/plan/check/plan_check.cpp)
target_link_libraries(r7_plan_check PRIVATE mg_core)
mg_apply_flags(r7_plan_check)
add_test(NAME core.r7_mgl_ablate COMMAND mg_core_tests r7_plan_check ablate "${PROJECT_SOURCE_DIR}/tests/fixtures/r7/plan/expected/oracle.json" "${PROJECT_SOURCE_DIR}")
add_test(NAME core.r7_plan_set COMMAND mg_core_tests r7_plan_check set "${PROJECT_SOURCE_DIR}/tests/fixtures/r7/plan/expected/oracle.json" "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r7_mgl_ablate core.r7_plan_set PROPERTIES PASS_REGULAR_EXPRESSION "r7_plan_check: OK" TIMEOUT 300)

# MG-919 (the platform plan G3): the E59 controls, E64 perturbations (with the random.Random port) and the E02 swap against values
# pinned from the Python (real-studio development songs and synthetic songs only).
mg_test_program(mg_core_tests r7_lab_check ${PROJECT_SOURCE_DIR}/tests/cli/studio/lab/check/lab_check.cpp)
target_link_libraries(r7_lab_check PRIVATE mg_core)
mg_apply_flags(r7_lab_check)
# Full case names, written out for the property-check lookup of tests/fixtures/pins-manifest.json:
#   core.r7_lab_control core.r7_lab_perturb
mg_param_tests(FAMILY lab NAME core.r7_lab_@CASE@ CASES control perturb
    COMMAND mg_core_tests r7_lab_check @CASE@ "${PROJECT_SOURCE_DIR}/tests/fixtures/r7/lab/expected/oracle.json"
            "${PROJECT_SOURCE_DIR}"
    PASS_REGULAR_EXPRESSION "r7_lab_check: OK" TIMEOUT 300)
# MG-986 (the platform plan L2): the platform seam (include/midigenesis/core/platform.h) on the host against the per-platform
# contract, and the campaign runner on the seam with its Windows outputs pinned byte-identical (dev fixture
# campaign_small.json; pins from the unchanged base build). Qt-free; every preset incl. core-only.
foreach(_r7seam r7_platform_seam_check r7_campaign_identity_check)
  mg_test_program(mg_core_tests ${_r7seam} core_standalone/${_r7seam}.cpp)
  target_link_libraries(${_r7seam} PRIVATE mg_core)
  mg_apply_flags(${_r7seam})
endforeach()
add_test(NAME core.r7_platform_seam COMMAND mg_core_tests r7_platform_seam_check)
set_tests_properties(core.r7_platform_seam PROPERTIES PASS_REGULAR_EXPRESSION "r7_platform_seam_check: OK" TIMEOUT 300 RESOURCE_LOCK r7_platform_seam)
# MG-2777: the ledger's test names over the seam check (one fixed lock name and folder, so never at the same time).
# ac01/ac04 macOS seam bodies (memory, load, processor name, file lock): proven on macOS CI; Windows and Linux run the
# same check on their own bodies. ac02/ac05 SQLite special names refused by the no-follow open: proven on macOS CI,
# the same refusal checked on every platform.
foreach(_ac ac01 ac02 ac04 ac05)
  add_test(NAME backlog.r8_504.${_ac} COMMAND mg_core_tests r7_platform_seam_check)
  set_tests_properties(backlog.r8_504.${_ac} PROPERTIES PASS_REGULAR_EXPRESSION "r7_platform_seam_check: OK" TIMEOUT 300 RESOURCE_LOCK r7_platform_seam)
endforeach()
# MG-5233: off Windows the named process lock lies in one folder per user, whatever TMPDIR says (Windows: a mutex without a folder).
if(NOT WIN32)
  mg_test_program(mg_core_tests posix_lock_folder_check core_standalone/posix_lock_folder_check.cpp)
  target_link_libraries(posix_lock_folder_check PRIVATE mg_core)
  mg_apply_flags(posix_lock_folder_check)
  add_test(NAME core.posix_lock_folder COMMAND mg_core_tests posix_lock_folder_check)
  set_tests_properties(core.posix_lock_folder PROPERTIES PASS_REGULAR_EXPRESSION "posix_lock_folder_check: OK" TIMEOUT 300)
  # MG-5242: is the process that a record names by its id and start time still alive?
  mg_test_program(mg_core_tests process_life_check core_standalone/process_life_check.cpp)
  target_link_libraries(process_life_check PRIVATE mg_core)
  mg_apply_flags(process_life_check)
  add_test(NAME core.process_life COMMAND mg_core_tests process_life_check)
  set_tests_properties(core.process_life PROPERTIES PASS_REGULAR_EXPRESSION "process_life_check: OK" TIMEOUT 60)
endif()
# MG-1200 (FR-018): runCommand from 4 threads at once, each child with its own working directory and environment value;
# this process's current directory and environment stay unchanged. Qt-free; every preset incl. core-only.
mg_test_program(mg_core_tests platform_run_command_threads core_standalone/platform_run_command_threads.cpp)
target_link_libraries(platform_run_command_threads PRIVATE mg_core)
mg_apply_flags(platform_run_command_threads)
add_test(NAME core.platform_run_command_threads COMMAND mg_core_tests platform_run_command_threads)
set_tests_properties(core.platform_run_command_threads PROPERTIES
    PASS_REGULAR_EXPRESSION "platform_run_command_threads: OK" TIMEOUT 300)
add_test(NAME core.r7_campaign_identity COMMAND mg_core_tests r7_campaign_identity_check "${MG_FIXTURE_DIR}"
  "${CMAKE_CURRENT_BINARY_DIR}/r7_campaign_identity_work")
set_tests_properties(core.r7_campaign_identity PROPERTIES PASS_REGULAR_EXPRESSION "r7_campaign_identity_check: OK" TIMEOUT 600)
# MG-984 (the platform plan L1): portable-source scan of mg_core part 1 (src/core, midi, mgl, theory, export and their headers:
# no Windows header, MSVC-only construct, Microsoft CRT name or unlisted platform macro; every checked standard name
# has its header) with a planted self-test, plus the Windows dev-fixture output pins. A review aid: the Linux build
# itself is first run by MG-993.
mg_test_program(mg_core_tests r7_linux_build_check core_standalone/r7_linux_build_check.cpp)
target_link_libraries(r7_linux_build_check PRIVATE mg_core)
mg_apply_flags(r7_linux_build_check)
add_test(NAME core.r7_linux_build_part1 COMMAND mg_core_tests r7_linux_build_check part1 "${PROJECT_SOURCE_DIR}" "${MG_FIXTURE_DIR}")
set_tests_properties(core.r7_linux_build_part1 PROPERTIES PASS_REGULAR_EXPRESSION "r7_linux_build_check: OK" TIMEOUT 300)
# MG-985 (the platform plan L1): the same scan over mg_core part 2 (generators, analysis, evolution, composer; empty allowlist),
# and the cross-platform note identity: notes and identity hashes of the 5 genre dev fixtures x 2 seeds x 2 engine arms
# pinned from the Windows Release build before any part 2 edit, compared on every platform (Linux first by MG-993).
add_test(NAME core.r7_linux_build_part2 COMMAND mg_core_tests r7_linux_build_check part2 "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r7_linux_build_part2 PROPERTIES PASS_REGULAR_EXPRESSION "r7_linux_build_check: OK" TIMEOUT 300)
mg_test_program(mg_core_tests r7_note_identity_check core_standalone/r7_note_identity_check.cpp)
target_link_libraries(r7_note_identity_check PRIVATE mg_core)
mg_apply_flags(r7_note_identity_check)
add_test(NAME core.r7_note_identity COMMAND mg_core_tests r7_note_identity_check "${MG_FIXTURE_DIR}" "${CMAKE_BINARY_DIR}/note_identity/receipt.tsv")
set_tests_properties(core.r7_note_identity PROPERTIES PASS_REGULAR_EXPRESSION "r7_note_identity_check: OK" TIMEOUT 600)
# MG-1733 (CAP-0270 AC-4): the same check (now with the written MIDI file hash per cell) under its acceptance name; no
# receipt argument, so only core.r7_note_identity writes the receipt. Windows CI and the macOS core job run every core test;
# the Linux CI identity step names it.
add_test(NAME backlog.cap_0270.ac04_same_midi_hashes_three_platforms COMMAND mg_core_tests r7_note_identity_check "${MG_FIXTURE_DIR}")
set_tests_properties(backlog.cap_0270.ac04_same_midi_hashes_three_platforms PROPERTIES
                     PASS_REGULAR_EXPRESSION "r7_note_identity_check: OK" TIMEOUT 600)
# MG-1023 (the refactor plan F08-1): error registry, canonical exit-code table and its subsets, ASCII string helpers and (when the
# evidence tool is built) the helper-error boundary mappings of mg_evidence and mg_repo_check. Every preset.
mg_test_program(mg_core_tests util_errors_text_check "${CMAKE_CURRENT_LIST_DIR}/util/errors_text_check.cpp")
target_link_libraries(util_errors_text_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(util_errors_text_check)
add_test(NAME core.util_errors COMMAND mg_core_tests util_errors_text_check errors)
add_test(NAME core.util_text COMMAND mg_core_tests util_errors_text_check text)
add_test(NAME core.util_exit_table_agree COMMAND mg_core_tests util_errors_text_check exit_table_agree)
set_tests_properties(core.util_errors core.util_text core.util_exit_table_agree
                     PROPERTIES PASS_REGULAR_EXPRESSION "errors_text_check: OK")
if(TARGET mg_evidence_lib)
    target_compile_definitions(util_errors_text_check PRIVATE MG_UTIL_WITH_TOOLS)
    target_include_directories(util_errors_text_check PRIVATE "${PROJECT_SOURCE_DIR}/tools/evidence"
                                                              "${PROJECT_SOURCE_DIR}/tools/repo_check")
    add_test(NAME core.util_error_boundaries COMMAND mg_core_tests util_errors_text_check error_boundaries)
    set_tests_properties(core.util_error_boundaries PROPERTIES PASS_REGULAR_EXPRESSION "errors_text_check: OK")
endif()
# MG-1032 (the refactor plan F10-b): simple ids by explicit ASCII grammar (no regex), malformed registrations refused (holdout
# hash record, MCP summary URIs and prompt arguments), prompt minimization without regex, retained schema-pattern regex
# bounded. Every preset.
mg_test_program(mg_core_tests util_simple_id_check "${CMAKE_CURRENT_LIST_DIR}/util/simple_id_check.cpp")
target_link_libraries(util_simple_id_check PRIVATE mg_core)
mg_apply_flags(util_simple_id_check)
add_test(NAME core.util_simple_id COMMAND mg_core_tests util_simple_id_check)
set_tests_properties(core.util_simple_id PROPERTIES PASS_REGULAR_EXPRESSION "util_simple_id_check: OK")
mg_test_program(mg_core_tests mg1032_registration_check core_standalone/mg1032_registration_check.cpp)
target_link_libraries(mg1032_registration_check PRIVATE mg_mcp mg_core)
mg_apply_flags(mg1032_registration_check)
add_test(NAME core.mg1032_registration COMMAND mg_core_tests mg1032_registration_check)
set_tests_properties(core.mg1032_registration PROPERTIES PASS_REGULAR_EXPRESSION "mg1032_registration_check: OK")
mg_test_program(mg_core_tests prompt_minimization_parity_check core_standalone/prompt_minimization_parity_check.cpp)
target_link_libraries(prompt_minimization_parity_check PRIVATE mg_core)
mg_apply_flags(prompt_minimization_parity_check)
add_test(NAME core.prompt_minimization_parity COMMAND mg_core_tests prompt_minimization_parity_check)
set_tests_properties(core.prompt_minimization_parity PROPERTIES PASS_REGULAR_EXPRESSION "prompt_minimization_parity_check: OK" TIMEOUT 600)
mg_test_program(mg_core_tests mg1032_schema_bounds_check core_standalone/mg1032_schema_bounds_check.cpp)
target_link_libraries(mg1032_schema_bounds_check PRIVATE mg_core)
mg_apply_flags(mg1032_schema_bounds_check)
add_test(NAME core.mg1032_schema_bounds COMMAND mg_core_tests mg1032_schema_bounds_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.mg1032_schema_bounds PROPERTIES PASS_REGULAR_EXPRESSION "mg1032_schema_bounds_check: OK" TIMEOUT 600)
# MG-1024 (the refactor plan F08-2): JSON integers exact or refused, strict UTF-8, stable order, one float spelling. Every preset.
mg_test_program(mg_core_tests util_json_precision_check "${CMAKE_CURRENT_LIST_DIR}/util/json_precision_check.cpp")
target_link_libraries(util_json_precision_check PRIVATE mg_core)
mg_apply_flags(util_json_precision_check)
if(EXISTS "${PROJECT_SOURCE_DIR}/tools/repo_check/helpers/py_json.h")
    target_compile_definitions(util_json_precision_check PRIVATE MG_UTIL_WITH_REPO_CHECK)
    target_include_directories(util_json_precision_check PRIVATE "${PROJECT_SOURCE_DIR}/tools/repo_check")
endif()
add_test(NAME core.util_json_int COMMAND mg_core_tests util_json_precision_check int)
add_test(NAME core.util_json_utf8 COMMAND mg_core_tests util_json_precision_check utf8)
add_test(NAME core.util_json_order COMMAND mg_core_tests util_json_precision_check order)
add_test(NAME core.util_float_repr COMMAND mg_core_tests util_json_precision_check float_repr)
set_tests_properties(core.util_json_int core.util_json_utf8 core.util_json_order core.util_float_repr
                     PROPERTIES PASS_REGULAR_EXPRESSION "json_precision_check: OK")
# MG-1026 (the refactor plan F08-4): SHA-256 published vectors (memory and streamed), the 300 MiB streamed golden, read failures,
# CRC-32 and FNV-1a check values. Every preset.
mg_test_program(mg_core_tests util_hash_check "${CMAKE_CURRENT_LIST_DIR}/util/hash_check.cpp")
target_link_libraries(util_hash_check PRIVATE mg_core)
mg_apply_flags(util_hash_check)
set(MG_UTIL_HASH_WORK "${CMAKE_CURRENT_BINARY_DIR}/util_hash")
add_test(NAME core.util_hash_vectors COMMAND mg_core_tests util_hash_check vectors "${MG_UTIL_HASH_WORK}/vectors")
add_test(NAME core.util_hash_large_file COMMAND mg_core_tests util_hash_check large "${MG_UTIL_HASH_WORK}/large")
add_test(NAME core.util_hash_errors COMMAND mg_core_tests util_hash_check errors "${MG_UTIL_HASH_WORK}/errors")
add_test(NAME core.util_crc_fnv COMMAND mg_core_tests util_hash_check crc_fnv)
set_tests_properties(core.util_hash_vectors core.util_hash_large_file core.util_hash_errors core.util_crc_fnv
                     PROPERTIES PASS_REGULAR_EXPRESSION "hash_check: OK")
# Not RUN_SERIAL: its 300 MiB file is written and removed in its own work folder util_hash/large; nothing is timed.

# MG-1025 (the refactor plan F08-4, AC02): shared atomic writer, bounded reader and path helpers. The kill case starts the
# runner again (its own argv[0]) as a child through the test harness, which kills it before the replace.
mg_test_program(mg_core_tests util_file_io_check "${CMAKE_CURRENT_LIST_DIR}/util/file_io_check.cpp")
target_link_libraries(util_file_io_check PRIVATE mg_core mg_test_harness)
mg_apply_flags(util_file_io_check)
set(MG_UTIL_FILE_IO_WORK "${CMAKE_CURRENT_BINARY_DIR}/util_file_io")
add_test(NAME core.util_save_atomic_faults COMMAND mg_core_tests util_file_io_check faults "${MG_UTIL_FILE_IO_WORK}/faults")
add_test(NAME core.util_save_atomic_kill COMMAND mg_core_tests util_file_io_check kill "${MG_UTIL_FILE_IO_WORK}/kill")
add_test(NAME core.util_replace_file COMMAND mg_core_tests util_file_io_check replace "${MG_UTIL_FILE_IO_WORK}/replace")  # MG-1282
add_test(NAME core.util_place_new_file COMMAND mg_core_tests util_file_io_check place "${MG_UTIL_FILE_IO_WORK}/place")  # MG-1282
add_test(NAME core.util_save_atomic_race COMMAND mg_core_tests util_file_io_check race "${MG_UTIL_FILE_IO_WORK}/race")
add_test(NAME core.util_read_limited COMMAND mg_core_tests util_file_io_check read "${MG_UTIL_FILE_IO_WORK}/read")
add_test(NAME core.util_paths COMMAND mg_core_tests util_file_io_check paths "${MG_UTIL_FILE_IO_WORK}/paths")
add_test(NAME core.util_midi_export_digest COMMAND mg_core_tests util_file_io_check midi_digest "${MG_UTIL_FILE_IO_WORK}/midi_digest")  # MG-1025 FR-013
set_tests_properties(core.util_save_atomic_faults core.util_save_atomic_kill core.util_save_atomic_race
                     core.util_replace_file core.util_place_new_file core.util_read_limited core.util_paths core.util_midi_export_digest PROPERTIES PASS_REGULAR_EXPRESSION "file_io_check: OK")
# MG-4754, MG-4755, MG-4759: output names compared with every spelling, and a set of files written together or not at all.
mg_test_program(mg_core_tests output_files_check "${CMAKE_CURRENT_LIST_DIR}/util/output_files_check.cpp")
target_link_libraries(output_files_check PRIVATE mg_core)
mg_apply_flags(output_files_check)
add_test(NAME core.output_files COMMAND mg_core_tests output_files_check "${CMAKE_CURRENT_BINARY_DIR}/output_files")
set_tests_properties(core.output_files PROPERTIES PASS_REGULAR_EXPRESSION "output_files_check: OK")
# MG-4870: a number typed as an option is read whole or refused.
mg_test_program(mg_core_tests option_number_check "${CMAKE_CURRENT_LIST_DIR}/util/option_number_check.cpp")
target_link_libraries(option_number_check PRIVATE mg_core)
mg_apply_flags(option_number_check)
add_test(NAME core.option_number COMMAND mg_core_tests option_number_check)
set_tests_properties(core.option_number PROPERTIES PASS_REGULAR_EXPRESSION "option_number_check: OK")
# MG-4144: does a command line ask for help?
mg_test_program(mg_core_tests help_request_check core_standalone/help_request_check.cpp)
target_link_libraries(help_request_check PRIVATE mg_core)
mg_apply_flags(help_request_check)
add_test(NAME core.help_request COMMAND mg_core_tests help_request_check)
set_tests_properties(core.help_request PROPERTIES PASS_REGULAR_EXPRESSION "help_request_check: OK")
# MG-3838: the macOS full flush (with the planted fsync-only save rejected) and a write stopped by a file size limit;
# Windows prints that each is skipped, Linux checks plain fsync only. The macOS proof needs a Mac run.
add_test(NAME core.util_save_full_flush COMMAND mg_core_tests util_file_io_check full_flush "${MG_UTIL_FILE_IO_WORK}/full_flush")
add_test(NAME core.util_save_cut_off COMMAND mg_core_tests util_file_io_check cut_off "${MG_UTIL_FILE_IO_WORK}/cut_off")
add_test(NAME core.util_save_clears_stopped_saves COMMAND mg_core_tests util_file_io_check leftovers "${MG_UTIL_FILE_IO_WORK}/leftovers")  # MG-4970
add_test(NAME core.util_save_long_name COMMAND mg_core_tests util_file_io_check long_name "${MG_UTIL_FILE_IO_WORK}/long_name")  # MG-4970 FR-006
add_test(NAME core.util_save_beside_damaged_name COMMAND mg_core_tests util_file_io_check damaged_name "${MG_UTIL_FILE_IO_WORK}/damaged_name")  # MG-4970 FR-004
add_test(NAME core.util_save_to_damaged_name COMMAND mg_core_tests util_file_io_check damaged_target "${MG_UTIL_FILE_IO_WORK}/damaged_target")  # MG-4970 FR-007
set_tests_properties(core.util_save_full_flush core.util_save_cut_off core.util_save_clears_stopped_saves core.util_save_long_name core.util_save_beside_damaged_name core.util_save_to_damaged_name PROPERTIES PASS_REGULAR_EXPRESSION "file_io_check: OK")
# MG-4721 FR-012 (Mac run at 723199c306, ALB-084): removeFolderWhole refuses a link written with a trailing separator.
add_test(NAME core.util_remove_folder_link COMMAND mg_core_tests util_file_io_check remove_folder_link "${MG_UTIL_FILE_IO_WORK}/remove_folder_link")
set_tests_properties(core.util_remove_folder_link PROPERTIES PASS_REGULAR_EXPRESSION "file_io_check: OK")
# Not RUN_SERIAL: each kill case works in its own folder (util_file_io/kill, util_file_io/replace) and its child blocks
# forever before the replace until it is killed (pauseBeforeReplace), so load only delays it within the 30 s waits.
set_tests_properties(core.util_save_atomic_kill core.util_replace_file PROPERTIES TIMEOUT 120)
# MG-1027 (the refactor plan F08-5, AC04): the bounded child run of the platform seam (mg::platform::runBounded) and its JSON
# form, against a separate test child (standard library only, no product code) so the modes are the same everywhere.
add_executable(mg_test_bounded_child "${CMAKE_CURRENT_LIST_DIR}/util/bounded_child.cpp")
mg_apply_flags(mg_test_bounded_child)
mg_test_program(mg_core_tests util_bounded_run_check "${CMAKE_CURRENT_LIST_DIR}/util/bounded_run_check.cpp")
target_link_libraries(util_bounded_run_check PRIVATE mg_core)
mg_apply_flags(util_bounded_run_check)
set(MG_UTIL_BOUNDED_WORK "${CMAKE_CURRENT_BINARY_DIR}/util_bounded")
foreach(_case exit timeout json cap start_failed args)
    add_test(NAME core.util_run_bounded_${_case}
             COMMAND mg_core_tests util_bounded_run_check ${_case} $<TARGET_FILE:mg_test_bounded_child>
                     "${MG_UTIL_BOUNDED_WORK}/${_case}")
    set_tests_properties(core.util_run_bounded_${_case} PROPERTIES PASS_REGULAR_EXPRESSION "bounded_run_check: OK"
                         TIMEOUT 300)
endforeach()
# MG-1151: the own-PID seam (processStartTime, stopRecordedProcess, BoundedOptions::onStarted) on the MG-1027 test child.
mg_test_program(mg_core_tests util_platform_process_check "${CMAKE_CURRENT_LIST_DIR}/util/platform_process_check.cpp")
target_link_libraries(util_platform_process_check PRIVATE mg_core)
mg_apply_flags(util_platform_process_check)
add_test(NAME core.platform_process_start_time COMMAND mg_core_tests util_platform_process_check start_time
                 $<TARGET_FILE:mg_test_bounded_child> "${CMAKE_CURRENT_BINARY_DIR}/util_platform_process/start_time")
add_test(NAME core.platform_stop_recorded COMMAND mg_core_tests util_platform_process_check stop
                 $<TARGET_FILE:mg_test_bounded_child> "${CMAKE_CURRENT_BINARY_DIR}/util_platform_process/stop")
set_tests_properties(core.platform_process_start_time core.platform_stop_recorded PROPERTIES
                     PASS_REGULAR_EXPRESSION "platform_process_check: OK" TIMEOUT 300)
# MG-1079 amendment 003: one durable budget journal (offline, 0 sends). Its own executable, because the race, crash and
# lock cases start copies of it as child processes.
add_executable(mg_budget_journal_check "${PROJECT_SOURCE_DIR}/tests/ai/budget/budget_journal_check.cpp")
target_link_libraries(mg_budget_journal_check PRIVATE mg_core)
mg_apply_flags(mg_budget_journal_check)
add_test(NAME core.budget_journal_faults COMMAND mg_budget_journal_check --self $<TARGET_FILE:mg_budget_journal_check>
                 --work "${CMAKE_CURRENT_BINARY_DIR}/budget_journal_faults")
# Not RUN_SERIAL: every case uses its own journal under its own --work folder, and the named process lock is derived
# from that journal path; the lock waits are 30 s (default) and a 5 s live holder against a 200 ms wait.
set_tests_properties(core.budget_journal_faults PROPERTIES PASS_REGULAR_EXPRESSION "budget_journal_check: OK"
                     TIMEOUT 900)
# MG-4774: two programs never lose a line in a shared log. Starts copies of itself; its own work folder, 0 sends.
mg_test_program(mg_core_tests shared_log_check core_standalone/shared_log_check.cpp)
target_link_libraries(shared_log_check PRIVATE mg_core)
mg_apply_flags(shared_log_check)
add_test(NAME core.shared_log COMMAND mg_core_tests shared_log_check run $<TARGET_FILE:mg_core_tests> "${CMAKE_CURRENT_BINARY_DIR}/shared_log")
set_tests_properties(core.shared_log PROPERTIES PASS_REGULAR_EXPRESSION "shared_log_check: OK" TIMEOUT 600)
# MG-4916: event log, progress list and selection with a second writer (copies of the test program are the other programs).
mg_test_program(mg_core_tests second_writers_check core_standalone/second_writers_check.cpp)
target_link_libraries(second_writers_check PRIVATE mg_core)
mg_apply_flags(second_writers_check)
add_test(NAME core.second_writers COMMAND mg_core_tests second_writers_check run $<TARGET_FILE:mg_core_tests> "${CMAKE_CURRENT_BINARY_DIR}/second_writers")
set_tests_properties(core.second_writers PROPERTIES PASS_REGULAR_EXPRESSION "second_writers_check: OK" TIMEOUT 600)
# MG-4903: which kept answers of Claude Code are listed, and what each is called; synthetic folders only.
mg_test_program(mg_core_tests cli_kept_replies_check core_standalone/cli_kept_replies_check.cpp)
target_link_libraries(cli_kept_replies_check PRIVATE mg_core)
mg_apply_flags(cli_kept_replies_check)
add_test(NAME core.cli_kept_replies COMMAND mg_core_tests cli_kept_replies_check "${CMAKE_CURRENT_BINARY_DIR}/cli_kept_replies")
set_tests_properties(core.cli_kept_replies PROPERTIES PASS_REGULAR_EXPRESSION "cli_kept_replies_check: OK" TIMEOUT 120)
# MG-3655: the Claude API route for the AI verbs (scripted mock only, 0 network): consent, journal reservation, open and
# closed call records, pinned key (a key ring refused), spend refusal stops, no resend, busy, never pooled with the CLI.
# MG-5240: what is booked for a request without a complete usage, in the window limit, the verb limit, the key limit and the
# request's cost record. Every part has a temporary folder of its own.
mg_test_program(mg_core_tests cost_counts_enough_check core_standalone/cost_counts_enough_check.cpp)
target_link_libraries(cost_counts_enough_check PRIVATE mg_core)
mg_apply_flags(cost_counts_enough_check)
foreach(_part cost_without_usage cost_record_clock)
    add_test(NAME core.mg5240_${_part} COMMAND mg_core_tests api_verb_route_check ${_part})
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/mg5240_${_part}_temp")
    set_tests_properties(core.mg5240_${_part} PROPERTIES PASS_REGULAR_EXPRESSION "api_verb_route_check: OK \\(${_part}\\)" TIMEOUT 300 ENVIRONMENT
        "TEMP=${CMAKE_CURRENT_BINARY_DIR}/mg5240_${_part}_temp;TMP=${CMAKE_CURRENT_BINARY_DIR}/mg5240_${_part}_temp;TMPDIR=${CMAKE_CURRENT_BINARY_DIR}/mg5240_${_part}_temp")
endforeach()
# MG-5231: the answer is stored, and an answer line written, before the settle and the closing line.
add_test(NAME core.mg5231_answer_stored_first COMMAND mg_core_tests api_verb_route_check answer_stored_first)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/mg5231_temp")
set_tests_properties(core.mg5231_answer_stored_first PROPERTIES PASS_REGULAR_EXPRESSION "api_verb_route_check: OK \\(answer_stored_first\\)" TIMEOUT 300
    ENVIRONMENT "TEMP=${CMAKE_CURRENT_BINARY_DIR}/mg5231_temp;TMP=${CMAKE_CURRENT_BINARY_DIR}/mg5231_temp;TMPDIR=${CMAKE_CURRENT_BINARY_DIR}/mg5231_temp")
add_test(NAME core.mg5268_other_model COMMAND mg_core_tests cost_counts_enough_check other_model)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/mg5268_temp")
set_tests_properties(core.mg5268_other_model PROPERTIES PASS_REGULAR_EXPRESSION "cost_counts_enough_check: OK other_model" TIMEOUT 300 ENVIRONMENT
    "TEMP=${CMAKE_CURRENT_BINARY_DIR}/mg5268_temp;TMP=${CMAKE_CURRENT_BINARY_DIR}/mg5268_temp;TMPDIR=${CMAKE_CURRENT_BINARY_DIR}/mg5268_temp")
foreach(_part endings limits estimate)
    add_test(NAME core.mg5240_${_part} COMMAND mg_core_tests cost_counts_enough_check ${_part})
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/mg5240_${_part}_temp")
    set_tests_properties(core.mg5240_${_part} PROPERTIES PASS_REGULAR_EXPRESSION "cost_counts_enough_check: OK ${_part}" TIMEOUT 300 ENVIRONMENT
        "TEMP=${CMAKE_CURRENT_BINARY_DIR}/mg5240_${_part}_temp;TMP=${CMAKE_CURRENT_BINARY_DIR}/mg5240_${_part}_temp;TMPDIR=${CMAKE_CURRENT_BINARY_DIR}/mg5240_${_part}_temp")
endforeach()
mg_test_program(mg_core_tests api_verb_route_check ai/budget/api_verb_route_check.cpp)
target_link_libraries(api_verb_route_check PRIVATE mg_core)
mg_apply_flags(api_verb_route_check)
add_test(NAME core.api_verb_route COMMAND mg_core_tests api_verb_route_check all)
# Not RUN_SERIAL: its only shared thing was the fixed folder %TEMP%/mg_api_verb_route_<case>; TEMP, TMP and TMPDIR now
# point at its own folder in the build tree (scripted mock provider only, no port, no timing).
set(MG_API_VERB_ROUTE_TEMP "${CMAKE_CURRENT_BINARY_DIR}/api_verb_route_temp")
file(MAKE_DIRECTORY "${MG_API_VERB_ROUTE_TEMP}")
set_tests_properties(core.api_verb_route PROPERTIES PASS_REGULAR_EXPRESSION "api_verb_route_check: OK" TIMEOUT 300
                     ENVIRONMENT "TEMP=${MG_API_VERB_ROUTE_TEMP};TMP=${MG_API_VERB_ROUTE_TEMP};TMPDIR=${MG_API_VERB_ROUTE_TEMP}")
# MG-1364 (CAP-0078 AC-1): an uncertain call is resent only with its saved key, only while open, only once.
add_test(NAME backlog.cap_0078.ac01_allow_keyed_resend_only_idempotency COMMAND mg_core_tests api_verb_route_check keyed_resend)
set_tests_properties(backlog.cap_0078.ac01_allow_keyed_resend_only_idempotency PROPERTIES
                     PASS_REGULAR_EXPRESSION "api_verb_route_check: OK \\(keyed_resend\\)" TIMEOUT 300
                     ENVIRONMENT "TEMP=${MG_API_VERB_ROUTE_TEMP};TMP=${MG_API_VERB_ROUTE_TEMP};TMPDIR=${MG_API_VERB_ROUTE_TEMP}")
# MG-4803: an answer that arrived and was not kept is read as such; the answer line, the notice's words.
add_test(NAME backlog.mg_4803.record COMMAND mg_core_tests api_verb_route_check answers)
set_tests_properties(backlog.mg_4803.record PROPERTIES PASS_REGULAR_EXPRESSION "api_verb_route_check: OK \\(answers\\)" TIMEOUT 300
                     ENVIRONMENT "TEMP=${MG_API_VERB_ROUTE_TEMP};TMP=${MG_API_VERB_ROUTE_TEMP};TMPDIR=${MG_API_VERB_ROUTE_TEMP}")
# MG-5277 (in MG-4803, ruling 495): an amount held for a request that never got its opening line is given back once at a song's
# opening, and only then; real stops of children of the runner.
add_test(NAME backlog.mg_5277.reserve_without_record COMMAND mg_core_tests api_verb_route_check reserve_without_record)
set_tests_properties(backlog.mg_5277.reserve_without_record PROPERTIES PASS_REGULAR_EXPRESSION "api_verb_route_check: OK \\(reserve_without_record\\)" TIMEOUT 300
                     ENVIRONMENT "TEMP=${MG_API_VERB_ROUTE_TEMP};TMP=${MG_API_VERB_ROUTE_TEMP};TMPDIR=${MG_API_VERB_ROUTE_TEMP}")
# MG-5306: a running studio stays marked as running for as long as it runs (its mark held by a thread that lives as long as the
# program), stray files in running/ don't stop a give-back, and a studio that marks itself removes ended studios' run files.
add_test(NAME backlog.mg_5306.running_mark COMMAND mg_core_tests api_verb_route_check running_mark)
set_tests_properties(backlog.mg_5306.running_mark PROPERTIES PASS_REGULAR_EXPRESSION "api_verb_route_check: OK \\(running_mark\\)" TIMEOUT 300
                     ENVIRONMENT "TEMP=${MG_API_VERB_ROUTE_TEMP};TMP=${MG_API_VERB_ROUTE_TEMP};TMPDIR=${MG_API_VERB_ROUTE_TEMP}")
# MG-5284: a stored paid answer is offered again until the person uses or discards it (route cases, Qt-free).
add_test(NAME backlog.mg_5284.request_facts COMMAND mg_core_tests api_verb_route_check request_facts)
set_tests_properties(backlog.mg_5284.request_facts PROPERTIES PASS_REGULAR_EXPRESSION "api_verb_route_check: OK \\(request_facts\\)" TIMEOUT 300
                     ENVIRONMENT "TEMP=${MG_API_VERB_ROUTE_TEMP};TMP=${MG_API_VERB_ROUTE_TEMP};TMPDIR=${MG_API_VERB_ROUTE_TEMP}")
add_test(NAME backlog.mg_5284.taken_state COMMAND mg_core_tests api_verb_route_check taken_state)
set_tests_properties(backlog.mg_5284.taken_state PROPERTIES PASS_REGULAR_EXPRESSION "api_verb_route_check: OK \\(taken_state\\)" TIMEOUT 300
                     ENVIRONMENT "TEMP=${MG_API_VERB_ROUTE_TEMP};TMP=${MG_API_VERB_ROUTE_TEMP};TMPDIR=${MG_API_VERB_ROUTE_TEMP}")
add_test(NAME backlog.mg_5284.taken_name_known COMMAND mg_core_tests api_verb_route_check taken_name_known)
set_tests_properties(backlog.mg_5284.taken_name_known PROPERTIES PASS_REGULAR_EXPRESSION "api_verb_route_check: OK \\(taken_name_known\\)" TIMEOUT 300
                     ENVIRONMENT "TEMP=${MG_API_VERB_ROUTE_TEMP};TMP=${MG_API_VERB_ROUTE_TEMP};TMPDIR=${MG_API_VERB_ROUTE_TEMP}")
add_test(NAME backlog.mg_5284.whole_after_cancel COMMAND mg_core_tests api_verb_route_check whole_after_cancel)
set_tests_properties(backlog.mg_5284.whole_after_cancel PROPERTIES PASS_REGULAR_EXPRESSION "api_verb_route_check: OK \\(whole_after_cancel\\)" TIMEOUT 300
                     ENVIRONMENT "TEMP=${MG_API_VERB_ROUTE_TEMP};TMP=${MG_API_VERB_ROUTE_TEMP};TMPDIR=${MG_API_VERB_ROUTE_TEMP}")
add_test(NAME backlog.mg_5284.new_song_answers COMMAND mg_core_tests api_verb_route_check new_song_answers)
set_tests_properties(backlog.mg_5284.new_song_answers PROPERTIES PASS_REGULAR_EXPRESSION "api_verb_route_check: OK \\(new_song_answers\\)" TIMEOUT 300
                     ENVIRONMENT "TEMP=${MG_API_VERB_ROUTE_TEMP};TMP=${MG_API_VERB_ROUTE_TEMP};TMPDIR=${MG_API_VERB_ROUTE_TEMP}")
add_test(NAME backlog.mg_5284.kept_line_open_list COMMAND mg_core_tests api_verb_route_check kept_line_open_list)
set_tests_properties(backlog.mg_5284.kept_line_open_list PROPERTIES PASS_REGULAR_EXPRESSION "api_verb_route_check: OK \\(kept_line_open_list\\)" TIMEOUT 300
                     ENVIRONMENT "TEMP=${MG_API_VERB_ROUTE_TEMP};TMP=${MG_API_VERB_ROUTE_TEMP};TMPDIR=${MG_API_VERB_ROUTE_TEMP}")
add_test(NAME backlog.mg_5284.taken_give_back COMMAND mg_core_tests api_verb_route_check taken_give_back)
set_tests_properties(backlog.mg_5284.taken_give_back PROPERTIES PASS_REGULAR_EXPRESSION "api_verb_route_check: OK \\(taken_give_back\\)" TIMEOUT 300
                     ENVIRONMENT "TEMP=${MG_API_VERB_ROUTE_TEMP};TMP=${MG_API_VERB_ROUTE_TEMP};TMPDIR=${MG_API_VERB_ROUTE_TEMP}")
# MG-3449: the send rights rule (material of a request, the check before any send, the record line, a failed write
# refused). Qt-free, no provider; its own work folder in the build tree.
mg_test_program(mg_core_tests send_rights_check ai/send_rights_check.cpp)
target_link_libraries(send_rights_check PRIVATE mg_core)
mg_apply_flags(send_rights_check)
add_test(NAME core.send_rights COMMAND mg_core_tests send_rights_check all "${CMAKE_CURRENT_BINARY_DIR}/send_rights_work")
set_tests_properties(core.send_rights PROPERTIES PASS_REGULAR_EXPRESSION "send_rights_check: OK" TIMEOUT 120)
# MG-3450: personal details in the Proof E sentence (made-up fixtures, counting mock transport, no provider).
mg_test_program(mg_core_tests brief_personal_check ai/brief_personal_check.cpp)
target_link_libraries(brief_personal_check PRIVATE mg_core)
mg_apply_flags(brief_personal_check)
add_test(NAME core.brief_personal COMMAND mg_core_tests brief_personal_check "${MG_FIXTURE_DIR}/brief_personal")
set_tests_properties(core.brief_personal PROPERTIES PASS_REGULAR_EXPRESSION "brief_personal_check: OK" TIMEOUT 120)
# MG-3662: the Claude Code usage reader's parser, arguments, due rule and log entry (planted reports only).
mg_test_program(mg_core_tests cli_usage_reader_check ai/cli_usage_reader_check.cpp)
target_link_libraries(cli_usage_reader_check PRIVATE mg_core)
mg_apply_flags(cli_usage_reader_check)
add_test(NAME core.cli_usage_reader COMMAND mg_core_tests cli_usage_reader_check all)
set_tests_properties(core.cli_usage_reader PROPERTIES PASS_REGULAR_EXPRESSION "cli_usage_reader_check: OK" TIMEOUT 120)
# MG-3774: the live-call guard rule (switch, planted stand-ins, refusal, usage-argument rule).
mg_test_program(mg_core_tests live_call_guard_check ai/live_call_guard_check.cpp)
target_link_libraries(live_call_guard_check PRIVATE mg_core)
mg_apply_flags(live_call_guard_check)
add_test(NAME core.live_call_guard COMMAND mg_core_tests live_call_guard_check all)
set_tests_properties(core.live_call_guard PROPERTIES PASS_REGULAR_EXPRESSION "live_call_guard_check: OK" TIMEOUT 120)
# MG-4741: with MG_NO_LIVE_CALLS=1 only test targets reach a stored key (the rule, the key-ring guard, the command-line host).
mg_test_program(mg_core_tests credential_guard_check ai/credential_guard_check.cpp)
target_link_libraries(credential_guard_check PRIVATE mg_core)
mg_apply_flags(credential_guard_check)
add_test(NAME core.credential_guard COMMAND mg_core_tests credential_guard_check "${PROJECT_SOURCE_DIR}/src/cli_ws/studio_host.cpp")
set_tests_properties(core.credential_guard PROPERTIES TIMEOUT 120)  # judged by its exit code
# MG-3665: the "ask for N songs" batch request parser (Qt-free).
mg_test_program(mg_core_tests factory_ask_check ai/factory_ask_check.cpp)
target_link_libraries(factory_ask_check PRIVATE mg_core)
mg_apply_flags(factory_ask_check)
add_test(NAME core.factory_ask COMMAND mg_core_tests factory_ask_check all)
set_tests_properties(core.factory_ask PROPERTIES PASS_REGULAR_EXPRESSION "factory_ask_check: OK" TIMEOUT 120)
# MG-1954: a tool argument cut off by the output limit gets its own code; tools withheld when the output budget is too
# small (scripted providers and fixed stream bytes; planted classifier revert must be caught).
mg_test_program(mg_core_tests toolloop_truncated_code_check ai/toolloop_truncated_code_check.cpp)
target_link_libraries(toolloop_truncated_code_check PRIVATE mg_core)
mg_apply_flags(toolloop_truncated_code_check)
add_test(NAME ai.toolloop_truncated_code COMMAND mg_core_tests toolloop_truncated_code_check)
set_tests_properties(ai.toolloop_truncated_code PROPERTIES PASS_REGULAR_EXPRESSION "toolloop_truncated_code_check: OK" TIMEOUT 120)
# MG-1293: a no-answer length stop states the reasoning share only when reported; no cause asserted otherwise (mocks only).
mg_test_program(mg_core_tests length_stop_reason_check ai/length_stop_reason_check.cpp)
target_link_libraries(length_stop_reason_check PRIVATE mg_core)
mg_apply_flags(length_stop_reason_check)
add_test(NAME backlog.cap_0007.ac01_length_stop_reasoning_breakdown COMMAND mg_core_tests length_stop_reason_check)
set_tests_properties(backlog.cap_0007.ac01_length_stop_reasoning_breakdown PROPERTIES PASS_REGULAR_EXPRESSION "length_stop_reason_check: OK" TIMEOUT 120)
# MG-1366: a reply without a word is a failure, is paid for and is not asked for again; a cut-off reply is nobody's answer.
mg_test_program(mg_core_tests empty_reply_check ai/empty_reply_check.cpp)
target_link_libraries(empty_reply_check PRIVATE mg_core)
mg_apply_flags(empty_reply_check)
add_test(NAME backlog.cap_0080.ac01_classify_empty_success_reply_failure COMMAND mg_core_tests empty_reply_check ac01)
add_test(NAME backlog.cap_0080.ac03_empty_or_truncated_success_replies_c COMMAND mg_core_tests empty_reply_check ac03)
set_tests_properties(backlog.cap_0080.ac01_classify_empty_success_reply_failure PROPERTIES PASS_REGULAR_EXPRESSION "empty_reply_check ac01: OK" TIMEOUT 120)
set_tests_properties(backlog.cap_0080.ac03_empty_or_truncated_success_replies_c PROPERTIES PASS_REGULAR_EXPRESSION "empty_reply_check ac03: OK" TIMEOUT 120)
# MG-1289: the failure notice opens the handoff; Offline moves only unfinished tasks and the song finishes (scripted, Qt-free).
mg_test_program(mg_core_tests notice_handoff_offline_check core_standalone/notice_handoff_offline_check.cpp)
target_link_libraries(notice_handoff_offline_check PRIVATE mg_core)
mg_apply_flags(notice_handoff_offline_check)
add_test(NAME backlog.cap_0003.ac01_fail_middle_role_handoff_offline COMMAND mg_core_tests notice_handoff_offline_check)
set_tests_properties(backlog.cap_0003.ac01_fail_middle_role_handoff_offline PROPERTIES PASS_REGULAR_EXPRESSION "notice_handoff_offline_check: OK" TIMEOUT 120)
# MG-1295: release-to-commit and Undo timed separately on notes1m, note multiset restored; slow store/Undo plants.
mg_test_program(mg_core_tests commit_undo_bench_check core_standalone/commit_undo_bench_check.cpp)
target_link_libraries(commit_undo_bench_check PRIVATE mg_core)
mg_apply_flags(commit_undo_bench_check)
add_test(NAME backlog.cap_0009.ac01_measure_commit_undo_million_notes COMMAND mg_core_tests commit_undo_bench_check)
# RUN_SERIAL kept: release-to-commit and Undo times are checked against their budgets in optimized builds.
set_tests_properties(backlog.cap_0009.ac01_measure_commit_undo_million_notes PROPERTIES PASS_REGULAR_EXPRESSION "commit_undo_bench_check: OK" TIMEOUT 900 RUN_SERIAL TRUE)
# MG-1296: whole-song zoom on the piano roll: cold/warm raster frames timed through drawing, click identity against
# the drawn rectangles; density-hit, deferred-draw and LOD-grid plants (Qt-free).
mg_test_program(mg_core_tests whole_song_bench_check core_standalone/whole_song_bench_check.cpp)
target_link_libraries(whole_song_bench_check PRIVATE mg_core)
mg_apply_flags(whole_song_bench_check)
add_test(NAME backlog.cap_0010.ac01_whole_song_zoom_hits COMMAND mg_core_tests whole_song_bench_check ac01)
set_tests_properties(backlog.cap_0010.ac01_whole_song_zoom_hits PROPERTIES PASS_REGULAR_EXPRESSION "whole_song_bench_check: OK" TIMEOUT 600)
# RUN_SERIAL kept on ac02 and ac03: they time raster frames (p95 and the 33 ms target, enforced in optimized builds) and
# compare the timing of two renderers.
add_test(NAME backlog.cap_0010.ac02_stress_scene_p95 COMMAND mg_core_tests whole_song_bench_check ac02)
set_tests_properties(backlog.cap_0010.ac02_stress_scene_p95 PROPERTIES PASS_REGULAR_EXPRESSION "whole_song_bench_check: OK" TIMEOUT 900 RUN_SERIAL TRUE)
add_test(NAME backlog.cap_0010.ac03_forced_raster_click_identity COMMAND mg_core_tests whole_song_bench_check ac03)
set_tests_properties(backlog.cap_0010.ac03_forced_raster_click_identity PROPERTIES PASS_REGULAR_EXPRESSION "whole_song_bench_check: OK" TIMEOUT 900 RUN_SERIAL TRUE)
# MG-1327: the whole-song bench with the proposal hatching timed present and absent, and notes and marks that start
# off screen checked against a plain geometric reference in 16 scrolled windows; start-only culling plant (Qt-free).
# RUN_SERIAL: it times raster frames of the 100,000-note song.
mg_test_program(mg_core_tests whole_song_crossing_check core_standalone/whole_song_crossing_check.cpp)
target_link_libraries(whole_song_crossing_check PRIVATE mg_core)
mg_apply_flags(whole_song_crossing_check)
add_test(NAME backlog.cap_0041.ac01_whole_song_hatching_crossing_notes COMMAND mg_core_tests whole_song_crossing_check)
set_tests_properties(backlog.cap_0041.ac01_whole_song_hatching_crossing_notes PROPERTIES PASS_REGULAR_EXPRESSION "whole_song_crossing_check: OK" TIMEOUT 900 RUN_SERIAL TRUE)
# MG-3082 (RR16-0007): five p95 values on notes100k are printed; the gate fails only above 100 ms in all five (ruling 571: a
# loaded machine). The 33 ms promise is proven by `whole_song_bench_check rr16_alone`, run by hand with nothing else running.
add_test(NAME backlog.rr16_0007.ac01_notes100k_p95_required COMMAND mg_core_tests whole_song_bench_check rr16)
set_tests_properties(backlog.rr16_0007.ac01_notes100k_p95_required PROPERTIES PASS_REGULAR_EXPRESSION "whole_song_bench_check: OK" TIMEOUT 900 RUN_SERIAL TRUE)
# MG-1297: a failed revision request is revised from the history: saved, linked, nothing dispatched (event-log count
# and a counting scripted mock); original, candidate and branch head unchanged; dispatching revise plant (Qt-free).
mg_test_program(mg_core_tests revise_failed_request_check core_standalone/revise_failed_request_check.cpp)
target_link_libraries(revise_failed_request_check PRIVATE mg_core)
mg_apply_flags(revise_failed_request_check)
add_test(NAME backlog.cap_0011.ac01_revise_failed_proposal_no_dispatch COMMAND mg_core_tests revise_failed_request_check)
set_tests_properties(backlog.cap_0011.ac01_revise_failed_proposal_no_dispatch PROPERTIES PASS_REGULAR_EXPRESSION "revise_failed_request_check: OK" TIMEOUT 300)
# MG-1300: wrong-provider keys and console addresses refused with a typed key-format error and 0 model-list calls
# (post-contact plant); connection and plan-check statuses apart, separate test-generation consent (Qt-free, mocks only).
mg_test_program(mg_core_tests provider_key_guard_check core_standalone/provider_key_guard_check.cpp)
target_link_libraries(provider_key_guard_check PRIVATE mg_core)
mg_apply_flags(provider_key_guard_check)
add_test(NAME backlog.cap_0014.ac02_wrong_value_zero_calls COMMAND mg_core_tests provider_key_guard_check ac02)
set_tests_properties(backlog.cap_0014.ac02_wrong_value_zero_calls PROPERTIES PASS_REGULAR_EXPRESSION "provider_key_guard_check: OK" TIMEOUT 300)
add_test(NAME backlog.cap_0014.ac03_statuses_apart COMMAND mg_core_tests provider_key_guard_check ac03)
set_tests_properties(backlog.cap_0014.ac03_statuses_apart PROPERTIES PASS_REGULAR_EXPRESSION "provider_key_guard_check: OK" TIMEOUT 300)
# MG-4060: one shape check of a Claude key in the core, the key ring and the key file; no write to a credential store
# around the common step (reads the sources of the studio and the commands only).
mg_test_program(mg_core_tests claude_key_shape_check core_standalone/claude_key_shape_check.cpp)
target_link_libraries(claude_key_shape_check PRIVATE mg_core)
mg_apply_flags(claude_key_shape_check)
add_test(NAME backlog.mg_4060.us1_one_shape_check COMMAND mg_core_tests claude_key_shape_check shape)
add_test(NAME backlog.mg_4060.us1_no_write_around COMMAND mg_core_tests claude_key_shape_check sources "${PROJECT_SOURCE_DIR}/src")
set_tests_properties(backlog.mg_4060.us1_one_shape_check backlog.mg_4060.us1_no_write_around PROPERTIES
    PASS_REGULAR_EXPRESSION "claude_key_shape_check: OK" TIMEOUT 300)
# MG-1101: one final request without tools at the tool-loop limit (option off by default), scripted mocks only (Qt-free).
mg_test_program(mg_core_tests final_turn_check core_standalone/final_turn_check.cpp)
target_link_libraries(final_turn_check PRIVATE mg_core)
mg_apply_flags(final_turn_check)
add_test(NAME core.final_turn COMMAND mg_core_tests final_turn_check all)
set_tests_properties(core.final_turn PROPERTIES PASS_REGULAR_EXPRESSION "final_turn_check: OK")
# MG-1363 (CAP-0077) ac01: the ceiling verdict on a tool loop under the budget layer, counted at the transport.
add_test(NAME backlog.cap_0077.ac01_ceiling_verdict COMMAND mg_core_tests final_turn_check ceiling)
set_tests_properties(backlog.cap_0077.ac01_ceiling_verdict PROPERTIES PASS_REGULAR_EXPRESSION "final_turn_check: OK" TIMEOUT 300)
# MG-2769: every use of an ordering function or container whose order the standard leaves open, in the mg_core folders of
# the two portable-source parts, is listed with a reviewed reason in core_standalone/order_sites.tsv (planted cases first);
# and the comparison of note-identity receipts of two or more platforms on planted receipts. Every preset.
add_test(NAME core.unspecified_order COMMAND mg_core_tests r7_linux_build_check order "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.unspecified_order PROPERTIES PASS_REGULAR_EXPRESSION "r7_linux_build_check: OK" TIMEOUT 300)
# MG-3466: the seven sorts that had real ties state their order (40 planted ties each). Qt-free, every preset.
mg_test_program(mg_core_tests tie_order_check core_standalone/tie_order_check.cpp)
target_link_libraries(tie_order_check PRIVATE mg_core)
mg_apply_flags(tie_order_check)
foreach(_mg3466 motif originality suite lab semantic sections chords)
    add_test(NAME backlog.mg3466.${_mg3466} COMMAND mg_core_tests tie_order_check ${_mg3466})
    set_tests_properties(backlog.mg3466.${_mg3466} PROPERTIES PASS_REGULAR_EXPRESSION "tie_order_check: OK ${_mg3466}" TIMEOUT 300)
endforeach()
add_test(NAME core.note_identity_receipts COMMAND ${CMAKE_COMMAND} -DSELF_TEST=ON
         "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/note_identity_receipts"
         -P "${PROJECT_SOURCE_DIR}/tests/core_standalone/note_identity_receipts.cmake")
set_tests_properties(core.note_identity_receipts PROPERTIES PASS_REGULAR_EXPRESSION "note_identity_receipts self-test: OK" TIMEOUT 300)

# MG-3588: Qt-free send guard of the studio's Claude Code CLI route and the append-only proof budget (every preset).
mg_test_program(mg_core_tests cli_send_guard_check core_standalone/cli_send_guard_check.cpp)
target_link_libraries(cli_send_guard_check PRIVATE mg_core)
mg_apply_flags(cli_send_guard_check)
add_test(NAME core.cli_send_guard COMMAND mg_core_tests cli_send_guard_check)
set_tests_properties(core.cli_send_guard PROPERTIES PASS_REGULAR_EXPRESSION "cli_send_guard_check: OK")
# MG-3656: the song factory runner over the scripted mock and a planted route (no program, no model, no connection).
mg_test_program(mg_core_tests factory_run_check core_standalone/factory_run_check.cpp)
target_link_libraries(factory_run_check PRIVATE mg_core)
mg_apply_flags(factory_run_check)
add_test(NAME core.factory_run COMMAND mg_core_tests factory_run_check)
set_tests_properties(core.factory_run PROPERTIES PASS_REGULAR_EXPRESSION "factory_run_check: OK" TIMEOUT 600)
# MG-4573 core.factory_usage_estimate: the per-song usage estimate of a run folder and the headroom refusal (Qt-free).
mg_test_program(mg_core_tests factory_usage_estimate_check core_standalone/factory_usage_estimate_check.cpp)
target_link_libraries(factory_usage_estimate_check PRIVATE mg_core)
mg_apply_flags(factory_usage_estimate_check)
add_test(NAME core.factory_usage_estimate COMMAND mg_core_tests factory_usage_estimate_check)
set_tests_properties(core.factory_usage_estimate PROPERTIES PASS_REGULAR_EXPRESSION "factory_usage_estimate_check: OK" TIMEOUT 120)
# MG-5323 core.factory_first_song_alone: one song at a time until a song or the plan says what one song uses; no song without a figure (Qt-free).
mg_test_program(mg_core_tests factory_first_song_alone_check core_standalone/factory_first_song_alone_check.cpp)
target_link_libraries(factory_first_song_alone_check PRIVATE mg_core)
mg_apply_flags(factory_first_song_alone_check)
add_test(NAME core.factory_first_song_alone COMMAND mg_core_tests factory_first_song_alone_check)
set_tests_properties(core.factory_first_song_alone PROPERTIES PASS_REGULAR_EXPRESSION "factory_first_song_alone_check: OK" TIMEOUT 600)
# MG-3910: --wait-for-reset over a planted route, readings and clock (no program, no model, no connection).
mg_test_program(mg_core_tests factory_reset_wait_check core_standalone/factory_reset_wait_check.cpp)
target_link_libraries(factory_reset_wait_check PRIVATE mg_core)
mg_apply_flags(factory_reset_wait_check)
add_test(NAME core.factory_reset_wait COMMAND mg_core_tests factory_reset_wait_check)
set_tests_properties(core.factory_reset_wait PROPERTIES PASS_REGULAR_EXPRESSION "factory_reset_wait_check: OK" TIMEOUT 300)
# MG-4848: a song ended by a second Ctrl+C is uncertain, and every wait sees a Stop (planted route, no program).
mg_test_program(mg_core_tests factory_ended_now_check core_standalone/factory_ended_now_check.cpp)
target_link_libraries(factory_ended_now_check PRIVATE mg_core)
mg_apply_flags(factory_ended_now_check)
add_test(NAME core.factory_ended_now COMMAND mg_core_tests factory_ended_now_check)
set_tests_properties(core.factory_ended_now PROPERTIES PASS_REGULAR_EXPRESSION "factory_ended_now_check: OK" TIMEOUT 120)
# MG-3911: the Claude Code config folder recorded at consent and compared before every send (planted route, no program).
mg_test_program(mg_core_tests factory_config_dir_check core_standalone/factory_config_dir_check.cpp)
target_link_libraries(factory_config_dir_check PRIVATE mg_core)
mg_apply_flags(factory_config_dir_check)
add_test(NAME core.factory_config_dir COMMAND mg_core_tests factory_config_dir_check)
set_tests_properties(core.factory_config_dir PROPERTIES PASS_REGULAR_EXPRESSION "factory_config_dir_check: OK" TIMEOUT 300)
# MG-4182 AC-2: made-up songs cut in two and damaged at the seam, joined, and their MIDI compared (no program, no connection).
mg_test_program(mg_core_tests factory_seam_damage_check core_standalone/factory_seam_damage_check.cpp)
target_link_libraries(factory_seam_damage_check PRIVATE mg_core)
mg_apply_flags(factory_seam_damage_check)
add_test(NAME core.factory_seam_damage COMMAND mg_core_tests factory_seam_damage_check "${MG_FIXTURE_DIR}")
set_tests_properties(core.factory_seam_damage PROPERTIES PASS_REGULAR_EXPRESSION "factory_seam_damage_check: OK" TIMEOUT 300)
# MG-3909: factory CLI arms that name a model alias (arm, args, stream, boundary run, package scan; planted only).
mg_test_program(mg_core_tests factory_model_alias_check core_standalone/factory_model_alias_check.cpp)
target_link_libraries(factory_model_alias_check PRIVATE mg_core)
mg_apply_flags(factory_model_alias_check)
add_test(NAME core.factory_model_alias COMMAND mg_core_tests factory_model_alias_check)
set_tests_properties(core.factory_model_alias PROPERTIES PASS_REGULAR_EXPRESSION "factory_model_alias_check: OK" TIMEOUT 300)
# MG-3526: the bench part of attempt records and the cells reader.
mg_test_program(mg_core_tests factory_cells_check core_standalone/factory_cells_check.cpp)
target_link_libraries(factory_cells_check PRIVATE mg_core)
mg_apply_flags(factory_cells_check)
add_test(NAME core.factory_cells COMMAND mg_core_tests factory_cells_check)
set_tests_properties(core.factory_cells PROPERTIES PASS_REGULAR_EXPRESSION "factory_cells_check: OK" TIMEOUT 300)
# MG-3690: interleaved, order-seeded factory runs over a planted route (no model, no connection).
mg_test_program(mg_core_tests factory_interleave_check core_standalone/factory_interleave_check.cpp)
target_link_libraries(factory_interleave_check PRIVATE mg_core)
mg_apply_flags(factory_interleave_check)
add_test(NAME core.factory_interleave COMMAND mg_core_tests factory_interleave_check)
set_tests_properties(core.factory_interleave PROPERTIES PASS_REGULAR_EXPRESSION "factory_interleave_check: OK" TIMEOUT 300)
# MG-3654 amendment 007: the sent-brief carrier of a factory arm on a dev pool and the built-in harness sheet (no model).
mg_test_program(mg_core_tests factory_sent_brief_check core_standalone/factory_sent_brief_check.cpp)
target_link_libraries(factory_sent_brief_check PRIVATE mg_core)
mg_apply_flags(factory_sent_brief_check)
add_test(NAME core.factory_sent_brief COMMAND mg_core_tests factory_sent_brief_check)
set_tests_properties(core.factory_sent_brief PROPERTIES PASS_REGULAR_EXPRESSION "factory_sent_brief_check: OK" TIMEOUT 300)
# MG-3689 core.factory_record_v2: the version 2 song record over planted routes and the mock route.
mg_test_program(mg_core_tests factory_record_v2_check core_standalone/factory_record_v2_check.cpp)
target_link_libraries(factory_record_v2_check PRIVATE mg_core)
mg_apply_flags(factory_record_v2_check)
add_test(NAME core.factory_record_v2 COMMAND mg_core_tests factory_record_v2_check)
set_tests_properties(core.factory_record_v2 PROPERTIES PASS_REGULAR_EXPRESSION "factory_record_v2_check: OK" TIMEOUT 300)

# MG-3681 follow-up: a fallback route is refused (factory.route_mismatch); tier_gate, never full or windows_only.
mg_test_program(mg_core_tests regress_route_check core_standalone/regress_route_check.cpp)
target_link_libraries(regress_route_check PRIVATE mg_core)
mg_apply_flags(regress_route_check)
add_test(NAME regress.route_fallback COMMAND mg_core_tests regress_route_check "${CMAKE_CURRENT_BINARY_DIR}/regress_route")
set_tests_properties(regress.route_fallback PROPERTIES PASS_REGULAR_EXPRESSION "regress.route_fallback: OK" TIMEOUT 300)
# MG-3679: the arm evidence envelope (planted envelopes only).
mg_test_program(mg_core_tests arm_envelope_check core_standalone/arm_envelope_check.cpp)
target_link_libraries(arm_envelope_check PRIVATE mg_core)
mg_apply_flags(arm_envelope_check)
add_test(NAME core.arm_envelope COMMAND mg_core_tests arm_envelope_check)
set_tests_properties(core.arm_envelope PROPERTIES PASS_REGULAR_EXPRESSION "arm_envelope_check: OK" TIMEOUT 300)
# MG-3680: factory re-proof comparison rule, plan refusals, item quarantine and the write-once report (planted data).
mg_test_program(mg_core_tests factory_reprove_check core_standalone/factory_reprove_check.cpp)
target_link_libraries(factory_reprove_check PRIVATE mg_core)
mg_apply_flags(factory_reprove_check)
add_test(NAME core.factory_reprove COMMAND mg_core_tests factory_reprove_check "${MG_FIXTURE_DIR}/chart/funk-002.mgchart")
set_tests_properties(core.factory_reprove PROPERTIES PASS_REGULAR_EXPRESSION "factory_reprove_check: OK" TIMEOUT 300)
# MG-4253: a drum row filled with rests in the song factory: record, joins as strict as before, archived records (planted data).
mg_test_program(mg_core_tests factory_filled_row_check core_standalone/factory_filled_row_check.cpp)
target_link_libraries(factory_filled_row_check PRIVATE mg_core)
mg_apply_flags(factory_filled_row_check)
add_test(NAME core.factory_filled_row COMMAND mg_core_tests factory_filled_row_check)
set_tests_properties(core.factory_filled_row PROPERTIES PASS_REGULAR_EXPRESSION "factory_filled_row_check: OK" TIMEOUT 300)
# MG-4187 with MG-4253: the twelve check rules versions, each re-proved by its own rules; unknown ids refused by name.
mg_test_program(mg_core_tests chart_rules_versions_check core_standalone/chart_rules_versions_check.cpp)
target_link_libraries(chart_rules_versions_check PRIVATE mg_core)
mg_apply_flags(chart_rules_versions_check)
foreach(_mg4187 table reprove planted corpus corpus_planted)
    add_test(NAME core.chart_rules_versions_${_mg4187} COMMAND mg_core_tests chart_rules_versions_check ${_mg4187})
    set_tests_properties(core.chart_rules_versions_${_mg4187} PROPERTIES PASS_REGULAR_EXPRESSION "chart_rules_versions_check ${_mg4187}: OK" TIMEOUT 300)
endforeach()
# MG-4188: the song record and the run's song list name the marks that had no effect; no reason, no change without them.
mg_test_program(mg_core_tests factory_marks_check core_standalone/factory_marks_check.cpp)
target_link_libraries(factory_marks_check PRIVATE mg_core)
mg_apply_flags(factory_marks_check)
foreach(_mg4188 record songs planted)
    add_test(NAME core.factory_marks_${_mg4188} COMMAND mg_core_tests factory_marks_check ${_mg4188} "${MG_FIXTURE_DIR}")
    set_tests_properties(core.factory_marks_${_mg4188} PROPERTIES PASS_REGULAR_EXPRESSION "factory_marks_check ${_mg4188}: OK" TIMEOUT 300)
endforeach()
# MG-3031: the take history of a factory song folder: each attempt's take link or its no-output reason (planted data).
mg_test_program(mg_core_tests mg3031_take_history core_standalone/mg3031_take_history.cpp)
target_link_libraries(mg3031_take_history PRIVATE mg_core)
mg_apply_flags(mg3031_take_history)
add_test(NAME backlog.mg3031.ac01_attempt_take_links COMMAND mg_core_tests mg3031_take_history)
set_tests_properties(backlog.mg3031.ac01_attempt_take_links PROPERTIES PASS_REGULAR_EXPRESSION "mg3031_take_history ac01: OK")
# MG-3686: forward and historical provenance records, the step chain and the check codes (planted data only).
mg_test_program(mg_core_tests factory_provenance_check core_standalone/factory_provenance_check.cpp)
target_link_libraries(factory_provenance_check PRIVATE mg_core)
mg_apply_flags(factory_provenance_check)
add_test(NAME core.factory_provenance COMMAND mg_core_tests factory_provenance_check)
set_tests_properties(core.factory_provenance PROPERTIES PASS_REGULAR_EXPRESSION "factory_provenance_check: OK" TIMEOUT 300)
# MG-3669: runner lock, restart recovery, events.log, status.tsv, watch, stall alarm and the needs-a-person list.
mg_test_program(mg_core_tests factory_watch_check core_standalone/factory_watch_check.cpp)
target_link_libraries(factory_watch_check PRIVATE mg_core)
mg_apply_flags(factory_watch_check)
add_test(NAME core.factory_watch COMMAND mg_core_tests factory_watch_check)
set_tests_properties(core.factory_watch PROPERTIES PASS_REGULAR_EXPRESSION "factory_watch_check: OK" TIMEOUT 300)
# MG-5375: which songs of a run folder are surely unsent. All attempts decide; a gap in the records is never "unsent" (planted folders).
mg_test_program(mg_core_tests factory_unsent_check core_standalone/factory_unsent_check.cpp)
target_link_libraries(factory_unsent_check PRIVATE mg_core)
mg_apply_flags(factory_unsent_check)
add_test(NAME backlog.mg_5375.groups COMMAND mg_core_tests factory_unsent_check)
set_tests_properties(backlog.mg_5375.groups PROPERTIES PASS_REGULAR_EXPRESSION "factory_unsent_check: OK" TIMEOUT 300)
# MG-5386: a new plan takes these songs, and no song can be sent from both folders, also when the program ends in between.
mg_test_program(mg_core_tests factory_take_over_check core_standalone/factory_take_over_check.cpp)
target_link_libraries(factory_take_over_check PRIVATE mg_core)
mg_apply_flags(factory_take_over_check)
foreach(_mg5386 IN ITEMS plan approval old_folder new_folder stops)
    add_test(NAME backlog.mg_5386.${_mg5386} COMMAND mg_core_tests factory_take_over_check ${_mg5386})
    set_tests_properties(backlog.mg_5386.${_mg5386} PROPERTIES PASS_REGULAR_EXPRESSION "factory_take_over_check: OK ${_mg5386}" TIMEOUT 300)
endforeach()
# MG-3675: the unattended-readiness drills (ownership, consent, settlement, recovery, quiet windows); no program, no model
mg_test_program(mg_core_tests factory_drills_check core_standalone/factory_drills_check.cpp)
target_link_libraries(factory_drills_check PRIVATE mg_core)
mg_apply_flags(factory_drills_check)
add_test(NAME core.factory_drills COMMAND mg_core_tests factory_drills_check)
set_tests_properties(core.factory_drills PROPERTIES PASS_REGULAR_EXPRESSION "factory_drills_check: OK" TIMEOUT 300)
# MG-5245: another program holds a file for a moment: saves and reads (held_file), the song runner and its lock (factory_held)
foreach(_mg5245 held_file factory_held)
    mg_test_program(mg_core_tests ${_mg5245}_check core_standalone/${_mg5245}_check.cpp)
    target_link_libraries(${_mg5245}_check PRIVATE mg_core)
    mg_apply_flags(${_mg5245}_check)
    add_test(NAME core.${_mg5245} COMMAND mg_core_tests ${_mg5245}_check)
    set_tests_properties(core.${_mg5245} PROPERTIES PASS_REGULAR_EXPRESSION "${_mg5245}_check: OK" TIMEOUT 600)
endforeach()

# MG-4859: a held file is named as held, and the exports and the .bak copy of a save wait for it
mg_test_program(mg_core_tests mg4859_held_exports_check core_standalone/mg4859_held_exports_check.cpp)
target_link_libraries(mg4859_held_exports_check PRIVATE mg_core)
mg_apply_flags(mg4859_held_exports_check)
add_test(NAME core.mg4859_held_exports COMMAND mg_core_tests mg4859_held_exports_check)
set_tests_properties(core.mg4859_held_exports PROPERTIES PASS_REGULAR_EXPRESSION "mg4859_held_exports_check: OK" TIMEOUT 300)

# MG-3590: the candidate flow (keep, list, apply, discard, undo over the song workspace; save and reopen; the stop between
# commit and confirmation; legacy records; two windows; orphans; autonomy and the theme clone).
mg_test_program(mg_core_tests candidate_flow_check core/test_candidate_flow.cpp)
target_link_libraries(candidate_flow_check PRIVATE mg_core)
mg_apply_flags(candidate_flow_check)
add_test(NAME core.candidate_flow COMMAND mg_core_tests candidate_flow_check)
set_tests_properties(core.candidate_flow PROPERTIES PASS_REGULAR_EXPRESSION "candidate_flow_check: OK" TIMEOUT 300)
# MG-4186: a damaged kept candidate is named by number and code, the others stay usable, reading writes nothing.
mg_test_program(mg_core_tests damaged_candidate_check core_standalone/damaged_candidate_check.cpp)
target_link_libraries(damaged_candidate_check PRIVATE mg_core)
mg_apply_flags(damaged_candidate_check)
add_test(NAME backlog.mg_4186.ac03_nothing_deleted COMMAND mg_core_tests damaged_candidate_check)
set_tests_properties(backlog.mg_4186.ac03_nothing_deleted PROPERTIES PASS_REGULAR_EXPRESSION "damaged_candidate_check: OK" TIMEOUT 300)

# MG-4114: a damage message names the newest version using the object, its date, names, part and the count.
mg_test_program(mg_core_tests damage_context_check core_standalone/damage_context_check.cpp)
target_link_libraries(damage_context_check PRIVATE mg_core)
mg_apply_flags(damage_context_check)
foreach(_dcx core.damage_context backlog.mg_4114.ac02_newest_and_count)
    add_test(NAME ${_dcx} COMMAND mg_core_tests damage_context_check)
    set_tests_properties(${_dcx} PROPERTIES PASS_REGULAR_EXPRESSION "damage_context_check: OK" TIMEOUT 300)
endforeach()

# MG-3012: the proposal screen's apply answer (reason shown, nothing applied; Apply's codes, read-only).
mg_test_program(mg_core_tests mg3012_apply_answer core/test_mg3012_apply_answer.cpp)
target_link_libraries(mg3012_apply_answer PRIVATE mg_core)
mg_apply_flags(mg3012_apply_answer)
add_test(NAME backlog.mg3012.ac01_reason_shown_nothing_applied COMMAND mg_core_tests mg3012_apply_answer)
set_tests_properties(backlog.mg3012.ac01_reason_shown_nothing_applied PROPERTIES PASS_REGULAR_EXPRESSION "mg3012_apply_answer ac01: OK")

# MG-3589: the studio AI verbs' Qt-free layer (request bytes, chart staleness, one question at a time, every reply contract
# row on stored replies, siblings and the whole-score event diff, undo through the MG-3590 flow). Synthetic fixtures only.
mg_test_program(mg_core_tests ai_verbs_check core/test_ai_verbs.cpp)
target_link_libraries(ai_verbs_check PRIVATE mg_core)
mg_apply_flags(ai_verbs_check)
add_test(NAME core.ai_verbs COMMAND mg_core_tests ai_verbs_check "${MG_FIXTURE_DIR}/ai_verbs")
set_tests_properties(core.ai_verbs PROPERTIES PASS_REGULAR_EXPRESSION "ai_verbs_check: OK" TIMEOUT 300)

# MG-4740: which locks are in the way of an AI request, asked with the commit's own lock rule before anything is paid for.
mg_test_program(mg_core_tests lock_send_check core/test_lock_send_check.cpp)
target_link_libraries(lock_send_check PRIVATE mg_core)
mg_apply_flags(lock_send_check)
add_test(NAME core.lock_send_check COMMAND mg_core_tests lock_send_check)
set_tests_properties(core.lock_send_check PROPERTIES PASS_REGULAR_EXPRESSION "lock_send_check: OK" TIMEOUT 300)

# MG-3602 (proof E, slice 1): the sentence-to-song core path over captured replies: the brief (profiles as data, local
# reading, strict interpreter reply, BRIEF section, comparison) and the run on a draft branch (sends with F2 run events,
# chart check, a confirmed F2 repair, open sends never resent, one backend). Synthetic fixtures only; no provider.
mg_test_program(mg_core_tests proof_e_flow_check core/test_proof_e_flow.cpp)
target_link_libraries(proof_e_flow_check PRIVATE mg_core)
mg_apply_flags(proof_e_flow_check)
add_test(NAME core.proof_e_flow COMMAND mg_core_tests proof_e_flow_check "${MG_FIXTURE_DIR}/proof_e")
set_tests_properties(core.proof_e_flow PROPERTIES PASS_REGULAR_EXPRESSION "proof_e_flow_check: OK" TIMEOUT 300)
# MG-1365 FR-003 (CAP-0079 AC-2): the sentence is read locally first; one mg.local_share/1 line (counts only) before the
# brief send; a brief send without it is refused. Scripted transport only.
mg_test_program(mg_core_tests local_share_check core_standalone/local_share_check.cpp)
target_link_libraries(local_share_check PRIVATE mg_core)
mg_apply_flags(local_share_check)
add_test(NAME backlog.cap_0079.ac02_process_free_text_locally_before_clo COMMAND mg_core_tests local_share_check)
set_tests_properties(backlog.cap_0079.ac02_process_free_text_locally_before_clo PROPERTIES PASS_REGULAR_EXPRESSION "local_share_check: OK"
    TIMEOUT 300)

# MG-3653: the song factory brief, pool and pool check (Qt-free): derivation, determinism, refusals and one planted
# fault per check code. Synthetic data only.
mg_test_program(mg_core_tests factory_brief_check core/test_factory_brief.cpp)
target_link_libraries(factory_brief_check PRIVATE mg_core)
mg_apply_flags(factory_brief_check)
add_test(NAME core.factory_brief COMMAND mg_core_tests factory_brief_check)
set_tests_properties(core.factory_brief PROPERTIES PASS_REGULAR_EXPRESSION "factory_brief_check: OK" TIMEOUT 300)
mg_test_program(mg_core_tests factory_prompt_check core/test_factory_prompt.cpp)
target_link_libraries(factory_prompt_check PRIVATE mg_core)
mg_apply_flags(factory_prompt_check)
add_test(NAME core.factory_prompt COMMAND mg_core_tests factory_prompt_check)
set_tests_properties(core.factory_prompt PROPERTIES PASS_REGULAR_EXPRESSION "factory_prompt_check: OK" TIMEOUT 300)
# MG-3654 amendment 001 (owner decision 206): the legacy format guides as a sheet set.
mg_test_program(mg_core_tests factory_guides_check core/test_factory_guides.cpp)
target_link_libraries(factory_guides_check PRIVATE mg_core)
mg_apply_flags(factory_guides_check)
add_test(NAME core.factory_guides COMMAND mg_core_tests factory_guides_check)
set_tests_properties(core.factory_guides PROPERTIES PASS_REGULAR_EXPRESSION "factory_guides_check: OK" TIMEOUT 300)
# MG-3654 amendment 002 (owner decision 214): the 400's harness system texts and PROMPT templates (data, pinned).
add_test(NAME core.factory_harness COMMAND ${CMAKE_COMMAND} "-DREPO=${PROJECT_SOURCE_DIR}" -P "${CMAKE_CURRENT_SOURCE_DIR}/core/factory_harness.cmake")
set_tests_properties(core.factory_harness PROPERTIES PASS_REGULAR_EXPRESSION "factory_harness: OK \\(10/10 pinned\\)" TIMEOUT 300)
# MG-3654 amendment 003: the pinned guides are the bytes the 400 were sent (text-mode read, strip, LF prompt); planted.
add_test(NAME core.factory_guide_continuity COMMAND ${CMAKE_COMMAND} "-DREPO=${PROJECT_SOURCE_DIR}"
    "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/factory_guide_continuity" -P "${CMAKE_CURRENT_SOURCE_DIR}/core/factory_guide_continuity.cmake")
set_tests_properties(core.factory_guide_continuity PROPERTIES PASS_REGULAR_EXPRESSION "factory_guide_continuity: OK" TIMEOUT 300)
# MG-4757: one writer at a time in a song record and a decision log, also between two programs; a failed write leaves the
# log as it was. MG-4758: the clean-up of `record from-cell` removes only its own files. MG-4760: five writers report a file
# as written only when it is (an injected failure in the shared writer).
mg_test_program(mg_core_tests record_append_check core_standalone/record_append_check.cpp)
target_link_libraries(record_append_check PRIVATE mg_core)
mg_apply_flags(record_append_check)
add_test(NAME core.record_append COMMAND mg_core_tests record_append_check)
set_tests_properties(core.record_append PROPERTIES PASS_REGULAR_EXPRESSION "record_append_check: OK" TIMEOUT 300)
mg_test_program(mg_core_tests from_cell_undo_check core_standalone/from_cell_undo_check.cpp)
target_link_libraries(from_cell_undo_check PRIVATE mg_core)
mg_apply_flags(from_cell_undo_check)
add_test(NAME core.from_cell_undo COMMAND mg_core_tests from_cell_undo_check "${MG_FIXTURE_DIR}/chart/funk-002.mgchart")
set_tests_properties(core.from_cell_undo PROPERTIES PASS_REGULAR_EXPRESSION "from_cell_undo_check: OK" TIMEOUT 300)
mg_test_program(mg_core_tests checked_writes_check core_standalone/checked_writes_check.cpp
    "${PROJECT_SOURCE_DIR}/src/cli/seam_preview_cli.cpp" "${PROJECT_SOURCE_DIR}/src/cli/factory_post_cli.cpp")
target_link_libraries(checked_writes_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(checked_writes_check)
add_test(NAME core.checked_writes COMMAND mg_core_tests checked_writes_check "${PROJECT_SOURCE_DIR}" commands)
add_test(NAME core.checked_writes_fixtures COMMAND mg_core_tests checked_writes_check "${PROJECT_SOURCE_DIR}" fixtures)
add_test(NAME core.checked_writes_fixtures_noted COMMAND mg_core_tests checked_writes_check "${PROJECT_SOURCE_DIR}" fixtures-noted)
add_test(NAME core.checked_writes_manifest COMMAND mg_core_tests checked_writes_check "${PROJECT_SOURCE_DIR}" manifest)
add_test(NAME core.checked_writes_audibility COMMAND mg_core_tests checked_writes_check "${PROJECT_SOURCE_DIR}" audibility)
set_tests_properties(core.checked_writes core.checked_writes_fixtures core.checked_writes_fixtures_noted core.checked_writes_manifest
    core.checked_writes_audibility PROPERTIES
    PASS_REGULAR_EXPRESSION "checked_writes_check: OK" TIMEOUT 300)
mg_test_program(mg_core_tests factory_record_check core/test_factory_record.cpp)
target_link_libraries(factory_record_check PRIVATE mg_core)
mg_apply_flags(factory_record_check)
add_test(NAME core.factory_record COMMAND mg_core_tests factory_record_check)
set_tests_properties(core.factory_record PROPERTIES PASS_REGULAR_EXPRESSION "factory_record_check: OK" TIMEOUT 300)
# MG-3663: per-song listening notes from the record (specs/3663-*).
mg_test_program(mg_core_tests factory_notes_check core/test_factory_notes.cpp)
target_link_libraries(factory_notes_check PRIVATE mg_core)
mg_apply_flags(factory_notes_check)
add_test(NAME core.factory_notes COMMAND mg_core_tests factory_notes_check)
set_tests_properties(core.factory_notes PROPERTIES PASS_REGULAR_EXPRESSION "factory_notes_check: OK" TIMEOUT 300)
mg_test_program(mg_core_tests factory_picks_check core/test_factory_picks.cpp)
target_link_libraries(factory_picks_check PRIVATE mg_core)
mg_apply_flags(factory_picks_check)
add_test(NAME core.factory_picks COMMAND mg_core_tests factory_picks_check)
set_tests_properties(core.factory_picks PROPERTIES PASS_REGULAR_EXPRESSION "factory_picks_check: OK" TIMEOUT 300)
mg_test_program(mg_core_tests factory_twists_check core/test_factory_twists.cpp)
target_link_libraries(factory_twists_check PRIVATE mg_core)
mg_apply_flags(factory_twists_check)
add_test(NAME core.factory_twists COMMAND mg_core_tests factory_twists_check)
set_tests_properties(core.factory_twists PROPERTIES PASS_REGULAR_EXPRESSION "factory_twists_check: OK" TIMEOUT 300)
mg_test_program(mg_core_tests factory_rebuild_check core/test_factory_rebuild.cpp)
target_link_libraries(factory_rebuild_check PRIVATE mg_core)
mg_apply_flags(factory_rebuild_check)
add_test(NAME core.factory_rebuild COMMAND mg_core_tests factory_rebuild_check)
set_tests_properties(core.factory_rebuild PROPERTIES PASS_REGULAR_EXPRESSION "factory_rebuild_check: OK" TIMEOUT 300)
# MG-3661: song records and play-first picks of a run folder (the studio panel's Qt-free helper).
mg_test_program(mg_core_tests factory_songs_check core/test_factory_songs.cpp)
target_link_libraries(factory_songs_check PRIVATE mg_core)
mg_apply_flags(factory_songs_check)
add_test(NAME core.factory_songs COMMAND mg_core_tests factory_songs_check)
set_tests_properties(core.factory_songs PROPERTIES PASS_REGULAR_EXPRESSION "factory_songs_check: OK" TIMEOUT 300)
# MG-3674: no-LLM conformance companion, generator and runner (specs/3674-*).
mg_test_program(mg_core_tests nollm_check core/test_nollm.cpp)
target_link_libraries(nollm_check PRIVATE mg_core)
mg_apply_flags(nollm_check)
add_test(NAME core.nollm COMMAND mg_core_tests nollm_check)
set_tests_properties(core.nollm PROPERTIES PASS_REGULAR_EXPRESSION "nollm_check: OK" TIMEOUT 300)
# MG-3674 amendment 002: per-fixture mg.factory.song/2 conformance records with no-send MG-3686 provenance.
mg_test_program(mg_core_tests nollm_records_check core_standalone/nollm_records_check.cpp)
target_link_libraries(nollm_records_check PRIVATE mg_core)
mg_apply_flags(nollm_records_check)
add_test(NAME core.nollm_records COMMAND mg_core_tests nollm_records_check)
set_tests_properties(core.nollm_records PROPERTIES PASS_REGULAR_EXPRESSION "nollm_records_check: OK" TIMEOUT 300)
# MG-3682: the MGChart format reference (docs/mgl/chart.md) agrees with the MG-3674 catalogue; planted references are
# refused; its labelled examples build with the stated facts (specs/3682-*).
mg_test_program(mg_core_tests chart_reference_check core/test_chart_reference.cpp)
target_link_libraries(chart_reference_check PRIVATE mg_core)
mg_apply_flags(chart_reference_check)
add_test(NAME core.chart_reference COMMAND mg_core_tests chart_reference_check "${PROJECT_SOURCE_DIR}/docs/mgl/chart.md"
         "${CMAKE_CURRENT_BINARY_DIR}/chart_reference")
set_tests_properties(core.chart_reference PROPERTIES PASS_REGULAR_EXPRESSION "chart_reference_check: OK" TIMEOUT 300)

# MG-3592 T009: the 24 captured proof D cases and the round trips on the Qt-free verb layer and candidate flow (no program
# start, no network; the GUI half is test_proof_d_cases).
mg_test_program(mg_core_tests proof_d_cases_check core_standalone/proof_d_cases_check.cpp)
target_link_libraries(proof_d_cases_check PRIVATE mg_core)
mg_apply_flags(proof_d_cases_check)
add_test(NAME core.proof_d_cases COMMAND mg_core_tests proof_d_cases_check "${MG_FIXTURE_DIR}/proof_d/cases" "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.proof_d_cases PROPERTIES PASS_REGULAR_EXPRESSION "proof_d_cases_check: OK" TIMEOUT 300)

# MG-3698: the review stdio adapter's listing and argument checks (src/orchestration/review_stdio.cpp).
mg_test_program(mg_core_tests review_stdio_check core_standalone/review_stdio_check.cpp)
target_link_libraries(review_stdio_check PRIVATE mg_core)
mg_apply_flags(review_stdio_check)
add_test(NAME core.review_stdio COMMAND mg_core_tests review_stdio_check)
set_tests_properties(core.review_stdio PROPERTIES PASS_REGULAR_EXPRESSION "review_stdio_check: OK" TIMEOUT 120)

# MG-3556: a note's release velocity is kept through import, edit, save and export on the person's own imports.
mg_test_program(mg_core_tests release_velocity_check core_standalone/release_velocity_check.cpp)
target_link_libraries(release_velocity_check PRIVATE mg_core)
mg_apply_flags(release_velocity_check)
add_test(NAME core.release_velocity_round_trip COMMAND mg_core_tests release_velocity_check)
set_tests_properties(core.release_velocity_round_trip PROPERTIES PASS_REGULAR_EXPRESSION "release_velocity_check: OK" TIMEOUT 300)

# MG-4177: a song exported by MidiGenesis is read back with its own track roles under names_v2 (the studio window's import);
# every other reader keeps program_v1. Planted: the program-only reading and a names_v2 default.
mg_test_program(mg_core_tests mg4177_import_roles_check core_standalone/mg4177_import_roles_check.cpp)
target_link_libraries(mg4177_import_roles_check PRIVATE mg_core)
mg_apply_flags(mg4177_import_roles_check)
add_test(NAME core.mg4177_import_roles COMMAND mg_core_tests mg4177_import_roles_check)
set_tests_properties(core.mg4177_import_roles PROPERTIES PASS_REGULAR_EXPRESSION "mg4177_import_roles_check: OK" TIMEOUT 300)

# MG-1591 (CAP-0215 AC-2): optional task fallback and blocked-move reasons in the song task graph.
mg_test_program(mg_core_tests optional_task_fallback_check core_standalone/optional_task_fallback_check.cpp)
target_link_libraries(optional_task_fallback_check PRIVATE mg_core)
mg_apply_flags(optional_task_fallback_check)
add_test(NAME backlog.cap_0215.ac02_optional_task_fallback COMMAND mg_core_tests optional_task_fallback_check)
set_tests_properties(backlog.cap_0215.ac02_optional_task_fallback PROPERTIES PASS_REGULAR_EXPRESSION "optional_task_fallback_check: OK" TIMEOUT 300)

# MG-1599 (CAP-0219 AC-1..AC-4): role screen facts before a run (ranges, tool sets, stored examples, task graph difference).
mg_test_program(mg_core_tests role_screen_check core_standalone/role_screen_check.cpp)
target_link_libraries(role_screen_check PRIVATE mg_core)
mg_apply_flags(role_screen_check)
add_test(NAME backlog.cap_0219.ac01_show_one_effective_role_pitch_range_ COMMAND mg_core_tests role_screen_check ac1)
add_test(NAME backlog.cap_0219.ac02_show_role_tool_set_before_run COMMAND mg_core_tests role_screen_check ac2)
add_test(NAME backlog.cap_0219.ac03_show_stored_example_output_role COMMAND mg_core_tests role_screen_check ac3)
add_test(NAME backlog.cap_0219.ac04_show_task_graph_difference_after_con COMMAND mg_core_tests role_screen_check ac4)
set_tests_properties(backlog.cap_0219.ac01_show_one_effective_role_pitch_range_ PROPERTIES PASS_REGULAR_EXPRESSION "role_screen_check ac1: OK" TIMEOUT 300)
set_tests_properties(backlog.cap_0219.ac02_show_role_tool_set_before_run PROPERTIES PASS_REGULAR_EXPRESSION "role_screen_check ac2: OK" TIMEOUT 300)
set_tests_properties(backlog.cap_0219.ac03_show_stored_example_output_role PROPERTIES PASS_REGULAR_EXPRESSION "role_screen_check ac3: OK" TIMEOUT 300)
set_tests_properties(backlog.cap_0219.ac04_show_task_graph_difference_after_con PROPERTIES PASS_REGULAR_EXPRESSION "role_screen_check ac4: OK" TIMEOUT 300)
# MG-1495: audition the song with its accent grid shifted (velocities only, in a copy); the song and its MIDI unchanged.
mg_test_program(mg_core_tests accent_audition_check core_standalone/accent_audition_check.cpp)
target_link_libraries(accent_audition_check PRIVATE mg_core)
mg_apply_flags(accent_audition_check)
add_test(NAME backlog.cap_0162.ac01_audition_shifted_accent_grid COMMAND mg_core_tests accent_audition_check)
set_tests_properties(backlog.cap_0162.ac01_audition_shifted_accent_grid PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "accent_audition_check: OK")
# MG-1496: infill honours per-bar density, polyphony, pitch range and busyness (opt-in regeneration controls).
mg_test_program(mg_core_tests infill_controls_check core_standalone/infill_controls_check.cpp)
target_link_libraries(infill_controls_check PRIVATE mg_core)
mg_apply_flags(infill_controls_check)
add_test(NAME backlog.cap_0162.ac02_infill_honours_controls COMMAND mg_core_tests infill_controls_check)
set_tests_properties(backlog.cap_0162.ac02_infill_honours_controls PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "infill_controls_check: OK")
# MG-2319 (extends MG-102, backlog.r8_046.ac01..ac05): MusicXML export part 1: interchange level in the export report,
# performed onsets as note attack offsets, legato as expression text, `ws reimport` of an edited score, and the proof of
# percussion, later tempo and key, doubled pitches and per-member chord lengths (Qt-free).
mg_test_program(mg_core_tests mg2319_musicxml_part1_check core_standalone/mg2319_musicxml_part1_check.cpp)
target_link_libraries(mg2319_musicxml_part1_check PRIVATE mg_core)
mg_apply_flags(mg2319_musicxml_part1_check)
foreach(_mg2319_ac 1 2 3 4 5)
  add_test(NAME backlog.r8_046.ac0${_mg2319_ac} COMMAND mg_core_tests mg2319_musicxml_part1_check ac${_mg2319_ac})
  set_tests_properties(backlog.r8_046.ac0${_mg2319_ac} PROPERTIES TIMEOUT 300
      PASS_REGULAR_EXPRESSION "mg2319_musicxml_part1_check ac${_mg2319_ac}: OK")
endforeach()
# MG-2320 (extends MG-102, backlog.r8_047.ac01..ac04): proof of the MusicXML export part 2: the AI provenance mark in the
# identification block (score and package, read back), dynamics from velocities, stored chords as chord symbols (Qt-free).
mg_test_program(mg_core_tests mg2320_musicxml_part2_check core_standalone/mg2320_musicxml_part2_check.cpp)
target_link_libraries(mg2320_musicxml_part2_check PRIVATE mg_core)
mg_apply_flags(mg2320_musicxml_part2_check)
foreach(_mg2320_ac 1 2 3 4)
  add_test(NAME backlog.r8_047.ac0${_mg2320_ac} COMMAND mg_core_tests mg2320_musicxml_part2_check ac${_mg2320_ac})
  set_tests_properties(backlog.r8_047.ac0${_mg2320_ac} PROPERTIES TIMEOUT 300
      PASS_REGULAR_EXPRESSION "mg2320_musicxml_part2_check ac${_mg2320_ac}: OK")
endforeach()
# MG-2991 (backlog.cap_export_roundtrip_report.ac01): the round-trip report of an export: losses listed, the intent kept in the
# score and the MIDI file, a score without performed onsets or dynamics rejected, legato read back (Qt-free).
mg_test_program(mg_core_tests mg2991_roundtrip_report_check core_standalone/mg2991_roundtrip_report_check.cpp)
target_link_libraries(mg2991_roundtrip_report_check PRIVATE mg_core)
mg_apply_flags(mg2991_roundtrip_report_check)
add_test(NAME backlog.cap_export_roundtrip_report.ac01 COMMAND mg_core_tests mg2991_roundtrip_report_check ac1)
set_tests_properties(backlog.cap_export_roundtrip_report.ac01 PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "mg2991_roundtrip_report_check ac1: OK")
# MG-2614 (extends MG-648, backlog.r8_341.ac01..ac05): the export fidelity report, part 2: every written format read back and
# counted, dynamics in the score, a complete drop report, the diagnosis in the bundle, overlaps and integer loss counts.
mg_test_program(mg_core_tests mg2614_fidelity_check core_standalone/mg2614_fidelity_check.cpp)
target_link_libraries(mg2614_fidelity_check PRIVATE mg_core)
mg_apply_flags(mg2614_fidelity_check)
foreach(_mg2614_ac 1 2 3 4 5)
  add_test(NAME backlog.r8_341.ac0${_mg2614_ac} COMMAND mg_core_tests mg2614_fidelity_check ac${_mg2614_ac})
  set_tests_properties(backlog.r8_341.ac0${_mg2614_ac} PROPERTIES TIMEOUT 300
      PASS_REGULAR_EXPRESSION "mg2614_fidelity_check ac${_mg2614_ac}: OK")
endforeach()
# MG-3080 (review RR19-0014, backlog.rr19_0014.ac01): the cost block of `studio audit export` against a hand-written
# answer key; unpriced calls bounded only by a reservation ceiling, no cost per approval at zero approvals, no saving.
mg_test_program(mg_core_tests mg3080_audit_cost_check core_standalone/mg3080_audit_cost_check.cpp)
target_link_libraries(mg3080_audit_cost_check PRIVATE mg_core)
mg_apply_flags(mg3080_audit_cost_check)
add_test(NAME backlog.rr19_0014.ac01 COMMAND mg_core_tests mg3080_audit_cost_check ac1)
set_tests_properties(backlog.rr19_0014.ac01 PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "mg3080_audit_cost_check ac1: OK")
# MG-1338 (CAP-0052 AC-1): every cost cell equals the answer key and a mock run costs 0 USD; MG-3080's check under the name of the ledger.
add_test(NAME backlog.cap_0052.ac01_show_cost_accepted_output COMMAND mg_core_tests mg3080_audit_cost_check ac1)
set_tests_properties(backlog.cap_0052.ac01_show_cost_accepted_output PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "mg3080_audit_cost_check ac1: OK")
# MG-4842: a long Claude Haiku 5.5 request has no known cost, and an answer under the dated name of the chosen model costs the same in the
# song's record, the session's counter, the audit export and the cost review (stand-in provider, no network).
mg_test_program(mg_core_tests mg4842_true_costs_check core_standalone/mg4842_true_costs_check.cpp)
target_link_libraries(mg4842_true_costs_check PRIVATE mg_core)
mg_apply_flags(mg4842_true_costs_check)
foreach(_tc "ac03_long_haiku;haiku" "ac04_one_cost;served")
  list(GET _tc 0 _tc_name)
  list(GET _tc 1 _tc_part)
  add_test(NAME backlog.mg4842.${_tc_name} COMMAND mg_core_tests mg4842_true_costs_check ${_tc_part})
  set_tests_properties(backlog.mg4842.${_tc_name} PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "mg4842_true_costs_check ${_tc_part}: OK")
endforeach()
# MG-1412 (CAP-0112 AC-7): a conflict names its token and gives one repair that validates in place; the later place
# changes, the first stays (seven conflict kinds, seed variants of the four new kinds).
mg_test_program(mg_core_tests mgl_conflict_repair_check "${PROJECT_SOURCE_DIR}/tests/core_standalone/mgl_conflict_repair_check.cpp")
target_link_libraries(mgl_conflict_repair_check PRIVATE mg_core)
mg_apply_flags(mgl_conflict_repair_check)
add_test(NAME mgl.validate.conflict_repair_validates COMMAND mg_core_tests mgl_conflict_repair_check)
set_tests_properties(mgl.validate.conflict_repair_validates PROPERTIES PASS_REGULAR_EXPRESSION "mgl_conflict_repair_check: OK" TIMEOUT 300)
# MG-2471 (extends MG-373, AC-1) backlog.r8_198.ac01: the transaction scope statement mg.edit.transaction_scope/1 and its
# proof on the real workspace service (gui, cli, mcp concurrent edits on one draft head; agent_batch over a moved base).
mg_test_program(mg_core_tests edit_transaction_scope_check core_standalone/edit_transaction_scope_check.cpp)
target_link_libraries(edit_transaction_scope_check PRIVATE mg_core)
mg_apply_flags(edit_transaction_scope_check)
add_test(NAME backlog.r8_198.ac01 COMMAND mg_core_tests edit_transaction_scope_check)
set_tests_properties(backlog.r8_198.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "edit_transaction_scope_check: OK" TIMEOUT 300)
# MG-2373 (extends MG-209): backlog.r8_100.ac01 fill intents apart from playability findings; backlog.r8_100.ac02 the
# candidate ranking against an independent oracle with planted rankings.
mg_test_program(mg_core_tests perc_fill_ranking_check core_standalone/perc_fill_ranking_check.cpp)
target_link_libraries(perc_fill_ranking_check PRIVATE mg_core)
mg_apply_flags(perc_fill_ranking_check)
add_test(NAME backlog.r8_100.ac01 COMMAND mg_core_tests perc_fill_ranking_check fills)
set_tests_properties(backlog.r8_100.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "perc_fill_ranking_check: OK" TIMEOUT 300)
add_test(NAME backlog.r8_100.ac02 COMMAND mg_core_tests perc_fill_ranking_check ranking)
set_tests_properties(backlog.r8_100.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "perc_fill_ranking_check: OK" TIMEOUT 300)
# MG-2546 (extends MG-504): backlog.r8_273.ac01 section-level preference between takes, kept apart from whole-take choices.
mg_test_program(mg_core_tests section_preference_check core_standalone/section_preference_check.cpp)
target_link_libraries(section_preference_check PRIVATE mg_core)
mg_apply_flags(section_preference_check)
add_test(NAME backlog.r8_273.ac01 COMMAND mg_core_tests section_preference_check)
set_tests_properties(backlog.r8_273.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "section_preference_check: OK" TIMEOUT 300)
# MG-2516 (extends MG-455): backlog.r8_243.ac01 the stated summary checked against the changed notes, unsupported lines marked.
mg_test_program(mg_core_tests summary_support_check core_standalone/summary_support_check.cpp)
target_link_libraries(summary_support_check PRIVATE mg_core)
mg_apply_flags(summary_support_check)
add_test(NAME backlog.r8_243.ac01 COMMAND mg_core_tests summary_support_check)
set_tests_properties(backlog.r8_243.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "summary_support_check: OK" TIMEOUT 300)
# MG-2498 (extends MG-427): backlog.r8_225.ac01 walk a proposal's changes one by one and apply only the accepted ones.
mg_test_program(mg_core_tests change_walk_check core_standalone/change_walk_check.cpp)
target_link_libraries(change_walk_check PRIVATE mg_core)
mg_apply_flags(change_walk_check)
add_test(NAME backlog.r8_225.ac01 COMMAND mg_core_tests change_walk_check)
set_tests_properties(backlog.r8_225.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "change_walk_check: OK" TIMEOUT 300)

# MG-2312 (extends MG-091): refinement trace and rule contracts in the evolutionary refinement.
mg_test_program(mg_core_tests refinement_trace_check core_standalone/refinement_trace_check.cpp)
target_link_libraries(refinement_trace_check PRIVATE mg_core)
mg_apply_flags(refinement_trace_check)
add_test(NAME backlog.r8_039.ac01 COMMAND mg_core_tests refinement_trace_check trace)
set_tests_properties(backlog.r8_039.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "refinement_trace_check: OK" TIMEOUT 300)
add_test(NAME backlog.r8_039.ac02 COMMAND mg_core_tests refinement_trace_check rules)
set_tests_properties(backlog.r8_039.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "refinement_trace_check: OK" TIMEOUT 300)
# MG-2276 (extends MG-015) backlog.r8_003.ac01: the opt-in length report of export_report.json (arranged length beside the
# sounded span of the written full MIDI file); ac02: an edit of one track leaves the other event streams unchanged.
mg_test_program(mg_core_tests mg2276_length_report_check core_standalone/mg2276_length_report_check.cpp)
target_link_libraries(mg2276_length_report_check PRIVATE mg_core)
mg_apply_flags(mg2276_length_report_check)
add_test(NAME backlog.r8_003.ac01 COMMAND mg_core_tests mg2276_length_report_check)
set_tests_properties(backlog.r8_003.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2276_length_report_check: OK" TIMEOUT 300)
mg_test_program(mg_core_tests mg2276_stream_diff_check core_standalone/mg2276_stream_diff_check.cpp)
target_link_libraries(mg2276_stream_diff_check PRIVATE mg_core)
mg_apply_flags(mg2276_stream_diff_check)
add_test(NAME backlog.r8_003.ac02 COMMAND mg_core_tests mg2276_stream_diff_check)
set_tests_properties(backlog.r8_003.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "mg2276_stream_diff_check: OK" TIMEOUT 300)
# MG-2318 (extends MG-101) backlog.r8_045.ac01..ac03: the opt-in AI disclosure sidecar of the export package, the lead-in
# before the first tempo event kept in song.mid and full_composition.mid, and the DAW warning when the tempo map outlasts
# the notes.
mg_test_program(mg_core_tests mg2318_export_package_check core_standalone/mg2318_export_package_check.cpp)
target_link_libraries(mg2318_export_package_check PRIVATE mg_core)
mg_apply_flags(mg2318_export_package_check)
foreach(_mg_case ac01 ac02 ac03)
    add_test(NAME backlog.r8_045.${_mg_case} COMMAND mg_core_tests mg2318_export_package_check ${_mg_case})
    set_tests_properties(backlog.r8_045.${_mg_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg2318_export_package_check ${_mg_case}: OK" TIMEOUT 300)
endforeach()
# MG-2723 (extends MG-830) backlog.r8_450.ac01..ac05: opt-in plan marks (sections, motifs, motif notes) come back on import
# with the song marks' chords and roles, and the AI provenance mark and licence of exported MIDI and MusicXML read back.
mg_test_program(mg_core_tests mg2723_plan_marks_check core_standalone/mg2723_plan_marks_check.cpp)
target_link_libraries(mg2723_plan_marks_check PRIVATE mg_core)
mg_apply_flags(mg2723_plan_marks_check)
foreach(_mg_case ac01 ac02 ac03 ac04 ac05)
    add_test(NAME backlog.r8_450.${_mg_case} COMMAND mg_core_tests mg2723_plan_marks_check ${_mg_case})
    set_tests_properties(backlog.r8_450.${_mg_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg2723_plan_marks_check ${_mg_case}: OK" TIMEOUT 300)
endforeach()
# MG-3485 backlog.mg3485.ac01..ac02: the comparison of two revisions in three lists (notes, notation, expression), one
# planted edit per kind in its own list only.
mg_test_program(mg_core_tests mg3485_three_list_check core_standalone/mg3485_three_list_check.cpp)
target_link_libraries(mg3485_three_list_check PRIVATE mg_core)
mg_apply_flags(mg3485_three_list_check)
foreach(_mg_case ac01 ac02)
    add_test(NAME backlog.mg3485.${_mg_case} COMMAND mg_core_tests mg3485_three_list_check ${_mg_case})
    set_tests_properties(backlog.mg3485.${_mg_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg3485_three_list_check ${_mg_case}: OK" TIMEOUT 300)
endforeach()
# MG-1525 (CAP-0173 part 4): every item of the export drop report names only its own file and events.
mg_test_program(mg_core_tests mg1525_drop_report_check core_standalone/mg1525_drop_report_check.cpp)
target_link_libraries(mg1525_drop_report_check PRIVATE mg_core)
mg_apply_flags(mg1525_drop_report_check)
add_test(NAME backlog.cap_0173.ac04_drop_report_per_file COMMAND mg_core_tests mg1525_drop_report_check)
set_tests_properties(backlog.cap_0173.ac04_drop_report_per_file PROPERTIES PASS_REGULAR_EXPRESSION "mg1525_drop_report_check: OK" TIMEOUT 300)
# MG-3920 (part a of MG-2119): the score export keeps or reports every tempo and key change.
mg_test_program(mg_core_tests musicxml_keeps_or_reports_check core_standalone/musicxml_keeps_or_reports_check.cpp)
target_link_libraries(musicxml_keeps_or_reports_check PRIVATE mg_core)
mg_apply_flags(musicxml_keeps_or_reports_check)
add_test(NAME backlog.cap_0502.ac01_musicxml_keeps_tempo_key_or_reports COMMAND mg_core_tests musicxml_keeps_or_reports_check)
set_tests_properties(backlog.cap_0502.ac01_musicxml_keeps_tempo_key_or_reports PROPERTIES PASS_REGULAR_EXPRESSION "musicxml_keeps_or_reports_check: OK" TIMEOUT 120)
# MG-3924 (CAP-0502 AC-6): a failed or successful bundle replace leaves similar-named neighbour folders unchanged; colliding
# section clip names get two folders, an explicit list with both is refused as duplicate name.
mg_test_program(mg_core_tests bundle_neighbour_check core_standalone/bundle_neighbour_check.cpp)
target_link_libraries(bundle_neighbour_check PRIVATE mg_core)
mg_apply_flags(bundle_neighbour_check)
add_test(NAME backlog.cap_0502.ac06_replace_keeps_similar_folder COMMAND mg_core_tests bundle_neighbour_check
    "${CMAKE_CURRENT_BINARY_DIR}/bundle_neighbour_check")
set_tests_properties(backlog.cap_0502.ac06_replace_keeps_similar_folder PROPERTIES PASS_REGULAR_EXPRESSION "bundle_neighbour_check: OK" TIMEOUT 600)
# MG-3921 (CAP-0502 AC-3): bank select MSB, then LSB, then the program at tick 0; the round trip keeps bytes and roles.
mg_test_program(mg_core_tests bank_order_roundtrip_check core_standalone/bank_order_roundtrip_check.cpp)
target_link_libraries(bank_order_roundtrip_check PRIVATE mg_core)
mg_apply_flags(bank_order_roundtrip_check)
add_test(NAME backlog.cap_0502.ac03_bank_select_before_program COMMAND mg_core_tests bank_order_roundtrip_check)
set_tests_properties(backlog.cap_0502.ac03_bank_select_before_program PROPERTIES PASS_REGULAR_EXPRESSION "bank_order_roundtrip_check: OK" TIMEOUT 120)
# MG-3916 (part a of MG-2118): tuned notes without a free bend channel are tuned by key and reported.
mg_test_program(mg_core_tests tuning_gap_kept_check core_standalone/tuning_gap_kept_check.cpp)
target_link_libraries(tuning_gap_kept_check PRIVATE mg_core)
mg_apply_flags(tuning_gap_kept_check)
add_test(NAME backlog.cap_0501.ac01_fix_remaining_midi_export_drop COMMAND mg_core_tests tuning_gap_kept_check)
set_tests_properties(backlog.cap_0501.ac01_fix_remaining_midi_export_drop PROPERTIES PASS_REGULAR_EXPRESSION "tuning_gap_kept_check: OK" TIMEOUT 120)
# MG-3917 (part b of MG-2118): swells, pedalling and tempo runs reach the score as marks.
mg_test_program(mg_core_tests musicxml_expression_marks_check core_standalone/musicxml_expression_marks_check.cpp)
target_link_libraries(musicxml_expression_marks_check PRIVATE mg_core)
mg_apply_flags(musicxml_expression_marks_check)
add_test(NAME backlog.cap_0501.ac02_keep_dynamics_musicxml_export COMMAND mg_core_tests musicxml_expression_marks_check)
set_tests_properties(backlog.cap_0501.ac02_keep_dynamics_musicxml_export PROPERTIES PASS_REGULAR_EXPRESSION "musicxml_expression_marks_check: OK" TIMEOUT 120)
# MG-3918 (CAP-0501 AC-3, AC-4): controller curves and note order survive a V3 MIDI write and read.
mg_test_program(mg_core_tests controller_roundtrip_check core_standalone/controller_roundtrip_check.cpp)
target_link_libraries(controller_roundtrip_check PRIVATE mg_core)
mg_apply_flags(controller_roundtrip_check)
add_test(NAME backlog.cap_0501.ac03_keep_editable_swell_breakpoint_throu COMMAND mg_core_tests controller_roundtrip_check swell)
set_tests_properties(backlog.cap_0501.ac03_keep_editable_swell_breakpoint_throu PROPERTIES PASS_REGULAR_EXPRESSION "controller_roundtrip_check swell: OK" TIMEOUT 120)
add_test(NAME backlog.cap_0501.ac04_keep_imported_cc_curve_export COMMAND mg_core_tests controller_roundtrip_check curve)
set_tests_properties(backlog.cap_0501.ac04_keep_imported_cc_curve_export PROPERTIES PASS_REGULAR_EXPRESSION "controller_roundtrip_check curve: OK" TIMEOUT 120)
# MG-2742 (extends MG-879): the planted files and core rules of backlog.r8_469.ac01..ac03 (tests in tests/cli/CMakeLists.txt).
mg_test_program(mg_core_tests mg2742_import_warnings_check core_standalone/mg2742_import_warnings_check.cpp)
target_link_libraries(mg2742_import_warnings_check PRIVATE mg_core)
mg_apply_flags(mg2742_import_warnings_check)
# MG-4163 core.midi_checks_seen: overlaps across tracks, a note ringing past the end, a track split by channel and a tempo
# change inside a bar (PF-1 per-track memory, PF-2 start-only rule); also writes the planted files of cli.midi_checks_seen.
mg_test_program(mg_core_tests midi_checks_seen_check core_standalone/midi_checks_seen_check.cpp)
target_link_libraries(midi_checks_seen_check PRIVATE mg_core)
mg_apply_flags(midi_checks_seen_check)
add_test(NAME core.midi_checks_seen COMMAND mg_core_tests midi_checks_seen_check)
set_tests_properties(core.midi_checks_seen PROPERTIES PASS_REGULAR_EXPRESSION "midi_checks_seen_check: OK" TIMEOUT 300)
# MG-4193 core.midi_value_limits: the MIDI writer limits every value to its range and names it (PF-1 the seven-bit cut);
# valid songs give the same events and no record.
mg_test_program(mg_core_tests midi_value_limits_check core_standalone/midi_value_limits_check.cpp)
target_link_libraries(midi_value_limits_check PRIVATE mg_core)
mg_apply_flags(midi_value_limits_check)
add_test(NAME core.midi_value_limits COMMAND mg_core_tests midi_value_limits_check)
set_tests_properties(core.midi_value_limits PROPERTIES PASS_REGULAR_EXPRESSION "midi_value_limits_check: OK" TIMEOUT 300)
# MG-4123 core.mg4123.fit: words fitted to a part's notes in 4/4, 3/4 and 6/8 (groups, shares, left-out names), no note
# changed, the entry kept across save and load, one lyric event per set syllable on export and otherwise the same bytes.
mg_test_program(mg_core_tests mg4123_lyric_fit_check core_standalone/mg4123_lyric_fit_check.cpp)
target_link_libraries(mg4123_lyric_fit_check PRIVATE mg_core)
mg_apply_flags(mg4123_lyric_fit_check)
add_test(NAME core.mg4123.fit COMMAND mg_core_tests mg4123_lyric_fit_check)
set_tests_properties(core.mg4123.fit PROPERTIES PASS_REGULAR_EXPRESSION "mg4123_lyric_fit_check: OK" TIMEOUT 300)
# MG-4194 core.mg4194.key_signature: version 3 writes a key without an exact signature with its root's minor or major
# signature by its third (276 keys; PF-1 the present choice, PF-2 a moved note, PF-3 an old file without its text).
mg_test_program(mg_core_tests mg4194_key_signature_check core_standalone/mg4194_key_signature_check.cpp)
target_link_libraries(mg4194_key_signature_check PRIVATE mg_core)
mg_apply_flags(mg4194_key_signature_check)
add_test(NAME core.mg4194.key_signature COMMAND mg_core_tests mg4194_key_signature_check)
set_tests_properties(core.mg4194.key_signature PROPERTIES PASS_REGULAR_EXPRESSION "mg4194_key_signature_check: OK" TIMEOUT 300)
# MG-5349: the notes of score.musicxml are named by the key signature written before them (major, minor and relatives; other scales unchanged; key changes, chords).
mg_test_program(mg_core_tests mg5349_score_spelling_check core_standalone/mg5349_score_spelling_check.cpp)
target_link_libraries(mg5349_score_spelling_check PRIVATE mg_core)
mg_apply_flags(mg5349_score_spelling_check)
foreach(_mg5349 sharps keys modes changes chords)
    add_test(NAME core.mg5349.score_spelling.${_mg5349} COMMAND mg_core_tests mg5349_score_spelling_check ${_mg5349})
    set_tests_properties(core.mg5349.score_spelling.${_mg5349} PROPERTIES PASS_REGULAR_EXPRESSION "mg5349_score_spelling_check: OK ${_mg5349}" TIMEOUT 120)
endforeach()
# MG-4575: chart warnings name lane, section, bar and song bar (unplayed controls, bends that fall back, mutes; made-up charts).
mg_test_program(mg_core_tests mg4575_chart_places_check core_standalone/mg4575_chart_places_check.cpp)
target_link_libraries(mg4575_chart_places_check PRIVATE mg_core)
mg_apply_flags(mg4575_chart_places_check)
foreach(_mg4575 control_place bend_falls_back mute_more_lanes)
    add_test(NAME core.mg4575.${_mg4575} COMMAND mg_core_tests mg4575_chart_places_check ${_mg4575})
    set_tests_properties(core.mg4575.${_mg4575} PROPERTIES PASS_REGULAR_EXPRESSION "mg4575_chart_places_check ${_mg4575}: OK" TIMEOUT 300)
endforeach()
# MG-4575 FR-010: the three new warnings are in no stored check and no stored record (against files from before the feature).
mg_test_program(mg_core_tests mg4575_record_unchanged_check core_standalone/mg4575_record_unchanged_check.cpp)
target_link_libraries(mg4575_record_unchanged_check PRIVATE mg_core)
mg_apply_flags(mg4575_record_unchanged_check)
foreach(_mg4575 stored_check stored_record older_record_proved)
    add_test(NAME core.mg4575.${_mg4575} COMMAND mg_core_tests mg4575_record_unchanged_check ${_mg4575} "${PROJECT_SOURCE_DIR}")
    set_tests_properties(core.mg4575.${_mg4575} PROPERTIES PASS_REGULAR_EXPRESSION "mg4575_record_unchanged_check ${_mg4575}: OK" TIMEOUT 300)
endforeach()

# MG-4577: the places in a song's record, the proof of records from before them, and that no text for an AI reads them.
mg_test_program(mg_core_tests mg4577_places_in_record_check core_standalone/mg4577_places_in_record_check.cpp)
target_link_libraries(mg4577_places_in_record_check PRIVATE mg_core)
mg_apply_flags(mg4577_places_in_record_check)
foreach(_mg4577 record proved_again not_for_ai)
    add_test(NAME core.mg4577.${_mg4577} COMMAND mg_core_tests mg4577_places_in_record_check ${_mg4577} "${PROJECT_SOURCE_DIR}")
    set_tests_properties(core.mg4577.${_mg4577} PROPERTIES PASS_REGULAR_EXPRESSION "mg4577_places_in_record_check ${_mg4577}: OK" TIMEOUT 300)
endforeach()

# MG-4024: every warning of a plan check gives bar, tick and source line, or says why there is none.
mg_test_program(mg_core_tests mg4024_warning_place_check core_standalone/mg4024_warning_place_check.cpp)
target_link_libraries(mg4024_warning_place_check PRIVATE mg_core)
mg_apply_flags(mg4024_warning_place_check)
set(_mg4024_codes mgl.validate.warning_bar_tick_line)
set(_mg4024_named core.mg4024.named_bar_is_the_place)
set(_mg4024_reasons core.mg4024.reason_when_no_place)
set(_mg4024_texts core.mg4024.texts_unchanged)
foreach(_mg4024 codes named reasons texts)
    add_test(NAME ${_mg4024_${_mg4024}} COMMAND mg_core_tests mg4024_warning_place_check ${_mg4024})
    set_tests_properties(${_mg4024_${_mg4024}} PROPERTIES PASS_REGULAR_EXPRESSION "mg4024_warning_place_check ${_mg4024}: OK" TIMEOUT 300)
endforeach()
# MG-4195 core.mg4195.muted_part: export and midi-export name each muted part and whether it is in the MIDI files
# (specs/4195-mg-4195-muted-part-named-on-export).
mg_test_program(mg_core_tests mg4195_muted_part_check core_standalone/mg4195_muted_part_check.cpp)
target_link_libraries(mg4195_muted_part_check PRIVATE mg_core)
mg_apply_flags(mg4195_muted_part_check)
add_test(NAME core.mg4195.muted_part COMMAND mg_core_tests mg4195_muted_part_check)
set_tests_properties(core.mg4195.muted_part PROPERTIES PASS_REGULAR_EXPRESSION "mg4195_muted_part_check: OK" TIMEOUT 120)
# MG-4292 core.mg4292.muted_part_studio: studio export, snapshot --out and album export name each muted part in
# `muted_parts`; the files do not change (mg_studio_cli in process, Qt-free, scratch folder).
mg_test_program(mg_core_tests mg4292_muted_part_studio_check cli/studio/mg4292/mg4292_muted_part_studio_check.cpp)
target_link_libraries(mg4292_muted_part_studio_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(mg4292_muted_part_studio_check)
add_test(NAME core.mg4292.muted_part_studio COMMAND mg_core_tests mg4292_muted_part_studio_check "${CMAKE_CURRENT_BINARY_DIR}/mg4292_muted_part_studio")
set_tests_properties(core.mg4292.muted_part_studio PROPERTIES PASS_REGULAR_EXPRESSION "mg4292_muted_part_studio_check: OK" TIMEOUT 600)
# MG-2722 backlog.r8_449.ac03..ac06 (extends MG-830): import.key_untrusted and import.duplicate_note on import, with proofs of
# the key approximation report, the provenance mark and plan fields. ac01..ac02 are in the proposed split.
mg_test_program(mg_core_tests mg2722_import_trust_check core_standalone/mg2722_import_trust_check.cpp)
target_link_libraries(mg2722_import_trust_check PRIVATE mg_core)
mg_apply_flags(mg2722_import_trust_check)
foreach(_mg_case ac03 ac04 ac05 ac06)
    add_test(NAME backlog.r8_449.${_mg_case} COMMAND mg_core_tests mg2722_import_trust_check ${_mg_case})
    set_tests_properties(backlog.r8_449.${_mg_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg2722_import_trust_check ${_mg_case}: OK" TIMEOUT 300)
endforeach()
# MG-3482 backlog.mg3482.ac01..ac02 (part 1 of 2): one part of one section as a named MIDI clip and an audition sound file
# (original offline synthesizer; files in the system temp folder only).
mg_test_program(mg_core_tests mg3482_part_clip_check core_standalone/mg3482_part_clip_check.cpp)
target_link_libraries(mg3482_part_clip_check PRIVATE mg_core)
mg_apply_flags(mg3482_part_clip_check)
foreach(_mg_case ac01 ac02)
    add_test(NAME backlog.mg3482.${_mg_case} COMMAND mg_core_tests mg3482_part_clip_check ${_mg_case})
    set_tests_properties(backlog.mg3482.${_mg_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg3482_part_clip_check ${_mg_case}: OK" TIMEOUT 300)
endforeach()
# MG-3922: a failed second export of a clip keeps the earlier .mid and .wav, byte for byte.
add_test(NAME backlog.cap_0502.part_clip_pair_kept COMMAND mg_core_tests mg3482_part_clip_check pair_kept)
set_tests_properties(backlog.cap_0502.part_clip_pair_kept PROPERTIES PASS_REGULAR_EXPRESSION "mg3482_part_clip_check pair_kept: OK" TIMEOUT 300)
# MG-4254: the adherence check reads a brief's prompt with its reading mark; a typed text with the newest reading.
mg_test_program(mg_core_tests adherence_reading_check core_standalone/adherence_reading_check.cpp)
target_link_libraries(adherence_reading_check PRIVATE mg_core mg_mcp)
mg_apply_flags(adherence_reading_check)
foreach(_mg4254 reading stored report planted)
    add_test(NAME core.adherence_reading_${_mg4254} COMMAND mg_core_tests adherence_reading_check ${_mg4254} "${MG_FIXTURE_DIR}")
    set_tests_properties(core.adherence_reading_${_mg4254} PROPERTIES PASS_REGULAR_EXPRESSION "adherence_reading_check ${_mg4254}: OK" TIMEOUT 300)
endforeach()
# T012: the brief field `reading` in the real MCP answer (tools/list of the built-in server) and a call of evaluate.adherence.
add_test(NAME mcp.adherence_reading_schema COMMAND mg_core_tests adherence_reading_check mcp "${MG_FIXTURE_DIR}")
set_tests_properties(mcp.adherence_reading_schema PROPERTIES PASS_REGULAR_EXPRESSION "adherence_reading_check mcp: OK" TIMEOUT 300)
add_test(NAME mcp.adherence_reading_schema_planted COMMAND mg_core_tests adherence_reading_check mcp_planted "${MG_FIXTURE_DIR}")
set_tests_properties(mcp.adherence_reading_schema_planted PROPERTIES PASS_REGULAR_EXPRESSION "adherence_reading_check mcp_planted: OK" TIMEOUT 300)
# R7-G146 album checks (MG-1419, MG-1415, MG-3107, MG-1421): one in-process driver on a memory workspace (mg_studio_cli, Qt-free, every preset;
# synthetic MGL songs written by the test). Sources in tests/cli/studio/album_g146.
mg_test_program(mg_core_tests album_g146_check "${PROJECT_SOURCE_DIR}/tests/cli/studio/album_g146/album_g146_check.cpp")
target_link_libraries(album_g146_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(album_g146_check)
foreach(_g146 findings:album_finding_located tie:album_arc_identical_tie motif:album_motif_transposed cues:album_cue_cumulative deciding:album_arc_deciding_pair)
    string(REPLACE ":" ";" _g146 "${_g146}")
    list(GET _g146 0 _g146_mode)
    list(GET _g146 1 _g146_name)
    add_test(NAME cli.studio.${_g146_name} COMMAND mg_core_tests album_g146_check ${_g146_mode}
             "${CMAKE_CURRENT_BINARY_DIR}/cli_studio_${_g146_name}")
    set_tests_properties(cli.studio.${_g146_name} PROPERTIES PASS_REGULAR_EXPRESSION "album_g146_check: OK ${_g146_mode}" TIMEOUT 600)
endforeach()
# MG-4154: adding a song keeps the album's planned key, tempo and energy; plan, song version and song values shown together.
# In process on a memory workspace (mg_studio_cli, Qt-free, every preset) over MG-3824's planted cases (read only).
mg_test_program(mg_core_tests album_planned_check "${PROJECT_SOURCE_DIR}/tests/cli/studio/album_planned/album_planned_check.cpp")
target_link_libraries(album_planned_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(album_planned_check)
foreach(_planned cases:album_planned_cases old:album_planned_old_album help:album_planned_help together:album_planned_together)
    string(REPLACE ":" ";" _planned "${_planned}")
    list(GET _planned 0 _planned_mode)
    list(GET _planned 1 _planned_name)
    add_test(NAME cli.studio.${_planned_name} COMMAND mg_core_tests album_planned_check ${_planned_mode}
             "${MG_FIXTURE_DIR}/album_stage/planted" "${CMAKE_CURRENT_BINARY_DIR}/cli_studio_${_planned_name}")
    set_tests_properties(cli.studio.${_planned_name} PROPERTIES PASS_REGULAR_EXPRESSION "album_planned_check: OK ${_planned_mode}" TIMEOUT 600)
endforeach()
# MG-4117: the album stage record (version 3) names each song's version and bible; --check FILE reads records 1, 2 and 3.
# In process on a memory workspace (mg_studio_cli, Qt-free, every preset) over MG-3824's planted cases (read only).
mg_test_program(mg_core_tests album_versions_check "${PROJECT_SOURCE_DIR}/tests/cli/studio/album_versions/album_versions_check.cpp")
target_link_libraries(album_versions_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(album_versions_check)
foreach(_versions_mode bible versions check old)
    add_test(NAME cli.studio.album_versions_${_versions_mode} COMMAND mg_core_tests album_versions_check ${_versions_mode}
             "${MG_FIXTURE_DIR}/album_stage/planted" "${CMAKE_CURRENT_BINARY_DIR}/cli_studio_album_versions_${_versions_mode}")
    set_tests_properties(cli.studio.album_versions_${_versions_mode} PROPERTIES PASS_REGULAR_EXPRESSION "album_versions_check: OK ${_versions_mode}" TIMEOUT 600)
endforeach()
# R7-G147 album checks (MG-1422, MG-1423, MG-1880, MG-1983, MG-1984): one in-process driver on a memory workspace
# (mg_studio_cli, Qt-free, every preset; synthetic MGL songs written by the test). Sources in tests/cli/studio/album_g147.
mg_test_program(mg_core_tests album_g147_check "${PROJECT_SOURCE_DIR}/tests/cli/studio/album_g147/album_g147_check.cpp")
target_link_libraries(album_g147_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(album_g147_check)
foreach(_g147 boundaries:album_boundaries lowenergy:album_low_energy_profile continuity:album_continuity_percentile seamwindow:album_seam_onset_window biblecheck:album_bible_check)
    string(REPLACE ":" ";" _g147 "${_g147}")
    list(GET _g147 0 _g147_mode)
    list(GET _g147 1 _g147_name)
    add_test(NAME cli.studio.${_g147_name} COMMAND mg_core_tests album_g147_check ${_g147_mode}
             "${CMAKE_CURRENT_BINARY_DIR}/cli_studio_${_g147_name}")
    set_tests_properties(cli.studio.${_g147_name} PROPERTIES PASS_REGULAR_EXPRESSION "album_g147_check: OK ${_g147_mode}" TIMEOUT 600)
endforeach()
# MG-1984 AC-1: the album bible guard with one repair turn (scripted repair steps, no provider).
add_test(NAME backlog.cap_0417.ac01_guard_album_bible_one_repair_turn COMMAND mg_core_tests album_g147_check bibleguard
         "${CMAKE_CURRENT_BINARY_DIR}/backlog_cap_0417_ac01")
set_tests_properties(backlog.cap_0417.ac01_guard_album_bible_one_repair_turn PROPERTIES
                     PASS_REGULAR_EXPRESSION "album_g147_check: OK bibleguard" TIMEOUT 600)
# MG-1643 AC-4 (helper block mg1643-ac04): a region replacement reports each new note it drops for a same-pitch overlap
# with a kept note (MG-159 fixture, Qt-free, every preset).
mg_test_program(mg_core_tests replace_region_dropped_check "${PROJECT_SOURCE_DIR}/tests/core_standalone/replace_region_dropped_check.cpp")
target_link_libraries(replace_region_dropped_check PRIVATE mg_core)
mg_apply_flags(replace_region_dropped_check)
add_test(NAME backlog.cap_0231.ac04_replace_region_reports_dropped COMMAND mg_core_tests replace_region_dropped_check "${MG_FIXTURE_DIR}")
set_tests_properties(backlog.cap_0231.ac04_replace_region_reports_dropped PROPERTIES
                     PASS_REGULAR_EXPRESSION "replace_region_dropped_check: OK" TIMEOUT 300)

# MG-1789: studio branch diff --notes lists exactly the changed notes between two revisions and a note F1 per bar
# (Qt-free; in-memory workspaces; specs/1789-*).
mg_test_program(mg_core_tests revision_note_diff_check cli/studio/branch/revision_note_diff_check.cpp)
target_link_libraries(revision_note_diff_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(revision_note_diff_check)
add_test(NAME backlog.cap_0301.ac02_revision_note_diff_exact COMMAND mg_core_tests revision_note_diff_check)
set_tests_properties(backlog.cap_0301.ac02_revision_note_diff_exact PROPERTIES PASS_REGULAR_EXPRESSION "revision_note_diff_check: OK" TIMEOUT 300)
# MG-1642 AC-5 (helper block mg1642-ac05): name a version, list branches and compare two versions chosen by id or name;
# the comparison reports exactly those two fingerprints (core and `studio branch diff`), unknown ids refused, no fallback.
mg_test_program(mg_core_tests compare_by_id_check "${PROJECT_SOURCE_DIR}/tests/core_standalone/compare_by_id_check.cpp")
target_link_libraries(compare_by_id_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(compare_by_id_check)
add_test(NAME backlog.cap_0230.ac05_compare_two_versions_by_id COMMAND mg_core_tests compare_by_id_check)
set_tests_properties(backlog.cap_0230.ac05_compare_two_versions_by_id PROPERTIES
                     PASS_REGULAR_EXPRESSION "compare_by_id_check: OK" TIMEOUT 300)
# MG-5358: the three-list comparison and the key correction show a key by its name, not by a number.
mg_test_program(mg_core_tests mg5358_key_by_name_check core_standalone/mg5358_key_by_name_check.cpp)
target_link_libraries(mg5358_key_by_name_check PRIVATE mg_core)
mg_apply_flags(mg5358_key_by_name_check)
foreach(_mg5358 compare correct pivot)  # pivot: MG-5430
    add_test(NAME core.mg5358.key_by_name.${_mg5358} COMMAND mg_core_tests mg5358_key_by_name_check ${_mg5358})
    set_tests_properties(core.mg5358.key_by_name.${_mg5358} PROPERTIES PASS_REGULAR_EXPRESSION "mg5358_key_by_name_check: OK ${_mg5358}" TIMEOUT 120)
endforeach()
# MG-3327: several previews labelled reference, identical, changed, silent or unavailable, never by a score (Qt-free).
mg_test_program(mg_core_tests preview_outcomes_check core_standalone/preview_outcomes_check.cpp)
target_link_libraries(preview_outcomes_check PRIVATE mg_core)
mg_apply_flags(preview_outcomes_check)
foreach(_mg_case ac01_identical_and_metadata ac01_equal_scores ac02_all_failing ac02_twelve_same ac02_silent ac04_engines changed_in groups notes_not_tracks
        reference_skip resolution same_sound_other_events sc001_mixed)
    add_test(NAME backlog.mg3327.${_mg_case} COMMAND mg_core_tests preview_outcomes_check ${_mg_case})
    set_tests_properties(backlog.mg3327.${_mg_case} PROPERTIES PASS_REGULAR_EXPRESSION "preview_outcomes_check: OK ${_mg_case}" TIMEOUT 120)
endforeach()
# MG-3331: one control of a plan at two values and one seed; each part's changes per bar and, apart from them, its causes (Qt-free).
mg_test_program(mg_core_tests plan_response_check core_standalone/plan_response_check.cpp)
target_link_libraries(plan_response_check PRIVATE mg_core)
mg_apply_flags(plan_response_check)
foreach(_mg_case ac01_inactive ac02_notes_per_bar ac03_notes_vs_velocity ac04_fields_apart ac05_refused ac06_effective ac07_per_instrument
        ac08_one_control ac10_section ac11_overridden added_removed density_is_not_the_parameter doubled_note per_quarter_in_other_metre
        repeat unavailable)
    add_test(NAME backlog.mg3331.${_mg_case} COMMAND mg_core_tests plan_response_check ${_mg_case})
    set_tests_properties(backlog.mg3331.${_mg_case} PROPERTIES PASS_REGULAR_EXPRESSION "plan_response_check: OK ${_mg_case}" TIMEOUT 120)
endforeach()
# MG-2989: the stops and the reachable range of the composition wizard's sliders, against the engine rule.
mg_test_program(mg_core_tests wizard_dial_steps_check core_standalone/wizard_dial_steps_check.cpp)
target_link_libraries(wizard_dial_steps_check PRIVATE mg_core)
mg_apply_flags(wizard_dial_steps_check)
add_test(NAME backlog.cap_2989.ac01_dial_steps COMMAND mg_core_tests wizard_dial_steps_check)
set_tests_properties(backlog.cap_2989.ac01_dial_steps PROPERTIES PASS_REGULAR_EXPRESSION "wizard_dial_steps_check: OK" TIMEOUT 300)
# MG-3362: the wizard's controls against notes per bar, a verdict per preset, planted controls (Qt-free). The full design makes 240 songs.
mg_test_program(mg_core_tests control_sweep_check core_standalone/control_sweep_check.cpp)
target_link_libraries(control_sweep_check PRIVATE mg_core)
mg_apply_flags(control_sweep_check)
foreach(_mg_case full_design planted_inert planted_off_target planted_unavailable repeat target_and_loudness verdict_per_preset verdict_rules)
    add_test(NAME backlog.mg3362.${_mg_case} COMMAND mg_core_tests control_sweep_check ${_mg_case})
    set_tests_properties(backlog.mg3362.${_mg_case} PROPERTIES PASS_REGULAR_EXPRESSION "control_sweep_check: OK ${_mg_case}" TIMEOUT 120)
endforeach()
set_tests_properties(backlog.mg3362.full_design PROPERTIES TIMEOUT 900)
