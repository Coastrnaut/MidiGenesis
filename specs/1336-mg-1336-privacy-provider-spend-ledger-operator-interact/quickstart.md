# Quickstart: Operator spend reconciliation (MG-1336)

Agent-run validation (planted inputs only; no provider, no paid lane):

1. Build `mg_evidence` and `mg_evidence_spend_reconcile_test` through the build token
   (`--target mg_evidence mg_evidence_spend_reconcile_test`).
2. Run `ctest --preset agent-ninja-release -R "^(backlog\.cap_0050\.|evidence\.spend_reconcile_cli$)"` through the test
   token. Expected: 5 tests pass; each acceptance test prints its planted reconciler as caught.
3. Rerun check: `cli.cmake` runs the command twice on `fixtures/` and compares the two reports byte for byte.

Operator use after a paid lane (person-run, never an agent): read the lane totals on the provider's own usage page, type
them into a `mg.spend_provider_total/1` file, then run the command of [contracts/spend-reconcile.md](contracts/spend-reconcile.md)
on the lane's journal, usage file, tariff, registered policy and manifest. Exit 0 means every lane reconciles.
