# Analysis: MG-4191 (spec, plan, tasks)

| ID | Category | Severity | Location | Summary | Applied |
|---|---|---|---|---|---|
| U1 | Underspecification | MEDIUM | tasks T001 | the readers' test names were guessed (core.r6_metamorphic_analyzers does not exist) | regex rebuilt from registered names (core.r6_mt_analyzers, core.r6_cadence_realised, cli.r6_seam_metrics_in_analyze); ctest -N first |
| C1 | Coverage | MEDIUM | FR-003, T005/T008 | the played-notes reading's detail was not tested | T008 checks the detail in both readings |
| C2 | Coverage | LOW | Clarifications (written roman), Edge Cases (bVII) | no task for a written "vi7" or for an unrelated unknown chord | T005 adds both |
| A1 | Ambiguity | LOW | T007 | the tie case's expected chord (C major) rests on reading the present code | accepted: the first run of T011 confirms it; a different winner is recorded, not tuned |

Coverage: FR-001 T003 T005; FR-002 T003 T005 T006; FR-003 T004 T005 T006 T008; FR-004 T002 T008; FR-005 T007;
FR-006 T007; FR-007 plan table, T001, T012; FR-008 T002 T003 T011. SC-001 T005; SC-002 T007; SC-003 T001 T012; SC-004
T011. Constitution: no conflict (Qt-free core, frozen definitions document not edited, no metric change).
Requirements 8 FR + 4 SC, tasks 12, coverage 100%, critical 0.
