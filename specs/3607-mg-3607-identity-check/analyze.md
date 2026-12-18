# Analyze: MG-3607 (spec set backfill, 2026-12-18)

Read-only pass over spec.md, plan.md, tasks.md, amendments 001-002, research, data model and contracts; resolutions
recorded here and in amendment 002 (spec.md stays as gated).

| ID | Category | Severity | Location | Summary | Resolution |
|---|---|---|---|---|---|
| A1 | Inconsistency | MEDIUM | spec FR-9 vs decision-128 block, code | Rules version `/1` vs `/2` | amendment 002 item 1 |
| A2 | Inconsistency | MEDIUM | spec anchors section | "seven known checks"; eight since decision 128 (denominators) | amendment 002 item 2 |
| A3 | Inconsistency | MEDIUM | spec SC-9 vs amendment 001 | "fails on the hook" vs report-only under 128; 103-s003 is a negative control | amendment 002 item 3 |
| A4 | Underspecification | LOW | spec FR-8 | holdout refusal exit 7 not in the spec | amendment 002 item 4, contracts/cli.md |
| C1 | Coverage | MEDIUM | tasks.md | No task names FR-17 (decision 127 riffs), FR-18 (quotes and doubling layers) or the decision-128 verdict change (denominators, report_only); the work landed in 3a96d2abf, 288878f71 and 64a20d4c0 | converge (traceability tasks appended after verification against the code) |

Coverage: FR-1..FR-11 map to T001-T003, T005, T006; FR-12..FR-16 to T004 and T005; FR-17, FR-18 and decision 128 see
C1. SC-1..SC-8, SC-10..SC-13 and SC-6 map to T005/T006 (core.chart_identity, mcp.chart_identity, cli.chart_identity);
SC-9 to T007 (local, amendment 001).

Constitution: no conflict (Qt-free core, offline, read only, no Python, privacy by hash).

Metrics: 18 FRs (FR-1..FR-18 without FR-5's gap: 17 numbered plus the decision-128 block), 12 SCs, 7 tasks; coverage
before converge 15 of 18 FRs; 0 critical, 0 duplication, 0 ambiguity after amendment 002.
