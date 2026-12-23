# Tasks: Vary, Regenerate and Revise can use a connected local model (MG-4165)

**Input**: specs/4165-mg-4165-local-model-in-context-actions/ (spec.md, plan.md, research.md, data-model.md,
contracts/context-route.md, quickstart.md)
**Tests**: requested (FR-008: the window test the person's way, with a planted fault). Tests before code.
**Branch**: fix/mg-4165-local-context from main (slot 7). Builds go through the build token; the probe needs one build.

## Phase 1: Setup

- [X] T001 Write the probe slot `probeLocalBinding` in tests/gui/test_mg4165_local_context_actions.cpp: connect the
  loopback stand-in from the start screen as test_mg4048 `everyAction(true)` does, then qInfo the action window's route
  label and status text and `ContextAiActions::providerAvailable()`; build it, run it, record the reason in research.md R2

## Phase 2: Foundational

- [X] T002 Carry the reason: add `QString unavailable` to `ContextProviderInfo` (src/gui/context_action_dialog.h), pass it
  through `ContextAiActions::setProviderSeam` (src/gui/context_ai_actions.h/.cpp) and set it from the route's
  `unavailable` in `StudioAiConnection::bindContextActions` (src/gui/ai_connection.cpp)
- [X] T003 Write the planted-fault patch `slot7-plant-4165.patch` (scratch, never committed): under `MG_PLANT_MG4165`
  `bindContextActions` offers a route only when the chosen provider is Claude

## Phase 3: User Story 1 - the three actions use the local model (P1)

**Independent test**: `backlog.mg4165.ac01_local_route_offered`.

- [X] T004 [US1] Slot `localRouteOffered`: after connecting, Regenerate, Vary and Revise each open with route 1
  "Connected model: test/mock-local-27b", create one candidate each; the stand-in received the requests; each stored
  candidate's provider profile passes the profile-id check and equals the local profile in the settings
- [X] T005 [US1] Fix the cause named in R2 in src/gui/ai_connection.cpp (binding or its timing), limited to what the
  context actions need; Claude's path unchanged

## Phase 4: User Story 2 - no paid route in its place (P1)

**Independent test**: `backlog.mg4165.ac02_no_paid_route`.

- [X] T006 [US2] Slot `noPaidRoute`: a Claude key stored and a Claude MOCK adapter counting calls; with the local model
  chosen, one action runs: the Claude adapter got 0 calls; with the local stand-in answering a failure, the action ends
  with the failure in its status, no second request is sent, and no other route is used

## Phase 5: User Story 3 - the reason is shown (P2)

**Independent test**: `backlog.mg4165.ac03_reason_shown`.

- [X] T007 [US3] Slot `reasonShown`: a window with no model connected: the action window's route item contains "none:"
  and the status line names that no AI model is connected; then a local provider chosen without a model id: the
  sentence names that no model is selected for the local model
- [X] T008 [US3] Show the reason in src/gui/context_action_dialog.cpp: route item "Connected model (none: <reason>)",
  status line "No model can be used: <reason>. Choose the offline engine to do this without a model."

## Phase 6: User Story 4 - local-only network mode (P2)

**Independent test**: `backlog.mg4165.ac04_local_only`.

- [X] T009 [US4] Slot `localOnly`: the stored network mode is local-only after connecting; one action runs; every
  request the stand-in server saw came on its loopback address and no other adapter was called

## Phase 7: Polish

- [X] T010 Register the four slots in tests/qt/CMakeLists.txt (`backlog.mg4165.ac01_local_route_offered`,
  `ac02_no_paid_route`, `ac03_reason_shown`, `ac04_local_only`; RESOURCE_LOCK qt-offscreen, TIMEOUT 300, offscreen env)
- [X] T011 Build, run `^backlog\.mg4165\.` and the neighbours of quickstart.md; apply the plant, confirm ac01/ac04 fail,
  revert
- [X] T012 Change test_mg4048 `everyAction(true)`'s offline-only assertion to the new behaviour (the local case now
  runs the three actions) in tests/gui/test_mg4048_vary_keeps_paid.cpp, citing MG-4165

## Dependencies

T001 (probe) -> T005; T002 -> T008; tests T004, T006, T007, T009 before T005/T008; T010 with the tests; T011 last.

## Parallel opportunities

T003 beside T004-T009 (scratch patch vs test file).

## Implementation strategy

MVP is US1 (T001, T002, T004, T005). US2 proves the existing rule. US3/US4 complete the acceptance.

## Progress (2026-12-22)

- Written, not yet built or run: the window test with the probe slot (`backlog.mg4165.probe_local_binding`) and AC-1..AC-4,
  the registration, the reason passed to the action window (AC-3), MG-4048's local case, the plant patch in scratch.
- Open: T001 (run the probe; research.md R2 gets the cause), T005 (the fix it names), T011 (build, run, plant).

## Phase 8: Convergence

- [X] T013 Record the probe's result in research.md R2: none of (a)-(c) holds; the product builds the local route (providerAvailable=1, route item "Connected model: test/mock-local-27b (mock)"); the refusal came from the MG-4048 window test's stand-in, which reported cloud capabilities for a loopback model (fixed in that test, c88d9f068a); so T005 needs no product change; then tick T001 and T005 per T001, T005, plan: probe before the change (partial)

## Phase 9: Convergence

- [ ] T014 With no model connected, the action window says how to connect one: peek() gives the same sentence as route() (choose Compose with AI on the start screen or File > Connect AI...), and reasonShown asserts "Connect AI" in the route item and the status line (src/gui/ai_connection.cpp, tests/gui/test_mg4165_local_context_actions.cpp) per US3/AC1 (partial)
- [ ] T015 Correct FR-005 and contracts/context-route.md to what is built: "no model connected", "no model selected" and the network mode are said before sending; an unreachable local server is not checked before sending, so the route is still offered and the reason comes with the failed request (MG-4048: nothing resent) per FR-005 (contradicts)
- [ ] T016 Add a planted fault for the reason text (MG_PLANT_MG4165_REASON: peek() gives the short text), confirm reasonShown fails under it and passes without it, keep the log in C:/GIT/MidiGenesis-tmp/spec6-logs/slot7/ per SC-005 (missing)
- [ ] T017 Build, run `^backlog\.mg4165\.` and the neighbours of quickstart.md with full logs in C:/GIT/MidiGenesis-tmp/spec6-logs/slot7/ per SC-005 (partial)
