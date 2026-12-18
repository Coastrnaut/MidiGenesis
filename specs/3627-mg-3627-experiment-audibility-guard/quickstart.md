# Quickstart: experiment audibility guard (MG-3627)

Prerequisite: Release build of `mg_evidence` (agent preset `agent-ninja-release`).

1. `ctest --preset agent-ninja-release -R "^core\.experiment_audibility_guard$"` → prints `audibility_guard_test: OK`.
2. In a local plan, bind `audibility` {setup {path, sha256}, receipts} and run `midigenesis experiment plan.json --workspace out/<run>`;
   a shortlisted choice with a new low velocity keeps its place only when every such cell is proven; otherwise
   `result.json` shows its `audibility` record with each refused cell and the choice is not recommended.
3. MG-3608's own receipts flow: `cli.audibility` and `analysis.audibility_*` tests.
