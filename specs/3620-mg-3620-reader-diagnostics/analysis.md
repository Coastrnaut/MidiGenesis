# Specification analysis: MG-3620 (backfill, 2026-12-18)

`/speckit-analyze`, read-only, over spec.md, plan.md, tasks.md, amendments/001.md and the backfilled research.md,
data-model.md, contracts/diagnostics.md and quickstart.md, checked against the code on origin/proto/1217 08098016e.
spec.md, plan.md and tasks.md were part of batch gate 20261217T051341Z and are not edited; the findings are recorded here.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| I1 | Inconsistency | LOW | spec.md FR-19; include/midigenesis/mgl/chart_check.h:24-25 | FR-19 names `mgchart-check/5` for CHART 3 checks; the code reports `/6` since MG-3695 added `chart.directive.no_effect`. The header comment says so. | None for MG-3620: a later id moved the version, with its own spec. research.md R4 and the contract name both. |
| C1 | Coverage | LOW | tasks.md T008; spec.md FR-24 | T008 names FR-20..FR-23; FR-24 (one retry with the lane's wire order for a same-tick permutation) has no task that names it. It is built (src/mgl/chart_writer.cpp:841, 1171-1207) and tested in core.chart_lossless (chart_lossless_check.cpp, the order-retry case). | None: covered by the work and the test of T008; noted so the coverage table is exact. |
| U1 | Underspecification | LOW | spec.md SC-3, SC-4, SC-6, SC-7 | The local 200-chart runs are evidence by hand, not CTest. The spec says so ("local, never committed"; only counts recorded). | None; quickstart.md now says which criteria are run by hand. |

## Coverage

| Requirement | Task(s) | Test |
|---|---|---|
| FR-1..FR-7, FR-8, FR-9 | T002, T003, T004 | core.chart_diagnose, cli.chart_diagnostics, core.chart_check |
| FR-10 | out of scope | - |
| FR-11..FR-19 | T006, T007 | core.chart_diagnose (v3 fixtures and their version-1 twins), cli.chart_diagnostics |
| FR-20..FR-23 | T008 | core.chart_lossless |
| FR-24 | T008 (by its work, see C1) | core.chart_lossless |
| FR-25..FR-29 | A001..A003 | core.chart_proposal |
| SC-1, SC-2, SC-5 | T004, T005, T007 | core.chart_diagnose, cli.chart_diagnostics |
| SC-3, SC-4 | T005, T007 | local, counts and aggregate hash only |
| SC-6, SC-7 | T008 | core.chart_lossless, cli.chart_diagnostics; local sweep |
| SC-8..SC-10 | A002, A003 | core.chart_proposal |

Constitution: no conflict. The reader, the check and the selector are in the Qt-free core; nothing is sent; no
provider; outputs are deterministic; the changed finding list carries a new rules version (Principle on recorded
outputs). The backfilled artifacts describe the built code and add no requirement.

Metrics: 29 functional requirements (1 out of scope), 10 success criteria, 9 tasks plus 4 amendment tasks; coverage 100%
of in-scope requirements (FR-24 through T008's work); ambiguities 0; duplications 0; critical 0.

Next actions: none needed before recording. No remediation edits are proposed.

## Convergence (2026-12-18)

`/speckit-converge` found the feature converged; tasks.md is unchanged. Checked:
- FR-1..FR-29 and SC-1..SC-10 against the code on 08098016e;
- every code in the contract, each defined once in src/mgl;
- the midi-export severity lines (src/cli/main.cpp:2087, 2103);
- the rules constants and the selector header;
- Qt-free sources (chart_diagnose.cpp and chart_select.cpp include no Qt).

Hand check: on funk.control_outside.fire, `studio chart check` gave `chart.control.outside` at line 8 (rules
mgchart-check/3), and midi-export printed the warning line and exited 0. No gap to report.
