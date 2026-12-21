# Quickstart

1. Build `mg_core_tests` (Release).
2. `ctest -R "^backlog\.r8_371\."`: 4 tests pass.
3. Read `tests/r6/transforms/detector-rates.json`: for `top_voice`, the row `inner_voice` has a low recall; for `all_voices`
   it is high.
4. Change one count in that file and run `backlog.r8_371.ac01` again: it fails.
