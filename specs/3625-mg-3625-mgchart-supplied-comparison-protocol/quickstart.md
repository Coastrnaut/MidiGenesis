# Quickstart: supplied comparison protocol (MG-3625)

Prerequisite: Release build of `mg_evidence` (agent preset `agent-ninja-release`).

1. `ctest --preset agent-ninja-release -R "^core\.experiment_contract$"` → passes (contract mode runs `f18()` on synthetic rows).
2. Read the plan reference paragraph in docs/cli/README.md (experiment section) for `when`, `groups` and `original`.
3. Run an existing plan with `midigenesis experiment plan.json --workspace out/<run>`: it is accepted unchanged and the
   result now carries `outstanding` and `groups` (empty when the plan has none).
