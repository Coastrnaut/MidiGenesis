# Specification Analysis Report: MG-2072 AC-4

Run on 2026-12-12 over spec.md, plan.md and tasks.md. Fixes were made at once.

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| A1 | Underspecification | HIGH | spec FR-005 | A moved hit next to a locked hit of the same drum was not covered | The moved hit keeps its old start |
| A2 | Consistency | MEDIUM | spec US1.4 | A replay without the stored percentage would give other notes | FR-008 and T003 |

| Requirement | Tasks |
|---|---|
| FR-001 to FR-005, SC-001, SC-002 | T001, T002 |
| FR-006, SC-003 | T003, T004 |
| FR-007, FR-009 | T004, T005 |
| FR-008 | T003 |

Constitution: no conflict. Coverage 100%, critical 0. Next: implement.

## Run of its own (2026-12-13)

The first version of this feature was written directly; the Spec Kit skills ran afterwards, as amendment 001. Read against the real code.

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| B1 | Inconsistency | HIGH | FR-005, drum_feel.cpp | Three very close hits of one drum: one goes back to its place and can land under a hit that moved | A-002, A103 |
| B2 | Underspecification | MEDIUM | FR-002, FR-003 | Limits after the draw and "in proportion" had no rule | A-001, A-003, contract |
| B3 | Coverage | HIGH | FR-001, FR-003, FR-008, FR-009, edge cases | Requirements with a task but without a test | A101, A102 |

Coverage, a test for each half of every MUST (`engines.drum_feel` unless named):

| Requirement | Half | Test |
|---|---|---|
| FR-001 | own timing and velocity values per drum | was missing: `checkOwnValues` |
| FR-001 | own share per place in the bar | was missing: `checkOwnValues` |
| FR-002, A-001 | same seed, drum and place: same offset | "the same feel one bar later" |
| FR-002, A-001 | nothing else counts (another drum added) | "One more drum does not change the others" |
| FR-003 | never larger than the limit | loop over 20 seeds; `checkOwnValues` |
| FR-003, A-003 | smaller in proportion | was missing: `checkProportion` |
| FR-004 | stays in its bar, pitch, number, velocity 1 to 127 | loop over 20 seeds; the end of a bar and loud or soft hits were missing: `checkEndOfBar` |
| FR-005 | locked hits unchanged | `tight` part; `checkCloseHits` |
| FR-005, A-002 | no overlap with a locked hit, or between two others | `tight` part; very close hits were missing: `checkCloseHits` |
| A-004 | metre of the bar | was missing: `checkChangingMetre` |
| FR-006 | off by default | `cli.mgl_drum_feel_flag`, case 1; end of `drum_feel_check` |
| FR-006 | same bytes | `cli.mgl_drum_feel_flag`, case 1 (0 and no flag); other tests with fixed hashes hold the old bytes |
| FR-007 | command | `cli.mgl_drum_feel_flag` |
| FR-007 | AI tool | `test_mcp_rhythm`, `deterministic` |
| FR-008 | stored | `cli.mgl_drum_feel_flag`, case 2; end of `drum_feel_check` |
| FR-008, A-005 | reproduce uses and names it | was missing: `storedDrumFeel` in `r6_studio_branch_check` |
| FR-009 | label in the help | was missing: `cli.mgl_drum_feel_flag`, case 4 |
| FR-009 | label in the tool | provenance: `test_mcp_rhythm`; the description was missing: the same test |
| SC-001, SC-002, SC-003 | | `drum_feel_check`; `cli.mgl_drum_feel_flag` |

Constitution: no conflict. Requirements 14, all with a task; critical 0. Next: tests, then code.

## Convergence of the run of its own (2026-12-13)

FR-001 to FR-009, SC-001 to SC-003 and A-001 to A-005 read against the real code: converged, no new task. The one code change of this run
(A-002: a hit that goes back to its old start is checked again against the others until nothing goes back) is in
`src/generators/textures/drum_feel.cpp`. The 6/8 test relies on the eighth being the beat (`TimeMap::ticksPerBeat`), which holds.
The programs and the three test files compile without warnings (23:53 EST). Tests written, not run; the run is deferred to the final test run.
