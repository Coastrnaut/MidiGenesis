# MG-416 speckit-analyze report (2026-11-30, read-only pass)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| A1 | Ambiguity | LOW | FR-007 "pointer leaving the 0..127 key area" | Horizontal exit from the strip while pressed not named explicitly | Implementation treats x outside the strip like out of range (stop); T011 asserts it |
| C1 | Coverage | LOW | Edge case "convention change while sounding" | Not in a named task | Covered by T011 middle-C test (label only, no audition event) |
| F1 | Consistency | LOW | SC-002 5,000 vs T007 6,000 events | Task exceeds the floor | Keep |

Coverage: FR-001 T005/T006/T011; FR-002 T005/T009; FR-003 T004/T005/T006; FR-004 T005; FR-005 T010/T011; FR-006 T007/T008/T009;
FR-007 T007/T009/T011; FR-008 T010/T011; FR-009 T010/T011; FR-010 T007/T011; FR-011 T011; NFR-001 T003/T012;
NFR-002 T005 (visible rows only); NFR-003 T012. SC-001 T004; SC-002 T007; SC-003 T005; SC-004 T011.
Constitution: Qt-free core, test-first, offline, honest claims - no conflicts.
Metrics: 14 requirements, 12 tasks, 100% coverage, 0 critical, 0 high, 1 ambiguity, 0 duplications.

# MG-416 speckit-converge (2026-11-30)

Checked FR-001..FR-011, NFR-001..NFR-003, SC-001..SC-004, US1-US3 scenarios and edge cases against
src/pianoroll/keyboard.cpp, src/gui/pianoroll_keyboard.*, the LayeredRollWidget viewportChanged signal, the keyboard
check (labels, 3,072 layouts, 6,500-event audition driver), the independent oracle (768 values, 0 mismatches) and
test_layered_roll_keyboard. 1 finding (partial, LOW): no test for changing the middle-C label while a note sounds ->
appended T013 (Phase 7: Convergence), implemented in test_layered_roll_keyboard and rerun (pass). Plan note: "leave
event while pressed" (T009) is realised as "pointer outside the strip during a press stops the note" in
mouseMoveEvent (mouse is grabbed during a press, so Qt sends moves rather than a leave event).
Limitations: no audible output (seam until MG-520), no screen-reader session.
