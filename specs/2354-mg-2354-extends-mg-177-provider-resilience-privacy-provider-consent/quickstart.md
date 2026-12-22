# Quickstart: MG-2354

Prerequisite: an agent Release build of `mg_core_tests` (program `outcome_denominator_check`).

1. `ctest --preset agent-ninja-release -R "^backlog\.r8_081\.ac01$"` → planted runs of 1, 12 and 10,000 units add up
   to their denominators; the 12-unit run gives 8/1/1/1/0/1 and a kept share of 8/12; unplanned and duplicate units are
   refused with `outcome.tally_invalid`; the batch tally counts a missing item as held; mock units are listed.
2. `ctest --preset agent-ninja-release -R "^backlog\.r8_081\.ac02$"` → every possibly processed kind makes exactly 1
   call under three policies, a rate limit is repeated, the not-retried result is marked held with the hold text, the
   containment rule against MG-372 holds for every kind, and the planted revert fails.
3. Regression: `ctest -R "^(core\.provider_ops|core\.retry_policy_standalone|test_resilience|test_qnam_no_resend)$"`.
4. Governance: `ctest -R "^governance\.(interface_index|r6_test_honesty)$"`.

No provider is contacted: scripted and fault-injection providers only.
