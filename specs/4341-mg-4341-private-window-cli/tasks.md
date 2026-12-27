# Tasks: Set and see private marks (MG-4341)

**Input**: Design documents from `specs/4341-mg-4341-private-window-cli/` and the shared contracts of `specs/4303-mg-4303-private-marks/`

**Tests**: required and written first. "PF": the patch `planted-4303-*.patch` that must make exactly this test fail; its log is named beside the tick.

## Phase 1: User Story 3 - the command line (P2, first because the other tests use it)

**Independent test**: `ctest -R "^private\.cli"`

- [X] T001 [US3] Tests `private.cli.person` and `private.cli.assistant` in `tests/cli/studio/private_marks_cli_check.cpp`: list, add of each kind, remove without and with the word, an assistant's session, settle; PF: remove without the word (reader PL, 2026-12-24: plant log spec-handover/MG-4341-plants-run-2026-12-24/planted-4303-cli-person.log: only private.cli.person fails; baseline-323b1090.log 21 of 21 passed)
- [X] T002 [US3] `src/cli/studio/studio_private.cpp`, registered in `src/cli/studio/studio_commands.cpp` and `studio_core.h` (reader tick01, 2026-12-24: src/cli/studio/studio_private.cpp, studio_commands.cpp:252, studio_core.h:261; private.cli.person Passed)

## Phase 2: User Story 1 - mark something in the window (P1)

- [X] T003 [US1] Test `private.window.marks` in `tests/gui/test_private_marks_panel.cpp`: four kinds, mouse and keyboard, at most 3 steps, signs in words, question at removal; PF: removal without the question (reader PL, 2026-12-24: plant log spec-handover/MG-4341-plants-run-2026-12-24/planted-4303-window-marks.log: only private.window.marks fails; baseline-b931a630.log 16 of 16 passed)
- [X] T004 [US1] Test `private.window.sent_before` in `tests/gui/test_private_marks_panel.cpp`; PF: only sends since the program start are named (reader PL, 2026-12-24: plant log spec-handover/MG-4341-plants-run-2026-12-24/planted-4303-window-sent-before.log: only private.window.sent_before fails; baseline-b931a630.log 16 of 16 passed)
- [X] T005 [US1] Set, settle and remove as one step in `src/gui/document.cpp` (reader tick01, 2026-12-24: src/gui/document.cpp:541-545, called from private_marks_panel.cpp:187, :217, :226; private.window.marks Passed)
- [X] T006 [US1] Panel `src/gui/private_marks_panel.h`, `.cpp`, opened with Edit > Private parts in `src/gui/mainwindow.cpp`; its entry in `src/shell/levels.cpp` (reader tick01, 2026-12-24: src/gui/private_marks_panel.h/.cpp, mainwindow.cpp:1160-1166, src/shell/levels.cpp:102, :120; core.shell_levels Passed)
- [X] T007 [US1] Signs in words in `src/gui/track_manager_panel.cpp`, `src/gui/section_edit_panel.cpp`, `src/gui/pianoroll_accessible.cpp` (reader tick01, 2026-12-24: track_manager_panel.cpp:161-169, section_edit_panel.cpp:182-187, pianoroll_accessible.cpp:162; private.window.marks Passed)

## Phase 3: User Story 2 - know before each send (P1)

- [X] T008 [US2] Test `private.window.line` in `tests/gui/test_private_line.cpp` for each place of the contract; PF: the line is missing in Regenerate (reader PL, 2026-12-24: plant log spec-handover/MG-4341-plants-run-2026-12-24/planted-4303-window-line-2026-12-24.log: only private.window.line fails; baseline-b931a630.log 16 of 16 passed)
- [X] T009 [US2] `src/gui/private_line.h`, `.cpp` and its use at each place (reader tick01, 2026-12-24: src/gui/private_line.h/.cpp, used in ai_verb_panel.cpp, brief_editor.cpp, brief_panel.cpp, composer_session.cpp, context_action_dialog.cpp, panels.cpp; private.window.line Passed)

## Phase 4: Closing

- [X] T010 Lists of actions, commands and shortcuts made again; list, guide and accessibility tests run; name the logs here (reader tick01, 2026-12-24: C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261224T082002Z/test-product.log: governance.interface_index, governance.r6_cli_reference_complete, governance.ia_catalogue, ux.inventory_drift, governance.r6_studio_action_audit Passed)
- [X] T011 Apply each PF, run, name log and line here (reader PL, 2026-12-24: plant log spec-handover/MG-4341-plants-run-2026-12-24/planted-4303-cli-person.log, planted-4303-window-marks.log, planted-4303-window-sent-before.log, planted-4303-window-line-2026-12-24.log: the PFs of T001, T003, T004, T008, each fails only its test; baselines 323b1090 and b931a630 green)
- [X] T012 Converge: FR and SC with file and line or test (reader tick01, 2026-12-24: specs/4341-mg-4341-private-window-cli/converge.md table)

**Dependencies**: MG-4303, MG-4338, MG-4339 and MG-4340 first.

## Coverage

| Item | Tasks | Test |
|---|---|---|
| FR-001, FR-002, FR-003, SC-001 | T003, T005 to T007 | `private.window.marks` |
| FR-004 | T004, T006 | `private.window.sent_before`, `private.window.marks` |
| FR-005, SC-002 | T008, T009 | `private.window.line` |
| FR-006, FR-007 | T001, T002 | `private.cli.person`, `private.cli.assistant` |
| FR-008 | T010 | list tests |
| SC-003 | T011 | logs |
