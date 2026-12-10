# Quickstart: MG-1113 validation (per wave, on the wave's commit)

Prerequisites: the change's own Release build tree (never the frozen bin-root or the freeze worktree).

1. `ctest -R "^governance\.r8_moved_paths_unread$"` -> pass (old paths gone, bytes equal, no reader, no dynamic read).
2. `mg_repo_check docs-count` on the wave's commit -> total = previous total - rows moved; record in the wave footer.
3. Targeted tests: the tests of every touched `tests/` folder and `ctest -R "^(governance|docs)\."` -> pass.
4. Batch gate (lead) -> green with no golden change.
