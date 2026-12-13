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
