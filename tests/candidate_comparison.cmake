# Studio 2.0 candidate comparison and audition (MG-497..MG-511). Included from tests/CMakeLists.txt. Qt-free checks link
# only mg_core and run in every preset including core-only; the Qt panel tests live in tests/gui (glob).

# MG-497: candidate browser - every stored candidate once with record fields, status from durable decisions, independent
# filter oracle for every facet value and combinations, reopen identical, zero writes, damaged event error, 500 timing.
mg_test_program(mg_core_tests candidate_browser_check core_standalone/candidate_browser_check.cpp)
target_link_libraries(candidate_browser_check PRIVATE mg_core)
mg_apply_flags(candidate_browser_check)
add_test(NAME core.candidate_browser COMMAND mg_core_tests candidate_browser_check)
set_tests_properties(core.candidate_browser PROPERTIES PASS_REGULAR_EXPRESSION "candidate_browser_check: OK" TIMEOUT 300)

# MG-498: before/after note diff - independent exact-note fixture with literal expectations (kinds, IDs, changed fields,
# bar and beat across a meter change, cues, labels), identity and swap, out-of-range refusal; stored candidates (counts
# equal the record, candidate pair vs an independent ID-keyed oracle, different-base refusal, no writes).
mg_test_program(mg_core_tests note_diff_check core_standalone/note_diff_check.cpp)
target_link_libraries(note_diff_check PRIVATE mg_core)
mg_apply_flags(note_diff_check)
add_test(NAME core.note_diff COMMAND mg_core_tests note_diff_check)
set_tests_properties(core.note_diff PROPERTIES PASS_REGULAR_EXPRESSION "note_diff_check: OK" TIMEOUT 300)

# MG-499: side-by-side roll - viewport synchronization (scroll, zoom, row height; size kept), selection mapping by
# stable ID with the IDs that have no counterpart, read-only sink refusing every note and controller edit.
mg_test_program(mg_core_tests compare_sync_check core_standalone/compare_sync_check.cpp)
target_link_libraries(compare_sync_check PRIVATE mg_core)
mg_apply_flags(compare_sync_check)
add_test(NAME core.compare_sync COMMAND mg_core_tests compare_sync_check)
set_tests_properties(core.compare_sync PROPERTIES PASS_REGULAR_EXPRESSION "compare_sync_check: OK" TIMEOUT 300)

# MG-500: A/B playback plan - candidate settings aligned to the original per shared track (each replacement reported),
# the same preview mix on both, content keys, same-tick switch mapping across tempo maps with clamping.
mg_test_program(mg_core_tests ab_audition_check core_standalone/ab_audition_check.cpp)
target_link_libraries(ab_audition_check PRIVATE mg_core)
mg_apply_flags(ab_audition_check)
add_test(NAME core.ab_audition COMMAND mg_core_tests ab_audition_check)
set_tests_properties(core.ab_audition PROPERTIES PASS_REGULAR_EXPRESSION "ab_audition_check: OK" TIMEOUT 300)
# MG-1072 (refactor group F20-AC03, aligned AC04 case): aligned audition of 2..8 variants from a selected bar through a recording
# transport stub (same bar/beat on switch, releases, stop/cancel with all-notes-off, preview crash clean-up).
mg_test_program(mg_core_tests audition_align_check core_standalone/audition_align_check.cpp)
target_link_libraries(audition_align_check PRIVATE mg_core)
mg_apply_flags(audition_align_check)
add_test(NAME core.audition_align COMMAND mg_core_tests audition_align_check)
set_tests_properties(core.audition_align PROPERTIES PASS_REGULAR_EXPRESSION "audition_align_check: OK" TIMEOUT 300)

