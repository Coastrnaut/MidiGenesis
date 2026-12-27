# Studio 2.0 arrangement editing (MG-437..MG-441). Included from tests/CMakeLists.txt. Qt-free checks link only mg_core
# and run in every preset including core-only; the Qt panel tests live in tests/gui.

# MG-437: section move/duplicate/resize/split with note and harmony policy: per-item oracle, preview == commit, undo
# exact, every lock kind refused with the song unchanged, stale, meter and argument refusals, 10,000-note timing.
mg_test_program(mg_core_tests section_edit_check core_standalone/section_edit_check.cpp)
target_link_libraries(section_edit_check PRIVATE mg_core)
mg_apply_flags(section_edit_check)
add_test(NAME core.section_edit COMMAND mg_core_tests section_edit_check)
set_tests_properties(core.section_edit PROPERTIES PASS_REGULAR_EXPRESSION "section_edit_check: OK" TIMEOUT 300)

# MG-1160: delete, duplicate and move through the workspace service: undo and redo restore the exact content hash, one by
# one and as a chain of three; refusals (locks, only section, stale) write nothing.
mg_test_program(mg_core_tests section_ops_undo_check core_standalone/section_ops_undo_check.cpp)
target_link_libraries(section_ops_undo_check PRIVATE mg_core)
mg_apply_flags(section_ops_undo_check)
add_test(NAME workspace.section_ops_undo COMMAND mg_core_tests section_ops_undo_check)
set_tests_properties(workspace.section_ops_undo PROPERTIES PASS_REGULAR_EXPRESSION "section_ops_undo_check: OK" TIMEOUT 300)


# MG-438: track management - identities, exact undo, confirmation-bound removal, locks, channel choice, group
# persistence (byte-identical songs without groups) and contrast-checked layer colours.
mg_test_program(mg_core_tests track_ops_check core_standalone/track_ops_check.cpp)
target_link_libraries(track_ops_check PRIVATE mg_core)
mg_apply_flags(track_ops_check)
add_test(NAME core.track_ops COMMAND mg_core_tests track_ops_check)
set_tests_properties(core.track_ops PROPERTIES PASS_REGULAR_EXPRESSION "track_ops_check: OK" TIMEOUT 300)

# MG-439: harmony lane - bar/beat positions and keys vs hand-computed values (4/4 -> 3/4, key change), every edit kind
# preview == commit with exact undo and non-harmony bytes unchanged, locks, invalid input, new overlaps, stale refs.
mg_test_program(mg_core_tests harmony_lane_check core_standalone/harmony_lane_check.cpp)
target_link_libraries(harmony_lane_check PRIVATE mg_core)
mg_apply_flags(harmony_lane_check)
add_test(NAME core.harmony_lane COMMAND mg_core_tests harmony_lane_check)
set_tests_properties(core.harmony_lane PROPERTIES PASS_REGULAR_EXPRESSION "harmony_lane_check: OK" TIMEOUT 300)

# MG-440: motif lane - occurrences and relations against the applied MG-033 transform (oracle), tagged-note coverage,
# labelled unknowns (altered, rhythm, out of scale, simultaneous, unstored), read-only and deterministic.
mg_test_program(mg_core_tests motif_lane_check core_standalone/motif_lane_check.cpp)
target_link_libraries(motif_lane_check PRIVATE mg_core)
mg_apply_flags(motif_lane_check)
add_test(NAME core.motif_lane COMMAND mg_core_tests motif_lane_check)
set_tests_properties(core.motif_lane PROPERTIES PASS_REGULAR_EXPRESSION "motif_lane_check: OK" TIMEOUT 300)

# MG-441: energy curve - measured values equal the MG-276 evaluation view, targets from covering sections, target-only
# edits with exact undo and refusals, generation requests that never change the song.
mg_test_program(mg_core_tests energy_curve_check core_standalone/energy_curve_check.cpp)
target_link_libraries(energy_curve_check PRIVATE mg_core)
mg_apply_flags(energy_curve_check)
add_test(NAME core.energy_curve COMMAND mg_core_tests energy_curve_check)
set_tests_properties(core.energy_curve PROPERTIES PASS_REGULAR_EXPRESSION "energy_curve_check: OK" TIMEOUT 300)

