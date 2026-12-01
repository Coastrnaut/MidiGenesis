# MG-420 speckit-analyze report (2026-11-30, read-only pass)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| F1 | Inconsistency | MEDIUM | FR-008 Ctrl+Enter vs MG-414 Enter | Plain Enter confirms the multi-track scope; Ctrl+Enter must be checked first | Handle Ctrl+Enter before Enter; T011 asserts Enter still confirms |
| U1 | Underspecification | LOW | FR-004 "last selected" | Which selection event updates the default | Any press that selects a single note and any drawn note |
| C1 | Coverage | LOW | Edge "end of tick domain" | Only core-tested | Core test T007 covers kMaxTick clamp |

Coverage: FR-001 T003/T010/T011; FR-002 T005/T006; FR-003 T007; FR-004 T009; FR-005 T005/T007/T011; FR-006 T008/T011;
FR-007 T005/T006; FR-008 T009/T010/T011; NFR-001 T003/T012; NFR-002 T012. SC-001 T007; SC-002 T008; SC-003 T005/T011.
Constitution: Qt-free core, test-first, single edit path with lock re-check - no conflicts.
Metrics: 10 requirements, 12 tasks, 100% coverage, 0 critical, 0 high, 1 ambiguity, 0 duplications.

# MG-420 speckit-converge (2026-11-30)

Checked FR-001..FR-008, NFR-001..NFR-002, SC-001..SC-003, US1-US4 and edge cases against src/pianoroll/edit.cpp
(EditKind::Create), gesture.cpp (draw tool, defaults, createAtCursor), src/gui/pianoroll_raster.* (B, Ctrl+Enter,
preview, mode text) and pianoroll_edit.cpp (draw track = active layer). Findings appended as Phase 8 and implemented:
T013 (partial, LOW) Ctrl+Enter without a cursor and on a locked track; T014 (partial, LOW) hidden / non-editable
active track refusals. Reruns pass. Note: MG-327 (workspace document bridge) landed on main after this branch point;
the roll still submits through LayeredRollEditor -> StudioDocument::apply, which the bridge makes the durable path.
Limitations: one note per gesture (no pencil strokes); no human evaluation.
