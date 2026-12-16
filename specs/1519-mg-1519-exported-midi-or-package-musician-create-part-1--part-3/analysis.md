# Specification analysis (speckit-analyze), 2026-12-13

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| A1 | Consistency | MEDIUM | FR-003, plan | Rounding after the distances are made smaller can make two notes equal | Allowed: FR-003 forbids only that the order turns round; T002 checks exactly this |
| A2 | Coverage | LOW | plan, MG-1478 | The group of an upbeat exists only when both features are in | Its check is written with whichever of the two comes second |

Coverage: FR-001 T001 T002; FR-002 to FR-004 T002 T003; FR-005 T002 T004; FR-006 T004 T005; FR-007 T001 T002 T005; SC-001 T002; SC-002 T005.
Requirements 7, tasks 7, coverage 100%. Constitution: no conflict. Critical issues: 0.

## Coverage of every MUST, 2026-12-13

Tests: backlog.cap_0172.ac03_mgl_velocity_curve_realised. Written, not run.

| MUST, each half | Where in the test |
|---|---|
| FR-001 a start and an end, 1 to 127 | VELOCITY 50 TO 100; refusals of 0, 128 and an end alone |
| FR-001 one value is the same in every bar | VELOCITY 64 |
| FR-002 each bar of each track is within one step | loop over 3 tracks and 8 bars, with and without ENERGY and TENSION |
| FR-002 exact and locked notes are not counted | the blocks exact and locked |
| FR-003 a louder note does not become softer than another | loop over all pairs of a bar |
| FR-004 starts, lengths and pitches stay | samePlaces in every bar |
| FR-005 exact notes keep their velocity | PATCH note with 127 |
| FR-005 locked notes keep their velocity | locked theme note with 11 |
| FR-006 plans without a curve stay | sections without the word; core.mgl_theme_follow, core.mgl_directives and core.mgl_modulate_key compare older plans with fixed hashes |
| FR-007 text form and JSON form keep the curve | last block |
| SC-001, SC-002 | as FR-002 and FR-006 |

nothing missing.
