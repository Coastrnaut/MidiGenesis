# Tasks: The model a window names is the model that is asked

**Input**: Design documents from `specs/4844-mg-4844-named-model-is-asked/`

**Tests**: asked for. Stand-in models only.

## Phase 1: Setup

- [ ] T001 Register the test names `backlog.mg4844.*` in `tests/qt/CMakeLists.txt`

## Phase 2: Foundational

- [ ] T002 Add the code `ctx.model_changed` (`kContextModelChanged`) in `include/midigenesis/orchestration/contextual_actions.h` and show its reason in `src/orchestration/contextual_actions.cpp`, like that of `ctx.locked`

## Phase 3: User Story 1 - The AI action window never sends to a model it doesn't name (P1)

**Independent test**: open the window with stand-in A, change to B, press Create twice: 0 requests and B named, then B is asked.

- [ ] T003 [US1] Write the test of the real window in `tests/gui/test_mg4443_actions_reach_the_model.cpp` (`namedModelIsAsked`): change, first press, second press, the stored record
- [ ] T004 [P] [US1] Write the tests of the window alone in `tests/gui/test_context_ai_actions.cpp` (`changedModelIsShownFirst`): other address, switched off, imported song, no change
- [ ] T005 [US1] Give the window a reader of the connected model, and compare at Create before and after the question about an imported song, in `src/gui/context_action_dialog.cpp` and `.h`
- [ ] T006 [US1] Set the reader in `src/gui/context_ai_actions.cpp`

## Phase 4: User Story 2 - The connection refuses a request made for another model (P1)

**Independent test**: hand the connection an action made for A while B is configured: 0 requests, no consent question, both names in the reason.

- [ ] T007 [US2] Write the test in `tests/gui/test_ai_connection_e2e.cpp` (`actionGoesOnlyToItsModel`): another model, another address, changed back; FR-006: an accepted one-time cloud offer (MG-1291) still goes through. The change that only the settings file holds is in T003
- [ ] T008 [US2] Compare the stored settings with the call before the consent question in `src/gui/ai_connection.cpp` (contextReply), and bind the actions anew on a difference

## Phase 5: User Story 3 - The Write panel sends only to the AI it names (P2)

**Independent test**: prepare for stand-in A, choose B, press Send: 0 requests and no send recorded; prepare again: 1 request to B.

- [ ] T009 [US3] Write the test in `tests/gui/test_proof_e_gui.cpp` (`sendsOnlyToTheNamedAi`)
- [ ] T010 [US3] Compare the AI the panel names now with the one of the request in `src/gui/brief_editor.cpp` (confirmSend)

## Phase 6: Polish & Cross-Cutting

- [ ] T011 Read every window in the table of `contracts/named-model.md` once more against the code, and correct the table
- [ ] T012 Build `mg_core_tests mg_studio_tests` and run the tests of `quickstart.md`; name the logs
- [ ] T013 Plant each fault and show its test red: the window's comparison out (T003, T004), the connection's comparison out (T007), the panel's comparison out (T009)
- [ ] T014 Run the area tests and the product guards after the last merge
- [ ] T015 Renew the generated lists in a separate last commit

## Dependencies

- T002 before T008. US1, US2 and US3 don't depend on each other's code; T003 needs T008 for its second case.
- T012 to T015 need a build and come last, in this order.

## Parallel example

T004, T009 and T010 are in files that no other open task touches.

## Implementation strategy

US1 alone already removes the reported fault. US2 closes the way around it, US3 the same fault on the second screen.

## Phase 7: Convergence

- [ ] T016 Test in tests/gui/test_mg4443_actions_reach_the_model.cpp that the studio itself names the AI of the roles (`StudioAiConnection::namedNow`), for a model on this computer, for the Claude API with "paid" and without a usable AI, per FR-014 and US4/AC1 (partial)
- [ ] T017 Test there that the action window says "Goes to: Claude API, MODEL (paid)" with the Claude API connected, per FR-013 (partial)
- [ ] T018 Build and run `backlog.mg4844.ac01` to the last one and every round of the plants, red and green, per SC-001 and SC-004 (partial)
- [ ] T019 Test there that AI switched off during the first of three alternatives leaves the other two unasked and the first answer stored, per the edge case of FR-010 (partial)
- [ ] T020 Test there that an action whose request failed is not announced as stored with candidates in Approvals, per FR-015 (partial)