# MG-3023: the section energy preview: per section the curve's target and measured energy, the parts entering and
# leaving and the controller motions; a preview without the motions or the exits is rejected.
mg_test_program(mg_core_tests energy_preview_check core_standalone/energy_preview_check.cpp)
target_link_libraries(energy_preview_check PRIVATE mg_core)
mg_apply_flags(energy_preview_check)
add_test(NAME backlog.mg_3023.ac01_preview_layers_controllers COMMAND mg_core_tests energy_preview_check layers)
set_tests_properties(backlog.mg_3023.ac01_preview_layers_controllers PROPERTIES PASS_REGULAR_EXPRESSION "energy_preview_check: OK layers" TIMEOUT 300)
add_test(NAME backlog.mg_3023.ac01_planted COMMAND mg_core_tests energy_preview_check planted)
set_tests_properties(backlog.mg_3023.ac01_planted PROPERTIES PASS_REGULAR_EXPRESSION "energy_preview_check: OK planted \\(2 faults rejected\\)" TIMEOUT 300)
# SC-003 is a wall-clock limit: alone on the machine, and in the full scope (tests/gate_scope.cmake), not in the gate.
add_test(NAME backlog.mg_3023.sc003_timing COMMAND mg_core_tests energy_preview_check timing)
set_tests_properties(backlog.mg_3023.sc003_timing PROPERTIES PASS_REGULAR_EXPRESSION "energy_preview_check: OK timing" TIMEOUT 300 RUN_SERIAL TRUE)

# MG-1438: inspecting one energy section shows its per-bar values, the mean's denominator and the busiest-bar scale.
mg_test_program(mg_core_tests energy_section_inspect_check core_standalone/energy_section_inspect_check.cpp)
target_link_libraries(energy_section_inspect_check PRIVATE mg_core)
mg_apply_flags(energy_section_inspect_check)
add_test(NAME backlog.cap_0125.ac01_inspect_energy_section COMMAND mg_core_tests energy_section_inspect_check)
set_tests_properties(backlog.cap_0125.ac01_inspect_energy_section PROPERTIES PASS_REGULAR_EXPRESSION "energy_section_inspect_check: OK" TIMEOUT 300)

# MG-442: arrangement templates - catalog browse/filter, adaptation per-bar oracle, every catalog template validates,
# refusals store nothing, workspace alternative branch with main unchanged, legacy file never overwrites, 100k timing.
mg_test_program(mg_core_tests arrangement_templates_check core_standalone/arrangement_templates_check.cpp)
target_link_libraries(arrangement_templates_check PRIVATE mg_core)
mg_apply_flags(arrangement_templates_check)
add_test(NAME core.arrangement_templates COMMAND mg_core_tests arrangement_templates_check)
set_tests_properties(core.arrangement_templates PROPERTIES PASS_REGULAR_EXPRESSION "arrangement_templates_check: OK" TIMEOUT 300)

# MG-2394 (backlog.r8_121.ac01, extends MG-244): the form-template preview names what the song keeps, its preset first.
mg_test_program(mg_core_tests mg2394_template_keeps_preset_check core_standalone/mg2394_template_keeps_preset_check.cpp)
target_link_libraries(mg2394_template_keeps_preset_check PRIVATE mg_core)
mg_apply_flags(mg2394_template_keeps_preset_check)
add_test(NAME backlog.r8_121.ac01 COMMAND mg_core_tests mg2394_template_keeps_preset_check)
set_tests_properties(backlog.r8_121.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "mg2394_template_keeps_preset_check: OK" TIMEOUT 300)

# MG-443: region locks - model and limits, exact-bound matrix (notes by sounding interval, controls by tick, chords),
# kinds and track scoping, exemption, malformed fail-closed, unchanged summaries without locks, workspace: agents refused
# inside / accepted outside, agents cannot change locks, person lock changes, reopen and restore, .mgproj round-trip.
mg_test_program(mg_core_tests region_locks_check core_standalone/region_locks_check.cpp)
target_link_libraries(region_locks_check PRIVATE mg_core)
mg_apply_flags(region_locks_check)
add_test(NAME core.region_locks COMMAND mg_core_tests region_locks_check)
set_tests_properties(core.region_locks PROPERTIES PASS_REGULAR_EXPRESSION "region_locks_check: OK" TIMEOUT 300)
# MG-1559 (CAP-0192 AC-6/AC-7): time locks and edit locks on regions, judged through the piano roll edit path and the
# shared lock check; refusals name the lock, its kind and its reason; full locks keep their stored form.
mg_test_program(mg_core_tests region_lock_aspects_check core_standalone/region_lock_aspects_check.cpp)
target_link_libraries(region_lock_aspects_check PRIVATE mg_core)
mg_apply_flags(region_lock_aspects_check)
add_test(NAME backlog.cap_0192.ac06_time_and_edit_locks COMMAND mg_core_tests region_lock_aspects_check)
set_tests_properties(backlog.cap_0192.ac06_time_and_edit_locks PROPERTIES PASS_REGULAR_EXPRESSION "region_lock_aspects_check: OK" TIMEOUT 300)

