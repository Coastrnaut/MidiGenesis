# Tasks: A pasted API key is never stored in a brief draft

**Input**: Design documents from `specs/4498-mg-4498-pasted-key-not-in-brief-draft/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md

**Tests**: asked for (the test that shows the fault comes first). The key text is made up. Each names the planted fault that must turn it red.

## Phase 1: Setup

No task: existing files only.

## Phase 2: User Story 1 - My key doesn't land in the song (P1)

**Goal**: no stored draft holds key-like text. **Independent test**: test_brief_panel.

- [ ] T001 [US1] Test pastedKeyIsNotStored in tests/gui/test_brief_panel.cpp: key-like text in the description, the mood, the instruments, the constraints and in an oversized description; the last draft stays; the message comes,
  doesn't repeat the text and goes; the brief is kept again; the field is unchanged [planted: the check left out in `edited`] (FR-001 to FR-005, SC-001)
- [ ] T002 [US1] The existing tests of tests/gui/test_brief_panel.cpp stay green (SC-002)
- [ ] T003 [US1] `briefHoldsKey` in include/midigenesis/composer/brief.h and src/composer/brief.cpp
- [ ] T004 [US1] The check and the message in src/gui/brief_panel.cpp
- [ ] T005 [P] [US1] Both rows of docs/guides/privacy-security.md, on the branch feat/mg-4498-wording (FR-006, FR-012)

## Phase 3: User Story 2 - My key doesn't land in the program's settings (P1)

**Goal**: the settings value `quickstart/draft` never holds key-like text. **Independent test**: test_quick_start_wizard, with a temporary settings file.

- [ ] T007 [US2] Test pastedKeyNeverReachesTheSettings in tests/gui/test_quick_start_wizard.cpp: made-up key-like text in the title, the location, the description, the mood, the instruments and the constraints; after Next, Back, Create, closing
  and Cancel the settings hold the earlier draft; the window says it without the key; the note goes with the key [planted: the check left out in `keepDraft`; the location left out of `quickStartKeyIssue`] (FR-007, SC-001, SC-002)
- [ ] T008 [US2] Test aKeyKeptEarlierIsRemoved in tests/gui/test_quick_start_wizard.cpp: the key leaves a readable and an unreadable old draft in the settings file, every other character and another setting stay, the fields show the mark [planted: the
  cleaning left out in `loadKeptDraft`; the draft removed instead of cleaned] (FR-008, SC-003)
- [ ] T016 [US2] Test aKeyThatCannotBeRemovedIsSaid in tests/gui/test_quick_start_wizard.cpp: a read-only settings file of the test's own, readable and unreadable draft; the key is still in the file, the window says that it could not be removed and
  where, and nowhere that it was removed [planted: the message left out] (FR-011, SC-003)
- [ ] T017 [US2] Test aKeyBehindATemporaryCopyIsSaid in tests/gui/test_quick_start_wizard.cpp: a damaged settings file that can't be written; the store reports no error, the window names the damaged file [planted: `damagedFileBehind` not asked]
  (FR-011). That a store keeps the old value without an error (the Windows registry) has no test: no such store can be made in a test without the real registry
- [ ] T018 [P] [US2] The rule's cases in tests/core_standalone/composer_quickstart_check.cpp and tests/core_standalone/candidate_annotations_check.cpp: "a slow songsk-ant-fake0123456789" is a key, "SK-Bratislava" is none [planted: "sk-ant-" only at a word start; the
  digit not asked for] (Words, FR-013)
- [ ] T019 [US2] `mg::findKey`, `looksLikeKey`, `withoutKeys` and `keyIssueText` in include/midigenesis/core/key_text.h; braces around the lyrics branch in src/composer/brief.cpp (GCC and Clang refuse an ambiguous else)
- [ ] T009 [US2] Test createRefusesAKeyThatCameLate in tests/gui/test_quick_start_wizard.cpp: no folder [planted: the check left out in `createSong`] (FR-009)
- [ ] T010 [P] [US2] Cases in tests/core_standalone/composer_quickstart_check.cpp, and the artist line in tests/gui/test_brief_panel.cpp: the title, the lyrics and the genre are refused without the key in the message; "sk-1234567" and "a task-oriented piece" are no keys; a cleaned draft keeps every other text; an unreadable draft [planted:
  the title check left out in `QuickStartFlow::next`] (FR-009, FR-010, SC-004)
- [ ] T011 [US2] `looksLikeKey` and the lyrics rule in src/composer/brief.cpp; `quickStartHoldsKey`, `unreadableDraftHoldsKey` and the title rule in src/composer/quickstart.cpp
- [ ] T012 [US2] The signal `briefEdited` in src/gui/brief_panel.h and src/gui/brief_panel.cpp
- [ ] T013 [US2] The note, `keepDraft`, `loadKeptDraft` and `createSong` in src/gui/quick_start_wizard.cpp

## Phase 4: Polish

- [ ] T006 Run the areas brief, quick start and Composer
- [ ] T014 Show each plant of T001, T007 to T010, T016 to T018 red and the code green; name the log
- [ ] T015 The owner has read the new sentences and the guide of the branch feat/mg-4498-wording (FR-012)

## Dependencies

T003 before T004. T005 can run beside them. T011 and T012 before T013. T006 and T014 last.

## Implementation Strategy

Two stories, one delivery: the ledger's "any draft" needs both.
