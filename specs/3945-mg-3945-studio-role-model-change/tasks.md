# Tasks: The revision panel announces a role's model change before it sends

**Input**: Design documents from `specs/3945-mg-3945-studio-role-model-change/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/role-model-change-panel.md, quickstart.md
**Tests**: requested (offscreen QtTest, ledger AC-3).

## Phase 1: Setup

- [X] T001 Declare in src/gui/revision_request_panel.h: `QString modelChangeText() const`, private `QString modelChangeLine(const QString& profile, const QString& model, bool mock) const`, private `bool modelChangeGate(const QString& profile, const QString& model, bool mock, const QString& shown)`, member `QLabel* modelChange_`

## Phase 2: Foundational

- [X] T002 Implement `modelChangeLine` in src/gui/revision_request_panel.cpp: with no candidate "" ; `orch::proposalDetail(*song_, parent_)` not ok -> "" ("unreadable: no line, no gate"); else `orch::roleModelChange(detail.role, {detail.providerProfile, detail.model, detail.mock}, {profile, model, mock})` -> its `text` or "" (FR-001, FR-002, data-model.md)

## Phase 3: User Story 1 - See the change before the request goes out (P1)

**Goal**: the "Role model change" area holds the core line on the provider route and is empty otherwise.
**Independent test**: a changed model gives the core line exactly; the same model and the offline route give "".

- [X] T003 [US1] In src/gui/revision_request_panel.cpp create `QLabel` `revisionRequestModelChange` (accessible name "Role model change", word wrap, plain text) and add it to the layout directly before `revisionRequestPreview`; in `previewText()` set it to `modelChangeLine(profile, model, mock)` on the provider route and to "" on the offline route or with no candidate (FR-001, contract)
- [X] T004 [P] [US1] Write tests/gui/test_role_model_change_panel.cpp slot `areaNamesTheChange`: a candidate from `mgtest::produceCandidate` (made by "offline" / "scripted-fixture" / mock); `setProvider("pp_00000000000000a1", "other-model", true)` + `previewText()` -> area equals `orch::roleModelChange(role, made, goes)->text` and contains the role, "scripted-fixture" and "other-model"; `setProvider("offline", "scripted-fixture", true)` -> ""; `setOfflineEdit(...)` + `previewText()` -> ""; `namingDefects` empty (SC-001, US1 scenarios 1-3)

## Phase 4: User Story 2 - Nothing is sent until the change was on screen (P1)

**Goal**: a send whose line was not on screen is refused once; nothing is saved or sent.
**Independent test**: a counting scripted sender gets 0 calls on the first send after an unseen change and 1 on the next.

- [X] T005 [US2] Implement `modelChangeGate` in src/gui/revision_request_panel.cpp: line = `modelChangeLine(...)`; when not empty and not equal to `shown`, set the area to the line, status "Not sent yet: the model for role <role> changed. Check the line above, then send again." and return false; else true (FR-003, FR-004)
- [X] T006 [US2] In `submit()` on the provider route, after the no-candidate and no-sender refusals, read `shown = modelChange_->text()` before `previewText()` and call the gate with the panel's profile, model and mock flag before `saveRevisionRequest`; in `resend()` after `loadRevisionRequest` call the gate with the saved request's providerProfile, model and mock (route Provider only) before the uncertain-send question (FR-003, FR-003a)
- [X] T007 [US2] Add slots to tests/gui/test_role_model_change_panel.cpp: `unseenChangeSendsNothing` (consent always yes, counting sender: change the model with no refresh, `submit()` false, 0 calls, no new saved request, no consent call, area = line, status = gate wording; second `submit()` true, `revisionFinished` within 10 s, 1 call) and `resendOfAnotherModelIsGated` (saved request to "third-model" via `saveRevisionRequest`, panel area showing the line for another model: `resend(id)` false with 0 calls and the area = the saved request's line; `resend(id)` again sends once) (SC-002, SC-003)

## Phase 5: Polish

- [X] T008 Re-read FR-001..FR-005 against src/gui/revision_request_panel.cpp; confirm tests/gui/test_revision_request_panel.cpp needs no change (its sends follow a preview refresh with the same fields) (SC-004)
- [X] T009 Combined build of MG-3940..3946 (fresh configure for the new test, build token, `-j 5`, targets per quickstart.md) and offscreen run of `test_role_model_change_panel` and `test_revision_request_panel` through the test token with `--timeout 900` (2026-12-24, slot-2b at e184ec5595, fresh configure: both passed, C:/GIT/MidiGenesis-tmp/group-logs/g3/test-green-1.log; planted-3945-gate-open turns test_role_model_change_panel red (unseenChangeSendsNothing, resendOfAnotherModelIsGated), spec-handover/3945-plants-run-2026-12-24/test-plantA.log)

## Dependencies

T001 -> T002 -> T003 -> T005 -> T006 -> T008 -> T009; tests T004 and T007 need T001 only to compile and run after T006.

## Parallel examples

T004 (test file) beside T003 (panel). T007 follows T004 in the same file.

## Implementation strategy

MVP is US1 (T001-T004). Build and test are left for T009, the combined build (lead ruling).

## Phase 6: Convergence

- [ ] T010 Reach the send refusal from the studio window: the studio's Revision tab (src/gui/compare_dock.cpp) creates the panel without a sender, so a provider request is refused "no provider is set up" before the model-change check; FR-001/FR-002 (the line) are reached when the person picks the provider route and types a profile and model, FR-003/FR-004 and SC-002/SC-003 only in tests. Giving the panel the studio's provider sender is MG-505's route, now MG-4568 (the lead, 2026-12-23); not built here, per FR-003, SC-002 (missing)

## Gate 4c review (2026-12-25)

- T010 stays open: the studio Revision tab creates the panel without a sender, so FR-003/FR-004 and SC-002/SC-003 are shown only in test, not from the window.
