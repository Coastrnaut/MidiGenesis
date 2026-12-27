# Tasks: Factory reply cut off at the output limit (MG-3912)

**Input**: [plan.md](plan.md), [spec.md](spec.md), [contracts/truncated-class.md](contracts/truncated-class.md),
[data-model.md](data-model.md), [research.md](research.md)

**Tests**: required by FR-007 (planted streams only)

## Phase 1: Setup

- [x] T001 [P] Add the planted streams factory_truncated.jsonl, factory_truncated_empty.jsonl and factory_truncated_continued.jsonl to tests/fixtures/claude_cli/ with their lines in tests/fixtures/claude_cli/README.md

## Phase 2: User Story 1 - a cut-off song is not taken for a finished one (P1)

**Goal**: held with `factory.reply_truncated`. **Independent test**: `core.factory_run`, `cli.factory_cli_route`.

- [x] T002 [US1] In src/ai/factory/factory_run.cpp class a reply without a failure and with the final stop reason `max_tokens` or `model_context_window_exceeded` as `truncated`, held, and write its record: code `factory.reply_truncated`, reply.txt, `reply_sha256` and `turns` when there is text, no join; name the class in include/midigenesis/ai/factory.h (FR-001, FR-002, FR-003)
- [x] T003 [US1] In src/ai/factory/factory_cells.cpp give a held `truncated` attempt the bench state `stopped`, and in src/orchestration/factory_record.cpp refuse its import with `factory.record_attempt` (FR-004)
- [x] T004 [US1] Tests: with and without text, both stop reasons, envelope, not sent again and one rerun, in tests/core_standalone/factory_run_check.cpp; the fake Claude program and the refused import in tests/cli/factory/test_factory_cli_route.cpp

## Phase 3: User Story 2 - finished replies are unchanged (P1)

**Goal**: a one-reply answer is classed as before. **Independent test**: one reply in two lines is replied without new fields.

- [x] T005 [US2] Test one reply in two lines in tests/cli/factory/test_factory_cli_route.cpp and run every existing factory test, changed only where it planted a two-turn stream (FR-005, SC-003)

## Phase 4: Polish

- [x] T006 Name the class, the code and what to do in docs/cli/README.md (FR-006)

## Phase 5: User Stories 3 and 4 - continued replies (P1, P2)

- [x] T007 [US3] Read the continuation facts (synthetic message, turns, tokens, replies by message id) in src/ai/factory/factory_join.cpp (FR-008)
- [x] T008 [US3] End the child at the synthetic message in src/qt/claude_cli.cpp, set only by src/qt/factory_cli_route.cpp (FR-010)
- [x] T009 [US3] Class `continued`, the record block and the refused import in src/ai/factory/factory_run.cpp, factory_cells.cpp and src/orchestration/factory_record.cpp (FR-009, FR-011)
- [x] T010 [US4] The arm setting `allow_continuation` in src/ai/factory/factory_spec.cpp, shown by src/cli/factory_batch_cli.cpp, and the rule without a guess, its name and each reply's file (FR-012 to FR-015)
- [x] T011 [US3] The fake Claude program notes the start of a second reply (tests/tools/fake_claude_cli.cpp); planted streams without song text in tests/fixtures/claude_cli/
- [x] T012 [US3] Tests of Stories 3 and 4 in tests/core_standalone/factory_run_check.cpp and tests/cli/factory/test_factory_cli_route.cpp; include the refused import of a continued attempt (FR-009); run them once against a planted build that reads only the final stop reason (FR-007, SC-004, SC-005)
- [x] T013 The class, the code and the setting in docs/cli/README.md (FR-006)

## Phase 6: User Story 5 - later steps use the whole song (P1)

