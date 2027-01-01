# Quickstart: MG-3445

Check `.claude/worktrees/build-tokens/QUIET` first; use the slot's build and test wrappers (CLAUDE.md slot rules).

1. Configure, build target `mg_repo_check`, then
   `ctest --preset agent-ninja-release -R "^(backlog\.cap_0517\.ac01_add_checker_research_ledger|governance\.r6_repo_check_.*)$"`: all pass.
   Then, by hand, `mg_repo_check research-records --part rules --root <checkout>`: the OK line names at least 1 rules file.
2. (Main has a rules file since 2026-12; this step is only for a checkout without one.) Write the nine files of `origin/research/paper` to a temporary folder outside the
   repository (`git archive origin/research/paper docs/lab/paper/rules`, unpacked there) and run the part with
   `--rules-dir`: the OK line names 9 files (or the number there is by then).
