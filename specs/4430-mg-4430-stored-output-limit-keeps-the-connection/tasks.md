# Tasks: A stored output limit keeps the local connection's values (MG-4430)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/limit-and-context.md, quickstart.md

**Tests**: requested (spec, SC-005): written first, red on the code before the repair, one planted fault per rule.

**Build and test tasks** (T006, T018, T019) wait for a build place from the lead. A result is one line beside its tick.

## Phase 1: Setup

- [X] T001 Register the 4 slots of quickstart.md as `backlog.mg4430.*` (program `mg_studio_tests`, offscreen, RESOURCE_LOCK qt-offscreen) in tests/qt/CMakeLists.txt

## Phase 2: Tests (red before the repair)

- [X] T002 [US1] Test limitKeepsValues in tests/gui/test_mg4430_limit_keeps_connection.cpp: context length 8192, timeout 300, both switches off; another program stores 9000; the settings differ in one key; a press in the Models panel changes one more; back to 1200 (SC-001)
- [X] T003 [US2] Test panelNamesBoth in the same file: the note with both numbers, and no note for a limit that fits, an unknown context length and Claude (SC-003)
- [X] T004 [US3] Tests otherFieldsSaved and applyKeepsLimit in the same file: address saved, context length 4096 refused; Apply with another timeout, then with another context length
- [X] T005 [US1] [US2] In tests/qt/test_provider_settings.cpp: a stored or given value outside its range ("contextTokens 0 to 4194304", "timeoutSeconds 0 to 900") alone becomes 0 and the others stay; replaces the expectation "the whole group falls back"; settings with 9000 against 8192 are stored and read, and a request made from them doesn't reach the stand-in server (SC-002)
- [ ] T006 Red run on the code before the repair: T002 to T005 fail with their own messages; otherFieldsSaved is green before too: it guards saves that work today
  Not run yet. The run to make: this feature's test commit 46cfe1f579 (tests in, repair d9c027e3a8 not in). Expected (research, 2026-12-31): limit_keeps_values,
  panel_names_both, apply_keeps_limit and test_provider_settings fail with their own messages; other_fields_saved passes. The planted fault
  "reset at read" is no substitute: it also turns other_fields_saved red, because it resets at the read only. The log is kept outside the repository.

## Phase 3: User Story 1 - My local connection stays (P1)

**Goal**: no value is lost. **Independent test**: `backlog.mg4430.limit_keeps_values`.

- [X] T007 [US1] `loadProviderSettings` and `saveProviderSettings` check each value only against its own range, in src/qt/providersettings.cpp (FR-001 to FR-003)
- [X] T008 [US1] Remove the workaround of MG-4318 from `ModelManager::readStored` in src/gui/panels.cpp

## Phase 4: User Story 2 - I am told (P1)

**Goal**: a note, and nothing wrong is sent. **Independent test**: `backlog.mg4430.panel_names_both`, `test_provider_settings`.

- [X] T009 [US2] `localConfigFrom` passes the stored values in src/qt/providersettings.cpp (FR-004)
- [X] T010 [US2] `localLimitProblem()` in include/midigenesis/qt/providersettings.h and src/qt/providersettings.cpp, with the words of contracts/limit-and-context.md; shown in the status line by `refreshProvider` in src/gui/panels.cpp (FR-005)

## Phase 5: User Story 3 - Other settings can still be saved (P2)

**Goal**: no save is blocked, no limit is lowered by a save that is not about it. **Independent test**: `backlog.mg4430.other_fields_saved`, `backlog.mg4430.apply_keeps_limit`.

- [X] T011 [US3] `updateLocalConnection` checks the context length only when it changes, in src/qt/ai_account.cpp (FR-006)
- [X] T012 [US3] `ProviderParameterStore::save` lowers the limit only when this Apply changed the context length, in src/qt/provider_parameters.cpp; correct the comment there and in include/midigenesis/qt/provider_parameters.h (FR-007)

## Phase 6: Polish

- [X] T013 [P] docs/guides/ai-composer.md, setting up a local model, step 4 (FR-009)
- [X] T014 Check that no key, range or default changed: `git diff` of src/qt/providersettings.cpp against data-model.md (FR-008)
- [X] T015 Write the 6 planted faults of quickstart.md as patch files in C:/GIT/MidiGenesis-tmp/spec-handover/, checked with `git apply --check`
- [X] T016 Check every changed source and test file with the compiler's syntax check: 6 files, no finding (2026-12-23; nothing is built or run yet)
- [X] T017 converge.md: each requirement with its place in the code and its test
- [X] T018 Build `mg_studio_tests mg_qt_tests`; green run: `ctest -R "mg4430|provider_settings|provider_parameters|mg_4318"` (SC-004) (reader tick01, 2026-12-24: C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261224T082002Z/test-product.log: the 33 matching tests, backlog.mg4430.* and backlog.mg_4318.* among them, Passed)
- [X] T019 Run the 6 planted faults: exactly the tests named in quickstart.md fail (reader PL, 2026-12-24: plant log spec-handover/MG-4430-plants-run-2026-12-24/planted-4430-reset-at-save-2026-12-24.log, planted-4430-reset-at-read-2026-12-24.log, planted-4430-reset-for-request.log, planted-4430-no-note.log, planted-4430-address-refused-2026-12-24.log, planted-4430-limit-lowered.log: each fails only the slots of its quickstart.md row; baseline-5df7bf70.log 6 of 6 passed)

## Dependencies

- Tests (Phase 2) before the repair. T007 before T008 (without the workaround the old save would lose the values). T010 needs T007.
- US2 and US3 are independent of each other; both need T007.

## Parallel work

One agent does all of it: the files are few and shared.

## Strategy

T007 alone ends the loss. T009 to T012 keep the rest honest: without them a request would go out unchecked or a save would be refused.

## Gate 4c review (2026-12-25)

- T006 stays open: no run on the code before the repair is saved; the plants in spec-handover/MG-4430-plants-run-2026-12-24 stand in for it but reset-at-read also turns other_fields_saved red, which the task says is green before.
