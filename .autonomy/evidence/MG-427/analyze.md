# MG-427 speckit-analyze report (2026-12-01, read-only pass)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| U1 | Underspecification | MEDIUM | Edge case "(track hidden)" vs contract proposalLines | The text function has no visibility input | Add an optional `const LayerOrder*` parameter to proposalLines; T007 covers it |
| D1 | Dependency | MEDIUM | FR-005 fingerprint includes the track channel | Channel enters the scene with MG-426 (TrackItems::channel) | Implement after MG-426 in the same branch (already ordered) |
| F1 | Inconsistency | LOW | plan "bar/beat via TimeMap" vs contract signature | Time map is taken from the `names` composition | Document in the header comment |
| C1 | Coverage | LOW | SC-002 "100 cycles" | Widget-only | T009 implements it |

Coverage: FR-001 T002/T005; FR-002 T002/T006; FR-003 T002/T009; FR-004 T002/T003/T007/T009; FR-005 T002/T005/T008;
FR-006 T002/T005; FR-007 T002/T006/T007; FR-008 T002/T005/T007; FR-009 T002/T005; NFR-001 T005-T007; NFR-002 T002/T010;
NFR-003 T008/T009. SC-001..SC-005 T002/T009.
Constitution: no conflicts (Qt-free core, test-first, read-only preview, measured performance).
Metrics: 12 requirements, 10 tasks, 100% coverage, 0 critical, 0 high, 1 ambiguity, 0 duplications.

# MG-427 speckit-converge (2026-12-01)

Checked FR-001..FR-009, NFR-001..NFR-003, SC-001..SC-005, US1-US4 and edge cases against src/pianoroll/proposal.cpp
and src/gui/pianoroll_raster.* (preview API, stale rule, accessible text). U1 from analyze is resolved (proposalLines
takes an optional LayerOrder). Outcome: converged; tasks.md unchanged. Test-side defects found and fixed during
implement (fixture index after an erase; a fingerprint mutation invisible under a track lock; a widget loop that
drifted the view); production code was not changed by them.
