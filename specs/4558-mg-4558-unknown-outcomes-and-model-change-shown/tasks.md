# Tasks: Unknown outcomes and model changes shown before a send (MG-4558)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/shown-before-send.md, quickstart.md
**Tests**: required; each red test is seen failing on today's code first.

## Phase 1: Setup

- [X] T001 Register `backlog.mg_4558.ac01` (test_connection_status_indicator uncertainCountShown) and `backlog.mg_4558.ac02` (test_composer_session modelChangeShownBeforeSend) in tests/qt/CMakeLists.txt, offscreen environment, RESOURCE_LOCK qt-offscreen

## Phase 2: User Story 1 - The status bar says how many requests have no known outcome (P1)

- [ ] T002 [US1] Red test uncertainCountShown in tests/gui/test_connection_status_indicator.cpp: a song folder fixture whose journal holds 2 dispatched attempts without results; open it: the indicator's text(), tooltip and accessible description end with `uncertainRequestsNote(2)`; the compact status bar text is the state only; settle one: the ending names 1; close and reopen: 2 again if unsettled; the provider's request count and the attempt count do not grow; no folder: today's text; opening a second folder without uncertain attempts: today's text (FR-002)
- [X] T003 [US1] Add `setUncertainCount(std::size_t)` to src/gui/connection_status_indicator.h/.cpp and use `mg::ai::connectionStatusText(machine_.status(), uncertain_)` in `apply` (:40)
- [x] T004 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: ai_connection_wiring.cpp:83-105; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 2374, 1811 Passed) In src/gui/ai_connection_wiring.cpp feed the count from the open song folder's `ProviderUsage::uncertainAttempts` at folder open, after each settle action and at each connection status change; 0 with no folder

## Phase 3: User Story 2 - A role's model change is shown before its send (P1)

- [ ] T005 [US2] Red test modelChangeShownBeforeSend in tests/gui/test_composer_session.cpp (MockRemote :57): a song whose latest harmony proposal was made by model X, the role configured to model Y: pressing Start shows the `RoleModelChange::text` line (compared with `orch::roleModelChange(...)->text`) before MockRemote receives any request; the session record's `modelChanges` holds it; same model: no line; a role without a proposal: no line; offline route: no line; two changed roles: two lines in role order; a change only between the mock and a real model with the same names: no line; the record holds the line before MockRemote receives request 1 (order asserted); close while request 1 is held: the line is recorded, request 1 is uncertain on reopen and not resent (user path KILL); close before Start: nothing recorded, provider count 0 (second KILL)
- [X] T006 [US2] In src/gui/composer_session.cpp (start path near :640) call `orch::announceRoleModelChanges(roles, proposals, configured)` before the coordinator's first send; add the lines to the start status and write "`modelChanges` (list of strings, each a `RoleModelChange::text`), absent when empty" into the session record
- T007 dropped (lead ruling, 2026-12-24): The workbench never sends to a provider, so it has no model change line to show (lead ruling, 2026-12-24); it is out of scope. No `backlog.mg_4558.ac03`.

## Phase 4: Polish

- [X] T008 [P] docs/guides/ai-composer.md opening paragraph (:10-14): the sentence of spec FR-008; new CI docs test `docs.mg_4558_ai_guide_text` (promise text, A8)
- [X] T009 Run `backlog.mg_4558.*`, the existing indicator, composer session, revision panel and core connection-status and role-model-change tests (unchanged texts with 0 and no change, FR-006)

## Dependencies

T001 first; T002 red before T003-T004; T005 red before T006. US1 and US2 are independent.

## Implementation strategy

MVP: US1 (money: uncertain requests visible). Lands with part M on one gate.

## Phase 5: Convergence

- [ ] T010 Add a fixture with request-journal proof so the settle action lowers the count from 2 to 1 in uncertainCountShown, per US1/AC3 and FR-002 (partial)
- [ ] T011 Hold request 1 in modelChangeShownBeforeSend, close the window and reopen: request 1 uncertain, not resent, the lines still in the record, per US2 KILL / T005 (partial)
- [ ] T012 Decide with the lead whether the workbench case of T007 is dropped (the workbench sends nothing) or names another run, per FR-003 / T007 (missing)

## Gate 4c review (2026-12-25)

- T002, T004, T005, T007, T010-T012 stay open: the uncertain count is not fed from the song folder, the reopen and settle cases are untested, and the workbench case of T007 waits on the lead's decision (T012).
