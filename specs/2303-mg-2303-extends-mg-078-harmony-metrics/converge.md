# Outside converge: MG-2303 (played-harmony report; melody and voicing chord-fit groups)

Date 2026-12-24. Commit fc642405e1. Batch batch-04 (outside converge, decision 446 A3, 5b).
Outcome: gaps. Gaps: 1 (the `studio harmony` command has no gate test). Convergence task T016 appended to tasks.md (Phase 8).

Entry points. Report: CLI `studio harmony --score FILE` src/cli/studio/studio_commands.cpp:239 addHarmonyCommand -> src/cli/studio/studio_harmony.cpp:47
(row) -> :16 cmdHarmony -> :19 -> H = src/analysis/harmony_report.cpp:43 harmonyReport, :94 harmonyReportJson.
Groups: CLI `studio adherence --segments` src/cli/studio/studio_adherence.cpp:77 -> A = src/analysis/adherence/adherence_instrument.cpp:369
-> A:529-587 groups (without --segments the CLI removes them, studio_adherence.cpp:82-86, MG-2592); MCP evaluation_tools.cpp:777 also calls it.
Gate tests (tier_gate, all Passed): `backlog.r8_030.ac01` .. `backlog.r8_030.ac04` (mg2303_harmony_report_check, library level),
`cli.r6_studio_adherence`, `core.metric_baseline`. `cli.r6_studio_catalog_sufficiency` (runs catalog examples) has label full: not in the gate.

| Item | Caller from entry point | Gate test | User-facing text | Gap |
|---|---|---|---|---|
| FR-001 | report chain above, H:43 | backlog.r8_030.ac01 (Passed), library only | JSON bars, declared_changes, played_changes | CLI command not tested in the gate |
| FR-002 | H:43 transitions | backlog.r8_030.ac03 (Passed), library only | - | (same gap) |
| FR-003 | H:43 agreement | backlog.r8_030.ac04 (Passed), library only | agreement_reason "no declared chords" (checked at library level) | (same gap) |
| FR-004 | groups chain above, A:529-587 | backlog.r8_030.ac02; cli.r6_studio_adherence (groups with --segments, none without) (Passed) | reasons "no melody track", "no voicing track" (checked) | none (groups shown with --segments since MG-2592; default bytes unchanged) |
| FR-005 | no registry row; metrics untouched | core.metric_baseline; backlog.r8_030.ac01 (metric equal before/after) (Passed) | - | none |
| FR-006 | offline, planted songs | backlog.r8_030.ac01..ac04 (Passed) | - | none |
| FR-007 | H:94 note | backlog.r8_030.ac01 ("not a quality judgement" checked) (Passed) | descriptive note (checked) | (same gap at CLI level) |
| SC-001 | as FR-001..FR-004 | backlog.r8_030.ac01..ac04 (Passed) | - | none |
| SC-002 | as FR-004/FR-005 | core.metric_baseline; cli.r6_studio_adherence (Passed) | - | none |
| SC-003 | 200-bar, 16-track song under 5 s | backlog.r8_030.ac01 (Passed) | - | none (1 s target is a one-time measurement) |

Gaps:
1. `studio harmony` (FR-001..FR-003, FR-007 at the entry point) is reached only through the catalog example run, which carries the full label
   and is not in the gate; the report itself is proved at library level. Task T016 adds a gated CLI test.

Notes: every original task box in tasks.md is still open although the code and tests exist (record keeping for the lead).
