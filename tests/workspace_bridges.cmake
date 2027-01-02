# Studio 2.0 workspace bridges (MG-327..MG-331). Included from tests/CMakeLists.txt. Qt-free checks link only mg_core and
# run in every preset including core-only; studio tests that need Qt live in tests/gui (globbed there).

# MG-327: document bridge - one version per gesture, shared stale and lock checks for manual edits and approvals,
# undo/redo as appended versions, refresh, read-only and failure handling, plan detachment without recompilation.
mg_test_program(mg_core_tests workspace_document_bridge_core_check core_standalone/workspace_document_bridge_check.cpp)
target_link_libraries(workspace_document_bridge_core_check PRIVATE mg_core)
mg_apply_flags(workspace_document_bridge_core_check)
add_test(NAME core.workspace_document_bridge_standalone COMMAND mg_core_tests workspace_document_bridge_core_check)
set_tests_properties(core.workspace_document_bridge_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_document_bridge_check: OK")

# MG-328: MGL bridge - manual edits detach the plan and remove its mirror (no destructive recompile), lock-only changes
# keep it attached, explicit compiles with stale/invalid refusals and undo, bounded draft bundles.
mg_test_program(mg_core_tests workspace_plan_bridge_core_check core_standalone/workspace_plan_bridge_check.cpp)
target_link_libraries(workspace_plan_bridge_core_check PRIVATE mg_core)
mg_apply_flags(workspace_plan_bridge_core_check)
add_test(NAME core.workspace_plan_bridge_standalone COMMAND mg_core_tests workspace_plan_bridge_core_check)
set_tests_properties(core.workspace_plan_bridge_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_plan_bridge_check: OK")

# MG-329: workbench bridge - every preview saved as an agent candidate on its own draft branch, the accepted head equals
# the preview hash for every offline proposal, stale/tampered/unsaved/read-only refusals, no agent commit to main.
mg_test_program(mg_core_tests workspace_workbench_bridge_core_check core_standalone/workspace_workbench_bridge_check.cpp)
target_link_libraries(workspace_workbench_bridge_core_check PRIVATE mg_core)
mg_apply_flags(workspace_workbench_bridge_core_check)
add_test(NAME core.workspace_workbench_bridge_standalone COMMAND mg_core_tests workspace_workbench_bridge_core_check)
set_tests_properties(core.workspace_workbench_bridge_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_workbench_bridge_check: OK")

# MG-330: composer session record (mg.composer.session/1 round trip, bounds, refusals, interruption) and the read-only
# CompositionState::pendingResult used to save staged candidates.
mg_test_program(mg_core_tests workspace_session_record_core_check core_standalone/workspace_session_record_check.cpp)
target_link_libraries(workspace_session_record_core_check PRIVATE mg_core)
mg_apply_flags(workspace_session_record_core_check)
add_test(NAME core.workspace_session_record_standalone COMMAND mg_core_tests workspace_session_record_core_check)
set_tests_properties(core.workspace_session_record_standalone PROPERTIES PASS_REGULAR_EXPRESSION "workspace_session_record_check: OK")
# MG-3013: the role completion rule and its words (Qt-free).
mg_test_program(mg_core_tests role_completion_core_check core_standalone/role_completion_check.cpp)
target_link_libraries(role_completion_core_check PRIVATE mg_core)
mg_apply_flags(role_completion_core_check)
add_test(NAME core.role_completion COMMAND mg_core_tests role_completion_core_check)
set_tests_properties(core.role_completion PROPERTIES PASS_REGULAR_EXPRESSION "role_completion_check: OK")

# MG-331: MCP song-workspace bridge - the real McpServer with song.* tools bound to an in-memory workspace: reads with
# default grants, proposals only with candidate.write, identity/path/SQL arguments, stale, locked, invalid and
# read-only refusals with nothing written, person approval with hash equality, built-in registry unchanged.
mg_test_program(mg_core_tests mcp_song_workspace_core_check core_standalone/mcp_song_workspace_check.cpp)
target_link_libraries(mcp_song_workspace_core_check PRIVATE mg_mcp)
mg_apply_flags(mcp_song_workspace_core_check)
add_test(NAME core.mcp_song_workspace_standalone COMMAND mg_core_tests mcp_song_workspace_core_check)
set_tests_properties(core.mcp_song_workspace_standalone PROPERTIES PASS_REGULAR_EXPRESSION "mcp_song_workspace_check: OK")

# MG-3953: a song refined over MCP is proposed by its candidate id: list, open, refine and keep, propose, approve without any
# score text, on the server as midigenesis_ws_mcp sets it up; stale, locked and ungranted proposals and each wrong id refused
# with nothing stored; calls by text answered as before. Five planted servers fail at their named step.
mg_test_program(mg_core_tests mcp_propose_candidate_check core_standalone/mcp_propose_candidate_check.cpp)
target_link_libraries(mcp_propose_candidate_check PRIVATE mg_mcp)
mg_apply_flags(mcp_propose_candidate_check)
add_test(NAME mcp.propose_candidate COMMAND mg_core_tests mcp_propose_candidate_check)
set_tests_properties(mcp.propose_candidate PROPERTIES PASS_REGULAR_EXPRESSION "mcp_propose_candidate_check: OK")

# MG-2057: the MCP song reader reads draft branches through the shared snapshot.read handler of the command-line route:
# a song.propose draft read on both routes (same branch, revision, token, plan state and score), main unchanged, one
# unknown-branch code on both routes, read-only still reads; a planted main-only reader fails.
mg_test_program(mg_core_tests mcp_score_reader_draft_core_check core_standalone/mcp_score_reader_draft_check.cpp)
target_link_libraries(mcp_score_reader_draft_core_check PRIVATE mg_mcp)
mg_apply_flags(mcp_score_reader_draft_core_check)
add_test(NAME mcp.score_reader_draft COMMAND mg_core_tests mcp_score_reader_draft_core_check)
set_tests_properties(mcp.score_reader_draft PROPERTIES PASS_REGULAR_EXPRESSION "mcp_score_reader_draft_check: OK")

# MG-626: MCP authoring - the real McpServer (built-in plus song tools) over an in-memory song workspace and a temporary
# session root: MGL text -> candidate -> export refused before the person's approval -> (test-simulated person approval)
# -> MGL/MIDI blob in at most 4 calls with no path arguments; locked, stale, lock-change, target and schema refusals with
# nothing stored; session compiles; documented transaction operations equal the loader's.
mg_test_program(mg_core_tests mcp_authoring_core_check core_standalone/mcp_authoring_check.cpp)
target_link_libraries(mcp_authoring_core_check PRIVATE mg_mcp)
mg_apply_flags(mcp_authoring_core_check)
# MG-1199: run through the temp_leak stamp runner (tests/cmake/MidiGenesisParamTests.cmake)
mg_test_stamp_command(core.mcp_authoring_standalone _mg_stamped_cmd mg_core_tests mcp_authoring_core_check)
add_test(NAME core.mcp_authoring_standalone COMMAND ${_mg_stamped_cmd})
set_tests_properties(core.mcp_authoring_standalone PROPERTIES PASS_REGULAR_EXPRESSION "mcp_authoring_check: OK")

# MG-2338 (threats T01, T20): every way a model's MGL reaches a song runs the MG-150 semantic validation first (MCP tools,
# role changes, the autonomous loop with a mock model); refusals store nothing, valid changes stay proposals.
mg_test_program(mg_core_tests model_mgl_validation_check core_standalone/model_mgl_validation_check.cpp)
target_link_libraries(model_mgl_validation_check PRIVATE mg_mcp)
mg_apply_flags(model_mgl_validation_check)
mg_test_stamp_command(backlog.r8_065.ac01 _mg_stamped_cmd mg_core_tests model_mgl_validation_check)
add_test(NAME backlog.r8_065.ac01 COMMAND ${_mg_stamped_cmd})
set_tests_properties(backlog.r8_065.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "model_mgl_validation_check: OK")

# MG-3791: every motif and phrase engine with chord_snap over the real McpServer: compiled into a candidate, gated, refusals store nothing.
mg_test_program(mg_core_tests mcp_chord_snap_gate_check core_standalone/mcp_chord_snap_gate_check.cpp)
target_link_libraries(mcp_chord_snap_gate_check PRIVATE mg_mcp)
mg_apply_flags(mcp_chord_snap_gate_check)
mg_test_stamp_command(mcp.chord_snap_candidate_gate _mg_stamped_cmd mg_core_tests mcp_chord_snap_gate_check)
add_test(NAME mcp.chord_snap_candidate_gate COMMAND ${_mg_stamped_cmd})
set_tests_properties(mcp.chord_snap_candidate_gate PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "mcp_chord_snap_gate_check: OK")

# MG-627: MCP usability - the real McpServer over a temporary session root: one contract check per output change (section
# activity map, styles list, diagnose track names, per-track metric scope, compact outputs, score labels, named failing
# gene, roman numerals, degenerate calibrated bands) and the research EP-19 journey by a SCRIPTED primed agent (fixed
# call sequence, not a model): a corpus song's LEAD moves into its calibrated band, gate passing, in at most 8 calls.
mg_test_program(mg_core_tests mcp_usability_core_check core_standalone/mcp_usability_check.cpp)
target_link_libraries(mcp_usability_core_check PRIVATE mg_mcp)
target_compile_definitions(mcp_usability_core_check PRIVATE MG_FIXTURE_DIR="${MG_FIXTURE_DIR}")
mg_apply_flags(mcp_usability_core_check)
# MG-1199: run through the temp_leak stamp runner (tests/cmake/MidiGenesisParamTests.cmake)
mg_test_stamp_command(core.mcp_usability_standalone _mg_stamped_cmd mg_core_tests mcp_usability_core_check)
add_test(NAME core.mcp_usability_standalone COMMAND ${_mg_stamped_cmd})
set_tests_properties(core.mcp_usability_standalone PROPERTIES PASS_REGULAR_EXPRESSION "mcp_usability_check: OK")
# MG-3551: what the tools for outside assistants show of names that came from a file. Written and compiled, not run.
mg_test_program(mg_core_tests mcp_sent_names_check core_standalone/mcp_sent_names_check.cpp)
target_link_libraries(mcp_sent_names_check PRIVATE mg_mcp)
mg_apply_flags(mcp_sent_names_check)
mg_test_stamp_command(backlog.mg_3551.ac03_mcp_names_are_plain _mg_stamped_cmd mg_core_tests mcp_sent_names_check)
add_test(NAME backlog.mg_3551.ac03_mcp_names_are_plain COMMAND ${_mg_stamped_cmd})
set_tests_properties(backlog.mg_3551.ac03_mcp_names_are_plain PROPERTIES PASS_REGULAR_EXPRESSION "mcp_sent_names_check: OK")
# MG-4172: the MG-214 form review from `studio analyze form-review` and MCP `score.form`, equal to the library's (Qt-free).
mg_test_program(mg_core_tests mg4172_form_review_check core_standalone/mg4172_form_review_check.cpp)
target_link_libraries(mg4172_form_review_check PRIVATE mg_studio_cli mg_mcp mg_core)
mg_apply_flags(mg4172_form_review_check)
add_test(NAME core.mg4172_form_review COMMAND mg_core_tests mg4172_form_review_check)
set_tests_properties(core.mg4172_form_review PROPERTIES PASS_REGULAR_EXPRESSION "mg4172_form_review_check: OK" TIMEOUT 300)
# MG-3757: over MCP a song is created, revised and committed by id; no path; a role-restricted session only proposes (Qt-free).
mg_test_program(mg_core_tests mcp_session_song_check core_standalone/mcp_session_song_check.cpp)
target_link_libraries(mcp_session_song_check PRIVATE mg_mcp)
mg_apply_flags(mcp_session_song_check)
add_test(NAME core.mcp_session_song_mg3757 COMMAND mg_core_tests mcp_session_song_check)
set_tests_properties(core.mcp_session_song_mg3757 PROPERTIES PASS_REGULAR_EXPRESSION "mcp_session_song_check: OK")
# MG-4887: over MCP a song says when its plan does not give its notes, and a changed plan file is noticed before every call (Qt-free).
mg_test_program(mg_core_tests mcp_plan_is_the_music_check core_standalone/mcp_plan_is_the_music_check.cpp)
target_link_libraries(mcp_plan_is_the_music_check PRIVATE mg_mcp mg_core)
mg_apply_flags(mcp_plan_is_the_music_check)
foreach(_case IN ITEMS ac01_stored_edits ac01_long_song ac02_open_again ac02_project_refused ac02_draft_told ac02_layout_gone_broken)
    add_test(NAME core.mg_4887.${_case} COMMAND mg_core_tests mcp_plan_is_the_music_check ${_case})
    set_tests_properties(core.mg_4887.${_case} PROPERTIES PASS_REGULAR_EXPRESSION "mcp_plan_is_the_music_check ${_case}: OK" TIMEOUT 300)
endforeach()
# MG-4889: one plan is the same music through mgl compile, ws import, create_song and open_project; repairs are named (Qt-free).
mg_test_program(mg_core_tests one_plan_four_doors_check core_standalone/one_plan_four_doors_check.cpp)
target_link_libraries(one_plan_four_doors_check PRIVATE mg_mcp mg_core)
mg_apply_flags(one_plan_four_doors_check)
add_test(NAME core.mg_4889.ac02_repairs_named COMMAND mg_core_tests one_plan_four_doors_check ac02_repairs_named)
set_tests_properties(core.mg_4889.ac02_repairs_named PROPERTIES PASS_REGULAR_EXPRESSION "one_plan_four_doors_check ac02_repairs_named: OK" TIMEOUT 300)
if(TARGET midigenesis AND TARGET midigenesis_ws)
    add_test(NAME core.mg_4889.ac01_four_doors COMMAND mg_core_tests one_plan_four_doors_check ac01_four_doors
             $<TARGET_FILE:midigenesis> $<TARGET_FILE:midigenesis_ws>)
    set_tests_properties(core.mg_4889.ac01_four_doors PROPERTIES PASS_REGULAR_EXPRESSION "one_plan_four_doors_check ac01_four_doors: OK" TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-4736: a proposal made on an older song is refused, whichever revision is named (Qt-free).
mg_test_program(mg_core_tests mcp_old_proposal_check core_standalone/mcp_old_proposal_check.cpp)
target_link_libraries(mcp_old_proposal_check PRIVATE mg_mcp)
mg_apply_flags(mcp_old_proposal_check)
foreach(_case IN ITEMS older_proposal_refused proposed_again_commits current_proposal_commits)
    add_test(NAME mcp.mg4736.${_case} COMMAND mg_core_tests mcp_old_proposal_check ${_case})
    set_tests_properties(mcp.mg4736.${_case} PROPERTIES PASS_REGULAR_EXPRESSION "mcp_old_proposal_check: OK ${_case}" TIMEOUT 300)
endforeach()
# MG-4274: every answer names the engine that played (Qt-free).
mg_test_program(mg_core_tests engine_that_played_check core_standalone/engine_that_played_check.cpp)
target_link_libraries(engine_that_played_check PRIVATE mg_mcp mg_core)
mg_apply_flags(engine_that_played_check)
foreach(_case IN ITEMS list song_report one_section locked_track tools_song tools_project tools_silent tools_plain compose_draft draft_review search_tool evolution benchmark)
    add_test(NAME core.engine_that_played.${_case} COMMAND mg_core_tests engine_that_played_check ${_case})
    set_tests_properties(core.engine_that_played.${_case} PROPERTIES PASS_REGULAR_EXPRESSION "engine_that_played_check ${_case}: OK" TIMEOUT 600)
endforeach()
# MG-4262: the warnings that depend on the notes, from a song that was edited (Qt-free).
mg_test_program(mg_core_tests note_warnings_check core_standalone/note_warnings_check.cpp)
target_link_libraries(note_warnings_check PRIVATE mg_core)
mg_apply_flags(note_warnings_check)
add_test(NAME core.note_warnings COMMAND mg_core_tests note_warnings_check)
set_tests_properties(core.note_warnings PROPERTIES PASS_REGULAR_EXPRESSION "note_warnings_check: OK" TIMEOUT 300)
# MG-4278: the callers of the compiler that read only its errors name the engine that played (Qt-free).
mg_test_program(mg_core_tests engine_callers_check core_standalone/engine_callers_check.cpp)
target_link_libraries(engine_callers_check PRIVATE mg_mcp mg_core)
mg_apply_flags(engine_callers_check)
foreach(_case IN ITEMS texts song_again same_list register_fix staged_change draft draft_without_notes experiments)
    add_test(NAME core.engine_callers.${_case} COMMAND mg_core_tests engine_callers_check ${_case})
    set_tests_properties(core.engine_callers.${_case} PROPERTIES PASS_REGULAR_EXPRESSION "engine_callers_check ${_case}: OK" TIMEOUT 600)
endforeach()
# MG-2045: MCP score.motifs returns `shared` equal to the core shared-motif list of the same song (Qt-free).
mg_test_program(mg_core_tests mcp_score_motifs_shared_check core_standalone/mcp_score_motifs_shared_check.cpp)
target_link_libraries(mcp_score_motifs_shared_check PRIVATE mg_mcp)
mg_apply_flags(mcp_score_motifs_shared_check)
add_test(NAME mcp.score_motifs_shared COMMAND mg_core_tests mcp_score_motifs_shared_check)
set_tests_properties(mcp.score_motifs_shared PROPERTIES PASS_REGULAR_EXPRESSION "mcp_score_motifs_shared_check: OK" TIMEOUT 300)

# MG-2440 (extends MG-327): a stale gesture shows the intervening change and can be reapplied (ac01); a redo version
# discarded by a new edit after undo stays reachable (ac02). Each part runs its assertions against a planted fault too.
mg_test_program(mg_core_tests gesture_reapply_check core_standalone/gesture_reapply_check.cpp)
target_link_libraries(gesture_reapply_check PRIVATE mg_core)
mg_apply_flags(gesture_reapply_check)
foreach(_part IN ITEMS ac01 ac02)
    add_test(NAME backlog.r8_167.${_part} COMMAND mg_core_tests gesture_reapply_check ${_part})
    set_tests_properties(backlog.r8_167.${_part} PROPERTIES PASS_REGULAR_EXPRESSION "backlog\\.r8_167\\.${_part}: OK"
                         FAIL_REGULAR_EXPRESSION "(^|\n)FAIL ")
endforeach()
