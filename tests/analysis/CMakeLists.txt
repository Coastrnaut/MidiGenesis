# Tests of the analysis code that stand on their own. Qt-free.
# MG-3056: how long a part sounds, rests or plays shortened notes. Written and compiled, not run.
mg_test_program(mg_core_tests playing_report_check "${CMAKE_CURRENT_LIST_DIR}/playing_report_check.cpp")
target_link_libraries(playing_report_check PRIVATE mg_core)
mg_apply_flags(playing_report_check)
add_test(NAME analysis.playing_report COMMAND mg_core_tests playing_report_check playing_report)
set_tests_properties(analysis.playing_report PROPERTIES PASS_REGULAR_EXPRESSION "playing_report_check playing_report: OK" TIMEOUT 300)
# MG-2999: pedal, gate and overlap are counted. Written and compiled, not run.
add_test(NAME analysis.playing_articulation COMMAND mg_core_tests playing_report_check playing_articulation)
set_tests_properties(analysis.playing_articulation PROPERTIES PASS_REGULAR_EXPRESSION "playing_report_check playing_articulation: OK" TIMEOUT 300)
# MG-3043: playing, stray and silent parts by the bars they sound in (planted songs, one planted wrong report).
mg_test_program(mg_core_tests coverage_report_check "${CMAKE_CURRENT_LIST_DIR}/coverage_report_check.cpp")
target_link_libraries(coverage_report_check PRIVATE mg_core)
mg_apply_flags(coverage_report_check)
foreach(_cr_case states planted)
    add_test(NAME analysis.coverage_report_${_cr_case} COMMAND mg_core_tests coverage_report_check ${_cr_case})
    set_tests_properties(analysis.coverage_report_${_cr_case} PROPERTIES PASS_REGULAR_EXPRESSION "coverage_report_check ${_cr_case}: OK" TIMEOUT 300)
endforeach()
# MG-3045: note counts and sounding time per part and per section (planted songs, two planted wrong reports).
mg_test_program(mg_core_tests density_report_check "${CMAKE_CURRENT_LIST_DIR}/density_report_check.cpp")
target_link_libraries(density_report_check PRIVATE mg_core)
mg_apply_flags(density_report_check)
foreach(_dr_case parts sections planted)
    add_test(NAME analysis.density_report_${_dr_case} COMMAND mg_core_tests density_report_check ${_dr_case})
    set_tests_properties(analysis.density_report_${_dr_case} PROPERTIES PASS_REGULAR_EXPRESSION "density_report_check ${_dr_case}: OK" TIMEOUT 300)
endforeach()
# MG-3042: swell carriers, accent steps within a part, levels within and across roles (planted songs, three planted wrong reports).
mg_test_program(mg_core_tests dynamics_report_check "${CMAKE_CURRENT_LIST_DIR}/dynamics_report_check.cpp")
target_link_libraries(dynamics_report_check PRIVATE mg_core)
mg_apply_flags(dynamics_report_check)
foreach(_dy_case swell accents levels planted)
    add_test(NAME analysis.dynamics_report_${_dy_case} COMMAND mg_core_tests dynamics_report_check ${_dy_case})
    set_tests_properties(analysis.dynamics_report_${_dy_case} PROPERTIES PASS_REGULAR_EXPRESSION "dynamics_report_check ${_dy_case}: OK" TIMEOUT 300)
endforeach()
# MG-3000: role accents, local keys and the metre map, each with its coverage (planted songs, four planted wrong reports).
mg_test_program(mg_core_tests song_context_check "${CMAKE_CURRENT_LIST_DIR}/song_context_check.cpp")
target_link_libraries(song_context_check PRIVATE mg_core)
mg_apply_flags(song_context_check)
foreach(_sc_case accents keys metres planted)
    add_test(NAME analysis.song_context_${_sc_case} COMMAND mg_core_tests song_context_check ${_sc_case})
    set_tests_properties(analysis.song_context_${_sc_case} PROPERTIES PASS_REGULAR_EXPRESSION "song_context_check ${_sc_case}: OK" TIMEOUT 300)
endforeach()
# MG-3027: melody phrases as the phrase-length metric splits them, and no-rest cadence boundaries (three planted wrong reports).
mg_test_program(mg_core_tests phrase_boundaries_check "${CMAKE_CURRENT_LIST_DIR}/phrase_boundaries_check.cpp")
target_link_libraries(phrase_boundaries_check PRIVATE mg_core)
mg_apply_flags(phrase_boundaries_check)
foreach(_pb_case rests cadence planted)
    add_test(NAME analysis.phrase_boundaries_${_pb_case} COMMAND mg_core_tests phrase_boundaries_check ${_pb_case})
    set_tests_properties(analysis.phrase_boundaries_${_pb_case} PROPERTIES PASS_REGULAR_EXPRESSION "phrase_boundaries_check ${_pb_case}: OK" TIMEOUT 300)
