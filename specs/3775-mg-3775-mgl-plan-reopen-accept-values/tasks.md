# Tasks: Reopening a song shows its plan; per-field plan choices reach adoption as the CLI's do (MG-3775)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/plan-sections-list.md](contracts/plan-sections-list.md)
**Tests**: requested by the acceptance criteria (two named offscreen tests).

## Phase 1: Foundational

- [X] T001 Add `PlanSectionState` (label, fromBar, toBar, state: "plan not approved" | "waiting for your approval" | "needs attention" | "approved" | "not finished" | "no section work") and `planSectionStates(const orch::PlanDraft&, const orch::SessionView*, bool planApproved)` in include/midigenesis/composer/ai_song_flow.h and src/composer/ai_song_flow.cpp (bars from `orch::previewPlan`; section tasks whose bar range overlaps; song-wide tasks left out; rule order as in the spec)

## Phase 2: User Story 1 - reopen shows the plan (P1)

**Goal**: after a reopen at generate or approve, the step tab lists the sections with states and the plan card shows the plan.
**Independent test**: `gui.ai_song_flow.reopen_shows_plan`.

- [X] T002 [US1] Add `refreshAdoptedPlan()`, `planSections()`, signals `planSectionsChanged()` and `adoptedPlanReady(QString mgl, QString source)` to `AiSongFlow`; call it from `begin()`, after a successful `approvePlan()` and from `composerUpdated()`; hide the rows at brief, plan and review; an unreadable session or plan gives a stated reason, not a state, in src/gui/ai_song_flow.h and src/gui/ai_song_flow.cpp
- [X] T003 [US1] Add the read-only list `aiSongPlanSections` (accessible name "Plan sections", rows `<label>: bars <from>-<to> - <state>`, visible only with rows) to `AiSongFlowPanel` in src/gui/ai_song_flow.cpp
- [X] T004 [US1] Connect `adoptedPlanReady` to the plan card's new `showApprovedPlan` (PlanSource::Accepted, in src/gui/plan_card_panel.h/.cpp) in a new block of src/gui/studio_shell.cpp
- [X] T005 [US1] Write slot `reopenShowsPlan`: approve a two-section mock plan, close, reopen; the list has both sections with a state, the plan card has two sections, the new mock's call count is 0, in tests/gui/test_plan_reopen_parity.cpp

## Phase 3: User Story 2 - parity with the CLI (P1)

**Goal**: the window's per-field choice gives the CLI rule's decisions and adopted values.
**Independent test**: `gui.ai_song_flow.accept_plan_value_parity`.

- [X] T006 [P] [US2] Write slot `acceptPlanValueParity`: for none, tempo, meter and both, approve in a fresh workspace (brief 84 BPM 4/4, mock plan 140 BPM 3/4) and compare the adoption record's decisions and adopted tempo and metre with `orch::planValueDecisions` + `orch::applyPlanValueDecisions` for the same list, in tests/gui/test_plan_reopen_parity.cpp

## Phase 4: Polish

- [X] T007 Register `gui.ai_song_flow.reopen_shows_plan` and `gui.ai_song_flow.accept_plan_value_parity` (offscreen, RESOURCE_LOCK qt-offscreen, timeout 300) in tests/qt/CMakeLists.txt
- [X] T008 Add the capability-map row for `aiSongPlanSections` in tools/repo_check/data/ux/capability-map.md and regenerate tools/repo_check/data/ux/inventory.json
- [X] T009 Build and run both tests, `test_ai_song_flow`, `test_plan_value_choice` and the ux checks after the final `git merge main`

## Dependencies

T001 -> T002 -> T003/T004 -> T005; T006 needs only the existing flow; T007 after T005/T006; T008 after T003; T009 last.

## Implementation strategy

US1 (new behaviour) first, US2 (parity proof) beside it; one build and one test run.
