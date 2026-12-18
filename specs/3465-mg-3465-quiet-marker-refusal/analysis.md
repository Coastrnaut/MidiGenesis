# Specification Analysis Report: MG-3465

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| A1 | Coverage | MEDIUM | plan.md Project Structure; tasks.md T003 | tests/gate_scope.cmake refuses at configure any governance.* name not in its lists ("every other governance/docs name is refused"); governance.gate_quiet is not added there | T003 also adds gate_quiet to MG_GATE_GOVERNANCE in tests/gate_scope.cmake (a product guard, beside gate_unknown_option) |
| A2 | Inconsistency | LOW | tasks.md T002 | T002 is marked [P] but the dependency line orders T001 -> T002 | Drop [P] |
| A3 | Underspecification | LOW | spec.md Edge Cases | "deleted between the check and the start": the gate reads the first line after seeing the file; a vanished file gives an empty note, so the refusal shows the path only | Accepted as is (same as build_token.cmake) |

**Coverage**: FR-001 T001/T002; FR-002 T001/T002; FR-003 T002; FR-004 T001/T002; FR-005 T004; FR-006 T002/T003; SC-001..SC-004 T002/T004. 100%.
**Constitution**: no issues (CMake only, tooling). **Unmapped tasks**: none.
**Metrics**: 6 FRs, 4 SCs, 4 tasks, 100% coverage, 0 critical.
**Next actions**: apply A1 and A2 to tasks.md and plan.md, then implement.