endforeach()
# MG-3003: the development metrics' reference cell and the theme after a leading intro (two planted wrong reports).
mg_test_program(mg_core_tests motif_reference_check "${CMAKE_CURRENT_LIST_DIR}/motif_reference_check.cpp")
target_link_libraries(motif_reference_check PRIVATE mg_core)
mg_apply_flags(motif_reference_check)
foreach(_mr_case reference theme planted)
    add_test(NAME analysis.motif_reference_${_mr_case} COMMAND mg_core_tests motif_reference_check ${_mr_case})
    set_tests_properties(analysis.motif_reference_${_mr_case} PROPERTIES PASS_REGULAR_EXPRESSION "motif_reference_check ${_mr_case}: OK" TIMEOUT 300)
endforeach()
# MG-3041: every registered metric on each role's parts alone (analyze --by-role; three planted wrong reports).
mg_test_program(mg_core_tests role_metrics_check "${CMAKE_CURRENT_LIST_DIR}/role_metrics_check.cpp")
target_link_libraries(role_metrics_check PRIVATE mg_core)
mg_apply_flags(role_metrics_check)
foreach(_rm_case split equal planted)
    add_test(NAME analysis.role_metrics_${_rm_case} COMMAND mg_core_tests role_metrics_check ${_rm_case})
    set_tests_properties(analysis.role_metrics_${_rm_case} PROPERTIES PASS_REGULAR_EXPRESSION "role_metrics_check ${_rm_case}: OK" TIMEOUT 300)
endforeach()
# MG-3004: motif report details: bar ranges, sections, pickups, relatives, static flags and a chosen start.
mg_test_program(mg_core_tests motif_details_check "${CMAKE_CURRENT_LIST_DIR}/motif_details_check.cpp")
target_link_libraries(motif_details_check PRIVATE mg_core)
mg_apply_flags(motif_details_check)
foreach(_md_case relatives occurrences chosen planted)
    add_test(NAME analysis.motif_details_${_md_case} COMMAND mg_core_tests motif_details_check ${_md_case})
    set_tests_properties(analysis.motif_details_${_md_case} PROPERTIES PASS_REGULAR_EXPRESSION "motif_details_check ${_md_case}: OK" TIMEOUT 300)
endforeach()
# MG-3378: note time, pedal-sustained time and the arrangement length apart (beats, seconds); three planted wrong reports.
add_test(NAME backlog.mg_3378.ac01_playing COMMAND mg_core_tests playing_report_check durations)
set_tests_properties(backlog.mg_3378.ac01_playing PROPERTIES PASS_REGULAR_EXPRESSION "playing_report_check durations: OK" TIMEOUT 300)
add_test(NAME backlog.mg_3378.ac01_planted COMMAND mg_core_tests playing_report_check planted)
set_tests_properties(backlog.mg_3378.ac01_planted PROPERTIES PASS_REGULAR_EXPRESSION "playing_report_check planted: 4 of 4 rejected[\r\n]+playing_report_check planted: OK" TIMEOUT 300)
# MG-3608: audibility proof cells, verdicts and receipts (synthetic signals and recorded floor readings).
mg_test_program(mg_core_tests audibility_check "${CMAKE_CURRENT_LIST_DIR}/audibility_check.cpp")
target_link_libraries(audibility_check PRIVATE mg_core)
mg_apply_flags(audibility_check)
foreach(_au_case organ_plateau plateau_after_window recorded_floor legacy_rows receipt_stable new_lows tail_window key_cells)
    add_test(NAME analysis.audibility_${_au_case} COMMAND mg_core_tests audibility_check ${_au_case})
    set_tests_properties(analysis.audibility_${_au_case} PROPERTIES PASS_REGULAR_EXPRESSION "audibility_check ${_au_case}: OK" TIMEOUT 300)
endforeach()
# MG-3657: the song factory judge, read-back metrics and likeness (synthetic songs, planted failures per guard).
mg_test_program(mg_core_tests factory_judge_check "${CMAKE_CURRENT_LIST_DIR}/factory_judge_check.cpp")
target_link_libraries(factory_judge_check PRIVATE mg_core)
mg_apply_flags(factory_judge_check)
foreach(_fj_case guards readback likeness rulesets facts)
    add_test(NAME analysis.factory_judge_${_fj_case} COMMAND mg_core_tests factory_judge_check ${_fj_case})
    set_tests_properties(analysis.factory_judge_${_fj_case} PROPERTIES PASS_REGULAR_EXPRESSION "factory_judge_check ${_fj_case}: OK" TIMEOUT 300)
endforeach()
# MG-3671: unisons, answers and the bend reset guard on planted inputs.
mg_test_program(mg_core_tests factory_extra_check "${CMAKE_CURRENT_LIST_DIR}/factory_extra_check.cpp")
target_link_libraries(factory_extra_check PRIVATE mg_core)
mg_apply_flags(factory_extra_check)
foreach(_fx_case bend unisons answers)
    add_test(NAME analysis.factory_extra_${_fx_case} COMMAND mg_core_tests factory_extra_check ${_fx_case})
    set_tests_properties(analysis.factory_extra_${_fx_case} PROPERTIES PASS_REGULAR_EXPRESSION "factory_extra_check ${_fx_case}: OK" TIMEOUT 300)
