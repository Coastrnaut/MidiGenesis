# Round 3 arrangement editing (MG-437..MG-441). Included from tests/CMakeLists.txt. Qt-free checks link only mg_core
# and run in every preset including core-only; the Qt panel tests live in tests/gui.

# MG-437: section move/duplicate/resize/split with note and harmony policy: per-item oracle, preview == commit, undo
# exact, every lock kind refused with the song unchanged, stale, meter and argument refusals, 10,000-note timing.
add_executable(section_edit_check core_standalone/section_edit_check.cpp)
target_link_libraries(section_edit_check PRIVATE mg_core)
mg_apply_flags(section_edit_check)
add_test(NAME core.section_edit COMMAND section_edit_check)
set_tests_properties(core.section_edit PROPERTIES PASS_REGULAR_EXPRESSION "section_edit_check: OK" TIMEOUT 300)


# MG-438: track management - identities, exact undo, confirmation-bound removal, locks, channel choice, group
# persistence (byte-identical songs without groups) and contrast-checked layer colours.
add_executable(track_ops_check core_standalone/track_ops_check.cpp)
target_link_libraries(track_ops_check PRIVATE mg_core)
mg_apply_flags(track_ops_check)
add_test(NAME core.track_ops COMMAND track_ops_check)
set_tests_properties(core.track_ops PROPERTIES PASS_REGULAR_EXPRESSION "track_ops_check: OK" TIMEOUT 300)

# MG-439: harmony lane - bar/beat positions and keys vs hand-computed values (4/4 -> 3/4, key change), every edit kind
# preview == commit with exact undo and non-harmony bytes unchanged, locks, invalid input, new overlaps, stale refs.
add_executable(harmony_lane_check core_standalone/harmony_lane_check.cpp)
target_link_libraries(harmony_lane_check PRIVATE mg_core)
mg_apply_flags(harmony_lane_check)
add_test(NAME core.harmony_lane COMMAND harmony_lane_check)
set_tests_properties(core.harmony_lane PROPERTIES PASS_REGULAR_EXPRESSION "harmony_lane_check: OK" TIMEOUT 300)

# MG-440: motif lane - occurrences and relations against the applied MG-033 transform (oracle), tagged-note coverage,
# labelled unknowns (altered, rhythm, out of scale, simultaneous, unstored), read-only and deterministic.
add_executable(motif_lane_check core_standalone/motif_lane_check.cpp)
target_link_libraries(motif_lane_check PRIVATE mg_core)
mg_apply_flags(motif_lane_check)
add_test(NAME core.motif_lane COMMAND motif_lane_check)
set_tests_properties(core.motif_lane PROPERTIES PASS_REGULAR_EXPRESSION "motif_lane_check: OK" TIMEOUT 300)

# MG-441: energy curve - measured values equal the MG-276 evaluation view, targets from covering sections, target-only
# edits with exact undo and refusals, generation requests that never change the song.
add_executable(energy_curve_check core_standalone/energy_curve_check.cpp)
target_link_libraries(energy_curve_check PRIVATE mg_core)
mg_apply_flags(energy_curve_check)
add_test(NAME core.energy_curve COMMAND energy_curve_check)
set_tests_properties(core.energy_curve PROPERTIES PASS_REGULAR_EXPRESSION "energy_curve_check: OK" TIMEOUT 300)

# MG-442: arrangement templates - catalog browse/filter, adaptation per-bar oracle, every catalog template validates,
# refusals store nothing, workspace alternative branch with main unchanged, legacy file never overwrites, 100k timing.
add_executable(arrangement_templates_check core_standalone/arrangement_templates_check.cpp)
target_link_libraries(arrangement_templates_check PRIVATE mg_core)
mg_apply_flags(arrangement_templates_check)
add_test(NAME core.arrangement_templates COMMAND arrangement_templates_check)
set_tests_properties(core.arrangement_templates PROPERTIES PASS_REGULAR_EXPRESSION "arrangement_templates_check: OK" TIMEOUT 300)

# MG-443: region locks - model and limits, exact-bound matrix (notes by sounding interval, controls by tick, chords),
# kinds and track scoping, exemption, malformed fail-closed, unchanged summaries without locks, workspace: agents refused
# inside / accepted outside, agents cannot change locks, person lock changes, reopen and restore, .mgproj round-trip.
add_executable(region_locks_check core_standalone/region_locks_check.cpp)
target_link_libraries(region_locks_check PRIVATE mg_core)
mg_apply_flags(region_locks_check)
add_test(NAME core.region_locks COMMAND region_locks_check)
set_tests_properties(core.region_locks PROPERTIES PASS_REGULAR_EXPRESSION "region_locks_check: OK" TIMEOUT 300)

# MG-444: agent overlay - per-cell counts and items from real stored candidates and a session record, ids resolve,
# task coverage by role, stale/missing/unreadable states, no percentages, reading writes nothing.
add_executable(agent_overlay_check core_standalone/agent_overlay_check.cpp)
target_link_libraries(agent_overlay_check PRIVATE mg_core)
mg_apply_flags(agent_overlay_check)
add_test(NAME core.agent_overlay COMMAND agent_overlay_check)
set_tests_properties(core.agent_overlay PROPERTIES PASS_REGULAR_EXPRESSION "agent_overlay_check: OK" TIMEOUT 300)

# MG-445: timeline comparison - hand-computed differences (sections, notes by stable id, tracks, chords, key, tempo,
# metre), identical versions, different lengths, workspace versions read by branch and by id without writing.
add_executable(timeline_compare_check core_standalone/timeline_compare_check.cpp)
target_link_libraries(timeline_compare_check PRIVATE mg_core)
mg_apply_flags(timeline_compare_check)
add_test(NAME core.timeline_compare COMMAND timeline_compare_check)
set_tests_properties(core.timeline_compare PROPERTIES PASS_REGULAR_EXPRESSION "timeline_compare_check: OK" TIMEOUT 300)

# MG-446: arrangement phase integration gate - large fixture (160 bars, 20 tracks, 100,000 notes): plan, rearrange,
# restart, export (exact duration, conductor track), constraints, branch provenance, locks and read models after restart.
add_executable(arrangement_integration_check core_standalone/arrangement_integration_check.cpp)
target_link_libraries(arrangement_integration_check PRIVATE mg_core)
mg_apply_flags(arrangement_integration_check)
add_test(NAME core.arrangement_integration COMMAND arrangement_integration_check)
set_tests_properties(core.arrangement_integration PROPERTIES PASS_REGULAR_EXPRESSION "arrangement_integration_check: OK" TIMEOUT 600)

# MG-531: accessible arrangement - parity table complete, every track x section cell names exactly the stored overlay
# items (or none / no workspace), stale marking, full listing, bar-cursor start and clamping; read-only.
add_executable(accessible_arrangement_check core_standalone/accessible_arrangement_check.cpp)
target_link_libraries(accessible_arrangement_check PRIVATE mg_core)
mg_apply_flags(accessible_arrangement_check)
add_test(NAME core.accessible_arrangement COMMAND accessible_arrangement_check)
set_tests_properties(core.accessible_arrangement PROPERTIES PASS_REGULAR_EXPRESSION "accessible_arrangement_check: OK" TIMEOUT 300)