- [x] T014 [US5] One reader of an attempt's text, `songText`, in src/ai/factory/factory_cells.cpp: checks the sha256 and gives the three codes (FR-016, FR-017)
- [x] T015 [US5] Use it in src/orchestration/factory_from_cell.cpp, src/orchestration/factory_record.cpp (attempt import), src/orchestration/factory_post.cpp and src/gui/factory_ask_view.cpp; the first-pass mark and the warning follow the song (FR-016 to FR-018, FR-021)
- [x] T016 [US5] The limit error and the failed save in src/ai/factory/factory_join.cpp and factory_run.cpp (FR-019, FR-020)
- [x] T024 [US5] `<synthetic>` is no model in src/ai/provider/claude_cli_stream.cpp; the class `limit_reached`; `factory post` refuses unfinished texts; planted faults in tests/qt/test_claude_cli_stream.cpp (FR-019, FR-025, FR-026)
- [x] T025 [US5] Claude Code's own error message is no reply and no turn, its words are the reason in src/ai/factory/factory_join.cpp and factory_run.cpp; tests in tests/core_standalone/factory_run_check.cpp and tests/cli/factory/test_factory_cli_route.cpp (FR-019)
- [x] T026 [US4] The warning for effort `max` without the setting in src/ai/factory/factory_spec.cpp and src/cli/factory_batch_cli.cpp; tests of the words, of the unchanged `run.json`, request and plan hash in the same two test files; docs/cli/README.md (FR-027)
- [x] T027 [US4] The same words in the studio's plan views: src/gui/factory_run_page.cpp and src/gui/factory_ask_view.cpp; test in tests/gui/test_factory_panel.cpp (FR-027)
- [x] T028 [US5] The warning for a join at a line end in src/ai/factory/factory_cells.cpp, and for a post of the imported text in src/orchestration/factory_post.cpp; tests of a line-end join, a join inside a line and a one-reply song in tests/core_standalone/factory_run_check.cpp and tests/cli/factory_from_cell.cmake (FR-021)
- [x] T029 [US5] The words that tell who accepted a join (nobody yet, the BAR rule, a person), the mark `joined.bar_rule`, and `accept-join` for a join at a line end, in src/ai/factory/factory_join.cpp, factory_run.cpp and factory_cells.cpp; tests in tests/core_standalone/factory_run_check.cpp, tests/cli/factory_from_cell.cmake and tests/cli/factory/test_factory_cli_route.cpp (FR-021, FR-023)
- [x] T017 [US5] Tests: import and post of a planted two-part song, three refusals, unchanged plain import in tests/cli/factory_from_cell.cmake; limit error with its own code and failed save in tests/core_standalone/factory_run_check.cpp and tests/cli/factory/test_factory_cli_route.cpp; run them once against a planted build that reads reply.txt (SC-006)
- [x] T018 [US5] docs/cli/README.md: what an import and a post read, and the new codes (FR-006)

## Phase 7: The BAR rule and a person's acceptance

- [x] T019 [US4] The BAR rule, exact joins, seam lines and the message with the marked seam in src/ai/factory/factory_join.cpp (FR-013, FR-022)
- [x] T020 [US5] `offerJoin`, `acceptJoin` and `withAcceptedJoin` in src/ai/factory/factory_cells.cpp; `factory accept-join` in src/cli/factory_batch_cli.cpp; used by the import, the post, the provenance record and src/gui/factory_ask_view.cpp (FR-023)
- [x] T021 [US5] The marks in src/ai/factory/factory_run.cpp, src/orchestration/factory_from_cell.cpp, factory_post.cpp and factory_songs.cpp (FR-024)
- [x] T030 [US4] Repeated lines at a seam: which are joined once and which hold the cell, the lines taken out in the record and the warning, in src/ai/factory/factory_join.cpp, factory_run.cpp and factory_cells.cpp; tests in tests/core_standalone/factory_run_check.cpp; run once against the rule of before, which must fail (FR-028)
- [x] T022 Tests with synthetic charts in tests/core_standalone/factory_run_check.cpp and the acceptance in tests/cli/factory_from_cell.cmake; run once against a planted build without the BAR rule
- [x] T023 docs/cli/README.md: the BAR rule and `factory accept-join` (FR-006)

## Dependencies

T002 → T003 → T004 → T005; T001 before T004; T006 any time. T007 → T008 → T009 → T010 → T012; T011 before T012; T013 any time. T014 → T015 → T017; T016 → T017; T018 any time. T019 → T020 → T021 → T022; T023 any time.

## Implementation strategy

Four steps: the cut-off reply (T001 to T006), the continued reply (T007 to T013), the whole song in later steps (T014 to T018, T024 to
T026), then the BAR rule, a person's acceptance and the studio's warning (T019 to T023, T027).

## Phase 8: Convergence

