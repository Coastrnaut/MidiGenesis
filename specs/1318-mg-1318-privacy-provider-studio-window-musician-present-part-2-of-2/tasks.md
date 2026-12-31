# Tasks: The Compose box names the AI that is asked

**Input**: Design documents from `specs/1318-mg-1318-privacy-provider-studio-window-musician-present-part-2-of-2/`

**Prerequisites**: plan.md, spec.md, research.md, quickstart.md

A box is ticked only from a build or test log.

## Phase 1: Setup

No setup and no foundation is needed.

## Phase 2: User Story 1 - The box names Claude when Claude is asked (P1)

**Goal**: with Claude chosen the box says "Plan with Claude".

**Independent test**: `composeBoxNamesTheAi`, the states "Claude without a key" and "Claude usable".

- [ ] T001 [US1] Test: with Claude chosen, without and with a key, the box's text and spoken name are "Plan with Claude"; without a key it is off with a tooltip; ticked and OK, the question's provider name holds "claude" and one Claude job runs, in tests/gui/test_provider_entrypoints.cpp (`composeBoxNamesTheAi`)
- [ ] T002 [US1] Add `CompositionWizard::setPlannerName` (text and spoken name together) in src/gui/panels.h and src/gui/panels.cpp
- [ ] T003 [US1] Name the box in the Claude branch of `configureWizard`, before the gate, in src/gui/mainwindow.cpp

## Phase 3: User Story 2 - The local name stays where it is true (P2)

**Goal**: every other state keeps today's words.

**Independent test**: `composeBoxNamesTheAi`, the states "no provider" and "local model".

- [ ] T004 [US2] Test: with no provider and with a local model the box says "Plan with local LLM"; ticked with the local model, only a local job runs, in tests/gui/test_provider_entrypoints.cpp

## Phase 4: Polish

- [ ] T005 Register `backlog.cap_0032.ac02_show_selected_provider_plan_option` in tests/qt/CMakeLists.txt and see it red with each plant: the fixed text of today, the name only when Claude is usable, "Plan with Claude" in every state, the spoken name left out
- [ ] T006 Run the tests of quickstart.md and renew the generated lists in a commit of their own

## Dependencies

T001 before T002 and T003. T004 uses the same test and follows T003. T005 follows T004, T006 comes last. Nothing runs in parallel: the
tests share one file.

## Implementation strategy

US1 alone ends the false name; US2 guards the true one.
