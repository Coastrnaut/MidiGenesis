# Tasks: Real private marks (MG-4303)

**Input**: Design documents from `specs/4303-mg-4303-private-marks/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/

**Tests**: required (FR-035). In each phase the tests are written first and must fail before the code is written.

> **Stop after T001 until the owner has said yes.** No task below T001 may be started before.

**Organization**: a phase is one id of the plan (A to I), because each id is gated and recorded by itself. The story label shows which user story a task serves. An id that isn't
MG-4303 takes its tasks into its own spec folder when it is allocated; this file stays the shared list. A test and its planted fault are named in
[contracts/route-tests.md](contracts/route-tests.md); "PF" means: plant the fault in a working copy, run, save the log beside the other logs, name log and line here, take the fault back.

## Phase 1: Setup

- [ ] T001 Get the owner's answers to O1 to O8 and write them, with date and words, into `specs/4303-mg-4303-private-marks/spec.md` (Clarifications). On a no to O1: stop, and use the short removal described in the Assumptions
- [ ] T002 The lead allocates MG-4303 and the ids B to I in `.autonomy/ledger.json`, sets the needs of the plan's table, and binds this folder with `mg_ledger bind`
- [ ] T003 An independent reader judges `specs/4303-mg-4303-private-marks/checklists/requirements.md` and `privacy.md`; open points are fixed in the spec before any code
- [ ] T004 [P] Create `tests/private_marks.cmake`, include it from `tests/CMakeLists.txt`, with one label `private` and test names `private.*`
- [ ] T005 [P] Create the canary song and its twin in `tests/fixtures/private/` with a small builder in `tests/core_standalone/private_canary.h` (contracts/route-tests.md); original music only

## Phase 2: Foundation, id A (MG-4303): marks in the song

**Goal**: a song holds marks, nothing loses them, unreadable means private. Serves stories 1, 3 and 6. No window or command shows it yet.

**Independent test**: `ctest -R "^private\.marks\."`

- [ ] T006 [P] [US3] Test `private.marks.life` (13 steps of AC-7) in `tests/core_standalone/private_marks_life_check.cpp`; PF: merge takes only one side's marks
- [ ] T007 [P] [US3] Test `private.marks.damage` (at least 20 damaged forms, version 2 without a list, a list in version 1, unknown kind, more than 256 marks) in `tests/core_standalone/private_marks_damage_check.cpp`; PF: an unknown kind is skipped
- [ ] T008 [P] [US6] Tests `private.marks.old_songs` and `private.marks.old_program` in `tests/core_standalone/private_marks_old_check.cpp`; PF: version 2 for all songs; PF: version 1 with marks
- [ ] T009 [P] [US3] Test `private.marks.history` in `tests/core_standalone/private_marks_history_check.cpp`; PF: only the version's own marks count
- [ ] T010 [P] [US1] Test `private.marks.actors` (role, assistant, merge, automatic run) in `tests/core_standalone/private_marks_actors_check.cpp`; PF: the commit path doesn't compare
- [ ] T011 Write `include/midigenesis/core/private_marks.h` and `src/core/private_marks.cpp`: read, check ("At most 256 marks", kinds `song`, `track`, `section`, `bars`, start before end), set, state (`none`, `some`, `whole`, `unreadable`, `unsettled`), cover, join, fingerprint; add to `src/CMakeLists.txt`
- [ ] T012 Write and read document version 2 only for songs with marks in `src/core/score.cpp`, `include/midigenesis/core/score.h` and `src/core/project.cpp`
- [ ] T013 [US3] Compare marks at every commit, join them at undo, redo and restore, and refuse a lost mark from anyone but a person in `src/workspace/service.cpp` and `src/workspace/revision_restore.cpp`
- [ ] T014 [US3] Join marks of both sides and name them in the report in `src/workspace/selective_merge.cpp`, `src/workspace/merge_action.cpp`, `src/workspace/candidate_promotion.cpp`
- [ ] T015 [US3] Keep marks or set `unsettled` after a rebuild in `src/mgl/compiler.cpp`, `src/workspace/chart_refresh.cpp`, `src/workspace/chart_project.cpp`, `src/workspace/midi_reimport.cpp`
- [ ] T016 [US3] The same rules for a song without a workspace (undo, redo, save, recovery) in `src/gui/document.cpp`; candidate records in `src/generators/candidate_record.cpp`
- [ ] T017 [US3] Present marks of all branch heads and the marks for a given version (research D5) in `src/workspace/service.cpp`, with a function other parts can call
- [ ] T018 Run the tests of T006 to T010 and the existing tests for locks, merge, restore, archive and song files; run the PFs; write logs and lines here

**Checkpoint**: marks can't be lost. Nobody can set one yet outside tests.

## Phase 3: id B: the gate, every route refuses

**Goal**: no request with song content of a marked song leaves. Serves stories 1, 2 and 5. Needs A and MG-4323.

**Independent test**: `ctest -R "^private\.(gate|route\.r([1-9]|10|11)_|route\.unknown)"`

- [ ] T019 [P] [US1] Tests `private.route.r1_ask`, `r1_edit`, `r2_cli`, `r3_create` in `tests/qt/test_private_route_verbs.cpp` with a recording stand-in; one PF each
- [ ] T020 [P] [US1] Tests `private.route.r4_compose`, `r5_generate`, `r6_region` in `tests/gui/test_private_route_compose.cpp`; one PF each
- [ ] T021 [P] [US4] Tests `private.route.r7_roles_text`, `r7_role_tools`, `r8_critique`, `r9_plan_file` in `tests/qt/test_private_route_roles.cpp`; tools taken from the running registry; one PF each
- [ ] T022 [P] [US1] Tests `private.route.r10_batch`, `r11_check`, `private.route.unknown` in `tests/qt/test_private_route_rest.cpp`; `unknown` goes through all values of the list of entry points; one PF each
- [ ] T023 [P] [US5] Test `private.gate.saved` in `tests/qt/test_private_gate_saved.cpp`; PF: check only when the request is written
- [ ] T024 [P] [US5] Tests `private.gate.retry` and `private.gate.no_fallback` in `tests/qt/test_private_gate_retry.cpp`; one PF each
- [ ] T025 Add the statement of content (never sent, never part of a fingerprint) to `include/midigenesis/ai/provider.h`; write `include/midigenesis/ai/private_gate.h` and `src/ai/consent/private_gate.cpp` with the rules of contracts/send-gate.md
- [ ] T026 Put the gate outside the privacy and budget layers and the second check around the adapter in `src/qt/provider_factory.cpp`; the same rules in `src/ai/provider/batch_send.cpp`; return a reservation as "not sent" in `src/ai/keys/budget.cpp`
- [ ] T027 [US1] State the content for the verbs in `src/ai/verbs.cpp`, `src/ai/api_verb_route.cpp`, `src/qt/cli_studio_route.cpp`, `src/gui/api_verb_transport.cpp`, `src/gui/cli_verb_transport.cpp`
- [ ] T028 [US1] State it for Compose and Regenerate, Vary, Revise in `src/gui/ai_connection.cpp`, `src/gui/ai_song_flow.cpp`, `src/gui/mainwindow.cpp`, `src/orchestration/contextual_actions.cpp`
- [ ] T029 [US4] State it for roles, tools and repairs in `src/orchestration/coordinator.cpp`, `src/orchestration/roles/role.cpp`, `src/ai/provider/toolloop.cpp`, `src/orchestration/critique_iteration.cpp`; a changed mark ends the run and keeps its results
- [ ] T030 [US1] State it for critique, plan file, batches and check in `src/orchestration/independent_critic.cpp`, `src/cli_ws/studio_host.cpp`, `src/cli/studio/studio_critique_s5a.cpp`, `src/ai/factory/factory_run.cpp`, `src/qt/factory_cli_route.cpp`, `src/gui/provider_studio.cpp`
- [ ] T031 [US5] Check saved requests again and offer to write them anew in `src/orchestration/revision_request.cpp`; keep the mark fingerprint beside stored critiques, candidates and send records
- [ ] T032 Run the tests of this phase and all existing provider tests; PFs; logs and lines here. Request texts of songs without marks unchanged

**Checkpoint**: a forgotten route is closed.

## Phase 4: id C: the MCP servers refuse

**Goal**: an assistant gets nothing of a marked song. Serves story 4. Needs A.

**Independent test**: `ctest -R "^private\.route\.r12_"`

- [ ] T033 [P] [US4] Tests `private.route.r12_files` and `private.route.r12_song` over stdio in `tests/mcp/private_marks_mcp_check.cpp`: every tool and resource from the running list, error texts included; one PF each
- [ ] T034 [US4] Refuse once, before the tool runs, in `src/mcp/protocol/server.cpp` and `src/mcp/resources.cpp`; one sentence, `private.refused`, for every reason
- [ ] T035 [US4] Files: the fixed line makes a `.mgl` file private; not opened, not listed by name, in `src/mcp/workspace.cpp` and `src/mcp/tools/workspace_tools.cpp`
- [ ] T036 [US4] Direct reads of the bound song in `src/mcp/tools/song_workspace_tools.cpp`, `mgl_tools.cpp`, `evaluation_tools.cpp`, `critique_check_tools.cpp`, `authoring_tools.cpp`; stored notes on a title in `src/mcp/tools/memory_tools.cpp`
- [ ] T037 [US4] Keep an attempt with its real code in the local record in `src/mcp/protocol/server.cpp`; run tests and PFs; logs and lines here

## Phase 5: id D: edits and exports keep the protection

**Goal**: marked music stays marked wherever it goes. Serves story 3. Needs A.

**Independent test**: `ctest -R "^private\.(marks\.edits|export)"`

- [ ] T038 [P] [US3] Test `private.marks.edits` in `tests/core_standalone/private_marks_edits_check.cpp`: insert and delete bars before, in and after a range, move a section, copy, duplicate, variation; PF: a duplicate track isn't marked
- [ ] T039 [P] [US3] Test `private.export` in `tests/core_standalone/private_export_check.cpp`: chart and plan text have the fixed line, formatting keeps it, MIDI, sheet music and audio are complete and the message is there; PF: the formatter drops the line
- [ ] T040 [US3] Ranges move with the music in `src/arrange/section_edit.cpp` and `src/arrange/shorten.cpp`; new tracks in `src/arrange/track_ops.cpp`
- [ ] T041 [US3] Copy, paste, move and duplicate in `src/pianoroll/clipboard.cpp` and `src/pianoroll/edit.cpp`; offline variations in `src/generators/edit.cpp` and `src/orchestration/contextual_actions.cpp`
- [ ] T042 [US3] The fixed line in `src/mgl/format.cpp`, `src/mgl/decompiler.cpp` and the chart text export; the message in `src/gui/export_assistant_dialog.cpp` and `src/cli/main.cpp`
- [ ] T043 Run tests and PFs; logs and lines here

## Phase 6: id E: window and command line

**Goal**: a person sets, sees and removes marks and knows before each send. Serves stories 1, 2 and 5. Needs A to D; shown to people only when B, C and D are recorded.

**Independent test**: `ctest -R "^private\.(window|cli)"`, offscreen

- [ ] T044 [P] [US1] Test `private.window.marks` (all four kinds, mouse and keyboard, at most 3 steps, sign and screen reader text, question at removal) in `tests/gui/test_private_marks_panel.cpp`; PF: removal without the question
- [ ] T045 [P] [US2] Test `private.window.line` for every place of contracts/send-gate.md in `tests/gui/test_private_line.cpp`; PF: the line is missing in Regenerate
- [ ] T046 [P] [US2] Test `private.window.own_words` (a marked name in the sentence) and `private.window.sent_before` in `tests/gui/test_private_words.cpp`; one PF each
- [ ] T047 [P] [US1] Test `private.cli` (list, add, remove, confirming word, who ran it) in `tests/cli/studio/private_marks_cli_check.cpp`; PF: remove without the word
- [ ] T048 [US1] Write `src/gui/private_marks_panel.h` and `.cpp`; signs in `src/gui/track_manager_panel.cpp`, `src/gui/section_edit_panel.cpp`, `src/gui/pianoroll_raster.cpp`, `src/gui/pianoroll_accessible.cpp`; place the panel in `src/gui/studio_shell.cpp`, `src/shell/layout.cpp`, `src/shell/pages.cpp`
- [ ] T049 [US2] Write `src/gui/private_line.h` and `.cpp`; use it in `src/gui/ai_verb_panel.cpp`, `src/gui/ai_new_song_window.cpp`, `src/gui/brief_editor.cpp`, `src/gui/context_action_dialog.cpp`, `src/gui/composer_session.cpp`, `src/gui/factory_run_page.cpp`; the printed line in `src/cli/studio/studio_critique.cpp`
- [ ] T050 [US1] Write `src/cli/studio/studio_private.cpp` and register it in `src/cli/studio/studio_catalog.cpp` and `studio_sources.cmake`
- [ ] T051 [US5] Earlier sends of a song, by date and route, from the send records, shown when a mark is set, in `src/gui/private_marks_panel.cpp`
- [ ] T052 Run tests, PFs, the existing accessibility and keyboard tests; logs and lines here

## Phase 7: id F: public texts, end of stage 1

- [ ] T053 [P] Test `private.docs` in `tests/core_standalone/private_docs_check.cpp`: each page of the spec's table names the state of the program; PF: the old sentence "tracks and regions you mark private" without the table of routes
- [ ] T054 Change the pages of the table "Public texts": `docs/guides/privacy-security.md`, `docs/guides/ai-composer.md`, `docs/mcp/README.md`, `docs/cli/README.md`, `docs/architecture/threat-register.json`, with the limits of FR-004, FR-008 and FR-034
- [ ] T055 Settings text and consent question in `src/ai/consent/privacy_summary.cpp` and `src/qt/consent.cpp`, together with MG-4324; the server's introduction in `src/mcp/protocol/server.cpp`
- [ ] T056 Remove the unused `src/ai/consent/context_scope.cpp` parts, `src/ai/consent/excluded_bars.cpp`, `src/ai/bar_diff_request.cpp` and their tests after a search for every use; keep the check for raw media that lives in the first file; ledger notes on MG-488, MG-2531 and the bar request
- [ ] T057 Research gets the changed texts and the test list for a second reading

**Checkpoint, stage 1 done**: people can set marks. Every AI route refuses such a song. The promise is true.

## Phase 8: id G: leave out in verbs and Regenerate

**Goal**: Ask, Regenerate, Vary and Revise work beside private parts. Serves stories 1 and 2. Needs F and MG-4315.

**Independent test**: `ctest -R "^private\.(clean|route\.r[1-6]_)"`

- [ ] T058 [P] [US1] Test `private.clean` in `tests/core_standalone/private_clean_check.cpp`: research D10 item by item, twin song gives the same bytes, no gap in numbers; PF: a metadata key outside the allowed list stays
- [ ] T059 [US1] Write `include/midigenesis/ai/cleaned_song.h` and `src/ai/consent/cleaned_song.cpp`; call it where `ai::songForProvider` is called
- [ ] T060 [US1] Ask from the cleaned copy as notes, with the sentence for the AI and the fingerprint of the copy, in `src/ai/verbs.cpp`; Section edit and Global change stay refused
- [ ] T061 [US2] Neighbours, locks and chords for Regenerate, Vary, Revise in `src/orchestration/region_instructions.cpp` and `src/orchestration/contextual_actions.cpp`; answers can't touch a marked part
- [ ] T062 [US2] The line names what is left out in `src/gui/private_line.cpp`; a critique from before the mark is left out in `src/gui/ai_verb_panel.cpp`
- [ ] T063 Change the expected end state of R1, R2 and R6 in the tests of phase 3; run tests and PFs; logs and lines here

## Phase 9: id H: leave out for roles and critique

- [ ] T064 [US4] First texts and findings from the cleaned copy in `src/orchestration/roles/role.cpp`, `src/orchestration/roles/role_context.cpp`, `src/orchestration/independent_critic.cpp`
- [ ] T065 [US4] All song tools from the cleaned copy in `src/orchestration/song_tools.cpp` (`runSongTool`, draft check, proposals); plan and chart tools not offered in `src/orchestration/roles/role_tools.cpp` and `src/mcp/tools/role_tools.cpp`
- [ ] T066 [US4] Repairs, lock refusals and checker's messages to an AI from the cleaned copy in `src/orchestration/coordinator.cpp` and `src/orchestration/lock_check.cpp`; the person sees the full text
- [ ] T067 [US4] Change the expected end state of R7 and R8 in the tests of phase 3; run tests and PFs; logs and lines here

## Phase 10: id I: leave out over MCP

- [ ] T068 [US4] Answers from the cleaned copy through `Target::shown()` in `src/mcp/tools/tool_support.h` and in every tool that reads the project directly (`inspection_tools.cpp`, `edit_tools.cpp`, `evaluation_tools.cpp`, `evolution_tools.cpp`, `melody_tools.cpp`)
- [ ] T069 [US4] Neutral version handles, history without reason and scope, and refusal of whole score, chart, plan, exports and whole-song proposals in `src/mcp/tools/song_workspace_tools.cpp`, `mgl_tools.cpp`, `export_tools.cpp`
- [ ] T070 [US4] The same sentence for each attempt on a marked place, in merge and promotion too, in `src/mcp/tools/song_workspace_tools.cpp`
- [ ] T071 [US4] Change the expected end state of R12; twin songs give the same answers of all tools; run tests and PFs; logs and lines here

## Phase 11: Closing

- [ ] T072 [P] Test `private.speed` in `tests/core_standalone/private_speed_check.cpp` with 10,000 notes; report the number (SC-009), no pass or fail on a loaded machine
- [ ] T073 Public pages, settings text and line texts for the end state of stage 2, in the files of T054 and T055
- [ ] T074 Converge with a table: each FR, SC and AC with file and line or test, or the gap, in the report of the id
- [ ] T075 An independent reader goes the person's way of `specs/4303-mg-4303-private-marks/quickstart.md` on a fresh build

## Dependencies

- T001, then T002 and T003, then everything else. T004 and T005 before the first test.
- A before all. B, C and D can be built at the same time after A (different files; B and D both touch `contextual_actions.cpp`, so D merges after B). E after B, C and D. F after E.
- G after F, H and I after G; H and I at the same time (both touch `src/mcp/tools/role_tools.cpp` only in H).
- From outside: MG-4314 before B; MG-4323 before B; MG-4315 before G; MG-4322 before I; MG-4324 with F.

## Parallel examples

- Phase 2: T006 to T010 are five files of their own.
- Phase 3: T019 to T024 are six files of their own.
- After A: one builder each on B, C and D.

## Implementation strategy

1. **Smallest useful step**: A to F. The promise is true, at the price that AI features refuse a song with a mark.
2. Then G, because Ask and Regenerate are what a person uses most beside a private part.
3. Then H and I.
4. Each id has its own gate. Stage 1 isn't shown to people in parts (FR-037).
