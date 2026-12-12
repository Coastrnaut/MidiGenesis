# Quickstart: MG-3447

Check `.claude/worktrees/build-tokens/QUIET` first; use the slot's build and test wrappers (CLAUDE.md slot rules).

1. Configure, build target `mg_repo_check`, then
   `ctest --preset agent-ninja-release -R "^governance\.(research_|r6_repo_check_)"`: all pass.
2. `mg_repo_check research-records --part proposals`: the OK line; compare the numbers with research.md.
3. The same with `--proposal docs/lab/paper/evidence/literature/review-round5-C05.json`: each proposal whose old text is
   gone is listed with its place. Look one of them up by hand.
