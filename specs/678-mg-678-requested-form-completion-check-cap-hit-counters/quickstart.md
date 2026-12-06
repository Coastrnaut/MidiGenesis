# Quickstart (MG-678)

```text
ctest --preset agent-ninja-release -N -R "^(core\.r6_cap_hits|core\.r6_plan_budget_precheck|core\.r6_requested_form)"   # Total Tests: 3
ctest --preset agent-ninja-release -R "^(core\.r6_cap_hits|core\.r6_plan_budget_precheck|core\.r6_requested_form)" --output-on-failure
```
Contract: [contracts/budget-form.md](contracts/budget-form.md).
