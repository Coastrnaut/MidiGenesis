# Tasks: Exact retrograde for the palindrome engine (MG-3788)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/exact-retrograde.md](contracts/exact-retrograde.md)

## Phase 1: Setup

- [X] T001 Register CTest `backlog.cap_0504.ac04_exact_retrograde_palindrome` (driver `palindrome_retrograde_check`, pass text `palindrome_retrograde_check: OK`, timeout 300) in tests/generators/CMakeLists.txt
- [X] T002 [P] Add the sorted dropped-list row in tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: Foundational

- [X] T003 Declare and implement `exactRetrograde(notes, spanStart, spanEnd)` ("keeps every note with 2s + d <= span; mirrors those with 2s + d < span to span - s - d") in include/midigenesis/generators/reaction_automata.h and src/generators/engines/reaction_automata.cpp
- [X] T004 [P] Add unit "switch (0 bar-order mirror, 1 exact note retrograde)" and control effects for `ra_reversible_palindrome.exact_retrograde` in src/generators/catalog_units.inc

## Phase 3: User Story 1 - A palindrome that reads the same backwards (P1)

**Independent test**: the second half equals the mirror of the first half on 8 and 3 bars; planted mixed lengths and a centred note; default unchanged.

- [X] T005 [US1] Add parameter `exact_retrograde` ("whole number 0..1, default 0, opt-in") to `ra_reversible_palindrome` only, and apply `exactRetrograde` when it is 1, in src/generators/engines/reaction_automata.cpp
- [X] T006 [US1] Check steps (parameter listed; default and 0 equal; mirror on 8 and 3 bars; planted long-short line and centred note; refusals 2, -1, 0.5) in tests/core_standalone/palindrome_retrograde_check.cpp

## Phase 4: Polish

- [X] T007 Regenerate catalogue snapshots (metadata.json, parameter-contracts.tsv, verification-matrix.json, strategies.md) with their tools
- [X] T008 Build `mg_core_tests`; run the check and `catalog.(f10_metadata|f08_params|f09_matrix|integration)`
- [X] T009 Interface index and test-honesty governance checks

## Dependencies

T003 before T005; T005 before T006..T008. T002, T004 parallel.

## Implementation strategy

Single story; MVP is the whole feature.
