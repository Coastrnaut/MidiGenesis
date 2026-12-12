# Quickstart: MG-3434

1. Build mg_ledger (agent-ninja-release) through the build token.
2. `ctest --preset agent-ninja-release -R "ledger_batch|r8_ledger_backlog|r8_ledger_four_digit|r6_readme_status|owner_review"`
   all pass; the allocate cases print `round manifests unchanged`.
3. `build/windows-msvc-ninja/Release/mg_ledger.exe validate` prints `ledger valid`.
4. `mg_ledger extend --round 8 --check-manifest` passes; the Round 8 manifest lists MG-1000..MG-1286.
5. `git diff main -- docs/lab/engineering/rounds/round4 rounds/round5 rounds/round6` is empty.
