# MG-417 speckit-analyze report (2026-11-30, read-only pass)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| U1 | Underspecification | MEDIUM | FR-006 nudge "first selected note" | Ordering of "first" not defined | Implement as the selected note with the earliest start (ties: lowest ID); state in data-model at converge |
| C1 | Coverage | LOW | FR-011 text alternatives | Only widget test covers it | T011 asserts accessible description mentions grid and preview summary |
| A1 | Ambiguity | LOW | Edge case "step under one tick" | Behaviour = coinciding positions | Covered by oracle dedup; keep |

Coverage: FR-001 T003/T005; FR-002 T004/T005; FR-003 T004/T005; FR-004 T005/T007; FR-005 T006; FR-006 T007/T008;
FR-007 T008; FR-008 T008/T011; FR-009 T009; FR-010 T009/T010/T011; FR-011 T008/T010/T011; NFR-001 T003/T012;
NFR-002 T008; NFR-003 T012. SC-001 T004; SC-002 T007; SC-003 T009/T011.
Constitution: Qt-free core, test-first, transactional edits via EditSink, honest claims - no conflicts.
Metrics: 14 requirements, 12 tasks, 100% coverage, 0 critical, 0 high, 1 ambiguity, 0 duplications.

# MG-417 speckit-converge (2026-11-30)

Checked FR-001..FR-011, NFR-001..NFR-003, SC-001..SC-003, US1-US4 scenarios and edge cases against
src/pianoroll/snap.cpp, edit.cpp (EditKind::Timing), gesture.cpp (snapped move/resize, nudgeGrid),
src/gui/pianoroll_raster.* and pianoroll_edit.* and the two tests. Findings appended as Phase 8 and implemented:
T013 (partial, MEDIUM) core checks of divisionLines (spacing >= 4 px, grid positions only, no bar/beat duplicates,
bounded, omitted flag); T014 (partial, LOW) cancelQuantize test; T015 (contradicts, LOW) plan named the widget for
the quantize API: it lives on LayeredRollEditor because quantizing needs the song (the widget only holds the scene),
and the widget exposes setQuantizePreview/clearQuantizePreview for the overlay. Recorded implementation decision
(spec Assumptions): the roll widget starts with snapping off so MG-413..MG-415 behaviour is unchanged until the host
enables snapping. Reruns pass. Limitations: no swing/groove/range; no human evaluation of snapping feel.
