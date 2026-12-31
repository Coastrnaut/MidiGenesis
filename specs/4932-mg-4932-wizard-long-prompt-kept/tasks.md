# Tasks: an over-long prompt typed in the new-song wizard comes back on reopening (MG-4932)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/kept-draft.md, quickstart.md

A box is ticked only from a build or test log that is named beside it. Plants are in `C:/GIT/MidiGenesis-tmp/spec-handover/`.

## Phase 1: Foundational

- [ ] T001 `parseKeptBrief(text, overLimit)` in include/midigenesis/composer/brief.h and src/composer/brief.cpp, sharing one body with `parseBrief` (FR-001, FR-006)
- [ ] T002 `parseKeptQuickStart(text, overLimit)` in include/midigenesis/composer/quickstart.h and src/composer/quickstart.cpp, sharing one body with `parseQuickStart` (FR-001, FR-005)
- [ ] T003 Readers' cases in tests/core_standalone/composer_quickstart_check.cpp: six over-long texts and too many lines come back whole with the strict reader's code, 1 MiB, the exact limit, the strict readers still refuse, damaged drafts refused by both (SC-001, SC-002, SC-004)

## Phase 2: User Story 1 - The long description is still there (P1)

**Independent test**: `overLimitTextsComeBack` in tests/gui/test_quick_start_wizard.cpp

- [ ] T004 [US1] Restore in `loadKeptDraft`, src/gui/quick_start_wizard.cpp: fields filled, catalogue words, code in tooltip, description and log (FR-001, FR-002)
- [ ] T012 [US1] No text readers and no reading notes for a description over the limit, src/gui/brief_panel.cpp (plan step 5); `test_brief_panel` stays green
- [ ] T005 [US1] Test: 16,385 bytes and 1 MiB typed, Next refused, closed, reopened whole; Next refuses again; shortened, Next goes on (FR-003). Plant `planted-mg4932-strict-restore.patch` turns it red

## Phase 3: User Story 2 - The other texts over their limit (P2)

- [ ] T006 [US2] Test: a title and a mood of 128 three-byte characters, a folder, an instrument line and a constraint line over their limits come back in the wizard, in tests/gui/test_quick_start_wizard.cpp. Plants `planted-mg4932-title-refused.patch` and `planted-mg4932-text-cut.patch` (the kept text is cut at its limit) turn it red
- [ ] T007 [US2] `wizardKeptDraft` in tests/gui/test_recovery_messages.cpp: the two limit codes are shown with the catalogue's words over a restored draft

## Phase 4: User Story 3 - A draft that can't be read isn't overwritten (P2)

- [ ] T008 [US3] Guard in `keepDraft`, src/gui/quick_start_wizard.cpp and .h (FR-004)
- [ ] T009 [US3] Test `unreadDraftStays` in tests/gui/test_quick_start_wizard.cpp: opened and cancelled, and opened and closed, 0 bytes changed; typed text is kept (SC-003). Plant `planted-mg4932-unread-overwritten.patch` turns it red

## Phase 5: Polish

- [ ] T010 The strict readers' own tests and `core.composer_brief` stay green (FR-006)
- [ ] T011 Quickstart step 1 run; quickstart step 2 run for the four plants

## Dependencies

T001 before T002; both before T004. T004 before T005 to T007. T008 before T009. US1 is the smallest useful part.
T003 and T007 touch files of their own and can go beside the others.
