# Quickstart: MG-1246

From the slot root, through the build token (CLAUDE.md slot rules):

1. Build Release (`agent-ninja-release`).
2. `ctest --preset agent-ninja-release -R "portable_math|x8_contour_wave|x1_census|golden" -j 8`: all pass.
3. Planted: `mg_repo_check portable-math-calls --self-test` prints `self-test: OK`.
4. Push the branch: Windows, Linux and macOS CI run `regression.x1_census` and `regression.x8_contour_wave_census`.
