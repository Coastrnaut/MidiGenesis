# Tasks: Proposal screen shows why a candidate cannot be applied (MG-3012)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/apply-answer.md
**Tests**: requested by the spec (FR-005).

## Phase 1: Setup

- [X] T001 Declare `Status CandidateStore::check(id, current, currentToken) const` in include/midigenesis/generators/candidate_record.h and `struct ApplyAnswer{applicable, code, reason}` plus `Result<ApplyAnswer> CandidateFlow::applyCheck(id, actor)` in include/midigenesis/orchestration/candidate_flow.h

## Phase 2: Foundational

- [X] T002 Move reserve's checks (unknown, altered, applied, reserved, sibling_approved, stale) into `CandidateStore::check`; `reserve` calls it first and then holds the candidate; codes and messages unchanged, in src/generators/candidate_record.cpp

## Phase 3: User Story 1 - The reason before pressing Apply (P1)

**Independent test**: each planted case answers its code and a non-empty reason; 0 versions, events, approvals or reservations added; Apply refuses with the same code.

- [X] T003 [US1] Implement `applyCheck`: reload, unknown, legacy, orphan, chart patch recheck, then `store_.check` against the branch head, in Apply's order; "code (string, empty when applicable)" and "reason (string, empty when applicable; non-empty plain words otherwise)"; writes nothing, in src/orchestration/candidates/candidate_flow.cpp
- [X] T004 [US1] Test stale, sibling_approved, applied, unknown (and asking twice) answers, nothing stored (head token, event count, candidate state), Apply refuses with the same code; an applicable candidate answers yes, stays open, then applies once, in tests/core_standalone/mg3012_apply_answer.cpp

## Phase 4: User Story 2 - Only the person applies (P2)

- [X] T005 [US2] `applyCheck` answers `candidate.person_only` for an agent or system actor before anything else, in src/orchestration/candidates/candidate_flow.cpp
- [X] T006 [US2] Test the agent answer and that nothing is stored, in tests/core_standalone/mg3012_apply_answer.cpp

## Phase 5: Polish

- [X] T007 Register `backlog.mg3012.ac01_reason_shown_nothing_applied` in tests/core/CMakeLists.txt and add its row to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [X] T008 Build, run `^backlog\.mg3012\.` and the existing candidate flow/store tests, plant the fault (applyCheck skips the song-changed check), record the split (studio proposal window, slot 8)

## Dependencies

T001 -> T002 -> T003 -> T004; T005 -> T006 (same files as US1, so sequential); T007-T008 last.

## Implementation Strategy

MVP is US1; US2 is a one-line actor rule plus its test.

## Implementation notes (2026-12-22)

- T008: `^backlog\.mg3012\.` and `core.candidate_flow` pass. Planted fault (applyCheck skips the store's checks,
  the song-changed check among them) fails ac01 at the `candidate.applied` answer; restored and rebuilt.
- Analysis E1: legacy, orphan, altered, reserved and the chart patch codes share Apply's code path (one check list:
  `CandidateStore::check` is called by reserve and by applyCheck); they stay covered by core.candidate_flow and the
  chart patch tests.
- Split (follow-up id): the studio proposal window shows the answer next to Apply (slot 8).

## Phase 6: Convergence

- [X] T009 Factor the flow-level checks (person_only, re-read, unknown, legacy, orphan, chart patch recheck) into one private helper of CandidateFlow in src/orchestration/candidates/candidate_flow.cpp that both `apply` and `applyCheck` call, so the two cannot drift per FR-004 (partial)
