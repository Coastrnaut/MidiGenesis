# Analysis: MG-1327 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| F1 | Inconsistency | HIGH | spec.md Clarifications, research.md R4, tasks.md T006 | Windows were placed at "the 16 longest notes", but src/pianoroll/stress.cpp gives the pad track three whole-song pedal notes (start 0, duration = song end): they are the longest and share one start, so several windows would coincide and the planted notes would not anchor them. | Windows now at fixed ticks `(2k + 1) * endTick / 32`; planted note k is centred on the same tick (spec, research R4/R5, T003, T006). Fixed. |
| F2 | Inconsistency | MEDIUM | research.md R6 vs tasks.md T009 | Research said the plant removes rectangles from the product list, but `ProductFrameRenderer::list_` is private. | Research R6 now matches T009: the plant keeps its own filtered copy and returns it from `drawList()`. Fixed. |
| F3 | Coverage | MEDIUM | spec.md US2 scenario 1 | "Nothing outside the view is listed as drawn" had no requirement or task. | Clause removed: the acceptance item asks for missing crossing notes; extra rectangles are already clipped by the renderer and are not part of AC-1. Fixed. |
| F4 | Clarity | LOW | spec.md FR-001 | "planted 100,000-note song" is really 100,016 notes. | FR-001 reworded ("the 100,000-note stress song plus its 16 planted sustained notes"). Fixed. |

Coverage: FR-001 T002, T004, T005; FR-002 T007, T008; FR-003 T006, T007; FR-004 T007; FR-005 T009, T010; FR-006 T004
(target string only); FR-007 T002 (no-overlay digest unchanged), T003 (stress catalog untouched); FR-008 T011. SC-001 T005,
SC-002 T008, SC-003 T006/T008, SC-004 T009.

Constitution: no conflict (Qt-free core addition, no I/O, seeded, honest timing).

Metrics: 8 FR, 4 SC, 15 tasks, coverage 100%, 0 critical, 1 high (fixed), 2 medium (fixed), 1 low (fixed).

Mismatch for the lead: the ledger gives no test name for MG-1327; this spec uses
`backlog.cap_0041.ac01_whole_song_hatching_crossing_notes`.
