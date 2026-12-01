# MG-415 speckit-analyze report (2026-11-30, read-only pass)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| C1 | Coverage | MEDIUM | FR-007 (song/scope change closes list) | Core via setScope/syncSelection; widget path relies on editor refresh | T009 asserts list closes after an undo while open |
| A1 | Ambiguity | LOW | US3 "same spot" | Data-model defines same pixel | Keep exact pixel |
| F1 | Consistency | LOW | research Decision 3 | Convention not backed by a retrieved source | Recorded as project choice |

Coverage: FR-001 T005/T006; FR-002 T005; FR-003 T005/T006; FR-004 T007/T008/T009; FR-005 T007; FR-006 T010;
FR-007 T006/T009; FR-008 T011; NFR-001 T003/T011; NFR-002 T009. SC-001 T005; SC-002 T009; SC-003 T005/T009.
Metrics: 10 requirements, 11 tasks, 100% coverage, 0 critical, 0 high.

# MG-415 speckit-converge (2026-11-30)

Converged: FR-001..FR-008, NFR-001..NFR-002, SC-001..SC-003 and US1-US3 scenarios checked against
src/pianoroll/gesture.cpp (ambiguity rule, pick API, pitchName, describeCandidate), src/gui/pianoroll_raster.*
(overlapPickList, keys, highlight, focus return), the overlap check (2,400 randomized gestures; 0 guessed notes; edits
only on explicit selections) and test_layered_roll_overlap (keyboard-only workflow). 0 findings; tasks.md unchanged.

Recorded consequences on earlier features (same commit): the MG-413 randomized gesture driver now resolves an
ambiguous press by picking (as a musician must) before dragging; the MG-414 tests' additive click on track C moved to
x 65 where C does not overlap A (at x 50 the press is now correctly ambiguous). Limitation: type-ahead in the pick list
is not implemented (entries start with "Note <id>"); no screen-reader session was run.
