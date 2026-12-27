# Outside converge: MG-2563 (interaction latency report v3, extends MG-545)

Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-04 (outside converge, decision 446 A3, 5b)
Outcome: gaps · Gaps: 11

Scope note: this is an evidence tool (benchmark tests/tools/interaction_latency_bench.cpp plus the checker
tools/repo_check/checks/interaction_latency.cpp, run by `mg_repo_check interaction-latency`); by the plan, product code is
unchanged, so no CLI command, MCP tool or studio action calls it. The rows below judge the tool against the spec; the
product path it is meant to measure (the Editor window command `actionOpenEditorWindow`, src/gui/studio_shell.cpp) is
named where relevant. Only the 2563a checker half is built: the checker knows `mg.interaction.latency.v3`
(interaction_latency.cpp:41-107) with six v3 fixtures (tests/fixtures/perf/interaction_latency_v3_*.json, self-test
table :227-232), but the bench still writes `mg.interaction.latency.v2` (bench:356) with no zoom, kind, backends,
undock/redock or parity, and `backlog.r8_290.ac01` / `ac02` are not registered (absent from ctest-fc64-names.tsv).

C = perf.interaction_latency_checker (tests/repo_check/batches/r6-276.cmake:26, selftest cases=30; tier_gate; Passed).
S = perf.interaction_latency_smoke (tier_gate; Passed; still v2).

| Item | Caller from entry point | Gate test | User-facing text | Gap |
|---|---|---|---|---|
| FR-001 zoom row per case | not reached; bench has no zoom interaction (bench:185 fixed zoom only) | none (backlog.r8_290.ac01 not registered) | none | missing in bench |
| FR-002 no-effect zoom samples excluded | not reached; no no_effect in bench | none | none | missing |
| FR-003 feedback vs durable rows | checker kindOf interaction_latency.cpp:42, :68; bench writes no `kind` | C (fixture v3_merged_commit) | checker message "kind must be ... (feedback and durable time are separate rows)", checked by C pass count only | partial (writer) |
| FR-004 checker refuses merged / durable verdict | checker interaction_latency.cpp:68-69 | C (v3_merged_commit, v3_verdict_on_durable refused) | checker error text; refusal checked, wording not | none |
| FR-005 undock/redock per backend | checker :51-61 only; bench never triggers actionOpenEditorWindow | C (v3_backend_missing) | none | missing in bench |
| FR-006 hit-test parity | checker :84-95 only; bench has no parity block | C (v3_parity_mismatch) | "parity: N of M probes match" (checker), not checked by text | missing in bench |
| FR-007 schema v3, v1/v2 still pass | checker :107 accepts v3; v1/v2 records still pass | C; perf.interaction_latency_record, perf.interaction_latency_fix_record (tier_gate; Passed) | none | partial: report never written as v3 |
| FR-008 real events through dispatch | existing v2 bench (real QMouseEvents, bench:3) | S | none | none (for the rows that exist) |
| FR-009 offline, temp workspace, offscreen smoke | existing v2 bench | S | none | none |
| SC-001 every case has a zoom row | not reached | none | none | missing |
| SC-002 0 durable verdicts; both rows per edit | checker only | C (fixtures) | none | partial: no real v3 report |
| SC-003 every backend measured or reasoned | checker only | C (fixture) | none | missing in bench |
| SC-004 parity 100% with two backends | not reached | none | none | missing |
| SC-005 planted faults fail the smoke check | fixture plants PF-1..PF-4 refused by C; no --plant-parity-offset, no ac01/ac02 smoke | C | none | partial |

Gaps
1. Bench (2563a writer half and all of 2563b) not built: zoom row, no_effect, kind, schema v3, backends[], undock/redock,
   parity, --plant-parity-offset (tasks T004, T006-T010 open).
2. backlog.r8_290.ac01 and backlog.r8_290.ac02 not registered, so no gate test runs a v3 report (T005, T012).
3. No product entry point by design (evidence tool); the studio path it should time is never driven.
Convergence tasks appended to tasks.md (Phase 7).