# MG-501: loop region audition - hand-written tick and second boundaries across a tempo change (bar 9) and a meter
# change (bar 11) for every bar and context windows, clamping at both ends, refusals, song unchanged.
mg_test_program(mg_core_tests loop_region_check core_standalone/loop_region_check.cpp)
target_link_libraries(loop_region_check PRIVATE mg_core)
mg_apply_flags(loop_region_check)
add_test(NAME core.loop_region COMMAND mg_core_tests loop_region_check)
set_tests_properties(core.loop_region PROPERTIES PASS_REGULAR_EXPRESSION "loop_region_check: OK" TIMEOUT 300)
# MG-1427: the lead-in plays on the first pass only; a shifted audition leaves the song unchanged.
mg_test_program(mg_core_tests loop_region_passes_check core_standalone/loop_region_passes_check.cpp)
target_link_libraries(loop_region_passes_check PRIVATE mg_core)
mg_apply_flags(loop_region_passes_check)
add_test(NAME core.loop_region.lead_in_first_pass_and_transpose COMMAND mg_core_tests loop_region_passes_check)
set_tests_properties(core.loop_region.lead_in_first_pass_and_transpose PROPERTIES
    PASS_REGULAR_EXPRESSION "loop_region_passes_check: OK" TIMEOUT 300)
include("${CMAKE_CURRENT_LIST_DIR}/ab_player.cmake")

# MG-1287 (backlog.cap_0001.ac01): the A/B player's passage audition within the rendered-audio memory limit, with peak
# and steady memory reported (specs/1287-mg-1287-privacy-provider-a-b-player-musician-interact).
mg_test_program(mg_core_tests ab_passage_audition_check core_standalone/ab_passage_audition_check.cpp)
target_link_libraries(ab_passage_audition_check PRIVATE mg_core)
mg_apply_flags(ab_passage_audition_check)
add_test(NAME backlog.cap_0001.ac01_audition_section_local_render_within COMMAND mg_core_tests ab_passage_audition_check)
set_tests_properties(backlog.cap_0001.ac01_audition_section_local_render_within PROPERTIES
    PASS_REGULAR_EXPRESSION "ab_passage_audition_check: OK" TIMEOUT 300)

# MG-1452 (CAP-0133 part 2): an edited MIDI file comes back as a candidate on a draft branch at the version it was
# exported from (named or from the MG-510 manifest), with per-category counts; no branch head moves; refusals store nothing.
mg_test_program(mg_core_tests reimport_candidate_check core_standalone/reimport_candidate_check.cpp)
target_link_libraries(reimport_candidate_check PRIVATE mg_core)
mg_apply_flags(reimport_candidate_check)
add_test(NAME core.candidate.reimport_against_origin COMMAND mg_core_tests reimport_candidate_check)
set_tests_properties(core.candidate.reimport_against_origin PROPERTIES PASS_REGULAR_EXPRESSION "reimport_candidate_check: OK" TIMEOUT 300)
# MG-1453 (CAP-0133 part 3): a section reorder as a candidate on its own draft branch; the inverse restores plan and SMF bytes.
mg_test_program(mg_core_tests reorder_candidate_check core_standalone/reorder_candidate_check.cpp)
target_link_libraries(reorder_candidate_check PRIVATE mg_core)
mg_apply_flags(reorder_candidate_check)
add_test(NAME core.candidate.section_reorder_inverse COMMAND mg_core_tests reorder_candidate_check)
set_tests_properties(core.candidate.section_reorder_inverse PROPERTIES PASS_REGULAR_EXPRESSION "reorder_candidate_check: OK" TIMEOUT 300)

# MG-1456 (CAP-0135): Stage fix for a register band overlap finding stores a compiled plan on its own draft branch that
# lints clean; the current version stays unchanged (planted plan).
mg_test_program(mg_core_tests register_fix_check core_standalone/register_fix_check.cpp)
target_link_libraries(register_fix_check PRIVATE mg_core)
mg_apply_flags(register_fix_check)
add_test(NAME core.findings.stage_register_fix COMMAND mg_core_tests register_fix_check)
set_tests_properties(core.findings.stage_register_fix PROPERTIES PASS_REGULAR_EXPRESSION "register_fix_check: OK" TIMEOUT 300)
# MG-3314: edit impact review - exact per-track counts by note field and controller event (a velocity swap is two
# velocity changes), changes outside a declared target, lock changes, new unison/octave doublings; the oracle refuses a
# summary-only reviewer, a missed non-target change and a missed doubling.
mg_test_program(mg_core_tests edit_impact_check core_standalone/edit_impact_check.cpp)
target_link_libraries(edit_impact_check PRIVATE mg_core)
mg_apply_flags(edit_impact_check)
add_test(NAME core.edit_impact COMMAND mg_core_tests edit_impact_check)
set_tests_properties(core.edit_impact PROPERTIES PASS_REGULAR_EXPRESSION "edit_impact_check: OK" TIMEOUT 300)

