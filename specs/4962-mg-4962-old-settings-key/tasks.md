# Tasks: An old settings file never costs a Claude key

**Input**: Design documents from `specs/4962-mg-4962-old-settings-key/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md

A box is ticked only when the thing is built and its test has passed.

## Phase 1: Setup

- [ ] T001 Work on a base with MG-4683, MG-4855 and MG-4831 in the branch `feat/mg-4962-old-settings-key`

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
- [ ] T007 [US2] Show the line below the state of the key in `src/gui/panels.cpp` (FR-003)
- [ ] T008 [US2] Test through the window that nothing is written, that the line is there, and that it is gone after a start with a working store, in `tests/gui/test_provider_panel.cpp`
- [ ] T009 [P] [US2] Name the case in `docs/guides/privacy-security.md` (FR-006)

- [ ] T013 [US2] Keep the usable old key when the stored value isn't a usable key, with a fitting line in the panel, in `src/qt/providersettings.cpp` and `src/gui/panels.cpp` (FR-002, FR-003)
- [ ] T014 [US2] Test it, with both ways out (the person saves a key, or removes the stored value), in `tests/qt/test_provider_settings.cpp` and `tests/gui/test_provider_panel.cpp` (SC-001, SC-002, SC-004)
- [x] T015 [US2] Leave a key that stays under its name: no take-over as a model id or address, not read as one, not replaced by an empty field, in `src/qt/providersettings.cpp`; test all three old names and today's fields in `tests/qt/test_provider_settings.cpp` (FR-002, FR-004, edge cases)
- [ ] T016 [US2] Say only what is left to do when the store works by now and holds nothing, in `src/gui/panels.cpp`; test it with the stored value removed in `tests/gui/test_provider_panel.cpp` (FR-003, edge cases)

## Phase 5: Polish

- [ ] T010 Plant each fault (patches outside the repository) and see the named test turn red: an unread store counts as empty; a kept key is erased; the panel says nothing; an unusable stored value counts as a key (SC-003)
- [ ] T011 Renew the generated lists in a separate last commit, when a list names something new
- [ ] T012 Get the owner's choice between A and B in `specs/4962-mg-4962-old-settings-key/contracts/owner-choice.md`; no join before it. With B, change the code, tests, plants, spec and guide first

## Dependencies

T002 before T005 and T007. T003 before T005. T004 and T006 share a test. T010 needs a build.

## Parallel example

T009 touches a file that no other task touches.

## Implementation strategy

Both stories join together: story 1 alone would erase the old key without a word.
