# Outside converge: MG-3375
Date: 2026-12-24. Commit: fc642405e1. Batch: batch-03 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: converged
Skill result: converged
Replaces the author's reading-only converge.md of 2026-12-23 (it stays in Git history).

Entry chains used below:
- (C) studio CLI: src/cli/studio/studio_core_host_main.cpp:55/:63 `hostMain` -> src/cli/studio/studio_commands.cpp:238
  `addAdherenceCommand` -> src/cli/studio/studio_adherence.cpp:174-179 row (schema `segments` :138, output :154/:158,
  `printsText` :178) -> `cmdAdherence` :52 -> without the flag :82-91 (report keeps its bytes) / with it :92-95
  `analysis::addChordFitSegments` and `chordFitSegmentsText` (src/analysis/chord_fit_span.cpp; walker :53, segments :156,
  count share :150, totals :119, no chord map :170, text :197-208).
- (M) MCP: src/mcp/tools/evaluation_tools.cpp:1016 tool `evaluate.adherence` (input `segments` :1015) -> `adherence`
  :749 -> refusal without plan :755-758 -> with plan `addChordFitSegments(r["instrument"], c)` (:782).
Gate tests (labels `tier_gate`, all Passed in gate 2): `evaluation.chord_fit_segments` (tests/adherence.cmake:35-38,
source tests/core_standalone/chord_fit_segments_check.cpp, runs the shipped command and MCP tool in process),
`evaluation.chord_fit_span` (tests/adherence.cmake:30, tests/core_standalone/chord_fit_span_check.cpp),
`cli.r6_studio_adherence`, `mcp.r6_evaluate_adherence`, `core.r6_adherence_planted`, `backlog.r8_359.ac02`.

| Req | Entry point and caller chain (file:line) | Reached | Gate test (labels) | Gate result | User-visible promise | Promise tested by | Gap |
|-----|------|-----|-----|-----|-----|-----|-----|
| FR-001 | (C) studio_adherence.cpp:92-95 -> chord_fit_span.cpp:53, :156 | yes | evaluation.chord_fit_segments (tier_gate) | Passed | `--segments` help (studio_adherence.cpp:138); `chord_fit.segments` schema (:154) | chord_fit_segments_check.cpp:176-187 (held E: C chord tone, G not, one bar each, track_index) | - |
| FR-002 | (C) chord_fit_span.cpp:150 count share, :197-208 text; studio_adherence.cpp:94 `text` | yes | evaluation.chord_fit_segments | Passed | text "LEAD: segments N, chord tones by count X, by time Y ..." and "outcome ..." | chord_fit_segments_check.cpp:194-196, :222-226 (0.5 and 0.888889) | - |
| FR-003 | chord_fit_span.cpp:119 one walker behind both readings | yes | evaluation.chord_fit_span | Passed | none | chord_fit_span_check.cpp:108 `sumsMatch` | - |
| FR-004 | (C) studio_adherence.cpp:82-91; (M) segments only when asked | yes | evaluation.chord_fit_segments; cli.r6_studio_adherence; mcp.r6_evaluate_adherence | Passed | output unchanged without the flag | chord_fit_segments_check.cpp:201-214 (flagged report minus new keys equals plain); cli.r6_studio_adherence golden comparison with tests/fixtures/r6_adherence; r6_evaluate_adherence_check.cpp:77-78; onset reading kept (:190) | - |
| FR-005 | (M) evaluation_tools.cpp:755-758 refusal, :782 segments | yes | evaluation.chord_fit_segments; mcp.r6_evaluate_adherence | Passed | "`segments` lists the chord fit in `instrument`, which needs a `plan` (the song's MGL plan)" | chord_fit_segments_check.cpp:243-252 (MCP equals CLI; refusal without plan); r6_evaluate_adherence_check.cpp:77-80 | - |
| FR-006 | n/a (process): no metric registry row in the change (decision 325) | n/a | - | - | none | n/a | - |
| SC-001 | as FR-001 | yes | evaluation.chord_fit_segments; evaluation.chord_fit_span | Passed | as FR-001 | chord_fit_segments_check.cpp:178-186; planted "onset only" fails at :185 | - |
| SC-002 | as FR-002 | yes | evaluation.chord_fit_segments | Passed | as FR-002 | chord_fit_segments_check.cpp:222-226; planted "count equals time" fails at :225 | - |
| SC-003 | as FR-004 | yes | cli.r6_studio_adherence; evaluation.chord_fit_segments | Passed | none | golden comparison; :212 | - |
| SC-004 | as FR-003 | yes | evaluation.chord_fit_span | Passed | none | chord_fit_span_check.cpp:108 | - |

## Gaps
None. Notes: the planted-fault patches named in tasks.md live outside the repository (MidiGenesis-tmp), so whether they
were run is not visible here; the assertions they target exist (:185, :225, and the golden comparison). The studio
window's view of segments is a split, as the spec says. tasks.md was left unchanged.
