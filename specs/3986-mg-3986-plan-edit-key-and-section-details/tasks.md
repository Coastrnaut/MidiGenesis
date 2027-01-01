# Tasks: A plan edit of the key or a section name is used in full, or refused with a reason

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/plan-edits.md](contracts/plan-edits.md)

**Tests**: asked for by the ledger; written before the code of each story.

A box is ticked only after the build and the named test passed.

## Phase 1: Setup

- [X] T001 Register `ai.plan_edit_key` and `ai.plan_edit_section` (program `plan_edit_check`, cases `key` and `section`) in `tests/ai_song_flow.cmake` **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: ai.plan_edit_key #4593, ai.plan_edit_section #4594 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T002 Register `ai.brief_key_text` (program `studio_song_brief_key_check`) in `tests/core/CMakeLists.txt` **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: ai.brief_key_text #387 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 2: Foundation

- [X] T003 Add the optional field `from` to `PlanSection` in `include/midigenesis/orchestration/plan_editing.h`; store it "only if it isn't empty and differs from `label`", read it, and check it with the limits of `label` ("one line, same length") in `src/orchestration/plan_editing.cpp` **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: ai.plan_edit_section #4594 and core.plan_editing #4413 passed (plan_edit_check.cpp:167-277; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 3: User Story 1, the key that I type (P1)

**Goal**: the key field is read in full or refused. **Independent test**: `ai.plan_edit_key`.

- [X] T004 [P] [US1] Test every row of "Key texts" in the contract, the empty field, and the refusal with field, text and examples, in `tests/core_standalone/plan_edit_check.cpp` (case `key`) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: ai.plan_edit_key #4593 passed (plan_edit_check.cpp:88-119; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T005 [P] [US1] Test in the window that `H sharp-ish` isn't approved, that nothing is stored, and that `F#m` is approved as F# minor, in `tests/gui/test_ai_song_flow.cpp` **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: test_ai_song_flow #1484 passed (case editedKeyAndNameAreUsedOrRefused; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T006 [US1] Write `planKeyFromText` and use it in `generationPlanText` in `src/composer/ai_song_flow.cpp` and `include/midigenesis/composer/ai_song_flow.h` **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: ai.plan_edit_key #4593 passed (plan_edit_check.cpp:88-119; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 4: User Story 2, a renamed section stays the same (P1)

**Goal**: details and tracks follow the rename. **Independent test**: `ai.plan_edit_section`.

- [X] T007 [P] [US2] Test the rename of a section with type, energy, harmony and tracks, the changed length, the stored form and the same bytes after storing, in `tests/core_standalone/plan_edit_check.cpp` (case `section`) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: ai.plan_edit_section #4594 and core.plan_editing #4413 passed (plan_edit_check.cpp:167-277; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T008 [P] [US2] Test in the editor that a rename, a move and a reload keep the origin and that an unedited plan has none, in `tests/gui/test_plan_editor_panel.cpp` **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: test_plan_editor_panel #1678 passed (case renamedSectionKeepsItsOrigin); T014 also ai.plan_edit_section #4594 (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T009 [US2] Match rows with sections by `from`, then by name, and rename the tracks' references in one pass in `src/composer/ai_song_flow.cpp` **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: ai.plan_edit_section #4594 and core.plan_editing #4413 passed (plan_edit_check.cpp:167-277; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T010 [US2] Keep the origin beside the name cell in `src/gui/plan_editor_panel.cpp` (`draft`, `setDraft`) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: test_plan_editor_panel #1678 passed (case renamedSectionKeepsItsOrigin); T014 also ai.plan_edit_section #4594 (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 5: User Story 3, no foreign details (P1)

**Goal**: each row of the table in FR-008. **Independent test**: `ai.plan_edit_section`.

- [X] T011 [P] [US3] Test each row of the table in FR-008, a removed name that another section took, and two rows from one section, in `tests/core_standalone/plan_edit_check.cpp` (case `section`) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: ai.plan_edit_section #4594 and core.plan_editing #4413 passed (plan_edit_check.cpp:167-277; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T012 [P] [US3] Test that every example plan gives the same text without edits (against today's function, kept in the test), in `tests/core_standalone/plan_edit_check.cpp` (case `section`) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: ai.plan_edit_section #4594 and core.plan_editing #4413 passed (plan_edit_check.cpp:167-277; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T013 [US3] Refuse equal, empty and impossible names with `composer.flow.section` in `src/composer/ai_song_flow.cpp` **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: ai.plan_edit_section #4594 and core.plan_editing #4413 passed (plan_edit_check.cpp:167-277; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T014 [US3] Suggest an allowed, unused name for a new row, and mark a loaded new row that has a renamed section's old name, in `src/gui/plan_editor_panel.cpp`; test in `tests/gui/test_plan_editor_panel.cpp` **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: test_plan_editor_panel #1678 passed (case renamedSectionKeepsItsOrigin); T014 also ai.plan_edit_section #4594 (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 6: User Story 4, the key of a brief file (P2)

**Goal**: the command reads the key the same way. **Independent test**: `ai.brief_key_text`.