- [x] T031 Hold a join when whole M, G, S or A lines come again, however short they are, in src/ai/factory/factory_join.cpp, with a test of two short lines in tests/core_standalone/factory_run_check.cpp per FR-028 (partial)
- [x] T032 Name a reply's own file that cannot be stored, like the other files, in src/ai/factory/factory_run.cpp, with a test in tests/core_standalone/factory_run_check.cpp per FR-015 (partial)
- [x] T033 Say in docs/cli/README.md which joins `factory accept-join` cannot take yet: one with a line-end join and repeated lines taken out, and how a held whole line without a line break looks per FR-023 (partial)

## Phase 9: A whole drum line at the seam, and the joined text read as a chart (lead 2026-12-22)

- [x] T034 Test first with invented funk charts in tests/core_standalone/factory_run_check.cpp: a whole drum line, then a new lane (a line break added, named in the warning); the same pair cut inside a grid (joined inside the line); a join the rule makes that the reader cannot read (held, at the seam); a model's own fault away from the seam (held, not at the seam) per FR-029 and FR-030
- [x] T035 Add the line break after a whole drum line in joinTurns, in src/ai/factory/factory_join.cpp per FR-029
- [x] T036 Read every joined text as a chart of the run's dialect and hold it with the reader's line and reason, in src/ai/factory/factory_join.cpp and src/ai/factory/factory_run.cpp per FR-030
- [x] T037 Run every existing join case (core.factory_run, core.factory_interleave, cli.factory_cli_route, cli.factory_post) and show that no other result changes; planted fault: without the break rule, the whole-drum-line case fails

## Accept what the runner joined (independent reader, lead 2026-12-22)

- [x] T038 [US4] `factory accept-join` takes a join inside a line (seam `inside_line`), one with a repeat taken out and one with an added line break: src/ai/factory/factory_cells.cpp; tests in tests/core_standalone/factory_run_check.cpp and tests/cli/factory/test_factory_cli_route.cpp (line end and inside a line, by the real command); docs/cli/README.md (FR-023)
- [x] T039 Planted fault: only the older seam kinds `cut_line` and `line_end` are taken; the test of the join inside a line fails; revert after

## Results

Ticked on 2026-12-22 after these results: the 44 tests of 79b9c75c26 (among them core.factory_run, core.factory_interleave, core.factory_reset_wait, cli.factory_reset_wait, test_claude_cli_stream, test_claude_cli_usage_reader, test_factory_panel, test_ai_verbs_gui, cli.factory_post, cli.factory_from_cell) and cli.factory_cli_route on 7b7ccd80e2 (538.48 s). The planted faults were built together on 7b7ccd80e2: with only the older seam kinds taken, core.factory_run and cli.factory_cli_route failed as they should (T039).

Planted fault of T037, 2026-12-23, on main's code 5a4c65af3e, whose gate had passed without the patch (.autonomy/evidence/MG-1807/20261223T064613Z). Four independent faults were in this one build (3910, 3911, 3912, 4119); log C:/GIT/MidiGenesis-tmp/mg4119-logs/planted-main-ctest.log, patch C:/GIT/MidiGenesis-tmp/spec-handover/planted-3912-T037.patch: without the break rule, core.factory_run failed with "a whole drum line, then the next lane: the break is added and named", and with the two checks that read the same joined song. core.factory_run, core.factory_interleave, cli.factory_cli_route and cli.factory_post passed in the gate named above, so no other join result changed.

Log of the planted fault of T039 (7b7ccd80e2, 2026-12-22 22:59 EST): C:/GIT/MidiGenesis-tmp/mg4119-logs/planted-7b7ccd80e2.log. Lines 78-83, core.factory_run: "break: the person sees the seam", "repeat: the person sees the seam" and the checks after them fail with "its last attempt has no join that waits for a person". Lines 125 and 127, cli.factory_cli_route: "inside_line: the join is shown with its seam" and "inside_line: an accepted join names the person at the import" fail with the same words. No other fault of that build touches the acceptance of a join. Patch C:/GIT/MidiGenesis-tmp/spec-handover/planted-3910-T020-3912-T039-on-7b7ccd80e2.patch; the patch file and the header of the log were made on 2026-12-23 from the unchanged script that planted the faults. The files of this rule and its tests are the same on 7b7ccd80e2 and on main 5a4c65af3e, but for one check of the usage hold that MG-3929 added to src/ai/factory/factory_run.cpp and one line of src/ai/provider/claude_cli_stream.cpp.
