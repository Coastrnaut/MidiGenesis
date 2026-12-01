# MG-411 speckit-analyze report (2026-11-30, read-only pass)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| C1 | Coverage | MEDIUM | spec NFR-002 / tasks | Bounded batch count (per track run) has no explicit assertion | Assert in T006 that batches per (layer, kind, style) are unique within each track run and total note batches <= tracks x styles |
| F1 | Consistency | LOW | spec FR-002 vs MG-407 contract | Batching rule changes from global to per-track run | T012 records the change in the MG-407 contract |
| U1 | Underspec | LOW | T010 | "Interior points" distance unspecified | Use points at least 2 px from every rectangle edge (plan §Design) |

Coverage: FR-001 T006/T007; FR-002 T006/T007; FR-003 T006; FR-004 T008; FR-005 T009; FR-006 T004/T008; FR-007 T010;
FR-008 T011; FR-009 T013; NFR-001 T003/T013 (core build); NFR-002 C1; NFR-003 T011. SC-001..SC-004 T006/T008/T009/T010.

Metrics: 12 requirements, 13 tasks, coverage 100% (NFR-002 partial), 0 ambiguities high, 0 duplications, 0 critical.
Constitution: no conflicts (Qt-free core, test-first, honest offscreen claim). No high-severity issue; C1 folded into T006 at implementation.

# MG-411 speckit-converge (2026-11-30)

Converged: FR-001..FR-009, NFR-001..NFR-003, SC-001..SC-004 and US1-US3 acceptance scenarios checked against
src/pianoroll/drawlist.cpp, include/midigenesis/pianoroll/drawlist.h, src/gui/pianoroll_raster.*, the multitrack check,
the committed fixture and the raster test; plan decisions (barrier, identity, pixel oracle, fixture regeneration) and
constitution II/V/VI/VII checked. 0 findings; tasks.md unchanged. Low note: `DrawnNote::contains` is a helper used by
the identity API (within contract scope). Old single-track roll (src/gui/editors.cpp) and MainWindow untouched.