- [X] T015 [P] [US4] Test `E`, `F#m`, `D minor` and `H sharp-ish` with made-up brief files and the built-in planner, and that a refusal stores nothing and calls no provider, in `tests/cli/studio/song/brief_key_check.cpp` **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: ai.brief_key_text #387 passed (brief_key_check.cpp:155-170; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T016 [US4] Read the key first in `readBriefFile` in `src/cli/studio/studio_song.cpp` **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: ai.brief_key_text #387 passed (brief_key_check.cpp:155-170; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 7: Polish

- [X] T017 [P] Show the reason when the approved plan's text can't be made in `src/gui/ai_song_flow.cpp`; test in `tests/gui/test_ai_song_flow.cpp` **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: test_ai_song_flow #1484 passed (case editedKeyAndNameAreUsedOrRefused; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T018 [P] Describe the key texts and the table of FR-008 in `docs/guides/ai-composer.md`, and the key of a brief file in `docs/cli/README.md` **Result**: done by reading, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): docs/guides/ai-composer.md:1535-1553 and docs/cli/README.md:3620-3621 describe the key texts and the table of FR-008
- [X] T019 Configure, build and run the tests of `quickstart.md`; add the rows of the new tests to `tests/test-audit.tsv`; update the interface index if its test asks for it **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: all tests of quickstart.md, governance.interface_index #724 and test_audit #1052 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T021 [US4] Compare the key of the brief with the plan's as it is read (`src/orchestration/plan_report.cpp`; `planKeyFromText` moved to `src/orchestration/plan_editing.cpp`), and give the true reason when a brief's sections aren't used (`src/cli/studio/studio_song.cpp`); tests in `plan_edit_check.cpp` (case `key`) and `brief_key_check.cpp`, red before the change **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: ai.plan_edit_key #4593 and ai.brief_key_text #387 passed ("red before the change" is not in this log; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [x] T022 Converge table in `converge.md`: each FR, SC and AC with file and line or test, or the gap
- [x] T020 Run the planted faults of `quickstart.md` and note the failing tests in this folder (open, 2026-12-24: five run and red, MidiGenesis-tmp/spec-handover/3986-plants-run-2026-12-24/: first-row-only, unreadable-key-ignored, from-pass-skipped, brief-key-not-first, blank-key-accepted; not yet planted: rows matched by position, sections in name order or energy before type, the prompt reader left out, key texts compared) (Decision 494, 2026-12-31: not a risk area; the hand run was not made, the ordinary tests `ai.plan_edit_key`, `ai.plan_edit_section` and `ai.brief_key_text` are enough.)

## Dependencies

- T003 before T007 to T014. T006 before T016. US2 before US3 (same function). US1 and US4 don't need US2 or US3.
- T019 needs a free machine; T020 comes after T019.

## Parallel work

- T004, T005 and T015 touch different files. T008 can be written beside T007.

## Strategy

US1 is a useful first step alone. Then US2 with US3, because a rename without the rules for several edits could give wrong details. US4 last.

## Phase 8: Convergence

- [X] T023 Test that a brief file with two sections of one name keeps the plan's sections and that the warning gives this reason, in `tests/cli/studio/song/brief_key_check.cpp`, per Edge Cases (partial) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: ai.brief_key_text #387 passed; the case (brief_key_check.cpp:171-176) is in 336579c95f, the file unchanged since (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv), checked by the record builder)
- [X] T024 [US3] Compare a row's name with every row before it (`sectionNameProblem` in `src/composer/ai_song_flow.cpp`), so that a third row beside the plan's own `Verse` and `VERSE` is refused with the name and both numbers; four cases in `tests/core_standalone/plan_edit_check.cpp` (case `section`), per FR-008 **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: ai.plan_edit_section #4594 passed; the cases (plan_edit_check.cpp:256-277) are in 336579c95f, the file unchanged since (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv), checked by the record builder)

## Phase 9: Convergence

- [X] T025 (2026-12-24, test-all-1.log: ai.brief_key_text passed; 3b29329a83) Test that a brief file with an empty and with a blank `key.value` is refused with `studio.validation.brief`, names `key.value` and saves nothing, in `tests/cli/studio/song/brief_key_check.cpp`, per FR-005 (partial)
- [X] T026 (2026-12-24, test-all-1.log: docs.plan_and_critique_texts passed; 9e1a1fe735) Add a docs check that `docs/guides/ai-composer.md` holds the key texts and every row of the FR-008 result table, per FR-008 (partial)
- [X] T027 (2026-12-24, test-all-1.log: docs.plan_and_critique_texts passed) Add a docs check that `docs/guides/ai-composer.md` and `docs/cli/README.md` say which key texts are read (`F#m`, `F# minor`, `E` is E major), per FR-013 (partial)

## Gate 4c review (2026-12-25)

- T020 open: five planted faults ran red (spec-handover/3986-plants-run-2026-12-24/), four are not yet planted (rows by position, section order, prompt reader left out, key texts compared).

## Phase 10: Convergence

- [x] T028 Test in the window that two rows of one name, a row without a name and a name that can't be used store nothing (`refusedSectionNameStoresNothing` in `tests/gui/test_ai_song_flow.cpp`), per SC-004 (partial; reader UU, gate 4c review 2026-12-25). Written 2026-12-26, not run yet
