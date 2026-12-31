# Quickstart: MG-3445

Check `.claude/worktrees/build-tokens/QUIET` first; use the slot's build and test wrappers (CLAUDE.md slot rules).

1. Configure, build target `mg_repo_check`, then
   `ctest --preset agent-ninja-release -R "^governance\.(research_|r6_repo_check_)"`: all pass.
2. If main still has no rules files, write the nine files of `origin/research/paper` to a temporary folder outside the
   repository (`git archive origin/research/paper docs/lab/paper/rules`, unpacked there) and run the part with
   `--rules-dir`: the OK line names 9 files (or the number there is by then).
