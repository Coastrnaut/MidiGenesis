# Quickstart (MG-674)

```text
ctest --preset agent-ninja-release -N -R "^(core\.r6_recheck_gate|core\.r6_plan_brief_conflict|core\.r6_plan_brief_scripted_approval)"   # Total Tests: 3
ctest --preset agent-ninja-release -R "^(core\.r6_recheck_gate|core\.r6_plan_brief_conflict|core\.r6_plan_brief_scripted_approval)" --output-on-failure
```
Expected: each prints its cases and `<program>: OK`. Contract: [contracts/recheck-and-decisions.md](contracts/recheck-and-decisions.md).
