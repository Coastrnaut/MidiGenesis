# Tasks: The tooltip of Offline says what is true (MG-4438)

**Input**: Design documents from `specs/4438-mg-4438-offline-tooltip-is-true/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/tooltips.md

**Tests**: the test is written first and rests the pointer on the entries as a person does.

**A box is ticked only from a log; the log's name stands beside it.**

## Phase 1: Setup

None.

## Phase 2: Foundational

None.

## Phase 3: User Story 1 - A person who chooses a mode reads what it stops and what it does not (P1)

**Goal**: both tooltips are true.

**Independent Test**: open the list and rest the pointer on both entries.

- [ ] T001 [US1] Test `tooltipsNameTheBatchThatGoesOn`: open the list in the window, rest the pointer on **Offline** and on **Local only**; the tooltip shown has the contract's text, no entry says "nothing leaves this computer" (FR-001, FR-002, FR-004), tests/gui/test_unchosen_network_mode.cpp
- [ ] T002 [US1] The two texts, src/gui/panels.cpp

## Phase 4: Polish

- [ ] T003 Planted fault `planted-4438-old-promise.patch` (the old text of **Offline**): exactly T001's case fails, src/gui/panels.cpp
- [ ] T004 Planted fault `planted-4438-local-only-silent.patch` (**Local only** without the sentence): exactly T001's case fails, src/gui/panels.cpp
- [ ] T005 The tests of the changed areas and of lists, guides and rules pass with current programs; the change of the program holds only texts (FR-003, SC-003), tests/gui/test_unchosen_network_mode.cpp

## Dependencies & Execution Order

T001, then T002, then T003 to T005.

## Parallel Example

None: one text file and one test.

## Implementation Strategy

One step.