# MG-2012 (CAP-0437 AC-1): diverse candidate archive - kept members pairwise below the similarity threshold (recomputed
# in the test), left-out candidates name the kept one they are like, each member opens as a draft with its record's
# content, a moved branch is left out, no writes, determinism, 100 candidates within 1 s.
mg_test_program(mg_core_tests candidate_archive_check core_standalone/candidate_archive_check.cpp)
target_link_libraries(candidate_archive_check PRIVATE mg_core)
mg_apply_flags(candidate_archive_check)
add_test(NAME backlog.cap_0437.ac01_choose_diverse_candidate_archive COMMAND mg_core_tests candidate_archive_check)
set_tests_properties(backlog.cap_0437.ac01_choose_diverse_candidate_archive PROPERTIES PASS_REGULAR_EXPRESSION "candidate_archive_check: OK" TIMEOUT 300)
# MG-1389 (specs/1389-mg-1389-a-b-player-musician-present): the A/B player's words. AC-1: disagreeing judge orders read
# tie with both picks; AC-2: raw and aligned renders labelled, changed settings listed. Each with a planted variant.
mg_test_program(mg_core_tests ab_player_text_check core_standalone/ab_player_text_check.cpp)
target_link_libraries(ab_player_text_check PRIVATE mg_core)
mg_apply_flags(ab_player_text_check)
add_test(NAME backlog.cap_0099.ac01_show_judge_order_disagreement_tie COMMAND mg_core_tests ab_player_text_check ac01)
add_test(NAME backlog.cap_0099.ac01_show_judge_order_disagreement_tie_planted COMMAND mg_core_tests ab_player_text_check ac01-planted)
add_test(NAME backlog.cap_0099.ac02_show_raw_aligned_render_comparison COMMAND mg_core_tests ab_player_text_check ac02)
add_test(NAME backlog.cap_0099.ac02_show_raw_aligned_render_comparison_planted COMMAND mg_core_tests ab_player_text_check ac02-planted)
set_tests_properties(backlog.cap_0099.ac01_show_judge_order_disagreement_tie PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "ab_player_text_check: OK ac01 \\(")
set_tests_properties(backlog.cap_0099.ac01_show_judge_order_disagreement_tie_planted PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "ab_player_text_check: OK planted ac01 \\(skipped disagreement step caught")
set_tests_properties(backlog.cap_0099.ac02_show_raw_aligned_render_comparison PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "ab_player_text_check: OK ac02 \\(")
set_tests_properties(backlog.cap_0099.ac02_show_raw_aligned_render_comparison_planted PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "ab_player_text_check: OK planted ac02 \\(skipped raw/aligned labels caught")

# MG-2517 (specs/2517-mg-2517-extends-mg-457-candidate-generation-ui): critique rounds grouped by their shared fact,
# one label per group. The planted variant runs the same oracle on the passed MG-457 state (one unlabelled row per round).
mg_test_program(mg_core_tests critique_groups_check core_standalone/critique_groups_check.cpp)
target_link_libraries(critique_groups_check PRIVATE mg_core)
mg_apply_flags(critique_groups_check)
add_test(NAME backlog.r8_244.ac01 COMMAND mg_core_tests critique_groups_check ac01)
add_test(NAME backlog.r8_244.ac01_planted COMMAND mg_core_tests critique_groups_check ac01-planted)
set_tests_properties(backlog.r8_244.ac01 PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "critique_groups_check: OK ac01 \\(")
set_tests_properties(backlog.r8_244.ac01_planted PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "critique_groups_check: OK planted ac01 \\(passed state caught")

# MG-3853: the archive view helpers (rows in words, opening a member) over the shared fixture with a not_draft record.
mg_test_program(mg_core_tests candidate_archive_view_check core_standalone/candidate_archive_view_check.cpp)
target_link_libraries(candidate_archive_view_check PRIVATE mg_core)
mg_apply_flags(candidate_archive_view_check)
add_test(NAME core.candidate_archive_view COMMAND mg_core_tests candidate_archive_view_check)
set_tests_properties(core.candidate_archive_view PROPERTIES PASS_REGULAR_EXPRESSION "candidate_archive_view_check: OK" TIMEOUT 300)
