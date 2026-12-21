# Tasks: An egress capture names the attempt it observed

**Input**: Design documents from `/specs/3800-mg-3800-attempt-ledger-capture-names-attempt/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/capture.md

**Tests**: named by the ledger, so they are required.

## Phase 1: Setup

- [X] T001 Register `backlog.cap_0039.ac03_capture_names_its_attempt` and `backlog.cap_0039.ac04_capture_used_once` in tests/evidence/CMakeLists.txt, with their rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: Foundational

- [X] T002 Capture version 2 with `run`, `stage`, `cell` ("text, not empty") and `attempt` ("whole number from 1"); version 1 refused as unusable with a message that it names no attempt, in tools/evidence/attempt_ledger.h and tools/evidence/attempt_ledger.cpp (FR-001, FR-003)
- [X] T003 The planted captures of MG-1325 gain the four names in tests/evidence/g005/network_claim.cmake (SC-003)

## Phase 3: User Story 1 - A capture backs only the attempt it watched (P1)

**Goal**: a capture that names another attempt is refused.

**Independent test**: `backlog.cap_0039.ac03_capture_names_its_attempt`

- [X] T004 [US1] Scenarios 1 to 4, each of the four names changed once, a missing, empty or wrongly typed name, network use together with another name, the folder typed in two ways, upper and lower case, and the message with the first difference and both values, in tests/evidence/g005/capture_names.cmake (FR-001 to FR-003, FR-005, FR-006)
- [X] T005 [US1] Compare the four names in the order run folder, stage, cell, attempt; `evidence.attempt_ledger.capture_mismatch` with both values, in tools/evidence/attempt_ledger.cpp (FR-002)

## Phase 4: User Story 2 - One capture backs one attempt (P1)

**Goal**: a capture file already in the ledger for another attempt is refused.

**Independent test**: `backlog.cap_0039.ac04_capture_used_once`

- [X] T006 [US2] Scenarios 1 to 3, with another attempt, cell and stage, and a planted ledger line that holds the hash of a capture with the right names, in tests/evidence/g005/capture_once.cmake (FR-004, FR-005)
- [X] T007 [US2] Look up the hash in the ledger before the names are compared; `evidence.attempt_ledger.capture_used` names the attempt it backs, in tools/evidence/attempt_ledger.cpp (FR-004)

## Phase 5: Polish

- [X] T008 Build `mg_evidence`; run the attempt ledger, lane switch and evidence command tests (FR-007, SC-003)
- [X] T009 The three fail checks of quickstart.md; results in specs/3800-mg-3800-attempt-ledger-capture-names-attempt/analysis.md (SC-001, SC-002)

## Dependencies

T001 to T003 first. T004 with T005 and T006 with T007 can be done in either order; T005 and T007 change the same file. T008
and T009 last.

## Parallel example

T004 and T006 are separate files.

## Implementation strategy

User Story 1 alone closes the limit of MG-1325 for ordinary use. User Story 2 adds the second barrier.
