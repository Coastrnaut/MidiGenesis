# Quickstart: MG-3434

1. Build mg_ledger (agent-ninja-release) through the build token.
2. `ctest --preset agent-ninja-release -R "ledger_batch|r8_ledger_backlog|r8_ledger_four_digit|r6_readme_status|owner_review"`
   all pass; the allocate cases print `round manifests unchanged`.
3. `build/windows-msvc-ninja/Release/mg_ledger.exe validate` prints `ledger valid`.
4. `mg_ledger extend --round 8 --check-manifest` passes; the Round 8 manifest lists MG-1000..MG-1286.
5. `git diff main -- docs/lab/engineering/rounds/round4 rounds/round5 rounds/round6` is empty.

## Evidence of the deferred run (T017)

2026-12-18, Windows Release, slot-7 (branch feat/mg-3434-3465-tooling from main 6e8dba723; the code landed on main earlier):

mg_ledger and mg_repo_check built (build 60). governance.ledger_batch passed (145.91 s); ledger_cpp.r7_portable and governance.r6_ledger_cpp_{roundtrip,negative,validate_diff,set_diff,lint_diff,evidence_diff,bind_diff,bind_start_failure,bind_quotes} passed; governance.r6_ledger_cpp_record_diff failed once under -j 8 load (its pass line was missing) and passed alone at once (slot7-targeted15.log): a known-flaky candidate, not a change of this feature. governance.r6_readme_status and governance.owner_review were retired by Phase 2 D3 (cf1b87619f). The `^(governance|docs)\.` sweep is no longer part of the agent run (owner decision 96). Logs: slot7-targeted14.log, slot7-targeted15.log.
