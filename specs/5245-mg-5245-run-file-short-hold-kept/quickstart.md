# Quickstart: check it

From the worktree, with the project's build wrapper and token (see CLAUDE.md):

1. Build `mg_core_tests`, `midigenesis_ws`, the workspace tests and the CLI tests.
2. `ctest --preset agent-ninja-release -R "^(core\.held_file|core\.factory_held|workspace\.held_folder|cli\.factory_held_files)$"`: all pass. They take about a minute, because the holds are real.
3. `ctest --preset agent-ninja-release -R "^core\.factory_"`: the runner's older tests pass.
4. Search: no `ownsRunnerLock` and no loop with its own `Sleep(delay)` is left in `src/platform/platform_windows.cpp`.

By hand: start a mock batch, open its `runner.lock` in a program that keeps it open for two seconds, and see that the batch goes on. Keep it open for more than two minutes: the text names `runner.lock`.
