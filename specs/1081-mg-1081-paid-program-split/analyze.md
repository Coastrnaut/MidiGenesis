# Analysis: MG-1081 (spec.md, plan.md, tasks.md)

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| I1 | Inconsistency | HIGH | tasks T005 vs spec FR-005/FR-008 | The parity check in a CTest script would start `mg_real_run` from a test (through `cmake -P`), which the feature itself forbids in spirit. | Fixed in tasks: CTest checks only configure-time facts (runner lists, target existence, install rules); the usage/spend-total parity (SC-004) runs once by hand in T014 against a temp mock ledger and is recorded in quickstart notes. SC-004 wording unchanged (still measured). |
| U1 | Underspecification | MEDIUM | T001 | Capturing `spend-total` needs a mock ledger path; the default reads LOCALAPPDATA's key-ring ledger, which agents must never touch. | Fixed in tasks: always pass `--key-ring-ledger` to a temp file created by the step; never run without it. |
| C1 | Coverage | LOW | FR-007 / freeze_tools | The frozen bin-root and freeze worktree keep `mg_qt_tests real_validation`; only future freezes hash `mg_real_run`. | By design (Edge Cases); noted for the lead. |
| D1 | Dependency | LOW | MG-1078 order | T004 edits the same main as MG-1078's gate; MG-1081 implements after MG-1078. | Phase order already 1078 -> 1081. |

Coverage: FR-001..009 and SC-001..005 each have at least one task (FR-009 via T014 build of other programs unchanged). 100%.
Constitution: no conflict (CMake only; one engineering-owned line in the experiments pipeline; no network, no provider).
Metrics: 9 FR, 5 SC, 14 tasks, coverage 100%, ambiguity 0, duplication 0, critical 0.
