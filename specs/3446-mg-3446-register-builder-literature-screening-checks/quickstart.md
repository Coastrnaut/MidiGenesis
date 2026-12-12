# Quickstart: MG-3446

Check `.claude/worktrees/build-tokens/QUIET` first; use the slot's build and test wrappers (CLAUDE.md slot rules).

1. Configure, build target `mg_repo_check`, then
   `ctest --preset agent-ninja-release -R "^governance\.(research_|r6_repo_check_)"`: all pass.
2. `mg_repo_check research-records --part registers`: the OK line with 20 claim records and the known numbers; compare
   the totals with research.md and explain a difference.
3. Copy the literature folder to a temporary folder, add a free-text `review_status` to one contrary entry of C20, run
   with `--literature-dir <copy>`: exit 1, rule `review-status`, claim C20, all its rows listed. Delete the copy.
