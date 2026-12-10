# Analysis: MG-1101 (spec.md, plan.md, tasks.md)

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| U1 | Underspecification | MEDIUM | research R1, FR-002 | Whether the Claude Messages API accepts a history with tool blocks and no tool list is not verified in this repo; if it refuses, every final turn is an invalid outcome (safe, but no value). | Safe by FR-005 (provider failure = invalid, no retry). Open item for the lead: check the official API documentation before the paid route enables the option; `tool_choice: none` with the tool list kept is the fallback design (needs a spec change). |
| I1 | Inconsistency risk | MEDIUM | T014 studio_roles.cpp | Turning the option on in studio role tasks changes `studio role` results at the limit (an extra mock call); any golden of that command would change. | T015 runs the studio/role tests; a golden change is updated in the same commit with a note, never silently. |
| C1 | Coverage | LOW | SC-005 | "Recorded fixtures unchanged" relies on e34/e36 callers leaving the option off. | Covered by T001 baseline and T015 rerun. |
| D1 | Dependency | LOW | MG-1079 | The reserve is exercised through a journal stub; the real budget journal path is MG-1079's. | Integration covered once MG-1079 lands (implementation order 1078 -> 1079 -> 1080, 1081, 1101). |

Coverage: FR-001..011 and SC-001..005 each map to at least one task (FR-010 T003/T015, FR-011 all test tasks). 100%.
Constitution: Qt-free core kept (mg_ai, mg_core_tests); one bounded request, reserved and journaled; no fallback; no
provider contact in tests. No conflict.
Metrics: 11 FR, 5 SC, 15 tasks, coverage 100%, ambiguity 0, duplication 0, critical 0.
