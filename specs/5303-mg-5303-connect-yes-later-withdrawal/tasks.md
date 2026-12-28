# Tasks: A withdrawal after the yes to connect wins (MG-5303)

**Input**: `specs/5303-mg-5303-connect-yes-later-withdrawal/` (spec.md, plan.md, research.md, data-model.md, contracts/yes-moment.md, quickstart.md)

**Tests**: wanted, and first. They use only what the old code offers, so that they compile there and are red by what they see. Boxes are ticked from a reviewer's report or a test log, never by the author alone.

## Phase 1: Setup

- [ ] T001 Branch and worktree on the key part, `.specify/feature.json` on this folder; it goes back to main's line before the join

## Phase 2: Tests first (one commit on the old code)

- [x] T002 [P] [US1] tests/qt/test_claude_connect.cpp: `aWithdrawalAfterTheYesWins`. "Revoke all" and "Revoke consent" from a second `ConsentStore` and "Revoke all" from the same one, each while the model list is fetched, without and with an earlier connection: not connected, kind cancelled, the exact text of FR-006; key, settings and allowlist as before; no permission counts in either store nor after a restart; the next connect is saved and counts in both (SC-001, SC-003)
- [x] T003 [P] [US1] The same file: `aWithdrawalBetweenLookAndSavingWins`. The withdrawal comes while the key is written (`MemoryStore`, a hook): the same outcome, key put back; with a key store that then refuses to put it back: MG-4855's text with the withdrawal in its brackets (FR-002, FR-003, FR-006)
- [x] T004 [P] [US1] The same file: `aWithdrawalThatCouldNotBeStoredHoldsToo`. A plain file has the folder's name: withdrawn after the yes, not connected; before the yes, connected (FR-004)
- [x] T005 [P] [US1] The same file: `inDoubtNothingIsSaved`. The record unreadable at the yes and readable at the saving; an entry after the yes that is damaged; numbers missing: not connected, today's text; a permission that is stored and counts: connected (FR-005)
- [x] T006 [P] [US2] The same file: `onlyALaterWithdrawalOfThisPermissionStopsIt`. Withdrawn before the yes, another model, Claude Code only, a newer "always" from another window, and entries missing at the end of the record before the press (the gap is closed): connected and counting (FR-002, FR-004, SC-002)
- [x] T007 [P] [US1] tests/core_standalone/claude_connect_check.cpp: the yes is noted before the first page is asked, once for each `connect`, and not without the person's consent; a withdrawal found before the key: no further call; found at the permission: rollback; every other fault as today
- [x] T008 [P] [US2] tests/gui/test_connect_claude_dialog.cpp: the yes is noted at the press, on the window's thread, before the first page is asked, and once more at "Use (model)"; the window shows the text of FR-006

## Phase 3: User Story 1 - The last word counts (P1)

**Goal**: FR-001 to FR-003, FR-005, FR-006. **Independent test**: T002 to T005 and T007.

- [x] T009 [US1] include/midigenesis/workspace/consent_withdrawals.h, src/workspace/consent_withdrawals.cpp: `YesMoment`, `moment`, `since`; `standing` and `since` share the walk through the entries; `rememberYes` with the order number of the yes
- [x] T010 [US1] include/midigenesis/workspace/consent_store.h, src/workspace/consent_store.cpp: `update`, `recordProvider` and `rewrite` with an optional moment (depends on T009)
- [x] T011 [US1] include/midigenesis/qt/consent.h, src/qt/consent.cpp: `yesNow`, `standingSince`, `grant` with a moment (depends on T010)
- [x] T012 [US1] include/midigenesis/ai/claude_connect.h, src/ai/provider/claude_connect.cpp: `noteYes`, `yesStands`, `kConnectConsentWithdrawn`, the cancelled kind with the reason
- [x] T013 [US1] include/midigenesis/qt/claude_connect_service.h, src/qt/claude_connect_service.cpp: both functions, and `recordConsent` with the moment and the second look (depends on T011, T012)

## Phase 4: User Story 2 - Only a later withdrawal of this permission stops it (P2)

**Goal**: FR-001 (second press), FR-004, FR-007. **Independent test**: T006 and T008.

- [x] T014 [US2] src/gui/connect_claude_dialog.cpp: note the yes in `startConnect` and `acceptOffered` (depends on T012)
- [ ] T015 [US2] tests/tools/real_validation.cpp: one line before `validate` in `connect` (depends on T012). No test of its own: the client asks a live provider and has a consent file of its own that nobody else writes; its connect tests with a stand-in run in the gate as before

## Phase 4b: After the outside reading (converge-5303-g15.md)

- [x] T022 [US1] Test first (F1), tests/qt/test_claude_connect.cpp, end of `inDoubtNothingIsSaved`: the record can't be read at the press, and the saved permission is withdrawn while the key is stored: not connected, today's text, no permission counts, the earlier key is back (FR-003, FR-005)
- [x] T023 [US1] src/qt/claude_connect_service.cpp: without a known moment `recordConsent` stores no new permission (depends on T022)
- [x] T024 [P] [US1] Test (F4), tests/core_standalone/mg4365_withdrawal_check.cpp, `no_withdrawal_is_lost`: a yes that is written after a withdrawal which couldn't be stored doesn't count; the next one does (FR-003, FR-004)
- [x] T025 [P] [US2] Test (F4), tests/qt/test_claude_connect.cpp: `usingTheOfferedModelIsANewYes`, with the studio's own commit step (FR-001, SC-002)

## Phase 5: Proof and join

- [x] T016 Syntax check of the changed files; the text checks (own profile, real store, consent register)
- [x] T017 Build and run at the tests commit: the three tests are red at the new cases of T002 to T005, T007 and T008; the cases of T006 are green there already and guard against too much refusing. T022 red at its own tests commit. T024 and T025 have no red run (quickstart.md). Logs in C:/GIT/MidiGenesis-tmp/spec-handover/mg-5303-g15: red1-test.log (4e9bb9897c, `core.claude_connect` and `test_claude_connect`), red1b-test.log (4e9bb9897c, `test_connect_claude_dialog`), red2-test.log (a6f0a70cdf, T022)
- [ ] T018 Build and run at the code commit: these, `backlog.mg_4365.*`, `backlog.mg_4353`, `backlog.cap_0034.*`, the key, consent and connect tests and the product guards green; no older expected value changed (SC-004)
- [ ] T019 Outside reading of code and texts; the boxes of checklists/consent.md and checklists/requirements.md from its report
- [ ] T020 The three planted faults of quickstart.md, only after the owner's yes (FR-009)
- [ ] T021 At the join: the generated lists; `.specify/feature.json` as on main

## Dependencies

- T002 to T008 before T009 to T015. T009, T010, T011, T013 in this order; T012 beside them; T014 and T015 after T012.
- T022 before T023; T024 and T025 beside them; all before T018.
- T017 needs the tests commits, T018 the code commit. T019 may start before the builds.

## Parallel work

T002 to T006 share one file and are written one after the other; T007 and T008 can go beside them.

## Implementation strategy

Story 1 alone already closes the gap for a connection without the offer of another model. Story 2 adds the second press and the test client. Both join together.
