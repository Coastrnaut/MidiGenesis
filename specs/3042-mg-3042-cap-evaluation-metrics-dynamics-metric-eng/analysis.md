# Analysis: MG-3042 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| A1 | Underspecification | MEDIUM | tasks T004 | "value in force at the end of each bar" had no tick rule | T004 now: the last event of that controller with tick < `barToTick(bar + 1)` |
| A2 | Coverage | MEDIUM | tasks T011 / PF-2 | PF-2 must differ from the real count to be a real fault | T007's song gives the merged count > 0 (60 then 110 at each drum hit) while the real piano count is 0; stated in T011 |
| A3 | Consistency | LOW | spec SC-005 vs FR-001 | the normal output gains `dynamics`; only `--all` and metric values stay byte-identical | wording already says so; the consumer tests of the normal output are in the regex (cli.open_notes, cli.r6_seam_metrics_in_analyze, mgl.genre.kept_and_checked) |
| A4 | Consistency | LOW | contract `about` text | must not contain `note: ` (cli.open_notes) or `seam.` (cli.r6_seam_metrics_in_analyze) | checked: neither appears |

Coverage: FR-001 T013/T014; FR-002 T004/T005; FR-003 T003/T004/T005; FR-004 T006/T007; FR-005 T008/T009; FR-006 T011; SC-001 T005; SC-002 T007; SC-003 T009; SC-004 T011; SC-005 T014/T015. 6 FR + 5 SC, 15 tasks, 100%.
Constitution: no conflict (Qt-free core report; no registry or metric change; CHART-read metrics untouched). Ambiguities 0 after A1, duplications 0, critical 0.
