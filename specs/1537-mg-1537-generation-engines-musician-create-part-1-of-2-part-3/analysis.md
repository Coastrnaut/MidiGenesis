# Specification Analysis Report: MG-1537

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| A1 | Constitution | MEDIUM | plan §V | written, not run | Recorded; T007 |
| A2 | Coverage | LOW | FR-004 retry | the retry path needs a scenario where the first solve fails | Accepted: scenario 7 exercises both passes failing; the retry itself is visible only by reading |

Coverage: FR-001..006 T001-T003; FR-007 T005. Metrics: 7 FR, 3 SC, 7 tasks, 100% coverage, 0 critical, 0 high.

## Make-up analysis (2026-12-13, /speckit-analyze run through the Skill tool)

The spec, plan, tasks and contract of MG-1537 were first written directly, beside the code, not through the Spec Kit skills; the checklist, analyze and converge steps were run afterwards on 2026-12-13 at the lead's request.

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| M1 | Conflict | MEDIUM | spec Edge Cases vs contract | "starting outside" vs "span outside" the bars | Resolved by amendment 001 (span, as built) |
| M2 | Conflict | LOW | spec Assumptions vs task T008 | MCP anchors called out of lane, then built | Superseded by amendment 001 |
| M3 | Coverage | LOW | amendment 001 anchor span | The core test plants anchors starting before and at the end of the bars, not one starting inside and ending past the last bar | Converge adds a test task |
| M4 | Coverage | LOW | amendment 001 whole-span anchor | No test covers anchors that leave no free cell | Converge adds a test task |

The anchored search writes no workspace state (MCP returns notes as a proposal), so no lock rule applies. Constitution: no conflict beyond the recorded "written, not run" deviation. Coverage: FR-001..007, SC-001..003; every requirement has a task; 0 critical, 0 high.

Converge (2026-12-13): code matches FR-001..007 and amendment 001; two test tasks appended and done (T011 anchor past the last bar, T012 anchors on every beat). Written and compiled, not run.

## Coverage by MUST half (lead rule 2026-12-13 02:17)

Tests: `backlog.cap_0180.ac03_melody_keeps_anchor_notes` (AN, tests/core_standalone/melody_anchor_check.cpp) and
`test_mcp_melody` slot `constrainedAnchors` (MCP). Written and compiled, not run.

| Requirement | Half | Test |
|---|---|---|
| FR-001 entry point | takes anchors, leap limit, stream; returns notes | AN 1 |
| FR-002 anchors | start, length, pitch, velocity unchanged | AN 1, T012 (every beat), MCP |
| | beat cells cut around an anchor | AN 1 (off-beat half-beat anchor), AN 3 (no overlap, no gap) |
| FR-003 | intervals at most the leap limit | AN 2, MCP |
| | pitches in the register | AN 2 |
| FR-004 free notes | strong beats on chord tones, else scale pitches | missing as a direct check: the single retry may relax strong beats, which the result does not show; the scale rule holds by construction (the cells allow only `scalePitches(in)`) |
| | the single retry | missing (no fixture found whose first try fails and second succeeds) |
| | free-note velocity 96 / 82 (amendment 001) | AN 7 |
| FR-005 refusals | `melody.anchor_out_of_range` (register, span, past the end) | AN 6, T011 |
| | `melody.anchor_overlap` | AN 6 |
| | `melody.anchor_invalid` | AN 6 (zero length, velocity 0 and 128, a negative leap limit) |
| | `melody.anchor_infeasible` | AN 6 |
| | nothing generated on a refusal | by construction (the result is an error, no notes) |
| FR-006 | deterministic | AN 4 |
| | search_* strategies byte-identical | `test_catalog` and the strategy goldens (unchanged files) |
| FR-007 offline, Qt-free core | | the core build and `governance.qt_free_core` |
| Amendment 001 MCP | anchors kept, leaps bounded | MCP |
| | `mcp.melody.span`, `mcp.melody.anchors_conflict` | MCP (`constrainedAnchors`) |
