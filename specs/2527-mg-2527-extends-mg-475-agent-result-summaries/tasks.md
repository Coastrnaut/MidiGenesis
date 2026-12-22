# Tasks: Bar comment markers and earlier decisions in the result summary (MG-2527)

**Input**: Design documents from `specs/2527-mg-2527-extends-mg-475-agent-result-summaries/`
**Tests**: requested by the acceptance (backlog.r8_254.ac01, ac02 with planted faults).

## Phase 1: Setup

- [X] T001 Write RESUME.md in specs/2527-mg-2527-extends-mg-475-agent-result-summaries/RESUME.md (done, next step, commands)

## Phase 2: Foundational

- [X] T002 Add `EarlierDecision`, the OutputLine fields `note`, `bars`, `earlier`, `supersedes`, `supersededDecision` and `barMarkers(std::string_view)` to include/midigenesis/orchestration/result_summaries.h per contracts/summary-context.md

## Phase 3: User Story 1 - bar comments stay in the summary (P1)

**Independent test**: backlog.r8_254.ac01 passes; its planted variant fails.

- [X] T003 [US1] Implement `barMarkers` in src/orchestration/result_summaries.cpp: "bar"/"bars" at a word boundary, any case, one space, digits, optional "-" digits; "N >= 1; range N-M needs N <= M and M - N < 64; otherwise not listed"; ascending, unique
- [X] T004 [US1] In `buildResultSummary` read `candidateAnnotation` per candidate; set `note` and `bars` only for a non-empty note; a read error adds the note "task <key>: an annotation could not be read (<code>)" in src/orchestration/result_summaries.cpp
- [X] T005 [US1] Append ` Person's note: "<note>" (bars a, b).` in `OutputLine::text()` only when a note exists in src/orchestration/result_summaries.cpp
- [X] T006 [US1] Check program modes `bars` and `bars-planted` (annotation dropped) in tests/core_standalone/result_summary_context_check.cpp: verbatim note, bar oracle 5,6,7,8,9, cleared annotation shows nothing, unannotated line equals the MG-475 text, record and event counts unchanged

## Phase 4: User Story 2 - earlier decisions on the same take (P1)

**Independent test**: backlog.r8_254.ac02 passes; its planted variant fails.

- [X] T007 [US2] Keep every patch decision per candidate in storage order; newest decides the outcome, the rest fill `earlier` ("no reason recorded" for empty) in src/orchestration/result_summaries.cpp
- [X] T008 [US2] Invert the task's rebase map: a successor line gets `supersedes` and the original's newest decision in src/orchestration/result_summaries.cpp
- [X] T009 [US2] Append ` Earlier decision: <choice> at <time> - reason: <r>.` per earlier decision and ` Supersedes candidate <hash> (<choice> - reason: <r>).` in `OutputLine::text()` in src/orchestration/result_summaries.cpp
- [X] T010 [US2] Check program modes `decisions` and `decisions-planted` (only the newest decision) in tests/core_standalone/result_summary_context_check.cpp: reject-then-approve take, rejected original rebased into a successor, single-decision line equals MG-475 text, outcomes and counts unchanged

## Phase 5: Polish

- [X] T011 Register backlog.r8_254.ac01, ac01_planted, ac02, ac02_planted (planted WILL_FAIL) in tests/agent_insight.cmake and add four rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [X] T012 Build mg_core_tests through the build token and run `-R "^(backlog\.r8_254\.|.*result_summar)"` plus `^governance\.(interface_index|r6_test_honesty)$`; record results in RESUME.md

## Dependencies

T002 before all; US1 (T003-T006) and US2 (T007-T010) share result_summaries.cpp, so run sequentially; T011-T012 last.

## Parallel example

T006 and T010 extend the same new test file; none of the tasks run in parallel.

## Implementation strategy

MVP is US1; US2 follows in the same unit; one build at the end.

## Phase 6: Convergence

- [X] T013 Cover the damaged-annotation note in tests/core_standalone/result_summary_context_check.cpp (bars mode: an unreadable annotation record yields the summary note "an annotation could not be read (orch.annotation.record)" and the summary still builds) per FR-007 (partial)
