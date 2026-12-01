# Round 3 layered piano roll (MG-407..MG-410). Included from tests/CMakeLists.txt. Qt-free checks link only mg_core
# and run in every preset including core-only; the Qt raster backend test lives in tests/gui.

# MG-407: scene, interval index (brute-force oracle), hit testing, draw list and recording backend.
add_executable(pianoroll_scene_check core_standalone/pianoroll_scene_check.cpp)
target_link_libraries(pianoroll_scene_check PRIVATE mg_core)
mg_apply_flags(pianoroll_scene_check)
add_test(NAME core.pianoroll_scene COMMAND pianoroll_scene_check)
set_tests_properties(core.pianoroll_scene PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_scene_check: OK" TIMEOUT 300)

# MG-408: exact integer viewport mapping and inverse, anchored zoom, variable-meter grid, bounds and long songs.
add_executable(pianoroll_viewport_check core_standalone/pianoroll_viewport_check.cpp)
target_link_libraries(pianoroll_viewport_check PRIVATE mg_core)
mg_apply_flags(pianoroll_viewport_check)
add_test(NAME core.pianoroll_viewport COMMAND pianoroll_viewport_check)
set_tests_properties(core.pianoroll_viewport PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_viewport_check: OK" TIMEOUT 300)

# MG-409: track layer model (visible/editable/active/order/colour keyed by stable track ID, independent of the song).
add_executable(pianoroll_layers_check core_standalone/pianoroll_layers_check.cpp)
target_link_libraries(pianoroll_layers_check PRIVATE mg_core)
mg_apply_flags(pianoroll_layers_check)
add_test(NAME core.pianoroll_layers COMMAND pianoroll_layers_check)
set_tests_properties(core.pianoroll_layers PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_layers_check: OK" TIMEOUT 300)

# MG-410: track palette from the embedded MG-312 tokens; contrast/CVD, cues, label ink, custom colours.
add_executable(pianoroll_palette_check core_standalone/pianoroll_palette_check.cpp)
target_link_libraries(pianoroll_palette_check PRIVATE mg_core)
target_compile_definitions(pianoroll_palette_check PRIVATE MG_TOKENS_FILE="${PROJECT_SOURCE_DIR}/docs/round3/design/tokens.json")
mg_apply_flags(pianoroll_palette_check)
add_test(NAME core.pianoroll_palette COMMAND pianoroll_palette_check)
set_tests_properties(core.pianoroll_palette PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_palette_check: OK" TIMEOUT 300)
# Independent oracle: the MG-312 Python reference checker recomputes every dumped value.
find_package(Python3 3.10 COMPONENTS Interpreter)
if(Python3_EXECUTABLE)
    add_test(NAME core.pianoroll_palette_oracle
             COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/pianoroll_palette_oracle.py" $<TARGET_FILE:pianoroll_palette_check>)
    set_tests_properties(core.pianoroll_palette_oracle PROPERTIES PASS_REGULAR_EXPRESSION "palette oracle: [0-9]+ values compared, 0 mismatches" TIMEOUT 300)
endif()

# MG-411: multi-track rendering - committed drawn-note fixture (layer, track, note, rectangle, paint order), layer
# stacking with shared styles, hidden layers, front-most drawn note equal to hit testing, bounded batching.
add_executable(pianoroll_multitrack_check core_standalone/pianoroll_multitrack_check.cpp)
target_link_libraries(pianoroll_multitrack_check PRIVATE mg_core)
mg_apply_flags(pianoroll_multitrack_check)
add_test(NAME core.pianoroll_multitrack COMMAND pianoroll_multitrack_check "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/pianoroll/multitrack_drawn_notes.txt")
set_tests_properties(core.pianoroll_multitrack PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_multitrack_check: OK" TIMEOUT 300)

# MG-412: ghost notes - focus hit tests never return editable ghosts (random property test), inspection marks context,
# ghost outline pass after all ghost fills, optional dimming with a visibility floor, cues unchanged.
add_executable(pianoroll_ghosts_check core_standalone/pianoroll_ghosts_check.cpp)
target_link_libraries(pianoroll_ghosts_check PRIVATE mg_core)
mg_apply_flags(pianoroll_ghosts_check)
add_test(NAME core.pianoroll_ghosts COMMAND pianoroll_ghosts_check)
set_tests_properties(core.pianoroll_ghosts PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_ghosts_check: OK" TIMEOUT 300)

# MG-413: focus mode - click/drag/delete cannot modify inactive tracks (randomized gesture driver), one edit per
# gesture, clamping, cancel, typed validation refusals.
add_executable(pianoroll_focus_check core_standalone/pianoroll_focus_check.cpp)
target_link_libraries(pianoroll_focus_check PRIVATE mg_core)
mg_apply_flags(pianoroll_focus_check)
add_test(NAME core.pianoroll_focus COMMAND pianoroll_focus_check)
set_tests_properties(core.pianoroll_focus PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_focus_check: OK" TIMEOUT 300)

# MG-414: explicit multi-track edit - scope rules and texts, confirmation rule, randomized bulk edits with injected
# stale targets (all-or-nothing, tracks outside the scope unchanged) and exact undo through the core UndoHistory.
add_executable(pianoroll_multiedit_check core_standalone/pianoroll_multiedit_check.cpp)
target_link_libraries(pianoroll_multiedit_check PRIVATE mg_core)
mg_apply_flags(pianoroll_multiedit_check)
add_test(NAME core.pianoroll_multiedit COMMAND pianoroll_multiedit_check)
set_tests_properties(core.pianoroll_multiedit PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_multiedit_check: OK" TIMEOUT 300)

# MG-415: overlap selection - pick list instead of a guess for overlapping editable notes (randomized: no ambiguous
# edit, edits target only the explicit selection), keyboard cycling with wrap, accept/cancel/additive, stale picks.
add_executable(pianoroll_overlap_check core_standalone/pianoroll_overlap_check.cpp)
target_link_libraries(pianoroll_overlap_check PRIVATE mg_core)
mg_apply_flags(pianoroll_overlap_check)
add_test(NAME core.pianoroll_overlap COMMAND pianoroll_overlap_check)
set_tests_properties(core.pianoroll_overlap PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_overlap_check: OK" TIMEOUT 300)

# MG-416: piano keyboard - labels (anchors + independent oracle over 128 pitches x 3 middle-C conventions), label
# policy, key rows equal roll rows at many row heights and scrolls, keyAtY inverse, single-voice audition state machine
# with guaranteed note-off (randomized >= 6,000 events, cancel/output swap/destruction).
add_executable(pianoroll_keyboard_check core_standalone/pianoroll_keyboard_check.cpp)
target_link_libraries(pianoroll_keyboard_check PRIVATE mg_core)
mg_apply_flags(pianoroll_keyboard_check)
add_test(NAME core.pianoroll_keyboard COMMAND pianoroll_keyboard_check)
set_tests_properties(core.pianoroll_keyboard PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_keyboard_check: OK" TIMEOUT 300)
if(Python3_EXECUTABLE)
    add_test(NAME core.pianoroll_keyboard_oracle
             COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/pianoroll_keyboard_oracle.py" $<TARGET_FILE:pianoroll_keyboard_check>)
    set_tests_properties(core.pianoroll_keyboard_oracle PROPERTIES PASS_REGULAR_EXPRESSION "keyboard oracle: 768 values compared, 0 mismatches" TIMEOUT 300)
endif()

# MG-417: grid and snap - exact grid positions against an independent oracle (18 divisions x 8 bars of a variable
# meter, every tick), idempotent drift-free snapping, snapped drags and grid nudges, override, quantize preview and its
# Timing edit (all-or-nothing, undo).
add_executable(pianoroll_snap_check core_standalone/pianoroll_snap_check.cpp)
target_link_libraries(pianoroll_snap_check PRIVATE mg_core)
mg_apply_flags(pianoroll_snap_check)
add_test(NAME core.pianoroll_snap COMMAND pianoroll_snap_check)
set_tests_properties(core.pianoroll_snap PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_snap_check: OK" TIMEOUT 300)

# MG-418: zoom and pan - exact ladders, 20,000 anchored zooms per axis, 10,000 pan round trips, wheel accumulation,
# simulated display scales 1/1.25/1.5/2 (floored logical pixels), fit optimality.
add_executable(pianoroll_navigation_check core_standalone/pianoroll_navigation_check.cpp)
target_link_libraries(pianoroll_navigation_check PRIVATE mg_core)
mg_apply_flags(pianoroll_navigation_check)
add_test(NAME core.pianoroll_navigation COMMAND pianoroll_navigation_check)
set_tests_properties(core.pianoroll_navigation PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_navigation_check: OK" TIMEOUT 300)

# MG-419: selection tools - lasso/range against a brute-force oracle with Replace/Add/Toggle modes, Shift/Ctrl clicks,
# keyboard cursor order, keyboard<->mouse equivalence over random targets, selection by IDs, summaries, shared notes.
add_executable(pianoroll_selection_check core_standalone/pianoroll_selection_check.cpp)
target_link_libraries(pianoroll_selection_check PRIVATE mg_core)
mg_apply_flags(pianoroll_selection_check)
add_test(NAME core.pianoroll_selection COMMAND pianoroll_selection_check)
set_tests_properties(core.pianoroll_selection PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_selection_check: OK" TIMEOUT 300)

# MG-420: note creation - Create edit validation/apply/undo, draw gesture defaults (snap, length, velocity), cancel,
# randomized draw gestures with locks, visibility and lock races: one edit per completed gesture, never into locked tracks.
add_executable(pianoroll_create_check core_standalone/pianoroll_create_check.cpp)
target_link_libraries(pianoroll_create_check PRIVATE mg_core)
mg_apply_flags(pianoroll_create_check)
add_test(NAME core.pianoroll_create COMMAND pianoroll_create_check)
set_tests_properties(core.pianoroll_create PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_create_check: OK" TIMEOUT 300)

# MG-421: move and resize - ResizeStart edit and the non-positive length refusal, start/end handles against a pixel
# oracle, Shift axis constraint, start-handle end-fixed property, randomized cancellation (song bytes and selection
# restored, no edit), randomized locks and lock races (no locked note changed, no length below one tick), keyboard edges.
add_executable(pianoroll_move_check core_standalone/pianoroll_move_check.cpp)
target_link_libraries(pianoroll_move_check PRIVATE mg_core)
mg_apply_flags(pianoroll_move_check)
add_test(NAME core.pianoroll_move COMMAND pianoroll_move_check)
set_tests_properties(core.pianoroll_move PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_move_check: OK" TIMEOUT 300)

# MG-422: copy, paste, duplicate - clipboard snapshot, bar placement across meter changes, explicit track mappings and
# refusals, lock at apply, randomized paste/duplicate operations through the core UndoHistory (relative timing,
# attributes, new distinct IDs, mapped tracks only, byte-exact undo).
add_executable(pianoroll_clipboard_check core_standalone/pianoroll_clipboard_check.cpp)
target_link_libraries(pianoroll_clipboard_check PRIVATE mg_core)
mg_apply_flags(pianoroll_clipboard_check)
add_test(NAME core.pianoroll_clipboard COMMAND pianoroll_clipboard_check)
set_tests_properties(core.pianoroll_clipboard PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_clipboard_check: OK" TIMEOUT 300)

# MG-423: velocity lane - VelocityValues edit (range, pairing, locks, identity, undo), lane mapping, bars against a
# brute-force oracle, randomized group/per-note drags and ramps against an independent oracle, audition sequences.
add_executable(pianoroll_velocity_check core_standalone/pianoroll_velocity_check.cpp)
target_link_libraries(pianoroll_velocity_check PRIVATE mg_core)
mg_apply_flags(pianoroll_velocity_check)
add_test(NAME core.pianoroll_velocity COMMAND pianoroll_velocity_check)
set_tests_properties(core.pianoroll_velocity PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_velocity_check: OK" TIMEOUT 300)

# MG-424: expression lanes - controller policy over all numbers vs the production export policy, line drawing, edit
# validation, randomized edits against an oracle with canonical order, untouched lanes/notes/tracks, byte-exact undo
# and the written-and-reread export order (controllers before note-ons), articulation edits vs export counts.
add_executable(pianoroll_expression_check core_standalone/pianoroll_expression_check.cpp)
target_link_libraries(pianoroll_expression_check PRIVATE mg_core)
mg_apply_flags(pianoroll_expression_check)
add_test(NAME core.pianoroll_expression COMMAND pianoroll_expression_check)
set_tests_properties(core.pianoroll_expression PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_expression_check: OK" TIMEOUT 300)

# MG-425: scale and chord guides - fixed harmony examples, randomized songs with key changes and progressions on random
# viewports against an independent per-column reference, colour-independent cues and labels, disable option (identical
# draw list) and unchanged note rectangles.
add_executable(pianoroll_guides_check core_standalone/pianoroll_guides_check.cpp)
target_link_libraries(pianoroll_guides_check PRIVATE mg_core)
mg_apply_flags(pianoroll_guides_check)
add_test(NAME core.pianoroll_guides COMMAND pianoroll_guides_check)
set_tests_properties(core.pianoroll_guides PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_guides_check: OK" TIMEOUT 300)
# MG-426: drum lanes - GM1 percussion names (committed oracle table + independent Python oracle), channel-only
# classification over random tracks (invalid channels, drums-role notices, audition channel), lane rows equal to the
# keyboard rows, no pitch-name labels, label threshold, scene channel/role.
add_executable(pianoroll_drums_check core_standalone/pianoroll_drums_check.cpp)
target_link_libraries(pianoroll_drums_check PRIVATE mg_core)
mg_apply_flags(pianoroll_drums_check)
add_test(NAME core.pianoroll_drums COMMAND pianoroll_drums_check "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/pianoroll/gm_percussion_oracle.txt")
set_tests_properties(core.pianoroll_drums PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_drums_check: OK" TIMEOUT 300)
if(Python3_EXECUTABLE)
    add_test(NAME core.pianoroll_drums_oracle
             COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/pianoroll_drums_oracle.py" $<TARGET_FILE:pianoroll_drums_check>)
    set_tests_properties(core.pianoroll_drums_oracle PROPERTIES PASS_REGULAR_EXPRESSION "drums oracle: 384 values compared, 0 mismatches" TIMEOUT 300)
endif()

# MG-427: proposal overlay - diff by stable note ID against a brute-force oracle (600 random pairs), FR-009 order, lock
# marks, invalid inputs, content fingerprints (identical rebuild equal, 1,200 single-field mutations differ), overlay
# styles/culling/hidden layers with drawnNotes and hit tests unchanged, committed text fixture, measured 100k diff time.
add_executable(pianoroll_proposal_check core_standalone/pianoroll_proposal_check.cpp)
target_link_libraries(pianoroll_proposal_check PRIVATE mg_core)
mg_apply_flags(pianoroll_proposal_check)
add_test(NAME core.pianoroll_proposal COMMAND pianoroll_proposal_check "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/pianoroll/proposal_text.txt")
set_tests_properties(core.pianoroll_proposal PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_proposal_check: OK" TIMEOUT 300)

# MG-428: playhead synchronization - exact seconds<->tick conversions against an integer oracle (10,000 positions over
# random tempo maps), follow controller over 5,000+ simulated updates with manual navigation (never scrolls while
# suspended/disabled/dragging; playhead visible while following), resume rules, loop band/playhead overlay, texts.
add_executable(pianoroll_playhead_check core_standalone/pianoroll_playhead_check.cpp)
target_link_libraries(pianoroll_playhead_check PRIVATE mg_core)
mg_apply_flags(pianoroll_playhead_check)
add_test(NAME core.pianoroll_playhead COMMAND pianoroll_playhead_check)
set_tests_properties(core.pianoroll_playhead PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_playhead_check: OK" TIMEOUT 300)

# MG-429: render path selection - every refusal reason and its precedence over all failure-flag combinations
# (remote session, no module, no context, old GL, software renderer, earlier context loss), parsing, frame statistics.
# MG-549: render-fallback wording and the remote-session re-check interval.
add_executable(pianoroll_render_fallback_check core_standalone/pianoroll_render_fallback_check.cpp)
target_link_libraries(pianoroll_render_fallback_check PRIVATE mg_core)
mg_apply_flags(pianoroll_render_fallback_check)
add_test(NAME core.pianoroll_render_fallback COMMAND pianoroll_render_fallback_check)
set_tests_properties(core.pianoroll_render_fallback PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_render_fallback_check: OK")

add_executable(pianoroll_backend_check core_standalone/pianoroll_backend_check.cpp)
target_link_libraries(pianoroll_backend_check PRIVATE mg_core)
mg_apply_flags(pianoroll_backend_check)
add_test(NAME core.pianoroll_backend COMMAND pianoroll_backend_check)
set_tests_properties(core.pianoroll_backend PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_backend_check: OK" TIMEOUT 300)

# MG-430: large-score indexing - deterministic 100k-note fixture, 200 views against a brute-force reference (draw list
# digest), examined fraction <= 5%, 10,000 hit tests against a full scan, O(1) note/track lookups, bounded grid cache
# (2,000 view sequences, cached == fresh), timings with the host CPU (sanity bounds only; distributions -> evidence).
add_executable(pianoroll_stress_check core_standalone/pianoroll_stress_check.cpp)
target_link_libraries(pianoroll_stress_check PRIVATE mg_core)
mg_apply_flags(pianoroll_stress_check)
add_test(NAME core.pianoroll_stress COMMAND pianoroll_stress_check)
set_tests_properties(core.pianoroll_stress PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_stress_check: OK" TIMEOUT 900)

# MG-429/MG-430 rendering benchmark (evidence tool run natively by hand); CTest runs a smoke pass on the offscreen
# platform only (no timing claims from CTest).
if(MIDIGENESIS_BUILD_QT AND TARGET mg_gui)
    add_executable(roll_render_bench tools/roll_render_bench.cpp)
    target_link_libraries(roll_render_bench PRIVATE mg_gui Qt6::Gui)
    mg_apply_flags(roll_render_bench)
    add_test(NAME perf.roll_render_bench_smoke COMMAND roll_render_bench --frames 2 --sizes 2000)
    set_tests_properties(perf.roll_render_bench_smoke PROPERTIES PASS_REGULAR_EXPRESSION "roll_render_bench: done" TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-530: accessible notes of the layered roll (wording with a literal oracle, view list vs brute-force scan, order,
# cap, cursor outside the view, track switching).
add_executable(pianoroll_accessible_notes_check core_standalone/pianoroll_accessible_notes_check.cpp)
target_link_libraries(pianoroll_accessible_notes_check PRIVATE mg_core)
mg_apply_flags(pianoroll_accessible_notes_check)
add_test(NAME core.pianoroll_accessible_notes COMMAND pianoroll_accessible_notes_check)
set_tests_properties(core.pianoroll_accessible_notes PROPERTIES PASS_REGULAR_EXPRESSION "pianoroll_accessible_notes_check: OK" TIMEOUT 300)
