# Tasks: A typed limit is stored when the typing is finished

**Lead decision 2026-12-23 (gate MG-1807, trial 3)**: 39 of 39 planted faults were caught (C:/GIT/MidiGenesis-tmp/mg4379-work/logs/plant-*.log), and every one of the 54 cases of MG-4379 and MG-4396 was red with a plant; that replaces the red runs on the old code. The green run is trial 3 (9aa95966ed).

**Input**: Design documents from `specs/4396-mg-4396-typed-limit-is-stored-when-finished/`

**Prerequisites**: plan.md, spec.md, research.md

**Tests**: asked for by the lead: written first and red on the code before the repair, and planted faults. Every box stays open until its proof exists:
a saved log for a run, an independent reader for a text.

## Phase 1: Setup

- [x] T001 Register the cases as `backlog.mg_4396.*` in tests/qt/CMakeLists.txt **Result**: 57 of 57 pass on 207a5385e1 (7 cases of MG-4396), current programs; log mg4379-work/logs/green-own.log

## Phase 2: Foundational

- [X] T002 The helper in src/gui/typed_limit.h: reports a finished number, keeps the typing when another window or list comes to the front (reader tick01, 2026-12-24: src/gui/typed_limit.h:11-28; backlog.mg_4396.other_window_does_not_end_cost Passed)

## Phase 3: User Story 1 - The cost limit I type is the one that counts (P1)

**Goal**: never 0 on the way to 0.25. **Independent test**: `ctest -R "mg_4396.*cost"`

- [X] T003 [US1] Case costTypedKeyByKey in tests/gui/test_mg4396_typed_limits.cpp: stored limit and field text after each key, then Enter, Tab and another field -> done: backlog.mg_4396.cost_typed_key_by_key passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)
- [X] T004 [US1] Cases otherWindowDoesNotEndCost and requestWhileTypingUsesStoredCost in the same file -> done: backlog.mg_4396.other_window_does_not_end_cost and backlog.mg_4396.request_while_typing_uses_stored_cost passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)
- [X] T005 [US1] The helper on the cost limit in src/gui/provider_studio.cpp (reader tick01, 2026-12-24: src/gui/provider_studio.cpp:257; backlog.mg_4396.cost_typed_key_by_key Passed)

## Phase 4: User Story 2 - Every other limit behaves the same way (P1)

**Goal**: 6 of 6 fields. **Independent test**: `ctest -R "mg_4396.*(every|empty|step)"`

- [X] T006 [US2] Cases everyFieldWaits (each number field of the Provider studio, the Models page and the parameters), emptyFieldKeepsLimit and stepIsStoredAtOnce in tests/gui/test_mg4396_typed_limits.cpp -> done: backlog.mg_4396.every_field_waits, empty_field_keeps_limit and step_is_stored_at_once passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)
- [X] T007 [US2] The helper on the other two limits and the transcript time in src/gui/provider_studio.cpp and on the three limits in src/gui/panels.cpp (reader tick01, 2026-12-24: src/gui/provider_studio.cpp:256, :311, src/gui/panels.cpp:695; backlog.mg_4396.every_field_waits Passed)

## Phase 5: User Story 3 - The buttons beside the limits use the number I see (P2)

**Goal**: the shown number counts. **Independent test**: `ctest -R "mg_4396.*button"`

- [X] T008 [US3] Case buttonTakesTypedLimit in tests/gui/test_mg4396_typed_limits.cpp -> done: backlog.mg_4396.button_takes_typed_limit passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)
- [X] T009 [US3] `takeTypedLimits` before "Use these limits", "Check status" and the batch buttons in src/gui/provider_studio.cpp (reader tick01, 2026-12-24: src/gui/provider_studio.cpp:360, :1111-1116, :1211; backlog.mg_4396.button_takes_typed_limit Passed)

## Phase 6: Proof and polish

- [X] T010 One sentence in docs/guides/ai-composer.md (reader tick01, 2026-12-24: docs/guides/ai-composer.md:968-969)
- [X] T011 Red run on the code before the repair; log -> done: replaced by the lead's decision of 2026-12-23: every one of the 54 cases was red with a plant (C:/GIT/MidiGenesis-tmp/mg4379-work/logs/plant-*.log), which replaces the red run on old code (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)
- [X] T012 Green run and the neighbours of quickstart.md; logs -> done: the 7 backlog.mg_4396.* cases, the 47 backlog.mg_4379.* cases, the backlog.mg_4318.* cases and the tests of the Provider studio, the Models page and the transcript time passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)
- [x] T013 Planted faults (patch `planted-4396-switches.patch` in the scratch folder `spec-handover`; `tracking-on` is the variable `MG_PLANT_4396_TRACKING_ON`); log **Result**: 6 of 6 caught on 54aa93d834, current programs, 2026-12-23; every named case fails; logs plants.log, plants-6.log in mg4379-work/logs

  | Plant | What it does | Case that must fail |
  |---|---|---|
  | tracking-on | the cost limit reports every key again | cost_typed_key_by_key, every_field_waits, request_while_typing_uses_stored_cost |
  | models-tracking-on | the requests for each session of the Models page report every key | every_field_waits |
  | window-ends-typing | another window ends the typing | other_window_does_not_end_cost |
  | button-uses-stored | the buttons do not take the typed number | button_takes_typed_limit |
  | empty-is-zero | an emptied field becomes 0 | empty_field_keeps_limit |
  | step-waits | a step is stored only when the field is left | step_is_stored_at_once |

- [X] T014 Independent reader: the boxes of checklists/requirements.md and checklists/limits.md (reader tick01, 2026-12-24: checklists/requirements.md and checklists/limits.md, every box ticked)

## Dependencies & Execution Order

T003, T004, T006, T008 (tests) before T002, T005, T007, T009 (code); T011 before T012; T013 last. The stories share one file and are done one after
the other.

## Implementation Strategy

Story 1 alone already closes the gap that costs money; the other two make every limit behave alike.
