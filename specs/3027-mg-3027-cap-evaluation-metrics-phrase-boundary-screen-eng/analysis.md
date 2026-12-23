# Analysis: MG-3027 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| A1 | Coverage | MEDIUM | tasks.md CTest regex | Other tests read the normal `analyze` output and could break when `phrases` is added: `cli.r6_seam_metrics_in_analyze` (tests/r6/seams/seam_cli.cmake:82-86 refuses `"seams"` or `seam.` without --all), `cli.open_notes` (tests/cli/open_notes.cmake:13-15 refuses `note: ` on stdout), `mgl.genre.kept_and_checked` (tests/cli/mgl_genre.cmake:65-72) | Added to the regex; T012 states the `phrases` text contains no `seam.` and the key `note` prints as `"note": ` (never `note: `) |
| A2 | Non-functional | LOW | plan.md Technical Context | `boundaryCadenceLabels` also builds the seam report (src/analysis/boundary_cadence.cpp:67), so plain `analyze` now does that work every run | Plan names the cost; acceptable for a read-only view; no new limit |
| A3 | Inconsistency | LOW | plan.md vs tasks.md | plan said "CMake source list EDIT"; the analysis sources are globbed | Already fixed at tasks (plan names src/CMakeLists.txt:19-22) |
| A4 | Underspecification | LOW | tasks T008 | the join rule when the first onset at or after the boundary is far later than the boundary (a long silence) | It starts a phrase whenever the silence is at least one beat, so join = rest; stated in T008 |

Coverage: FR-001 T003/T005; FR-002 T003/T004; FR-003 T006; FR-004 T008/T009/T010; FR-005 T008/T010; FR-006 T005/T012; FR-007 T011; SC-001 T006; SC-002 T010; SC-003 T011; SC-004 T012. 7 FR + 4 SC, 13 tasks, 100%.
Constitution: no conflict. Ambiguities 1 (A4, fixed), duplications 0, critical 0.
