# Studio 2.0 layered piano roll (MG-407..MG-410). Included from tests/CMakeLists.txt. Qt-free checks link only mg_core
# and run in every preset including core-only; the Qt raster backend test lives in tests/gui.

# MG-407: scene, interval index (brute-force oracle), hit testing, draw list and recording backend.
mg_test_program(mg_core_tests pianoroll_scene_check core_standalone/pianoroll_scene_check.cpp)
target_link_libraries(pianoroll_scene_check PRIVATE mg_core)
mg_apply_flags(pianoroll_scene_check)
add_test(NAME core.pianoroll_scene COMMAND mg_core_tests pianoroll_scene_check)
set_tests_properties(core.pianoroll_scene PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_scene_check: OK" TIMEOUT 300)

# MG-408: exact integer viewport mapping and inverse, anchored zoom, variable-meter grid, bounds and long songs.
mg_test_program(mg_core_tests pianoroll_viewport_check core_standalone/pianoroll_viewport_check.cpp)
target_link_libraries(pianoroll_viewport_check PRIVATE mg_core)
mg_apply_flags(pianoroll_viewport_check)
add_test(NAME core.pianoroll_viewport COMMAND mg_core_tests pianoroll_viewport_check)
set_tests_properties(core.pianoroll_viewport PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_viewport_check: OK" TIMEOUT 300)

# MG-409: track layer model (visible/editable/active/order/colour keyed by stable track ID, independent of the song).
mg_test_program(mg_core_tests pianoroll_layers_check core_standalone/pianoroll_layers_check.cpp)
target_link_libraries(pianoroll_layers_check PRIVATE mg_core)
mg_apply_flags(pianoroll_layers_check)
add_test(NAME core.pianoroll_layers COMMAND mg_core_tests pianoroll_layers_check)
set_tests_properties(core.pianoroll_layers PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_layers_check: OK" TIMEOUT 300)

# MG-410: track palette from the embedded MG-312 tokens; contrast/CVD, cues, label ink, custom colours.
mg_test_program(mg_core_tests pianoroll_palette_check core_standalone/pianoroll_palette_check.cpp)
target_link_libraries(pianoroll_palette_check PRIVATE mg_core)
target_compile_definitions(pianoroll_palette_check PRIVATE MG_TOKENS_FILE="${PROJECT_SOURCE_DIR}/resources/design/tokens.json")
mg_apply_flags(pianoroll_palette_check)
add_test(NAME core.pianoroll_palette COMMAND mg_core_tests pianoroll_palette_check)
set_tests_properties(core.pianoroll_palette PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_palette_check: OK" TIMEOUT 300)
# Independent oracle: the MG-312 reference checker (mg_repo_check design-tokens oracle, MG-845) recomputes every dumped
# value of `pianoroll_palette_check --dump`.
include("${PROJECT_SOURCE_DIR}/cmake/MidiGenesisRepoToolCheck.cmake")
mg_add_repo_tool_check(NAME core.pianoroll_palette_oracle CHECK design-tokens
    TOOL $<TARGET_FILE:mg_core_tests> TOOL_ARGS pianoroll_palette_check --dump ARGS oracle
    PASS_REGULAR_EXPRESSION "palette oracle: [0-9]+ values compared, 0 mismatches" TIMEOUT 300)

# MG-411: multi-track rendering - committed drawn-note fixture (layer, track, note, rectangle, paint order), layer
# stacking with shared styles, hidden layers, front-most drawn note equal to hit testing, bounded batching.
mg_test_program(mg_core_tests pianoroll_multitrack_check core_standalone/pianoroll_multitrack_check.cpp)
target_link_libraries(pianoroll_multitrack_check PRIVATE mg_core)
mg_apply_flags(pianoroll_multitrack_check)
add_test(NAME core.pianoroll_multitrack COMMAND mg_core_tests pianoroll_multitrack_check "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/pianoroll/multitrack_drawn_notes.txt")
set_tests_properties(core.pianoroll_multitrack PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_multitrack_check: OK" TIMEOUT 300)

# MG-412: ghost notes - focus hit tests never return editable ghosts (random property test), inspection marks context,
# ghost outline pass after all ghost fills, optional dimming with a visibility floor, cues unchanged.
mg_test_program(mg_core_tests pianoroll_ghosts_check core_standalone/pianoroll_ghosts_check.cpp)
target_link_libraries(pianoroll_ghosts_check PRIVATE mg_core)
mg_apply_flags(pianoroll_ghosts_check)
add_test(NAME core.pianoroll_ghosts COMMAND mg_core_tests pianoroll_ghosts_check)
set_tests_properties(core.pianoroll_ghosts PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_ghosts_check: OK" TIMEOUT 300)

# MG-413: focus mode - click/drag/delete cannot modify inactive tracks (randomized gesture driver), one edit per
# gesture, clamping, cancel, typed validation refusals.
mg_test_program(mg_core_tests pianoroll_focus_check core_standalone/pianoroll_focus_check.cpp)
target_link_libraries(pianoroll_focus_check PRIVATE mg_core)
mg_apply_flags(pianoroll_focus_check)
add_test(NAME core.pianoroll_focus COMMAND mg_core_tests pianoroll_focus_check)
set_tests_properties(core.pianoroll_focus PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_focus_check: OK" TIMEOUT 300)

# MG-414: explicit multi-track edit - scope rules and texts, confirmation rule, randomized bulk edits with injected
# stale targets (all-or-nothing, tracks outside the scope unchanged) and exact undo through the core UndoHistory.
mg_test_program(mg_core_tests pianoroll_multiedit_check core_standalone/pianoroll_multiedit_check.cpp)
target_link_libraries(pianoroll_multiedit_check PRIVATE mg_core)
mg_apply_flags(pianoroll_multiedit_check)
add_test(NAME core.pianoroll_multiedit COMMAND mg_core_tests pianoroll_multiedit_check)
set_tests_properties(core.pianoroll_multiedit PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_multiedit_check: OK" TIMEOUT 300)

# MG-415: overlap selection - pick list instead of a guess for overlapping editable notes (randomized: no ambiguous
# edit, edits target only the explicit selection), keyboard cycling with wrap, accept/cancel/additive, stale picks.
mg_test_program(mg_core_tests pianoroll_overlap_check core_standalone/pianoroll_overlap_check.cpp)
target_link_libraries(pianoroll_overlap_check PRIVATE mg_core)
mg_apply_flags(pianoroll_overlap_check)
add_test(NAME core.pianoroll_overlap COMMAND mg_core_tests pianoroll_overlap_check)
set_tests_properties(core.pianoroll_overlap PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_overlap_check: OK" TIMEOUT 300)

# MG-416: piano keyboard - labels (anchors + independent oracle over 128 pitches x 3 middle-C conventions), label
# policy, key rows equal roll rows at many row heights and scrolls, keyAtY inverse, single-voice audition state machine
# with guaranteed note-off (randomized >= 6,000 events, cancel/output swap/destruction).
mg_test_program(mg_core_tests pianoroll_keyboard_check core_standalone/pianoroll_keyboard_check.cpp)
target_link_libraries(pianoroll_keyboard_check PRIVATE mg_core)
mg_apply_flags(pianoroll_keyboard_check)
add_test(NAME core.pianoroll_keyboard COMMAND mg_core_tests pianoroll_keyboard_check)
set_tests_properties(core.pianoroll_keyboard PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_keyboard_check: OK" TIMEOUT 300)
mg_r7_converted_test(
    NAME core.pianoroll_keyboard_oracle
    PROGRAM pianoroll_keyboard_oracle RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/scripts/pianoroll_keyboard_oracle.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS mg_core
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/scripts/pianoroll_keyboard_oracle.py)
add_test(NAME core.pianoroll_keyboard_oracle
         COMMAND mg_core_tests pianoroll_keyboard_oracle $<TARGET_FILE:mg_core_tests> --program pianoroll_keyboard_check)
set_tests_properties(core.pianoroll_keyboard_oracle PROPERTIES PASS_REGULAR_EXPRESSION "keyboard oracle: 768 values compared, 0 mismatches" TIMEOUT 300)

# MG-417: grid and snap - exact grid positions against an independent oracle (18 divisions x 8 bars of a variable
# meter, every tick), idempotent drift-free snapping, snapped drags and grid nudges, override, quantize preview and its
# Timing edit (all-or-nothing, undo).
mg_test_program(mg_core_tests pianoroll_snap_check core_standalone/pianoroll_snap_check.cpp)
target_link_libraries(pianoroll_snap_check PRIVATE mg_core)
mg_apply_flags(pianoroll_snap_check)
add_test(NAME core.pianoroll_snap COMMAND mg_core_tests pianoroll_snap_check)
set_tests_properties(core.pianoroll_snap PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_snap_check: OK" TIMEOUT 300)

# MG-418: zoom and pan - exact ladders, 20,000 anchored zooms per axis, 10,000 pan round trips, wheel accumulation,
# simulated display scales 1/1.25/1.5/2 (floored logical pixels), fit optimality.
mg_test_program(mg_core_tests pianoroll_navigation_check core_standalone/pianoroll_navigation_check.cpp)
target_link_libraries(pianoroll_navigation_check PRIVATE mg_core)
mg_apply_flags(pianoroll_navigation_check)
add_test(NAME core.pianoroll_navigation COMMAND mg_core_tests pianoroll_navigation_check)
set_tests_properties(core.pianoroll_navigation PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_navigation_check: OK" TIMEOUT 300)

# MG-419: selection tools - lasso/range against a brute-force oracle with Replace/Add/Toggle modes, Shift/Ctrl clicks,
# keyboard cursor order, keyboard<->mouse equivalence over random targets, selection by IDs, summaries, shared notes.
mg_test_program(mg_core_tests pianoroll_selection_check core_standalone/pianoroll_selection_check.cpp)
target_link_libraries(pianoroll_selection_check PRIVATE mg_core)
mg_apply_flags(pianoroll_selection_check)
add_test(NAME core.pianoroll_selection COMMAND mg_core_tests pianoroll_selection_check)
set_tests_properties(core.pianoroll_selection PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_selection_check: OK" TIMEOUT 300)

# MG-1564: the note cursor stops on locked notes without selecting them; a move drag keeps its first axis.
mg_test_program(mg_core_tests pianoroll_mg1564_check core_standalone/pianoroll_mg1564_check.cpp)
target_link_libraries(pianoroll_mg1564_check PRIVATE mg_core)
mg_apply_flags(pianoroll_mg1564_check)
add_test(NAME core.pianoroll_mg1564 COMMAND mg_core_tests pianoroll_mg1564_check)
set_tests_properties(core.pianoroll_mg1564 PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_mg1564_check: OK" TIMEOUT 300)

# MG-420: note creation - Create edit validation/apply/undo, draw gesture defaults (snap, length, velocity), cancel,
# randomized draw gestures with locks, visibility and lock races: one edit per completed gesture, never into locked tracks.
mg_test_program(mg_core_tests pianoroll_create_check core_standalone/pianoroll_create_check.cpp)
target_link_libraries(pianoroll_create_check PRIVATE mg_core)
mg_apply_flags(pianoroll_create_check)
add_test(NAME core.pianoroll_create COMMAND mg_core_tests pianoroll_create_check)
set_tests_properties(core.pianoroll_create PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_create_check: OK" TIMEOUT 300)

# MG-421: move and resize - ResizeStart edit and the non-positive length refusal, start/end handles against a pixel
# oracle, Shift axis constraint, start-handle end-fixed property, randomized cancellation (song bytes and selection
# restored, no edit), randomized locks and lock races (no locked note changed, no length below one tick), keyboard edges.
mg_test_program(mg_core_tests pianoroll_move_check core_standalone/pianoroll_move_check.cpp)
target_link_libraries(pianoroll_move_check PRIVATE mg_core)
mg_apply_flags(pianoroll_move_check)
add_test(NAME core.pianoroll_move COMMAND mg_core_tests pianoroll_move_check)
set_tests_properties(core.pianoroll_move PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_move_check: OK" TIMEOUT 300)

# MG-422: copy, paste, duplicate - clipboard snapshot, bar placement across meter changes, explicit track mappings and
# refusals, lock at apply, randomized paste/duplicate operations through the core UndoHistory (relative timing,
# attributes, new distinct IDs, mapped tracks only, byte-exact undo).
mg_test_program(mg_core_tests pianoroll_clipboard_check core_standalone/pianoroll_clipboard_check.cpp)
target_link_libraries(pianoroll_clipboard_check PRIVATE mg_core)
mg_apply_flags(pianoroll_clipboard_check)
add_test(NAME core.pianoroll_clipboard COMMAND mg_core_tests pianoroll_clipboard_check)
set_tests_properties(core.pianoroll_clipboard PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_clipboard_check: OK" TIMEOUT 300)

# MG-423: velocity lane - VelocityValues edit (range, pairing, locks, identity, undo), lane mapping, bars against a
# brute-force oracle, randomized group/per-note drags and ramps against an independent oracle, audition sequences.
mg_test_program(mg_core_tests pianoroll_velocity_check core_standalone/pianoroll_velocity_check.cpp)
target_link_libraries(pianoroll_velocity_check PRIVATE mg_core)
mg_apply_flags(pianoroll_velocity_check)
add_test(NAME core.pianoroll_velocity COMMAND mg_core_tests pianoroll_velocity_check)
set_tests_properties(core.pianoroll_velocity PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_velocity_check: OK" TIMEOUT 300)

# MG-424: expression lanes - controller policy over all numbers vs the production export policy, line drawing, edit
# validation, randomized edits against an oracle with canonical order, untouched lanes/notes/tracks, byte-exact undo
# and the written-and-reread export order (controllers before note-ons), articulation edits vs export counts.
mg_test_program(mg_core_tests pianoroll_expression_check core_standalone/pianoroll_expression_check.cpp)
target_link_libraries(pianoroll_expression_check PRIVATE mg_core)
mg_apply_flags(pianoroll_expression_check)
add_test(NAME core.pianoroll_expression COMMAND mg_core_tests pianoroll_expression_check)
set_tests_properties(core.pianoroll_expression PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_expression_check: OK" TIMEOUT 300)

# MG-425: scale and chord guides - fixed harmony examples, randomized songs with key changes and progressions on random
# viewports against an independent per-column reference, colour-independent cues and labels, disable option (identical
# draw list) and unchanged note rectangles.
mg_test_program(mg_core_tests pianoroll_guides_check core_standalone/pianoroll_guides_check.cpp)
target_link_libraries(pianoroll_guides_check PRIVATE mg_core)
mg_apply_flags(pianoroll_guides_check)
add_test(NAME core.pianoroll_guides COMMAND mg_core_tests pianoroll_guides_check)
set_tests_properties(core.pianoroll_guides PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_guides_check: OK" TIMEOUT 300)
# MG-426: drum lanes - GM1 percussion names (committed oracle table + independent Python oracle), channel-only
# classification over random tracks (invalid channels, drums-role notices, audition channel), lane rows equal to the
# keyboard rows, no pitch-name labels, label threshold, scene channel/role.
mg_test_program(mg_core_tests pianoroll_drums_check core_standalone/pianoroll_drums_check.cpp)
target_link_libraries(pianoroll_drums_check PRIVATE mg_core)
mg_apply_flags(pianoroll_drums_check)
add_test(NAME core.pianoroll_drums COMMAND mg_core_tests pianoroll_drums_check "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/pianoroll/gm_percussion_oracle.txt")
set_tests_properties(core.pianoroll_drums PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_drums_check: OK" TIMEOUT 300)
mg_r7_converted_test(
    NAME core.pianoroll_drums_oracle
    PROGRAM pianoroll_drums_oracle RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/scripts/pianoroll_drums_oracle.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS mg_core
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/scripts/pianoroll_drums_oracle.py)
add_test(NAME core.pianoroll_drums_oracle
         COMMAND mg_core_tests pianoroll_drums_oracle $<TARGET_FILE:mg_core_tests> --program pianoroll_drums_check)
set_tests_properties(core.pianoroll_drums_oracle PROPERTIES PASS_REGULAR_EXPRESSION "drums oracle: 384 values compared, 0 mismatches" TIMEOUT 300)

# MG-427: proposal overlay - diff by stable note ID against a brute-force oracle (600 random pairs), FR-009 order, lock
# marks, invalid inputs, content fingerprints (identical rebuild equal, 1,200 single-field mutations differ), overlay
# styles/culling/hidden layers with drawnNotes and hit tests unchanged, committed text fixture, measured 100k diff time.
mg_test_program(mg_core_tests pianoroll_proposal_check core_standalone/pianoroll_proposal_check.cpp)
target_link_libraries(pianoroll_proposal_check PRIVATE mg_core)
mg_apply_flags(pianoroll_proposal_check)
add_test(NAME core.pianoroll_proposal COMMAND mg_core_tests pianoroll_proposal_check "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/pianoroll/proposal_text.txt")
set_tests_properties(core.pianoroll_proposal PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_proposal_check: OK" TIMEOUT 300)

# MG-428: playhead synchronization - exact seconds<->tick conversions against an integer oracle (10,000 positions over
# random tempo maps), follow controller over 5,000+ simulated updates with manual navigation (never scrolls while
# suspended/disabled/dragging; playhead visible while following), resume rules, loop band/playhead overlay, texts.
mg_test_program(mg_core_tests pianoroll_playhead_check core_standalone/pianoroll_playhead_check.cpp)
target_link_libraries(pianoroll_playhead_check PRIVATE mg_core)
mg_apply_flags(pianoroll_playhead_check)
add_test(NAME core.pianoroll_playhead COMMAND mg_core_tests pianoroll_playhead_check)
set_tests_properties(core.pianoroll_playhead PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_playhead_check: OK" TIMEOUT 300)

# MG-429: render path selection - every refusal reason and its precedence over all failure-flag combinations
# (remote session, no module, no context, old GL, software renderer, earlier context loss), parsing, frame statistics.
# MG-549: render-fallback wording and the remote-session re-check interval.
mg_test_program(mg_core_tests pianoroll_render_fallback_check core_standalone/pianoroll_render_fallback_check.cpp)
target_link_libraries(pianoroll_render_fallback_check PRIVATE mg_core)
mg_apply_flags(pianoroll_render_fallback_check)
add_test(NAME core.pianoroll_render_fallback COMMAND mg_core_tests pianoroll_render_fallback_check)
set_tests_properties(core.pianoroll_render_fallback PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_render_fallback_check: OK")

mg_test_program(mg_core_tests pianoroll_backend_check core_standalone/pianoroll_backend_check.cpp)
target_link_libraries(pianoroll_backend_check PRIVATE mg_core)
mg_apply_flags(pianoroll_backend_check)
add_test(NAME core.pianoroll_backend COMMAND mg_core_tests pianoroll_backend_check)
set_tests_properties(core.pianoroll_backend PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_backend_check: OK" TIMEOUT 300)

# MG-430: large-score indexing - deterministic 100k-note fixture, 200 views against a brute-force reference (draw list
# digest), examined fraction <= 5%, 10,000 hit tests against a full scan, O(1) note/track lookups, bounded grid cache
# (2,000 view sequences, cached == fresh), timings with the host CPU (sanity bounds only; distributions -> evidence).
mg_test_program(mg_core_tests pianoroll_stress_check core_standalone/pianoroll_stress_check.cpp)
target_link_libraries(pianoroll_stress_check PRIVATE mg_core)
mg_apply_flags(pianoroll_stress_check)
add_test(NAME core.pianoroll_stress COMMAND mg_core_tests pianoroll_stress_check)
set_tests_properties(core.pianoroll_stress PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_stress_check: OK" TIMEOUT 900)

# MG-429/MG-430 rendering benchmark (evidence tool run natively by hand); CTest runs a smoke pass on the offscreen
# platform only (no timing claims from CTest).
if(MIDIGENESIS_BUILD_QT AND TARGET mg_gui)
    mg_test_program(mg_studio_tests roll_render_bench tools/roll_render_bench.cpp)
    target_link_libraries(roll_render_bench PRIVATE mg_gui Qt6::Gui)
    mg_apply_flags(roll_render_bench)
    add_test(NAME perf.roll_render_bench_smoke COMMAND mg_studio_tests roll_render_bench --frames 2 --sizes 2000)
    set_tests_properties(perf.roll_render_bench_smoke PROPERTIES PASS_REGULAR_EXPRESSION "roll_render_bench: done" TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-1503, MG-1560, MG-1566, MG-1575: folded drum rows, time range, swing, ramps, last length, zoom steps, reasons, earlier
# selections (written, not run).
mg_test_program(mg_core_tests pianoroll_tools_check core_standalone/pianoroll_tools_check.cpp)
target_link_libraries(pianoroll_tools_check PRIVATE mg_core)
mg_apply_flags(pianoroll_tools_check)
add_test(NAME core.pianoroll_tools.fold COMMAND mg_core_tests pianoroll_tools_check fold)
add_test(NAME core.pianoroll_tools.time_range COMMAND mg_core_tests pianoroll_tools_check time_range)
add_test(NAME core.pianoroll_tools.swing COMMAND mg_core_tests pianoroll_tools_check swing)
add_test(NAME backlog.cap_0193.ac04_velocity_ramp_time_vs_note_order COMMAND mg_core_tests pianoroll_tools_check ramp)
add_test(NAME backlog.cap_0193.ac06_new_note_reuses_last_length COMMAND mg_core_tests pianoroll_tools_check length)
add_test(NAME backlog.cap_0199.ac04_zoom_history_back_to_fit COMMAND mg_core_tests pianoroll_tools_check zoom_history)
add_test(NAME backlog.cap_0199.ac06_trackpad_zoom_anchor COMMAND mg_core_tests pianoroll_tools_check trackpad)
add_test(NAME backlog.cap_0199.ac07_transform_preview_reasons COMMAND mg_core_tests pianoroll_tools_check reasons)
add_test(NAME core.pianoroll_tools.selection_history COMMAND mg_core_tests pianoroll_tools_check selection_history)
set_tests_properties(core.pianoroll_tools.fold core.pianoroll_tools.time_range core.pianoroll_tools.swing
    core.pianoroll_tools.selection_history backlog.cap_0193.ac04_velocity_ramp_time_vs_note_order
    backlog.cap_0193.ac06_new_note_reuses_last_length backlog.cap_0199.ac04_zoom_history_back_to_fit
    backlog.cap_0199.ac06_trackpad_zoom_anchor backlog.cap_0199.ac07_transform_preview_reasons
    PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_tools_check [a-z_]+: OK" TIMEOUT 300)

# MG-530: accessible notes of the layered roll (wording with a literal oracle, view list vs brute-force scan, order,
# cap, cursor outside the view, track switching).
mg_test_program(mg_core_tests pianoroll_accessible_notes_check core_standalone/pianoroll_accessible_notes_check.cpp)
target_link_libraries(pianoroll_accessible_notes_check PRIVATE mg_core)
mg_apply_flags(pianoroll_accessible_notes_check)
add_test(NAME core.pianoroll_accessible_notes COMMAND mg_core_tests pianoroll_accessible_notes_check)
set_tests_properties(core.pianoroll_accessible_notes PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_accessible_notes_check: OK" TIMEOUT 300)

# MG-1567 (CAP-0200 AC-1): who wrote each note, person or model, from the stored version history; a later edit by another
# author changes only the notes it touched (planted fold cases plus a real in-memory song workspace). Qt-free.
mg_test_program(mg_core_tests pianoroll_authorship_check core_standalone/pianoroll_authorship_check.cpp)
target_link_libraries(pianoroll_authorship_check PRIVATE mg_core)
mg_apply_flags(pianoroll_authorship_check)
add_test(NAME backlog.cap_0200.ac01_note_authorship_shown COMMAND mg_core_tests pianoroll_authorship_check)
set_tests_properties(backlog.cap_0200.ac01_note_authorship_shown PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_authorship_check: OK" TIMEOUT 300)

# MG-4428: a person's edit of a model's candidate has two authors: which notes are whose, two edits in a row, undo and redo,
# discarded and damaged records, and everything stored before. Qt-free, in-memory song workspaces, no provider.
mg_test_program(mg_core_tests mg4428_edited_candidate_check core_standalone/mg4428_edited_candidate_check.cpp)
target_link_libraries(mg4428_edited_candidate_check PRIVATE mg_core)
mg_apply_flags(mg4428_edited_candidate_check)
foreach(_mode rule edits stored)
    add_test(NAME backlog.mg_4428.core_${_mode} COMMAND mg_core_tests mg4428_edited_candidate_check ${_mode})
    set_tests_properties(backlog.mg_4428.core_${_mode} PROPERTIES PASS_REGULAR_EXPRESSION "mg4428_edited_candidate_check: OK ${_mode}" TIMEOUT 300)
endforeach()

# MG-1573 (CAP-0204 AC-1): recording with a count-in: clicks and drums only during the count-in, the take starts after
# it, notes within one sixteenth of their beats, and no click note in the take, the song or the exported file. Qt-free.
mg_test_program(mg_core_tests record_count_in_check core_standalone/record_count_in_check.cpp)
target_link_libraries(record_count_in_check PRIVATE mg_core)
mg_apply_flags(record_count_in_check)
add_test(NAME backlog.cap_0204.ac01_record_with_count_in COMMAND mg_core_tests record_count_in_check)
set_tests_properties(backlog.cap_0204.ac01_record_with_count_in PROPERTIES PASS_REGULAR_EXPRESSION "record_count_in_check: OK" TIMEOUT 300)

# MG-1565 (CAP-0198 AC-1): a located voice-leading finding resolves to exactly its two notes (real checker on a planted
# parallel-fifth passage; sounding-through and tie rules; refusals). Qt-free.
mg_test_program(mg_core_tests pianoroll_finding_pair_check core_standalone/pianoroll_finding_pair_check.cpp)
target_link_libraries(pianoroll_finding_pair_check PRIVATE mg_core)
mg_apply_flags(pianoroll_finding_pair_check)
add_test(NAME core.pianoroll_finding_pair COMMAND mg_core_tests pianoroll_finding_pair_check)
set_tests_properties(core.pianoroll_finding_pair PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_finding_pair_check: OK" TIMEOUT 300)

# MG-3777 (CAP-0198 AC-3): paste modes merge, replace and insert, each one edit and one undo step (byte-identical restore);
# locks and range refuse the whole paste. Qt-free.
mg_test_program(mg_core_tests pianoroll_paste_modes_check core_standalone/pianoroll_paste_modes_check.cpp)
target_link_libraries(pianoroll_paste_modes_check PRIVATE mg_core)
mg_apply_flags(pianoroll_paste_modes_check)
add_test(NAME backlog.cap_0198.ac03_paste_modes_and_undo COMMAND mg_core_tests pianoroll_paste_modes_check)
set_tests_properties(backlog.cap_0198.ac03_paste_modes_and_undo PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_paste_modes_check: OK" TIMEOUT 300)

# MG-1576 (CAP-0204 AC-4): passage and track undo keeps later independent changes; overlapping later changes are
# conflicts that change nothing; one new undo step.
mg_test_program(mg_core_tests pianoroll_scoped_undo_check core_standalone/pianoroll_scoped_undo_check.cpp)
target_link_libraries(pianoroll_scoped_undo_check PRIVATE mg_core)
mg_apply_flags(pianoroll_scoped_undo_check)
add_test(NAME backlog.cap_0204.ac04_scoped_undo_keeps_independent_changes COMMAND mg_core_tests pianoroll_scoped_undo_check)
set_tests_properties(backlog.cap_0204.ac04_scoped_undo_keeps_independent_changes PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_scoped_undo_check: OK" TIMEOUT 300)

# MG-2218: the place under the listening position (locked, note, rest) and its three sounds.
mg_test_program(mg_core_tests pianoroll_sound_cues_check core_standalone/pianoroll_sound_cues_check.cpp)
target_link_libraries(pianoroll_sound_cues_check PRIVATE mg_core)
mg_apply_flags(pianoroll_sound_cues_check)
add_test(NAME backlog.cap_0577.ac01_piano_roll_earcons COMMAND mg_core_tests pianoroll_sound_cues_check)
set_tests_properties(backlog.cap_0577.ac01_piano_roll_earcons PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_sound_cues_check: OK" TIMEOUT 300)
