# Tasks: The frozen checks Q1-Q8 score a planted song file

**Input**: design documents in `specs/2134-mg-2134-lab-tool-studio-lab-system-guard-part-1-of-2/`

**Tests**: planted songs are part of the acceptance.

## Phase 1: Foundation

- [X] T001 Copy design v6.9 section 6.1 and the onset rule word for word to tests/oracles/q1q8/frozen-rules.md, and write sources,
  song folder, readings and limits in tests/oracles/q1q8/PROTOCOL.md (FR-001)
- [X] T002 Declare song table and answer in tests/oracles/q1q8/q18.h and score.h; read the table in tests/oracles/q1q8/main.cpp and
  refuse one that leaves something out ("none has a default") (FR-008)

## Phase 2: User Story 1 - A song file gets its eight verdicts (P1)

**Goal**: eight verdicts with reasons.

**Independent test**: `backlog.cap_0511.ac01_q1_q8_planted_songs`

- [X] T003 [US1] Judge Q1 and Q2, the rule for missing files and the stated limit of Q1 in tests/oracles/q1q8/main.cpp
  (FR-002, FR-006, FR-007)
- [X] T004 [US1] Judge Q3 to Q8 on the MG-1037 reader in tests/oracles/q1q8/first.cpp (FR-002, FR-009)
- [X] T005 [US1] Plant one song per rule sentence with hand-worked verdicts in tests/oracles/q1q8/planted.cpp, and fail when a row
  lacks a passing or a failing song (FR-003, SC-002)

## Phase 3: User Story 2 - Two implementations agree (P1)

**Goal**: a second, separate judgement of Q3 to Q8.

**Independent test**: the same test; every planted song is judged by both.

- [X] T006 [US2] Judge Q3 to Q8 with a reader and pairing of its own in tests/oracles/q1q8/second.cpp (FR-004)
- [X] T007 [US2] Give no score when the two differ, in tests/oracles/q1q8/main.cpp (FR-005)

## Phase 4: User Story 3 - The rules stay the frozen rules (P2)

**Goal**: a changed character is noticed.

**Independent test**: `backlog.cap_0511.ac01_q1_q8_frozen_text`

- [X] T008 [US3] Check the hash of the text and the separation of second.cpp in tests/oracles/q1q8/main.cpp (FR-001, FR-004)

## Phase 5: Polish

- [X] T009 Register target and tests in tests/oracles/CMakeLists.txt, with rows in
  tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [ ] T010 Build; run both tests and `governance.oracle_independence`; remove a rule from each implementation and change a character
  of the text, see the tests fail, restore, and record it in quickstart.md (SC-001, SC-003, SC-004)

## Dependencies

T001 and T002 first; T003 to T005 before T006 and T007; T008 after T001; T009 before T010.

## Implementation Strategy

One program; the three stories ship together.

## Phase 6: Convergence

- [ ] T011 Test that two differing answers give no score, in tests/oracles/q1q8/planted.cpp, per FR-005 (partial)

## Phase 7: Research's ruling on Q3, Q6 and Q8

- [X] T012 Apply the ruling in tests/oracles/q1q8/first.cpp and second.cpp, each in its own code: expected meta events, conductor
  track, "unreadable"; cite it in PROTOCOL.md, with how to run the checker on a folder (FR-002, FR-004)
- [X] T013 Plant the changed rules in tests/oracles/q1q8/planted.cpp: unlisted, listed and always expected meta types; name, text,
  marker, note, controller, SysEx and unlisted meta on the conductor; unreadable file with a failing Q1 or Q2; zero-length drum
  note; several open notes (FR-003)
- [X] T014 Add `backlog.cap_0511.ac01_q1_q8_product_export` in tests/oracles/q1q8/product/ and register it (SC-005)
- [ ] T015 Build and run the three tests; put the old reading of Q3 and of Q6 back, see the tests fail, restore, and record it in
  quickstart.md (SC-001, SC-004, SC-005)
