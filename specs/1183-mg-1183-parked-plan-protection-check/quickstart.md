# Quickstart: validating MG-1183

1. `ctest --preset windows-msvc-release -R "^docs\.parked_plan_protected(_negative)?$"` passes.
2. Each planted tree under `tests/docs/parked_plan/planted/` fails with its file and row named.
3. `git status` after the feature shows only added files: nothing moved, renamed or deleted.
