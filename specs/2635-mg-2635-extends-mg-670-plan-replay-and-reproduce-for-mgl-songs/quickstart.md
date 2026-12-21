# Quickstart: MG-2635

1. Build `r6_studio_reproduce` and the new `mg2635_plan_saved_by` test (build token, `--target`).
2. `ctest --preset agent-ninja-release -R "^(backlog\.r8_362\.ac01|cli\.r6_studio_reproduce_mgl)$"`.
3. Expect: head after apply names the apply version; `--revision <first>` names the import version; file source has
   no plan_saved_by.
