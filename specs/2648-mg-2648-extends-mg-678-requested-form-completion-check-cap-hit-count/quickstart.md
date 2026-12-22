# Quickstart: MG-2648

Offline only: scripted mock providers, a fake clock and planted songs. No provider is contacted.

1. Build `mg_core_tests` (through the build token, `--target mg_core_tests`).
2. Run `ctest --preset agent-ninja-release -R "^(backlog\.r8_375\.ac0[1-4]|core\.r6_(cap_hits|plan_budget_precheck|requested_form))$"`.
   Expect `budget_form_ext_check: OK` for ac01..ac04 and the three MG-678 tests unchanged.
3. Planted reversions: without the step or wait line ac01 fails; ignoring `label_match` ac02 fails; without the
   scope arrays ac03 fails; without `recordStop` ac04 fails.
4. Shapes: see contracts/budget-form-ext.md and data-model.md.
