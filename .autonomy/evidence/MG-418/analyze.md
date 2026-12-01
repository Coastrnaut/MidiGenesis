# MG-418 speckit-analyze report (2026-11-30, read-only pass)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| F1 | Inconsistency | LOW | FR-005 vs existing roll keys | '=' / '-' without Ctrl change velocity (MG-414); Ctrl+=/- must take precedence | Check Ctrl first in keyPressEvent; T011 asserts velocity unchanged by Ctrl+= |
| F2 | Consistency | LOW | MG-416 keyboard wheel | Keyboard strip scrolls 3 rows per notch with its own code | Same amount as FR-003; route through WheelNavigator later if needed (no behaviour difference) |
| U1 | Underspecification | LOW | FR-005 keyboard zoom anchor | "pointer over the roll" requires a known pointer position | Use the last hover/press position when inside the widget, else the centre |

Coverage: FR-001 T005/T006; FR-002 T005/T006; FR-003 T005/T006/T010; FR-004 T007; FR-005 T010/T011; FR-006 T009/T011;
FR-007 T008/T011; FR-008 T011; FR-009 T010/T011; NFR-001 T003/T012; NFR-002 T012. SC-001 T005; SC-002 T007;
SC-003 T002/T008/T011; SC-004 T009.
Constitution: Qt-free core, test-first, honest claims (emulated scales) - no conflicts.
Metrics: 11 requirements, 12 tasks, 100% coverage, 0 critical, 0 high, 1 ambiguity, 0 duplications.

# MG-418 speckit-converge (2026-11-30)

Checked FR-001..FR-009, NFR-001..NFR-002, SC-001..SC-004, US1-US4 and edge cases against src/pianoroll/navigation.cpp,
src/gui/pianoroll_raster.* (wheelEvent, navigation keys, floored positions, zoom text) and the tests. Findings
appended as Phase 8 and implemented: T013 (partial, LOW) empty-song fit status; T014 (partial, LOW) wheel zoom during
a drag commits nothing and the drag stays one edit; T015 (partial, LOW) keyboard zoom anchors at the pointer when it
is over the roll. Reruns pass at all four scale factors. Other changes recorded: Viewport gained a defaulted
operator== (exact round-trip comparisons); LayeredRollWidget::setViewport now clamps the scroll. Limitations: display
scales are emulated by Qt offscreen (device pixel ratio verified), no physical monitor or high-resolution wheel was
used; no smooth zoom or pinch.
