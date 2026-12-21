# Quickstart: MG-2149

1. Build `mg_repo_check` (token wrapper, `--target mg_repo_check`).
2. `ctest --preset agent-ninja-release -R "^backlog\.cap_0517\."` → passes (every planted case).
3. By hand on the research file: `mg_repo_check research-records --part ledger --root .` → the evidence line, then OK.
