# Analysis: MG-3729 (spec, plan, tasks)

| ID | Category | Severity | Location | Summary | Action |
|----|----------|----------|----------|---------|--------|
| C1 | Coverage | LOW | FR-013 | Self-check unchanged: no own task; the MG-3714/3728 cases in T014 cover it | none |
| F1 | Consistency | LOW | FR-008 vs Clarifications | `name=` only on primary lanes; FR-009 and the clarification agree | none |
| U1 | Underspecification | LOW | FR-012 | Superseded 2026-12-19 (b): FR-012 now covers every section of a MAP chart with a song-end bound | none |

Coverage: FR-001..FR-006 T006; FR-007 T008; FR-008 T002-T004; FR-009, FR-010 T010; FR-011 T012; FR-012 T005;
FR-013, FR-014 T006-T014. SC-001 T007; SC-002 T009; SC-003 T011; SC-004 T013; SC-005 T014.
Constitution: no conflict. Metrics: 14 FR, 5 SC, 14 tasks, 100% coverage, 0 ambiguity, 0 duplication, 0 critical.

## Amendment 2026-12-19 (b) (marker-exact sections)

| ID | Category | Severity | Location | Summary | Action |
|----|----------|----------|----------|---------|--------|
| A2 | Ambiguity | LOW | FR-003, FR-014 | notes_cross_section counts notes, not crossings: a note across two starts counts once ("each such note") | none; tests plant one crossing per note |
| C2 | Coverage | LOW | T018 | docs/cli/README.md lists only refusal codes, not report diagnostics; T018 adds one sentence on markers -> SECTIONs instead of a code list | none |
| F2 | Consistency | LOW | FR-011 vs US4 | Bars covering a marker past the last note can add a bar without notes; US4 files have no such marker, so US4 holds | none |
| F3 | Consistency | LOW | data-model.md | `markers_dropped` named only as no longer emitted; spec, contract and tasks use markers_merged | none |

Coverage: FR-002, FR-003, FR-011, FR-014 T016-T017; FR-012 T015, T017; SC-006 and US1 scenarios 4-5 T017; T018 docs;
T019 build and tests. Constitution: no conflict (Qt-free core, planted fixtures only, deterministic order).
Metrics (amendment): 5 FR touched, 1 SC added, 5 tasks, 100% coverage, 1 low ambiguity, 0 duplication, 0 critical.
