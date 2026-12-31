# Quickstart: MG-3444

Check `.claude/worktrees/build-tokens/QUIET` first; use the slot's build and test wrappers (CLAUDE.md slot rules).

1. Configure (a check file and a batch file were added), build target `mg_repo_check`.
2. `ctest --preset agent-ninja-release -R "^backlog\.cap_0517\.ac01_add_checker_research_ledger$"`: passes.
3. `mg_repo_check research-records --part ledger`: the OK line with the counts; under 10 s.
4. Copy the ledger to a temporary folder, change one status to `blocked`, run with `--ledger <copy>`: exit 1 and the
   item is named. Delete the copy.