# MG-3580..3584: lanes - references by name and by "id:<n>", ambiguity refused, the ID in lock refusals; empty lanes and
# 32-lane layouts; channel allocation at export; independent per-lane locks; the 32-lane round trip.
mg_test_program(mg_core_tests lanes_check core_standalone/lanes_check.cpp)
target_link_libraries(lanes_check PRIVATE mg_core)
mg_apply_flags(lanes_check)
add_test(NAME core.lanes COMMAND mg_core_tests lanes_check)
set_tests_properties(core.lanes PROPERTIES PASS_REGULAR_EXPRESSION "lanes_check: OK" TIMEOUT 300)
# MG-3591: the planned MIDI export (channel plan on every export, one file per port, source routes replayed); Qt-free.
mg_test_program(mg_core_tests export_planned_check core_standalone/export_planned_check.cpp)
target_link_libraries(export_planned_check PRIVATE mg_core)
mg_apply_flags(export_planned_check)
add_test(NAME core.export_planned COMMAND mg_core_tests export_planned_check "${MG_FIXTURE_DIR}")
set_tests_properties(core.export_planned PROPERTIES PASS_REGULAR_EXPRESSION "export_planned_check: OK" TIMEOUT 300)
# MG-2205: the role-to-instrument routing dictionary (made, read, applied, refused); Qt-free.
mg_test_program(mg_core_tests routing_dictionary_check core_standalone/routing_dictionary_check.cpp)
target_link_libraries(routing_dictionary_check PRIVATE mg_core)
mg_apply_flags(routing_dictionary_check)
add_test(NAME core.routing_dictionary COMMAND mg_core_tests routing_dictionary_check)
set_tests_properties(core.routing_dictionary PROPERTIES PASS_REGULAR_EXPRESSION "routing_dictionary_check: OK" TIMEOUT 300)

# MG-444: agent overlay - per-cell counts and items from real stored candidates and a session record, ids resolve,
# task coverage by role, stale/missing/unreadable states, no percentages, reading writes nothing.
mg_test_program(mg_core_tests agent_overlay_check core_standalone/agent_overlay_check.cpp)
target_link_libraries(agent_overlay_check PRIVATE mg_core)
mg_apply_flags(agent_overlay_check)
add_test(NAME core.agent_overlay COMMAND mg_core_tests agent_overlay_check)
set_tests_properties(core.agent_overlay PROPERTIES PASS_REGULAR_EXPRESSION "agent_overlay_check: OK" TIMEOUT 300)

# MG-445: timeline comparison - hand-computed differences (sections, notes by stable id, tracks, chords, key, tempo,
# metre), identical versions, different lengths, workspace versions read by branch and by id without writing.
mg_test_program(mg_core_tests timeline_compare_check core_standalone/timeline_compare_check.cpp)
target_link_libraries(timeline_compare_check PRIVATE mg_core)
mg_apply_flags(timeline_compare_check)
add_test(NAME core.timeline_compare COMMAND mg_core_tests timeline_compare_check)
set_tests_properties(core.timeline_compare PROPERTIES PASS_REGULAR_EXPRESSION "timeline_compare_check: OK" TIMEOUT 300)

# MG-446: arrangement phase integration gate - large fixture (160 bars, 20 tracks, 100,000 notes): plan, rearrange,
# restart, export (exact duration, conductor track), constraints, branch provenance, locks and read models after restart.
mg_test_program(mg_core_tests arrangement_integration_check core_standalone/arrangement_integration_check.cpp)
target_link_libraries(arrangement_integration_check PRIVATE mg_core)
mg_apply_flags(arrangement_integration_check)
add_test(NAME core.arrangement_integration COMMAND mg_core_tests arrangement_integration_check)
set_tests_properties(core.arrangement_integration PROPERTIES PASS_REGULAR_EXPRESSION "arrangement_integration_check: OK" TIMEOUT 600)

# MG-531: accessible arrangement - parity table complete, every track x section cell names exactly the stored overlay
# items (or none / no workspace), stale marking, full listing, bar-cursor start and clamping; read-only.
mg_test_program(mg_core_tests accessible_arrangement_check core_standalone/accessible_arrangement_check.cpp)
target_link_libraries(accessible_arrangement_check PRIVATE mg_core)
mg_apply_flags(accessible_arrangement_check)
add_test(NAME core.accessible_arrangement COMMAND mg_core_tests accessible_arrangement_check)
set_tests_properties(core.accessible_arrangement PROPERTIES PASS_REGULAR_EXPRESSION "accessible_arrangement_check: OK" TIMEOUT 300)

