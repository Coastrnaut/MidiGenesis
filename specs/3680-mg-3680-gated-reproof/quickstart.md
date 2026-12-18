# Quickstart: MG-3680 validation

1. Build: `cmake --build --preset agent-ninja-release --target midigenesis mg_core_tests` (through the build token).
2. Core check: `ctest --preset agent-ninja-release -R "^core\.factory_reprove$"` — plants every quarantine code on
   synthetic songs and steps, checks a 1e-15 drift is reproved and that song folders are unchanged.
3. CLI check: `ctest --preset agent-ninja-release -R "^cli\.factory_reprove$"` — records a dev song from a fixture reply
   (`factory record init`, `factory post`), re-proves it (exit 0, `purpose` dev, both builds), plants a changed number in
   a copy (exit 5, `reprove.score_differs`), and refuses an existing output folder (exit 2).
4. Regression: `ctest -R "^(core|cli)\.factory_"` — the post-step tests still pass after the computation split.
