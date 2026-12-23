# Analysis: MG-3043 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| A1 | Underspecification | MEDIUM | tasks T009 | a text search for `"coverage"` could also match other output | T009 now parses the output JSON and checks the top-level key only (no text search) |
| A2 | Consistency | LOW | spec FR-002 "song's bar count" vs `totalBars()` rounding | `totalBars()` rounds the last note's end up to a whole bar (src/core/score.cpp:38-45) | the spec's "the bar of its last note's end" matches; no change |
| A3 | Consistency | LOW | contract `about` text | must not contain `note: ` (cli.open_notes) or `seam.` (cli.r6_seam_metrics_in_analyze) | checked: neither appears |

Coverage: FR-001 T008/T009; FR-002 T003/T005; FR-003 T003/T004/T005; FR-004 T007; SC-001 T005; SC-002 T007; SC-003 T009/T010. 4 FR + 3 SC, 10 tasks, 100%.
Constitution: no conflict (Qt-free core report; CHART-read metric untouched; no registry row). Ambiguities 0, duplications 0, critical 0.