# MG-3778 (CAP-0198 AC-5): shorten preview lists the removed bars, sections and losing tracks with roles before anything
# changes, keeps the chosen peak, and commits as one undo step only on the unchanged song.
mg_test_program(mg_core_tests arrange_shorten_check core_standalone/arrange_shorten_check.cpp)
target_link_libraries(arrange_shorten_check PRIVATE mg_core)
mg_apply_flags(arrange_shorten_check)
add_test(NAME backlog.cap_0198.ac05_shorten_preview_lists_removed_bars COMMAND mg_core_tests arrange_shorten_check)
set_tests_properties(backlog.cap_0198.ac05_shorten_preview_lists_removed_bars PROPERTIES PASS_REGULAR_EXPRESSION "arrange_shorten_check: OK" TIMEOUT 300)

# MG-3834: a drum fill in the bar before a section: the preview changes nothing, only the drum part's notes of that bar
# differ, commit equals the preview, every refusal leaves the song as it was.
mg_test_program(mg_core_tests section_fill_check core_standalone/section_fill_check.cpp)
target_link_libraries(section_fill_check PRIVATE mg_core)
mg_apply_flags(section_fill_check)
add_test(NAME core.section_fill COMMAND mg_core_tests section_fill_check)
set_tests_properties(core.section_fill PROPERTIES PASS_REGULAR_EXPRESSION "section_fill_check: OK" TIMEOUT 300)

# MG-3021: seam edit preview - untouched, tension-only, texture-only and combined takes of one seam, each changing only
# its own dimension in the window, all with one audition window; five planted faults refused; with the CLI, the
# `midigenesis seam-preview` files, refusals and no overwrite.
mg_test_program(mg_core_tests seam_preview_check core_standalone/seam_preview_check.cpp)
target_link_libraries(seam_preview_check PRIVATE mg_core)
mg_apply_flags(seam_preview_check)
if(TARGET midigenesis)
    add_test(NAME core.seam_edit_preview
             COMMAND ${CMAKE_COMMAND} "-DCORE_TESTS=$<TARGET_FILE:mg_core_tests>" "-DCLI=$<TARGET_FILE:midigenesis>"
                     "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/seam_preview" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/seam_preview.cmake")
    set_tests_properties(core.seam_edit_preview PROPERTIES PASS_REGULAR_EXPRESSION "seam_preview: OK" TIMEOUT 300)
else()
    add_test(NAME core.seam_edit_preview COMMAND mg_core_tests seam_preview_check)
    set_tests_properties(core.seam_edit_preview PROPERTIES PASS_REGULAR_EXPRESSION "seam_preview_check: OK" TIMEOUT 300)
endif()

# MG-1687: the kick rule, groove.kick_bass_alignment_v2 and the version 2 kick/bass check on the pitch-24 kit; Qt-free.
mg_test_program(mg_core_tests kick_rule_check core_standalone/kick_rule_check.cpp)
target_link_libraries(kick_rule_check PRIVATE mg_core)
mg_apply_flags(kick_rule_check)
add_test(NAME core.kick_rule_v2 COMMAND mg_core_tests kick_rule_check)
set_tests_properties(core.kick_rule_v2 PROPERTIES PASS_REGULAR_EXPRESSION "kick_rule_check: OK" TIMEOUT 300)

# MG-2503 (backlog.r8_230.ac01/ac04/ac05/ac06/ac07, extends MG-441, part 1 of 2): section transition report (boundary
# matching and contradiction mark, section shapes and "average hides", arrival harmony, proxy statement); each _planted
# test runs the ask's oracle on the MG-441 state and passes only when the oracle rejects it. Qt-free.
mg_test_program(mg_core_tests mg2503_energy_transitions_check core_standalone/mg2503_energy_transitions_check.cpp)
target_link_libraries(mg2503_energy_transitions_check PRIVATE mg_core)
mg_apply_flags(mg2503_energy_transitions_check)
foreach(_mg2503_ac ac01 ac04 ac05 ac06 ac07)
    add_test(NAME backlog.r8_230.${_mg2503_ac} COMMAND mg_core_tests mg2503_energy_transitions_check ${_mg2503_ac})
    set_tests_properties(backlog.r8_230.${_mg2503_ac} PROPERTIES PASS_REGULAR_EXPRESSION "mg2503_energy_transitions_check ${_mg2503_ac}: OK" TIMEOUT 300)
    add_test(NAME backlog.r8_230.${_mg2503_ac}_planted COMMAND mg_core_tests mg2503_energy_transitions_check ${_mg2503_ac}-planted)
    set_tests_properties(backlog.r8_230.${_mg2503_ac}_planted PROPERTIES
        PASS_REGULAR_EXPRESSION "mg2503_energy_transitions_check ${_mg2503_ac}-planted: OK \\(reverted MG-441 state caught\\)" TIMEOUT 300)
endforeach()
