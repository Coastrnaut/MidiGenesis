# Specification analysis (speckit-analyze), 2026-12-13

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| A1 | Coverage | MEDIUM | plan, T004 | A region that is made again (transaction) and the list of motif places use the same loop; the start before the section must not be read as bar 0 of another section | T004 covers the list of places too; T003 checks the place named for the first statement |
| A2 | Coverage | LOW | T005 | The reference text for the AI also says that themes start at bar 1; that file belongs to another lane | Goes into the word list for that lane, no change here |

Coverage: FR-001 T001 T002 T003; FR-002 to FR-004 T003 T004; FR-005 T005 T006 T007; FR-006 T004 T008; FR-007 T001 T003 T008; SC-001 T003;
SC-002 T008. Requirements 7, tasks 10, coverage 100%. Constitution: no conflict. Critical issues: 0.

## Coverage of every MUST, 2026-12-13

Tests: mgl.theme.anacrusis_without_patch (A), mgl.theme.upbeat_sections (B), mgl.theme.upbeat_without_room (C). Written, not run.

| MUST, each half | Where in the test |
|---|---|
| FR-001 a theme says how long its upbeat is; notes and rests count | A: G4 as 1/4; G4 R as 1/2 |
| FR-001 a length that cannot be an upbeat is refused | A: five refusals with their text |
| FR-002 the upbeat sounds right before bar 1 | A: starts at 0 and ends at 480, also with a longer pickup |
| FR-003 the next note is on beat 1 in bar 1 and in later sections | A bar 1; B sections A, B, C, a late track and a theme of one section |
| FR-004 repeats without a gap | A: all nine places |
| FR-005 no warning about a silent pickup when the upbeat sounds | A: first check |
| FR-005 a warning when the upbeat cannot sound | C: no pickup and a short one, with the text; once per theme; not for a later or muted start |
| FR-006 plans without the word keep their notes | A: theme without PICKUP; core.mgl_theme_follow, core.mgl_directives and core.mgl_modulate_key compare older plans with fixed hashes |
| FR-007 text form and JSON form keep the upbeat | A: last block |
| SC-001, SC-002 | as FR-002, FR-003 and FR-006 |

nothing missing.
