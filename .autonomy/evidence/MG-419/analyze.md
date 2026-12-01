# MG-419 speckit-analyze report (2026-11-30, read-only pass)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| F1 | Inconsistency | MEDIUM | FR-004 vs MG-414/MG-417 arrows | Plain arrows nudge notes; Ctrl+arrows must be handled before the nudge path | Check Ctrl before nudging in keyPressEvent; T011 asserts Ctrl+Right changes no note |
| F2 | Consistency | LOW | Escape | Escape already cancels a drag; clearing must only happen when no gesture/pick list is active | Two-stage Escape; test both |
| U1 | Underspecification | LOW | FR-008 adoption of range notes | Which range change triggers adoption | Adopt when the range fingerprint changes and the range has notes |

Coverage: FR-001 T005/T006/T011; FR-002 T005/T006/T011; FR-003 T005/T006; FR-004 T007/T008/T009; FR-005 T007;
FR-006 T009/T011; FR-007 T010; FR-008 T010/T011; FR-009 T005/T011; NFR-001 T003/T012; NFR-002 T006; NFR-003 T012.
SC-001 T005; SC-002 T007; SC-003 T009/T011; SC-004 T011.
Constitution: Qt-free core, test-first, single shared selection - no conflicts.
Metrics: 12 requirements, 12 tasks, 100% coverage, 0 critical, 0 high, 1 ambiguity, 0 duplications.

# MG-419 speckit-converge (2026-11-30)

Checked FR-001..FR-009, NFR-001..NFR-003, SC-001..SC-004, US1-US4 and edge cases against src/pianoroll/select.cpp,
gesture.cpp (marquee/range states, Shift-click, keyboard cursor API, selectIds), src/timeline/selection.cpp (notes),
src/gui/pianoroll_raster.* (keys, lasso overlay, count label, accessible text) and pianoroll_edit.* (shared
selection publish/adopt). Findings appended as Phase 8 and implemented: T013 (partial, LOW) lasso/range overlay
asserted while dragging and removed after release; T014 (partial, LOW) cursor dropped when its note disappears.
Reruns pass. Recorded consequence: a plain press on empty space now starts a lasso after clearing (the release of a
click without movement changes nothing further), so MG-413..MG-418 tests are unchanged. Limitations: rectangle lasso
only (no polygon); no screen-reader session; the shared note set is view state (not persisted).
