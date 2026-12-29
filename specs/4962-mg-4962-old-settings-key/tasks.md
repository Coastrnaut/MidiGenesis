# Tasks: An old settings file never costs a Claude key

**Input**: Design documents from `specs/4962-mg-4962-old-settings-key/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md

A box is ticked only when the thing is built and its test has passed.

## Phase 1: Setup

- [x] T001 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: met in substance; note: the work was done on `feat/mg-4962-g13`, not on the branch named here, with MG-4683, MG-4855 and MG-4831 in it, and all four are joined in b8af58b861, join b18e9a1e14) Work on a base with MG-4683, MG-4855 and MG-4831 in the branch `feat/mg-4962-old-settings-key`

## Phase 2: Foundational

- [x] T002 Add `secretsKept` ("how many usable keys stayed") to the report in `include/midigenesis/qt/providersettings.h` (FR-002)

## Phase 3: User Story 1 - The stored key is never replaced by an old one (P1)

**Goal**: 0 writes unless the store says "nothing stored". **Independent test**: `test_provider_settings`.

- [x] T003 [US1] Ask the store whether something is stored before writing, in `src/qt/providersettings.cpp` (FR-001)
- [x] T004 [US1] Test "can't say" with a stored key and "can't be read out", and the next start, in `tests/qt/test_provider_settings.cpp` (SC-001, SC-002)

## Phase 4: User Story 2 - The old key isn't lost either, and the person is told (P1)

**Goal**: 0 usable keys disappear; the panel names a key that stayed. **Independent test**: `test_provider_settings`, `test_provider_panel`.

- [x] T005 [US2] Leave a usable key in the file when it wasn't moved, register it as a secret, and remove unusable values as before, in `src/qt/providersettings.cpp` (FR-002, FR-004, FR-005)
- [x] T006 [US2] Test "can't say" with an empty store and "refuses the write", the next start, an unusable value, and that no report line holds the key, in `tests/qt/test_provider_settings.cpp` (SC-001, SC-002, SC-004)
- [x] T007 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, src/gui/panels.cpp 1175-1186; test_provider_panel Passed in gate 14, MG-1807 run 20261228T230637Z) [US2] Show the line below the state of the key in `src/gui/panels.cpp` (FR-003)
- [x] T008 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, tests/gui/test_provider_panel.cpp 313-365 aKeyLeftInTheSettingsFileIsNamed; Passed in gate 14, MG-1807 run 20261228T230637Z) [US2] Test through the window that nothing is written, that the line is there, and that it is gone after a start with a working store, in `tests/gui/test_provider_panel.cpp`
- [x] T009 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET by reading, docs/guides/privacy-security.md 707-710) [P] [US2] Name the case in `docs/guides/privacy-security.md` (FR-006)

- [x] T013 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, providersettings.cpp secretsKept and panels.cpp 1184-1186, the approved A text; test_provider_settings and test_provider_panel Passed in gate 14, MG-1807 run 20261228T230637Z) [US2] Keep the usable old key when the stored value isn't a usable key, with a fitting line in the panel, in `src/qt/providersettings.cpp` and `src/gui/panels.cpp` (FR-002, FR-003)
- [x] T014 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, both ways out in test_provider_settings.cpp 289-325 and test_provider_panel.cpp 385-396; Passed in gate 14, MG-1807 run 20261228T230637Z) [US2] Test it, with both ways out (the person saves a key, or removes the stored value), in `tests/qt/test_provider_settings.cpp` and `tests/gui/test_provider_panel.cpp` (SC-001, SC-002, SC-004)
- [x] T015 [US2] Leave a key that stays under its name: no take-over as a model id or address, not read as one, not replaced by an empty field, in `src/qt/providersettings.cpp`; test all three old names and today's fields in `tests/qt/test_provider_settings.cpp` (FR-002, FR-004, edge cases)
- [x] T016 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, panels.cpp 1177-1179 checked word for word in test_provider_panel.cpp 387-389; words in wording-gate-14.md line 43, owner decisions 477-480) [US2] Say only what is left to do when the store works by now and holds nothing, in `src/gui/panels.cpp`; test it with the stored value removed in `tests/gui/test_provider_panel.cpp` (FR-003, edge cases)

## Phase 5: Polish

- [ ] T010 Plant each fault (patches outside the repository) and see the named test turn red: an unread store counts as empty; a kept key is erased; the panel says nothing; an unusable stored value counts as a key (SC-003)
- [x] T011 (`closeout/box-verdicts-g14.md`, third batch, outside reader: MET, no new CTest name, code commits bdacc6c899 and 00e00b8b5d before lists commit e0f9d1cc16; list checks Passed in gate 14, MG-1807 run 20261228T230637Z) Renew the generated lists in a separate last commit, when a list names something new
- [x] T012 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, contracts/owner-choice.md lines 3-6, choice A, "Yes, keep it", owner decision 471, 2026-12-27 23:39 EST; the code is A) Get the owner's choice between A and B in `specs/4962-mg-4962-old-settings-key/contracts/owner-choice.md`; no join before it. With B, change the code, tests, plants, spec and guide first

## Dependencies

T002 before T005 and T007. T003 before T005. T004 and T006 share a test. T010 needs a build.

## Parallel example

T009 touches a file that no other task touches.

## Implementation strategy

Both stories join together: story 1 alone would erase the old key without a word.
