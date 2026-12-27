# Tasks: Motif answer reachable, relation report readable (MG-4151)

**Tests**: required. **CTest regex**: `^core\.mg4151\.motif_answer$|^test_mg4151_motif_answer_window$` (touched area:
`^core\.motif_develop`, `^mg1075|develop_idea`, `^cli\.studio_part`).

Planted faults: (a) "no caller": the command not registered -> core.mg4151.motif_answer fails (unknown command);
(b) the panel button not connected -> test_mg4151_motif_answer_window fails (no pending proposal); (c) the lock check left out
-> the locked-bars cases store a proposal and both tests fail.

## Phase 1: Foundational

- [X] T001 AnswerRequest, AnswerProposal and answerProposal() in include/midigenesis/generators/motif_develop.h and src/generators/motif_develop.cpp: refusals motif.invalid (unknown part, bad bars, answer bars overlapping the source bars), motif.empty (no note of the part starts in the source bars), motif.locked (locked part, locked note, notes region lock covering the part or locked section over the answer bars); then figureFromNotes, answer, placeDevelopment over [barToTick(atBar), barToTick(atBar + endBar - startBar)), relationReportText

## Phase 2: User Story 1 and 3 (P1) - command line

- [X] T002 [US1] `studio motif answer` in src/cli/studio/studio_motif.cpp (store like studio part add: candidateEnvelope, saveCandidate, proposal event; --dry-run prints only), registered in src/cli/studio/studio_core.h and studio_commands.cpp; refusals mapped: motif.locked -> ws.service.locked, others -> studio.validation.motif
- [X] T003 [US1] Qt-free check tests/cli/studio/motif/mg4151_motif_answer_check.cpp (studio command family on an in-memory workspace): C4 F4 B4 in bar 1 of a C major lead, +5 at bar 2 -> exit 0, one proposal listed by `studio proposals`, main head unchanged, report with `relation: real +5`, 3 pair lines and a `warning:` line naming the pitches outside C major; the same warning in `warnings`; --dry-run stores nothing
- [X] T004 [US3] In the same check: empty source bar -> studio.validation.motif naming the bars; a locked note in the answer bars, a region lock over the part, and a locked part -> ws.service.locked; 0 proposals after each
- [X] T005 Register `core.mg4151.motif_answer` in tests/core/CMakeLists.txt (mg_studio_cli, mg_core)

## Phase 3: User Story 2 (P2) - window

- [X] T006 [US2] src/gui/develop_idea_panel.{h,cpp}: spin boxes "Answer from bar", "Answer to bar", "Answer at bar" (1-based), "Answer interval in semitones" (default 5), button "Answer motif", report label developAnswerReport; slot answerMotif() over the selected track builds the pending proposal (Accept/Reject as for Add bass and drums), shows the report text; refusals "No answer: <reason>"
- [X] T007 [US2] Qt offscreen test tests/gui/test_mg4151_motif_answer_window.cpp: the song in the window, the controls set by keyboard, Answer motif -> pending, report label has the warning, revision unchanged; Accept -> the answer notes in bar 3; a locked note in the answer bars -> "No answer:" naming the lock, no proposal; empty source bars -> "No answer:" naming the bars; each new control has its accessible name and is reached with Tab (FR-005)
- [X] T008 Register `test_mg4151_motif_answer_window` (the tests/gui glob in tests/qt/CMakeLists.txt adds it; offscreen, timeout and resource lock set there)

## Phase 4: Polish

- [X] T009 Build after the gate; run the regexes and touched-area tests; plant (a), (b), (c) once each and record them caught (2026-12-24, slot-6: core.mg4151.motif_answer and test_mg4151_motif_answer_window passed, group-logs/g5/t2.log; planted-MG-4151-a-no-caller, -b-button-not-connected and -c-lock-check-left-out each turned a test red, spec-handover/MG-4151-plants-run-2026-12-24/)

## Dependencies

T001 -> T002..T005; T001 -> T006..T008; all -> T009.

## Phase 5: Convergence

- [X] T010 Add a locked-section case to tests/cli/studio/motif/mg4151_motif_answer_check.cpp (variant with the verse section locked: `ws.service.locked`, "the locked section verse covers bar 3", 0 proposals) per US3 AC2 and FR-004 (partial)
- [X] T011 Run `^core\.mg4151\.motif_answer$|^test_mg4151_motif_answer_window$|^core\.motif_develop|develop_idea|^cli\.studio_part` from a77's q-try drop, then plant (a), (b), (c) once each and record them caught, per SC-001..SC-003 (partial: written, not yet built or run) (gate 4c review 2026-12-25: core.mg4151.motif_answer, test_mg4151_motif_answer_window, core.develop_idea, core.motif_develop_standalone, test_develop_idea_task_path and cli.studio_part_context_section passed in gate 4c test-product.log; plants (a), (b), (c) each turned a test red: MidiGenesis-tmp/spec-handover/MG-4151-plants-run-2026-12-24/*-ctest.log)