endforeach()
# MG-3678: the must-sound guards in the core (decisions 140 and 141, mg.kit.keymap/1) on planted MIDI.
mg_test_program(mg_core_tests must_sound_check "${CMAKE_CURRENT_LIST_DIR}/must_sound_check.cpp")
target_link_libraries(must_sound_check PRIVATE mg_core)
mg_apply_flags(must_sound_check)
foreach(_ms_case keymaps key_states silent lengths absolute profile lane_lookup)
    add_test(NAME analysis.must_sound_${_ms_case} COMMAND mg_core_tests must_sound_check ${_ms_case})
    set_tests_properties(analysis.must_sound_${_ms_case} PROPERTIES PASS_REGULAR_EXPRESSION "must_sound_check ${_ms_case}: OK" TIMEOUT 300)
endforeach()
# MG-4576: notes outside an instrument's range or on silent keys of a kit are named before rendering (made-up charts and maps).
mg_test_program(mg_core_tests mg4576_range_check "${CMAKE_CURRENT_LIST_DIR}/mg4576_range_check.cpp")
target_link_libraries(mg4576_range_check PRIVATE mg_core)
mg_apply_flags(mg4576_range_check)
foreach(_rc_case instrument_range sounding_only kit_keys keymap_lanes keymap_kit)
    add_test(NAME analysis.mg4576.${_rc_case} COMMAND mg_core_tests mg4576_range_check ${_rc_case})
    set_tests_properties(analysis.mg4576.${_rc_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg4576_range_check ${_rc_case}: OK" TIMEOUT 300)
endforeach()
# MG-4575: a chart is warned about the silences that hold its song later: one rule for the check and the judge.
mg_test_program(mg_core_tests mg4575_silence_check "${CMAKE_CURRENT_LIST_DIR}/mg4575_silence_check.cpp")
target_link_libraries(mg4575_silence_check PRIVATE mg_core)
mg_apply_flags(mg4575_silence_check)
add_test(NAME core.mg4575.silence_as_judge COMMAND mg_core_tests mg4575_silence_check)
set_tests_properties(core.mg4575.silence_as_judge PROPERTIES PASS_REGULAR_EXPRESSION "mg4575_silence_check: OK" TIMEOUT 300)
# MG-4577: every finding of the judge gives its bars, its chart lines or "whole song" beside today's sentence (made-up songs).
mg_test_program(mg_core_tests mg4577_judge_places_check "${CMAKE_CURRENT_LIST_DIR}/mg4577_judge_places_check.cpp")
target_link_libraries(mg4577_judge_places_check PRIVATE mg_core)
mg_apply_flags(mg4577_judge_places_check)
foreach(_jp_case finding_bars every_rule_has_a_place old_fields_same)
    add_test(NAME analysis.mg4577.${_jp_case} COMMAND mg_core_tests mg4577_judge_places_check ${_jp_case})
    set_tests_properties(analysis.mg4577.${_jp_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg4577_judge_places_check ${_jp_case}: OK" TIMEOUT 300)
endforeach()
# MG-3676: the versioned note matcher mg.match/1 and the side-by-side comparison on planted MIDI.
mg_test_program(mg_core_tests match_check "${CMAKE_CURRENT_LIST_DIR}/match_check.cpp")
target_link_libraries(match_check PRIVATE mg_core)
mg_apply_flags(match_check)
foreach(_mc_case descriptor chord modes hook compare)
    add_test(NAME analysis.match_${_mc_case} COMMAND mg_core_tests match_check ${_mc_case})
    set_tests_properties(analysis.match_${_mc_case} PROPERTIES PASS_REGULAR_EXPRESSION "match_check ${_mc_case}: OK" TIMEOUT 300)
endforeach()
# MG-3681 follow-up: the silent_140 and length_141 regression cases on MG-3678's core guards (silentNew, lengthCheck).
add_test(NAME regress.silent_140 COMMAND mg_core_tests must_sound_check silent)
set_tests_properties(regress.silent_140 PROPERTIES PASS_REGULAR_EXPRESSION "must_sound_check silent: OK" TIMEOUT 300)
add_test(NAME regress.length_141 COMMAND mg_core_tests must_sound_check lengths)
set_tests_properties(regress.length_141 PROPERTIES PASS_REGULAR_EXPRESSION "must_sound_check lengths: OK" TIMEOUT 300)
# MG-3684: the industrial lead-lane map reader on planted maps and the embedded map against its manifest row.
mg_test_program(mg_core_tests lead_map_check "${CMAKE_CURRENT_LIST_DIR}/lead_map_check.cpp")
target_link_libraries(lead_map_check PRIVATE mg_core)
mg_apply_flags(lead_map_check)
add_test(NAME analysis.lead_map_reader COMMAND mg_core_tests lead_map_check reader)
set_tests_properties(analysis.lead_map_reader PROPERTIES PASS_REGULAR_EXPRESSION "lead_map_check reader: OK" TIMEOUT 300)
add_test(NAME analysis.lead_map_embedded COMMAND mg_core_tests lead_map_check embedded "${PROJECT_SOURCE_DIR}/resources/MANIFEST.json")
set_tests_properties(analysis.lead_map_embedded PROPERTIES PASS_REGULAR_EXPRESSION "lead_map_check embedded: OK" TIMEOUT 300)
# MG-3683: the industrial weight profile v2 beside v1: band rule, quantiles, split, profile document, calibration, the v1
# migration pins (values captured before MG-3683) and the committed industrial-v2 resource; amendment 003: the anchored
# composite (anchor) and research's destructive operators C1/C2/C8 on industrial-035 (gameability).
mg_test_program(mg_core_tests profile_calibration_check "${CMAKE_CURRENT_LIST_DIR}/profile_calibration_check.cpp")
target_link_libraries(profile_calibration_check PRIVATE mg_core)
mg_apply_flags(profile_calibration_check)
foreach(_pc_case bands quantiles document calibrate migration resource partial anchor gameability)
    add_test(NAME analysis.profile_calibration_${_pc_case} COMMAND mg_core_tests profile_calibration_check ${_pc_case}
        "${PROJECT_SOURCE_DIR}/tests/fixtures/chart/funk-002.mgchart" "${PROJECT_SOURCE_DIR}/tests/fixtures/chart/industrial-035.mgchart")
    set_tests_properties(analysis.profile_calibration_${_pc_case} PROPERTIES PASS_REGULAR_EXPRESSION "profile_calibration_check ${_pc_case}: OK" TIMEOUT 300)
endforeach()
set_tests_properties(analysis.profile_calibration_gameability PROPERTIES TIMEOUT 900)  # about 3 min alone: ~95 full analyses
# MG-3706: cross-genre range profiles. range_migration: every built-in profile's chart composite on the MG-3683 fixtures
# against goldens written before MG-3706 changed analysis.cpp (SC-001); edit_operators: C0-C10 on synthetic MIDI;
# range_profile: declaration, statistics reader, screen order and clusters, builder and range scoring. Synthetic inputs only.
mg_test_program(mg_core_tests range_migration_check "${CMAKE_CURRENT_LIST_DIR}/range_migration_check.cpp")
target_link_libraries(range_migration_check PRIVATE mg_core)
mg_apply_flags(range_migration_check)
add_test(NAME analysis.range_migration COMMAND mg_core_tests range_migration_check check
    "${PROJECT_SOURCE_DIR}/tests/resources/analysis/range/goldens/composites.txt"
    "${PROJECT_SOURCE_DIR}/tests/fixtures/chart/funk-002.mgchart" "${PROJECT_SOURCE_DIR}/tests/fixtures/chart/industrial-035.mgchart")
set_tests_properties(analysis.range_migration PROPERTIES PASS_REGULAR_EXPRESSION "range_migration_check check: OK" TIMEOUT 600)
# MG-3707: the damaging-edit gate on planted metric tables (no dataset, no MIDI).
mg_test_program(mg_core_tests range_gate_check "${CMAKE_CURRENT_LIST_DIR}/range_gate_check.cpp")
target_link_libraries(range_gate_check PRIVATE mg_core)
mg_apply_flags(range_gate_check)
foreach(_rg_case gate candidate)
    add_test(NAME analysis.range_gate_${_rg_case} COMMAND mg_core_tests range_gate_check ${_rg_case})
    set_tests_properties(analysis.range_gate_${_rg_case} PROPERTIES PASS_REGULAR_EXPRESSION "range_gate_check ${_rg_case}: OK" TIMEOUT 300)
endforeach()
mg_test_program(mg_core_tests edit_operators_check "${CMAKE_CURRENT_LIST_DIR}/edit_operators_check.cpp")
target_link_libraries(edit_operators_check PRIVATE mg_core)
mg_apply_flags(edit_operators_check)
foreach(_eo_case operators edges format0 table)
    add_test(NAME analysis.edit_operators_${_eo_case} COMMAND mg_core_tests edit_operators_check ${_eo_case})
    set_tests_properties(analysis.edit_operators_${_eo_case} PROPERTIES PASS_REGULAR_EXPRESSION "edit_operators_check ${_eo_case}: OK" TIMEOUT 300)
endforeach()
mg_test_program(mg_core_tests range_profile_check "${CMAKE_CURRENT_LIST_DIR}/range_profile_check.cpp")
target_link_libraries(range_profile_check PRIVATE mg_core)
mg_apply_flags(range_profile_check)
foreach(_rp_case declaration order stats screen build scoring guard paths sources candidate resource report)
    set(_rp_arg "${PROJECT_SOURCE_DIR}/resources/MANIFEST.json")
    if(_rp_case STREQUAL "report")
        set(_rp_arg "${PROJECT_SOURCE_DIR}/tests/fixtures/chart/funk-002.mgchart")
    endif()
    add_test(NAME analysis.range_profile_${_rp_case} COMMAND mg_core_tests range_profile_check ${_rp_case} "${_rp_arg}")
    set_tests_properties(analysis.range_profile_${_rp_case} PROPERTIES PASS_REGULAR_EXPRESSION "range_profile_check ${_rp_case}: OK" TIMEOUT 300)
endforeach()
# MG-3688: genre selection of weights and kit keymap; parity with accept.py through one expected file.
mg_test_program(mg_core_tests genre_selection_check "${CMAKE_CURRENT_LIST_DIR}/genre_selection_check.cpp")
target_link_libraries(genre_selection_check PRIVATE mg_core)
mg_apply_flags(genre_selection_check)
add_test(NAME analysis.genre_selection_parity COMMAND mg_core_tests genre_selection_check parity
    "${PROJECT_SOURCE_DIR}/tests/fixtures/genre/selection-expected.json")
set_tests_properties(analysis.genre_selection_parity PROPERTIES PASS_REGULAR_EXPRESSION "genre_selection_check parity: OK" TIMEOUT 300)
# MG-3715: the graded CHART (decision 271) and the v4 pass check on planted songs: rules, term shapes, families, two
# synthetic genres, every gate reason and each located fault family with its exemption.
mg_test_program(mg_core_tests v4_target_check "${CMAKE_CURRENT_LIST_DIR}/v4_target_check.cpp")
target_link_libraries(v4_target_check PRIVATE mg_core)
mg_apply_flags(v4_target_check)
foreach(_tg_case rules term_shapes families threshold genres gate blocks clash wrong_chord clutter stab)
    add_test(NAME analysis.fault_${_tg_case} COMMAND mg_core_tests v4_target_check ${_tg_case})
    set_tests_properties(analysis.fault_${_tg_case} PROPERTIES PASS_REGULAR_EXPRESSION "v4_target_check ${_tg_case}: OK" TIMEOUT 300)
endforeach()
# MG-1467: section texture trace (role entries and exits beside the count) and the carried MG-1505 AC-1 trajectories.
mg_test_program(mg_core_tests section_texture_check "${CMAKE_CURRENT_LIST_DIR}/section_texture_check.cpp")
target_link_libraries(section_texture_check PRIVATE mg_core)
mg_apply_flags(section_texture_check)
add_test(NAME backlog.cap_0144.ac01_trace_role_entrie_exit_section COMMAND mg_core_tests section_texture_check texture)
add_test(NAME backlog.cap_0166.ac01_show_entering_dropped_voice COMMAND mg_core_tests section_texture_check trajectory)
set_tests_properties(backlog.cap_0144.ac01_trace_role_entrie_exit_section backlog.cap_0166.ac01_show_entering_dropped_voice
                     PROPERTIES PASS_REGULAR_EXPRESSION "section_texture_check: OK" TIMEOUT 300)
# MG-1471: located line clash report (boundary clash located, unison and octave doublings apart).
mg_test_program(mg_core_tests line_clashes_check "${CMAKE_CURRENT_LIST_DIR}/line_clashes_check.cpp")
target_link_libraries(line_clashes_check PRIVATE mg_core)
mg_apply_flags(line_clashes_check)
add_test(NAME backlog.cap_0148.ac01_locate_line_clashe_across_section_bo COMMAND mg_core_tests line_clashes_check)
set_tests_properties(backlog.cap_0148.ac01_locate_line_clashe_across_section_bo PROPERTIES PASS_REGULAR_EXPRESSION "line_clashes_check: OK" TIMEOUT 300)
# MG-1472: harmony overlay (analysed chords apart, provenance marks, spelling explanation, registry card tooltip) and the
# carried MG-1470 AC-1 passage states.
mg_test_program(mg_core_tests harmony_overlay_check "${CMAKE_CURRENT_LIST_DIR}/harmony_overlay_check.cpp")
target_link_libraries(harmony_overlay_check PRIVATE mg_core)
mg_apply_flags(harmony_overlay_check)
add_test(NAME backlog.cap_0149.ac01_show_analysis_harmony_overlay_apart_ COMMAND mg_core_tests harmony_overlay_check overlay)
add_test(NAME backlog.cap_0149.ac03_explain_enharmonic_spelling_choice COMMAND mg_core_tests harmony_overlay_check spelling)
add_test(NAME backlog.cap_0149.ac04_mark_authored_inferred_harmony_annot COMMAND mg_core_tests harmony_overlay_check provenance)
add_test(NAME backlog.cap_0149.ac05_metric_card_tooltip_verbatim COMMAND mg_core_tests harmony_overlay_check tooltip)
add_test(NAME backlog.cap_0147.ac01_separate_no_chord_data_unanalysed_pa COMMAND mg_core_tests harmony_overlay_check passages)
set_tests_properties(backlog.cap_0149.ac01_show_analysis_harmony_overlay_apart_ backlog.cap_0149.ac03_explain_enharmonic_spelling_choice
                     backlog.cap_0149.ac04_mark_authored_inferred_harmony_annot backlog.cap_0149.ac05_metric_card_tooltip_verbatim
                     backlog.cap_0147.ac01_separate_no_chord_data_unanalysed_pa
                     PROPERTIES PASS_REGULAR_EXPRESSION "harmony_overlay_check: OK" TIMEOUT 300)
# Wave-1 group G023: read-only song measures on planted songs. MG-1647: the expectation explanation names only the
# model's inputs.
mg_test_program(mg_core_tests song_measure_check "${CMAKE_CURRENT_LIST_DIR}/song_measure_check.cpp")
target_link_libraries(song_measure_check PRIVATE mg_core)
mg_apply_flags(song_measure_check)
add_test(NAME backlog.cap_0233.ac01_expectation_explanation_only_model_inputs COMMAND mg_core_tests song_measure_check expectancy)
set_tests_properties(backlog.cap_0233.ac01_expectation_explanation_only_model_inputs PROPERTIES
    PASS_REGULAR_EXPRESSION "song_measure_check expectancy: OK" TIMEOUT 300)
# MG-1648: an untagged literal repeat is a motif; an ostinato is not.
add_test(NAME backlog.cap_0234.ac01_untagged_motif_found_ostinato_not COMMAND mg_core_tests song_measure_check motifs)
set_tests_properties(backlog.cap_0234.ac01_untagged_motif_found_ostinato_not PROPERTIES
    PASS_REGULAR_EXPRESSION "song_measure_check motifs: OK" TIMEOUT 300)
# MG-1649: a lead gap under a playing band is not a dead section.
add_test(NAME backlog.cap_0234.ac02_lead_gap_not_dead_section COMMAND mg_core_tests song_measure_check dead)
set_tests_properties(backlog.cap_0234.ac02_lead_gap_not_dead_section PROPERTIES
    PASS_REGULAR_EXPRESSION "song_measure_check dead: OK" TIMEOUT 300)
# MG-2029: form inference from the notes (labels ignored): planted forms, a transposed chorus, renamed labels, a held pedal.
mg_test_program(mg_core_tests form_inference_check "${CMAKE_CURRENT_LIST_DIR}/form_inference_check.cpp")
target_link_libraries(form_inference_check PRIVATE mg_core)
mg_apply_flags(form_inference_check)
add_test(NAME evaluation.form_inference COMMAND mg_core_tests form_inference_check)
set_tests_properties(evaluation.form_inference PROPERTIES PASS_REGULAR_EXPRESSION "form_inference_check: OK" TIMEOUT 300)
# MG-1420: section boundary cadence labels (closing, open, unknown; fewer unknowns than the seam cadence on the
# constructed fixture set) and the punch joins (both joins and sides, empty scope undefined).
mg_test_program(mg_core_tests boundary_cadence_check "${CMAKE_CURRENT_LIST_DIR}/boundary_cadence_check.cpp")
target_link_libraries(boundary_cadence_check PRIVATE mg_core)
mg_apply_flags(boundary_cadence_check)
add_test(NAME core.analysis.boundary_cadence_labels COMMAND mg_core_tests boundary_cadence_check labels)
set_tests_properties(core.analysis.boundary_cadence_labels PROPERTIES PASS_REGULAR_EXPRESSION "boundary_cadence_check labels: OK" TIMEOUT 300)
add_test(NAME core.analysis.punch_joins COMMAND mg_core_tests boundary_cadence_check joins)
set_tests_properties(core.analysis.punch_joins PROPERTIES PASS_REGULAR_EXPRESSION "boundary_cadence_check joins: OK" TIMEOUT 300)
# MG-1422 (part 2): the boundary report, novelty proposals and the play range (constructed songs, no copied music).
mg_test_program(mg_core_tests boundary_report_check "${CMAKE_CURRENT_LIST_DIR}/boundary_report_check.cpp")
target_link_libraries(boundary_report_check PRIVATE mg_core)
mg_apply_flags(boundary_report_check)
add_test(NAME core.analysis.boundary_novelty_proposals COMMAND mg_core_tests boundary_report_check)
set_tests_properties(core.analysis.boundary_novelty_proposals PROPERTIES PASS_REGULAR_EXPRESSION "boundary_report_check: OK" TIMEOUT 300)
# MG-3716: the edit gates match notes by lane and onset and count against the parent's section map (v4 pilot false positives).
add_test(NAME analysis.fault_gate_matching COMMAND mg_core_tests v4_target_check gate_matching "${PROJECT_SOURCE_DIR}/tests/fixtures/target/gate-matching")
set_tests_properties(analysis.fault_gate_matching PROPERTIES PASS_REGULAR_EXPRESSION "v4_target_check gate_matching: OK" TIMEOUT 300)
# MG-3721: the v4 check's range row is parent-relative (research chart2 §18.3).
add_test(NAME analysis.fault_range_parent_relative COMMAND mg_core_tests v4_target_check range_parent)
set_tests_properties(analysis.fault_range_parent_relative PROPERTIES PASS_REGULAR_EXPRESSION "v4_target_check range_parent: OK" TIMEOUT 300)
# MG-3722: range bounds by General MIDI program (decision 302, research §18.4 and P3).
add_test(NAME analysis.range_bounds_program COMMAND mg_core_tests v4_target_check range_bounds)
set_tests_properties(analysis.range_bounds_program PROPERTIES PASS_REGULAR_EXPRESSION "v4_target_check range_bounds: OK" TIMEOUT 300)
# MG-3725: an unmeasured configured v4 gate refuses with <gate>_not_measured (research P1).
add_test(NAME analysis.gate_not_measured_refuses COMMAND mg_core_tests v4_target_check not_measured)
set_tests_properties(analysis.gate_not_measured_refuses PROPERTIES PASS_REGULAR_EXPRESSION "v4_target_check not_measured: OK" TIMEOUT 300)
# MG-3718 (research 16a): the hook gate is measured by position or fails hook_not_measured (MG-3725).
add_test(NAME analysis.fault_hook_measured COMMAND mg_core_tests v4_target_check hook)
set_tests_properties(analysis.fault_hook_measured PROPERTIES PASS_REGULAR_EXPRESSION "v4_target_check hook: OK" TIMEOUT 300)
# MG-1486: playability profile (simultaneous-note limit and keyboard hand span, located by bar and note).
mg_test_program(mg_core_tests playability_profile_check "${CMAKE_CURRENT_LIST_DIR}/playability_profile_check.cpp")
target_link_libraries(playability_profile_check PRIVATE mg_core)
mg_apply_flags(playability_profile_check)
add_test(NAME core.analysis.playability_profile COMMAND mg_core_tests playability_profile_check)
set_tests_properties(core.analysis.playability_profile PROPERTIES PASS_REGULAR_EXPRESSION "playability_profile_check: OK" TIMEOUT 300)
# MG-1487: interlock reading anchored to a selected phrase (busiest part and gap fill within the phrase).
mg_test_program(mg_core_tests phrase_interlock_check "${CMAKE_CURRENT_LIST_DIR}/phrase_interlock_check.cpp")
target_link_libraries(phrase_interlock_check PRIVATE mg_core)
mg_apply_flags(phrase_interlock_check)
add_test(NAME core.metric.interlock_selected_phrase COMMAND mg_core_tests phrase_interlock_check)
set_tests_properties(core.metric.interlock_selected_phrase PROPERTIES PASS_REGULAR_EXPRESSION "phrase_interlock_check: OK" TIMEOUT 300)
# MG-1485, MG-2051, MG-2063, MG-2074 core.metrics_identity_w1: every metric value registered before the group (recorded at
# main 30478fb939, before any src/ edit) stays byte-identical on the MGL genre plans, the chart fixtures and two inline
# songs; only rows of new ids may appear. The expected file is never re-recorded to make this test pass.
mg_test_program(mg_core_tests metrics_identity_w1_check "${CMAKE_CURRENT_LIST_DIR}/metrics_identity_w1_check.cpp")
target_link_libraries(metrics_identity_w1_check PRIVATE mg_core)
mg_apply_flags(metrics_identity_w1_check)
add_test(NAME core.metrics_identity_w1 COMMAND mg_core_tests metrics_identity_w1_check check "${PROJECT_SOURCE_DIR}"
         "${CMAKE_CURRENT_LIST_DIR}/expected/metrics_identity_w1.tsv")
set_tests_properties(core.metrics_identity_w1 PROPERTIES PASS_REGULAR_EXPRESSION "metrics_identity_w1_check: OK" TIMEOUT 600)
# Group feat/w1-metrics-research planted checks: MG-1485 relative register (known answers; transposes +1/+7/+12/-12/-5 over
# three planted songs and the four MG-3716 gate-matching charts), MG-2051 coordination descriptors, MG-2063 versioned
# fixes and weighted chromaticism, MG-2074 accent alignment by beat grouping, MG-2045 shared motifs (Qt-free).
mg_test_program(mg_core_tests research_metrics_check "${CMAKE_CURRENT_LIST_DIR}/research_metrics_check.cpp")
target_link_libraries(research_metrics_check PRIVATE mg_core)
mg_apply_flags(research_metrics_check)
add_test(NAME core.relative_register_known COMMAND mg_core_tests research_metrics_check relative_register_known)
set_tests_properties(core.relative_register_known PROPERTIES PASS_REGULAR_EXPRESSION "research_metrics_check relative_register_known: OK" TIMEOUT 300)
add_test(NAME core.relative_register_metamorphic COMMAND mg_core_tests research_metrics_check relative_register_metamorphic "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.relative_register_metamorphic PROPERTIES PASS_REGULAR_EXPRESSION "research_metrics_check relative_register_metamorphic: OK" TIMEOUT 300)
add_test(NAME core.coordination_onset_alignment COMMAND mg_core_tests research_metrics_check onset_alignment)
set_tests_properties(core.coordination_onset_alignment PROPERTIES PASS_REGULAR_EXPRESSION "research_metrics_check onset_alignment: OK" TIMEOUT 300)
add_test(NAME core.coordination_range_overlap COMMAND mg_core_tests research_metrics_check range_overlap)
set_tests_properties(core.coordination_range_overlap PROPERTIES PASS_REGULAR_EXPRESSION "research_metrics_check range_overlap: OK" TIMEOUT 300)
add_test(NAME core.coordination_late_surprise COMMAND mg_core_tests research_metrics_check late_surprise)
set_tests_properties(core.coordination_late_surprise PROPERTIES PASS_REGULAR_EXPRESSION "research_metrics_check late_surprise: OK" TIMEOUT 300)
add_test(NAME core.coordination_hierarchy_depth COMMAND mg_core_tests research_metrics_check hierarchy_depth)
set_tests_properties(core.coordination_hierarchy_depth PROPERTIES PASS_REGULAR_EXPRESSION "research_metrics_check hierarchy_depth: OK" TIMEOUT 300)
add_test(NAME analysis.voice_pairs_tracks COMMAND mg_core_tests research_metrics_check voice_pairs_tracks)
set_tests_properties(analysis.voice_pairs_tracks PROPERTIES PASS_REGULAR_EXPRESSION "research_metrics_check voice_pairs_tracks: OK" TIMEOUT 300)
add_test(NAME analysis.closing_tonic_section COMMAND mg_core_tests research_metrics_check closing_tonic_section)
set_tests_properties(analysis.closing_tonic_section PROPERTIES PASS_REGULAR_EXPRESSION "research_metrics_check closing_tonic_section: OK" TIMEOUT 300)
add_test(NAME analysis.all_lead_tracks COMMAND mg_core_tests research_metrics_check all_lead_tracks)
set_tests_properties(analysis.all_lead_tracks PROPERTIES PASS_REGULAR_EXPRESSION "research_metrics_check all_lead_tracks: OK" TIMEOUT 300)
add_test(NAME analysis.chromaticism_weighted COMMAND mg_core_tests research_metrics_check chromaticism_weighted)
set_tests_properties(analysis.chromaticism_weighted PROPERTIES PASS_REGULAR_EXPRESSION "research_metrics_check chromaticism_weighted: OK" TIMEOUT 300)
add_test(NAME backlog.cap_0477d.ac01_accent_metric_real_bar_grouping COMMAND mg_core_tests research_metrics_check accent_grouping)
set_tests_properties(backlog.cap_0477d.ac01_accent_metric_real_bar_grouping PROPERTIES PASS_REGULAR_EXPRESSION "research_metrics_check accent_grouping: OK" TIMEOUT 300)
add_test(NAME backlog.cap_0461.ac01_require_pitch_match_shared_motif COMMAND mg_core_tests research_metrics_check shared_motif)
set_tests_properties(backlog.cap_0461.ac01_require_pitch_match_shared_motif PROPERTIES PASS_REGULAR_EXPRESSION "research_metrics_check shared_motif: OK" TIMEOUT 300)
# MG-3724 round 2 (decision 309, research chart2 §22): parent-fixed families and capped hook_development/energy_arc in a check.
add_test(NAME analysis.chart_credited_families COMMAND mg_core_tests v4_target_check credited)
set_tests_properties(analysis.chart_credited_families PROPERTIES PASS_REGULAR_EXPRESSION "v4_target_check credited: OK" TIMEOUT 300)
# MG-2159: the declared style (then genre) picks the composite profile without --weights; catalogue profiles only. Qt-free.
mg_test_program(mg_core_tests declared_profile_check "${CMAKE_CURRENT_LIST_DIR}/declared_profile_check.cpp")
target_link_libraries(declared_profile_check PRIVATE mg_core)
mg_apply_flags(declared_profile_check)
add_test(NAME backlog.cap_0527.ac01_choose_analysis_profile_declared_sty COMMAND mg_core_tests declared_profile_check)
set_tests_properties(backlog.cap_0527.ac01_choose_analysis_profile_declared_sty PROPERTIES PASS_REGULAR_EXPRESSION "declared_profile_check: OK" TIMEOUT 300)
# MG-2153: the reference guard (registered Q9 rule 9a and 9b, and the per-run verdict with the overlap alarm) on planted
# synthetic references. Qt-free.
mg_test_program(mg_core_tests reference_guard_check "${CMAKE_CURRENT_LIST_DIR}/reference_guard_check.cpp")
target_link_libraries(reference_guard_check PRIVATE mg_core)
mg_apply_flags(reference_guard_check)
add_test(NAME backlog.cap_0521.ac01_q9_rule_initial_state_and_injection COMMAND mg_core_tests reference_guard_check ac01)
set_tests_properties(backlog.cap_0521.ac01_q9_rule_initial_state_and_injection PROPERTIES PASS_REGULAR_EXPRESSION "reference_guard_check ac01: OK" TIMEOUT 300)
# MG-1366 AC-2: the same check of requests and results, under its own ledger name.
add_test(NAME backlog.cap_0080.ac02_scan_request_injected_reference_mate COMMAND mg_core_tests reference_guard_check ac01)
set_tests_properties(backlog.cap_0080.ac02_scan_request_injected_reference_mate PROPERTIES PASS_REGULAR_EXPRESSION "reference_guard_check ac01: OK" TIMEOUT 300)
add_test(NAME backlog.cap_0521.ac02_run_guard_empty_state_no_reference COMMAND mg_core_tests reference_guard_check ac02)
set_tests_properties(backlog.cap_0521.ac02_run_guard_empty_state_no_reference PROPERTIES PASS_REGULAR_EXPRESSION "reference_guard_check ac02: OK" TIMEOUT 300)
# MG-2995: the parts and roles shown before a MIDI file is opened, and the choice of the lead track (Qt-free).
mg_test_program(mg_core_tests import_preview_check core_standalone/import_preview_check.cpp)
target_link_libraries(import_preview_check PRIVATE mg_core)
mg_apply_flags(import_preview_check)
add_test(NAME midi.import_preview_lead COMMAND mg_core_tests import_preview_check)
set_tests_properties(midi.import_preview_lead PROPERTIES PASS_REGULAR_EXPRESSION "import_preview_check: OK")
# MG-2277 (extends MG-017): correct an imported song's opening key and meter without changing its timing (Qt-free).
mg_test_program(mg_core_tests mg2277_notation_correction core_standalone/mg2277_notation_correction.cpp)
target_link_libraries(mg2277_notation_correction PRIVATE mg_core)
mg_apply_flags(mg2277_notation_correction)
add_test(NAME backlog.r8_004.ac01 COMMAND mg_core_tests mg2277_notation_correction)
set_tests_properties(backlog.r8_004.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2277_notation_correction ac01: OK" TIMEOUT 300)
