# MG-430 speckit-analyze report (2026-12-01, read-only pass; bound feature MG-430 at the time of the pass)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| U1 | Underspecification | MEDIUM | FR-004 vs MG-426/MG-427 additions | The roll now appends drum-name labels, proposal overlays, guides and playhead after buildDrawList | Cache only the background+grid prefix produced by buildDrawList; everything appended later stays per frame (plan already says so) |
| F1 | Inconsistency | LOW | SC-003 lists raster paint "from MG-429's benchmark" | MG-429 tool is implemented before MG-430 in this branch, fine; if MG-429 slips, the paint number is reported as not measured | Keep order MG-429 before MG-430 |
| C1 | Coverage | LOW | Edge "stacked duplicates" | Not named in T003 | T003 adds duplicate stacks to the fixture views |
| A1 | Assumption | LOW | Reference host undesignated | Owner item | Already in clarifications and tasks real-validation |

Coverage: FR-001 T003/T005; FR-002 T003/T006; FR-003 T003/T005-T007; FR-004 T003/T007; FR-005 T002; FR-006 T003/T009;
FR-007 T008. NFR-001 T005-T007; NFR-002 T003/T007; NFR-003 T009. SC-001..SC-005 T003/T008/T009.
Constitution: no conflicts.
Metrics: 10 requirements, 9 tasks, 100% coverage, 0 critical, 0 high, 0 ambiguity after clarifications, 0 duplications.

# MG-430 speckit-converge (2026-12-01)

Checked FR-001..FR-007, NFR-001..NFR-003, SC-001..SC-005 against src/pianoroll/scene.cpp, drawlist.cpp,
render_cache.cpp, stress.cpp, src/gui/pianoroll_raster.* and the tests. Findings appended and completed: T010 (pitch
bands replace block pitch spans, which do not prune start-sorted blocks), T011 (SC-002 bound revised: 5% was below the
view's own 5.1% share of the song's time; measured max 5.67% examined, 1.28x the notes found), T012 (design-target
comparison recorded; dense full-frame raster paint p95 misses 16.7 ms on this host). Outcome after the appended tasks:
converged. Reference host designation remains an owner item.
