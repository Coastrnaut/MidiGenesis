# Specification Analysis Report: MG-1536

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| A1 | Coverage | MEDIUM | AC-2 vs FR-003 | AC-2 lists tempo map, pedal and controllers; no ex_* strategy produces them, so shaping cannot | Stated in Clarifications and Assumptions; follow-up requested |
| A2 | Constitution | MEDIUM | plan §V | written, not run | Recorded; T007 |

Coverage: FR-001..005 T001-T003; FR-006 T002 (untouched path) and the existing MG-248 test; FR-007 T005.
Metrics: 7 FR, 3 SC, 7 tasks, coverage 100%, 0 critical, 0 high.

## Make-up analysis (2026-12-13, /speckit-analyze run through the Skill tool)

The spec, plan, tasks and contract of MG-1536 were first written directly, beside the code, not through the Spec Kit skills; the checklist, analyze and converge steps were run afterwards on 2026-12-13 at the lead's request.

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| M1 | Constitution | CRITICAL | `midigenesis shape` (task T009) vs constitution "Locks, scope and stale revision checks MUST precede every mutation" | The command writes a shaped track and a tempo map without checking track, note or section locks | Amendment 001 FR-008; converge adds the code and test tasks |
| M2 | Conflict | MEDIUM | spec Assumptions and Clarification Q1 vs the 2026-12-12 amendment | Say tempo map, pedal and controllers are not produced and the command is out of lane; the amendment produces them | Superseded by amendment 001 |
| M3 | Underspecification | LOW | amendment (MIDI input) | "this needs a project" left open whether MIDI input with controls is refused | Amendment 001: allowed, guard on projects only, with a note; converge adds the note task |
| M4 | Coverage | LOW | contract | Covers `shapeExpression` only; `expressionControls` and the command's codes live in the amendment | Accepted; the amendment is the contract for them |

MCP `generator.run` with `shape_notes` shapes given notes and returns them without changing the workspace, so M1 applies to the CLI command only. Coverage: FR-001..007 plus FR-008 (new), SC-001..004; FR-008 has no task yet (converge). 1 critical, 0 high.

Converge (2026-12-13): FR-001..007 met; FR-008 (locks) and the MIDI note were missing. Tasks T011-T013 appended and implemented: `cmdShape` refuses a locked track and a tempo map with a locked section, keeps locked notes, and notes the missing run record on MIDI input; `cli.shape_expression` part 6 (written, not run; the script's syntax and its three locked copies were checked with a stand-in executable, no product run).

## Coverage by MUST half (lead rule 2026-12-13 02:17)

Tests: `backlog.cap_0180.ac02_expression_shapes_existing_notes` (EX, tests/core_standalone/expression_shaping_check.cpp),
`cli.shape_expression` (SH), `test_mcp_generators` slot `shapeNotesWithControls` (MCP). Written and compiled, not run.

| Requirement | Half | Test |
|---|---|---|
| FR-001 entry point | six ids shape given notes, in the order given | EX 1 (all six) |
| FR-002 | no pitch change | EX 1, SH 1, MCP |
| | no note added or removed | EX 1, MCP (8 in, 8 out) |
| | positive durations | EX 2 |
| FR-003 each strategy's rule | phrase crescendo velocity by phrase position | EX 7 |
| | accent shaping 60 + 12 per metric step (+12 on a peak) | EX 7 |
| | articulation: legato kept / staccato halved, by bar from the end | EX 7 |
| | ritardando only in the cadence bar | EX 7 (bars 1-3 untouched), EX 5 |
| | rubato keeps bar-line notes in place | EX 7; bar length in seconds: EX 5 |
| | ensemble timing: shared deviations, ends kept, no added voice | EX 7, EX 1 (count) |
| FR-004 | deterministic | EX 4, SH 2 |
| FR-005 refusals | `expr.outside_window` | EX refusals |
| | `expr.infeasible` | EX 7 (zero bars); fewer than two beats per bar: missing (no meter in the fixtures has one beat) |
| | `expr.unknown_strategy` | EX refusals |
| FR-006 generating ex_* strategies byte-identical | | `test_catalog` and the strategy goldens (unchanged files) |
| FR-007 offline, Qt-free core | | the core build and `governance.qt_free_core` |
| FR-008 (amendment 002) locks | locked track refused | SH 6 |
| | locked notes and notes in a locked section kept | SH 6, SH 7 |
| | tempo map, pedal, CC11 refused with a locked section | SH 6 (tempo map), SH 7 (pedal, expression) |
| | final lock check incl. region locks | SH 7 (region lock) |
| Amendment 2026-12-12 controls | tempo map: song tempo times factor, written at the song's changes, restored at the end | EX 5, EX 6 |
| | no double timing with the tempo map | EX 6 (keepTiming) |
| | pedal at chord onsets, up at the end; CC11 on beats, 1..127, no repeat | EX 5 |
| | second run refused (`shape.already_shaped`) | SH 4 |
| | MCP `shape_notes`: ex_* only; `controls` need notes | MCP |
| | everything off unless asked | EX 5 (no option, nothing), MCP (plain run has no controls) |
