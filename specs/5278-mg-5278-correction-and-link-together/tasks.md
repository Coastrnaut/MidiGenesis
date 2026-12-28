# Tasks: A correction and its link are stored together

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [contracts](contracts/correction-storing.md)

**Boxes**: left open by the author; the lead has them ticked from outside. What was done stands at the end of a line once it is there.

## Phase 1: Tests first

- [ ] T001 Register `core.mg5278_correction_link` in tests/composer_review.cmake
- [ ] T002 [US1] In tests/core_standalone/mg5278_correction_link_check.cpp: each commit of storing a correction fails once in turn, with a repeat after it; also a reported failure (FR-001, FR-002, FR-006)
- [ ] T003 [US2] In the same file: a child stored without a link, then a repeat with the same and with other words; a candidate that is no correction (FR-003, FR-004)
- [ ] T004 [US3] In the same file: a repeat of an open request; a finished one, another original, another instruction; two equal revisions, and a stop inside saving a revision (FR-005)
- [ ] T005 [US1] In tests/gui/test_inline_correction_panel.cpp: the store fails, the person presses the button again (FR-002)
- [ ] T006 Red: T002 to T005 on the unchanged program; the output is kept in red-6ce317f03b.txt (SC-001). Done: 5 of 6 cases and the panel's case red; [red-6ce317f03b.txt](red-6ce317f03b.txt). The sixth guards today's behaviour

## Phase 2: Repair

- [ ] T007 [US1] The extra write in include/midigenesis/orchestration/candidate_store.h and src/orchestration/candidates/candidate_store.cpp (FR-001)
- [ ] T008 [US1] [US2] Child and link in one commit, and the look at an existing candidate, in src/orchestration/inline_correction.cpp (FR-001, FR-003, FR-004, FR-006)
- [ ] T009 [US3] The open request in `requestCorrection`, src/orchestration/inline_correction.cpp (FR-005)
- [ ] T010 The promises in include/midigenesis/orchestration/inline_correction.h

## Phase 3: Proof

- [ ] T011 Green: T002 to T005; `core.inline_correction` and `core.revision_request` unchanged and green (FR-007, SC-001 to SC-004). Done on macOS: 6 of 6, the panel 2 of 2, both existing checks green; with T014 8 of 8; [green-macos.txt](green-macos.txt)
- [ ] T012 Core and full suites on macOS. Done: core 3224 of 3224, full 5676 of 5678, the two red ones not from this feature; [green-suites-2e084f4631.txt](green-suites-2e084f4631.txt)
- [ ] T013 Windows and Linux: the lead's gate (not possible on the Mac)
- [ ] T014 [US1] [US2] Two windows, in tests/core_standalone/mg5278_correction_link_check.cpp: the second one stores the whole correction just before the first one's last write, for a new child and for an older unlinked one (FR-006). Added after the outside reading. Done: red on `6ce317f03b`, green here

## Dependencies

T001 to T006 before T007 to T010; T007 before T008; then T011, T012.

## Strategy

All three stories in one go: they change the same two functions.
