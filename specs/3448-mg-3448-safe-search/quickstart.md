# Quickstart: MG-3448

Check `.claude/worktrees/build-tokens/QUIET` first; use the slot's build and test wrappers (CLAUDE.md slot rules).

1. Build target `mg_repo_check` (re-run configure first: a check file was added).
2. `ctest --preset agent-ninja-release -R "^governance\.(repo_search_selftest|r6_repo_check_batch_parity|r6_repo_check_helpers)$"`:
   all pass.
3. `mg_repo_check search --text "mg_add_repo_check(" --under tests`: lists files under `tests/repo_check/batches`, and the
   summary names more than 0 files.
4. `mg_repo_check search --text "no such text 3448" --under docs`: `no match in <n> files`, exit 1.

5. Time step 4 without `--under`: under 60 s (SC-003).

Never try the refusal on a real holdout path; the self-test covers it with planted trees. Never open or print a real key
file either; the planted ones have made-up content.

## Evidence of the deferred run (T006)

2026-12-18, Windows Release, slot-7 (branch feat/mg-3434-3465-tooling from main 6e8dba723; the code landed on main earlier):

Step 1: mg_repo_check built (build 60). Step 2: governance.repo_search_selftest (2.03 s) and governance.r6_repo_check_helpers (57.48 s) passed; governance.r6_repo_check_batch_parity was retired by Phase 2 D3 (cf1b87619f). Step 3: `search --text "mg_add_repo_check(" --under tests` lists files under tests/repo_check/batches, `148 matches in 8919 files`. Step 4: `no match in 652 files`, exit 1. Step 5: the same search over the whole repository took 15 s (under 60 s, SC-003); 73 holdout paths not searched. The `^(governance|docs)\.` sweep is no longer part of the agent run (owner decision 96).
