# Quickstart: MG-1001
Through the token wrappers from the slot root: build mg_ledger and mg_repo_check, then
`ctest --preset agent-ninja-release -R "^governance\.(r8_|round6_migration|owner_review|r6_ledger_cpp|ledger_)"`;
regenerate `mg_ledger evidence` and `mg_ledger owner-review --write` and commit them.
