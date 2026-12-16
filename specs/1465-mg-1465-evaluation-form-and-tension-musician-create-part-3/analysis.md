# Specification analysis (speckit-analyze), 2026-12-13

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| A1 | Consistency | MEDIUM | FR-002, Edge Cases | "First event with the start value" does not hold for a section too short for two events | Stated as an exception in the edge cases; T002 checks it |
| A2 | Underspecification | LOW | plan | Plans can be long: a curve over a long section writes at most 127 events, so no new limit is needed | None |
| A3 | Consistency | LOW | checklist | Bank select (controllers 0 and 32) is allowed; the file writer already puts it before the program at the start | None |

Coverage: FR-001 T001 T002; FR-002, FR-003 T002 T003; FR-004 to FR-006 T002 T004; FR-007 T001 T002 T005; SC-001 T002; SC-002 T005.
Requirements 7, tasks 7, coverage 100%. Constitution: no conflict. Critical issues: 0.

## Coverage of every MUST, 2026-12-13

Tests: mgl.automation.cc_exported. Written, not run.

| MUST, each half | Where in the test |
|---|---|
| FR-001 controllers with a start, with and without an end | CC 74 = 20 TO 110; CC 1 = 64; two controllers in one section |
| FR-001 wrong numbers are refused | 120, -1, 128, and the same controller twice |
| FR-002 events in the exported file, first at the start, end value inside the section, on a line | read back from the MIDI file: rise and fall |
| FR-002 the channel of the track | channel 4 of PAD |
| FR-003 no two equal values in a row | rise and fall are strict; CC 1 = 64 TO 64 is one event |
| FR-004 every section with that name | cannot occur: a second section with the same name is refused (mgl.sem.duplicate_name), shown in the test |
| FR-005 exact events stay | CC 74 = 99 AT BAR 2 replaces the event of the curve at that beat |
| FR-005 CLEAR CONTROLS clears the curve in its bars | bar 3 cleared, bar 2 stays |
| FR-006 no curve, no change | the plan without CC has no events; core.mgl_theme_follow, core.mgl_directives and core.mgl_modulate_key compare older plans with fixed hashes |
| FR-006 notes do not change | notes equal; a muted and a locked track |
| FR-007 text form and JSON form keep the curves | last block |
| SC-001, SC-002 | as FR-002 and FR-006 |

nothing missing.
